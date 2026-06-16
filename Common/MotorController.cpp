#include "MotorController.h"
#include "CurveSpeedCalibration.h"
#include "CurveMotorCommand.h"
#include <QElapsedTimer>
#include <QSignalBlocker>
#include <limits>

namespace
{
const int MONITOR_NORMAL_INTERVAL_MS = 1000;
const int MONITOR_BACKOFF_INTERVAL_MS = 5000;
const int MONITOR_READ_TIMEOUT_MS = 60;
const int MONITOR_FAILURES_BEFORE_BACKOFF = 2;

bool isMotorInt32Position (qint64 position)
{
    return position >= std::numeric_limits<int32_t>::min ()
            && position <= std::numeric_limits<int32_t>::max ();
}

bool readMotorLimitPair (const QString &positiveKey,
                         const QString &negativeKey,
                         qint64 &positiveLimit,
                         qint64 &negativeLimit)
{
    bool posOk = false;
    bool negOk = false;
    positiveLimit = getConfigItem ("/config.ini", "Calibration", positiveKey).toLongLong (&posOk);
    negativeLimit = getConfigItem ("/config.ini", "Calibration", negativeKey).toLongLong (&negOk);
    return posOk
            && negOk
            && positiveLimit != negativeLimit
            && isMotorInt32Position (positiveLimit)
            && isMotorInt32Position (negativeLimit);
}

bool readMotorConfiguredPositionLimits (int32_t &minPosition, int32_t &maxPosition)
{
    qint64 positiveLimit = 0;
    qint64 negativeLimit = 0;
    if (!readMotorLimitPair (QStringLiteral ("soft_pos_limit"),
                             QStringLiteral ("soft_neg_limit"),
                             positiveLimit,
                             negativeLimit)
            && !readMotorLimitPair (QStringLiteral ("pos_limit"),
                                    QStringLiteral ("neg_limit"),
                                    positiveLimit,
                                    negativeLimit))
    {
        return false;
    }

    minPosition = static_cast<int32_t> (qMin (positiveLimit, negativeLimit));
    maxPosition = static_cast<int32_t> (qMax (positiveLimit, negativeLimit));
    return true;
}

void readMotorSafePositionRange (int32_t &minPosition, int32_t &maxPosition)
{
    if (readMotorConfiguredPositionLimits (minPosition, maxPosition))
    {
        return;
    }

    minPosition = MIN_NEGATIVE_POSITION;
    maxPosition = MAX_POSITIVE_POSITION;
}

int32_t readMotorMiddlePosition ()
{
    int32_t minPosition = 0;
    int32_t maxPosition = 0;
    const bool hasLimits = readMotorConfiguredPositionLimits (minPosition, maxPosition);

    bool resetOk = false;
    const qint64 resetPosition = getConfigItem ("/config.ini", "Calibration", "reset_pos").toLongLong (&resetOk);
    if (resetOk && isMotorInt32Position (resetPosition))
    {
        const int32_t intResetPosition = static_cast<int32_t> (resetPosition);
        if (!hasLimits || (intResetPosition >= minPosition && intResetPosition <= maxPosition))
        {
            return intResetPosition;
        }
    }

    if (hasLimits)
    {
        return static_cast<int32_t> ((static_cast<qint64> (minPosition) + static_cast<qint64> (maxPosition)) / 2);
    }

    return MIDDLE_POSITION;
}
}

MotorController::MotorController (QObject *parent) : QObject (parent),
                                                     m_isRunning (false),
                                                     m_monitorCommunicationFailureCount (0),
                                                     m_monitorBackoffLogged (false)
{
    m_serialPort   = std::unique_ptr<QSerialPort> (new QSerialPort ());
    m_timer        = std::unique_ptr<QTimer> (new QTimer (this));
    m_monitorTimer = std::unique_ptr<QTimer> (new QTimer (this));

    // 绑定接收信号
    connect (m_serialPort.get (), &QSerialPort::readyRead, this, &MotorController::handleReadData);

    // 连接串口错误信号
    connect (m_serialPort.get (), &QSerialPort::errorOccurred, this, &MotorController::handleSerialError);

    // 定时器间隔
    m_timer->setInterval (100);

    // 连接定时器超时信号到槽函数
    connect (m_timer.get (), &QTimer::timeout, this, &MotorController::readRegisterValue);

    // 连接监控定时器
    m_monitorTimer->setInterval (MONITOR_NORMAL_INTERVAL_MS); // 1秒间隔
    connect (m_monitorTimer.get (), &QTimer::timeout, this, &MotorController::monitorMotorStatus);
}

MotorController::~MotorController ()
{
    // 确保断开连接
    disconnectPort ();
}

// 连接串口
bool MotorController::connectPort (const QString &portName, QSerialPort::BaudRate baudRate, QSerialPort::DataBits dataBits, QSerialPort::Parity parity,
                                   QSerialPort::StopBits stopBits)
{
    if (m_serialPort->isOpen ())
    {
        disconnectPort ();
    }

    m_serialPort->setPortName (portName);
    m_serialPort->setBaudRate (baudRate);
    m_serialPort->setDataBits (dataBits);
    m_serialPort->setParity (parity);
    m_serialPort->setStopBits (stopBits);

    if (m_serialPort->open (QIODevice::ReadWrite))
    {
        m_monitorCommunicationFailureCount = 0;
        m_monitorBackoffLogged             = false;
        m_monitorTimer->setInterval (MONITOR_NORMAL_INTERVAL_MS);
        // 开启定时器，检测电机运动状态
        m_timer->start ();
        // 启动实时监控
        startMotorMonitoring ();
        cout << "已连接到串口: " + portName;
        return true;
    }
    else
    {
        cout << "打开串口失败: " + m_serialPort->errorString ();
        return false;
    }
}

// 断开串口
void MotorController::disconnectPort ()
{
    if (m_serialPort->isOpen ())
    {
        // 关闭定时器
        m_timer->stop ();
        m_monitorTimer->stop ();

        // 失能电机
        disableMotor ();

        // 关闭串口
        m_serialPort->close ();

        cout << "已断开连接";
    }
}

// 电机模式切换-切换为速度模式
bool MotorController::modeChange2Speed ()
{
    QByteArray cmd;
    cmd.resize (8);
    cmd[0] = 0x01;
    cmd[1] = 0x06;
    cmd[2] = 0x02;
    cmd[3] = 0x00;
    cmd[4] = 0x00;
    cmd[5] = 0x00;
    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (cmd.left (6));
    cmd[6]              = crcBytes[0]; // CRC低字节
    cmd[7]              = crcBytes[1]; // CRC高字节

    bool result = sendCommandWithClearBuffer (cmd, 300);
    if (result)
    {
        result = writeRegister16 (0x06, 0x02, 4, 300);
    }
    if (result)
    {
        cout << "切换为速度模式 成功，速度来源=通讯给定";
    }
    else
    {
        cout << "切换为速度模式 失败";
    }
    return result;
}

// 电机模式切换-切换为位置模式
bool MotorController::modeChange2Position ()
{
    QByteArray cmd;
    cmd.resize (8);
    cmd[0] = 0x01;
    cmd[1] = 0x06;
    cmd[2] = 0x02;
    cmd[3] = 0x00;
    cmd[4] = 0x00;
    cmd[5] = 0x01;
    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (cmd.left (6));
    cmd[6]              = crcBytes[0]; // CRC低字节
    cmd[7]              = crcBytes[1]; // CRC高字节

    bool result = sendCommandWithClearBuffer (cmd, 300);
    if (result)
    {
        cout << "切换为时间模式 成功";
    }
    else
    {
        cout << "切换为时间模式 失败";
    }
    return result;
}

// 使能电机
bool MotorController::enableMotor ()
{
    QByteArray cmd;
    cmd.resize (8);
    cmd[0] = 0x01;
    cmd[1] = 0x06;
    cmd[2] = 0x31;
    cmd[3] = 0x00;
    cmd[4] = 0x00;
    cmd[5] = 0x01;
    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (cmd.left (6));
    cmd[6]              = crcBytes[0]; // CRC低字节
    cmd[7]              = crcBytes[1]; // CRC高字节

    bool result = sendCommandWithClearBuffer (cmd, 300);
    if (result)
    {
        //        cout << "电机已使能";
    }
    else
    {
        cout << "电机使能失败";
    }
    return result;
}

// 失能电机
bool MotorController::disableMotor ()
{
    QByteArray cmd;
    cmd.resize (8);
    cmd[0] = 0x01;
    cmd[1] = 0x06;
    cmd[2] = 0x31;
    cmd[3] = 0x00;
    cmd[4] = 0x00;
    cmd[5] = 0x00;
    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (cmd.left (6));
    cmd[6]              = crcBytes[0]; // CRC低字节
    cmd[7]              = crcBytes[1]; // CRC高字节

    bool result = sendCommandWithClearBuffer (cmd, 300);
    if (result)
    {
        m_isRunning = false;
        // cout << "电机已失能";
    }
    else
    {
        cout << "电机失能失败";
    }
    return result;
}

// 软件复位
bool MotorController::softwareReset ()
{
    QByteArray cmd;
    cmd.resize (8);
    cmd[0] = 0x01;
    cmd[1] = 0x06;
    cmd[2] = 0x0d;
    cmd[3] = 0x00;
    cmd[4] = 0x00;
    cmd[5] = 0x01;
    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (cmd.left (6));
    cmd[6]              = crcBytes[0]; // CRC低字节
    cmd[7]              = crcBytes[1]; // CRC高字节

    bool result = sendCommandWithClearBuffer (cmd, 300);
    if (result)
    {
        cout << "软件复位成功";
    }
    else
    {
        cout << "软件复位失败";
    }
    return result;
}

// 故障复位
bool MotorController::faultReset ()
{
    setMotorSpeed (0);
    disableMotor ();
    QThread::msleep (100);

    const bool resetHigh = writeRegister16 (0x0d, 0x01, 1, 300);
    QThread::msleep (100);
    const bool resetLow = writeRegister16 (0x0d, 0x01, 0, 300);

    const bool result = resetHigh && resetLow;
    if (result)
    {
        cout << "故障复位成功";
    }
    else
    {
        cout << "故障复位失败: 置位=" << resetHigh << "复位=" << resetLow;
    }
    return result;
}

// 汽缸是否复位
bool MotorController::isReset ()
{
    QString isReset = getConfigItem ("/config.ini", "System", "reset");
    return (isReset == "0") ? false : true;
}

// 获取汽缸当前位置
QString MotorController::getPosition ()
{
    return getConfigItem ("/config.ini", "System", "position");
}

// 初始化电机到0圈位置
void MotorController::initializeMotor ()
{
}

// 初始化电机到中间位置
void MotorController::initializeMotorToMiddle ()
{
}

// 获取当前状态
bool MotorController::isConnected () const
{
    return m_serialPort->isOpen ();
}

// 读取电机状态值（通用函数）
QByteArray MotorController::readMotorStatus (uint8_t regHighByte, uint8_t regLowByte, uint16_t wordCount, int timeoutMs)
{
    QByteArray result; // 统一返回路径

    if (!m_serialPort->isOpen ())
    {
        cout << "串口未连接，无法读取状态";
        return result;
    }

    // 在同步读取期间，暂停轮询定时器并阻断readyRead信号，避免异步槽抢占串口数据
    bool timerWasActive = m_timer->isActive ();
    if (timerWasActive)
    {
        m_timer->stop ();
    }
    QSignalBlocker signalBlocker (m_serialPort.get ());

    // 构建Modbus读取命令，按照通讯手册格式
    QByteArray cmd;
    cmd.resize (8);
    cmd[0] = 0x01;                    // 从站地址
    cmd[1] = 0x03;                    // 功能码：读保持寄存器
    cmd[2] = regHighByte;             // 寄存器地址高字节
    cmd[3] = regLowByte;              // 寄存器地址低字节
    cmd[4] = (wordCount >> 8) & 0xFF; // 寄存器数量高字节
    cmd[5] = wordCount & 0xFF;        // 寄存器数量低字节

    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (cmd.left (6));
    cmd[6]              = crcBytes[0]; // CRC低字节
    cmd[7]              = crcBytes[1]; // CRC高字节

    // 打印发送的命令（调试用）- 已屏蔽
    // QString cmdHex;
    // for (int i = 0; i < cmd.size (); i++)
    // {
    //     cmdHex += QString ("%1 ").arg ((unsigned char)cmd.at (i), 2, 16, QChar ('0'));
    // }
    // cout << "发送状态读取命令: " << cmdHex;

    // 清空缓冲区，确保无历史残留
    m_serialPort->clear ();

    // 发送命令
    if (m_serialPort->write (cmd) != cmd.size ())
    {
        cout << "发送读取命令失败";
        if (timerWasActive)
            m_timer->start ();
        return result;
    }

    // 等待数据写出到底层（最多100ms）
    m_serialPort->waitForBytesWritten (100);
    m_serialPort->flush ();

    // 等待响应。默认保持原有1500ms行为，实时曲线采样传入短超时避免拖住控制循环。
    QByteArray response;
    const int  boundedTimeoutMs = qMax (1, timeoutMs);
    QElapsedTimer timeoutTimer;
    timeoutTimer.start ();

    while (timeoutTimer.elapsed () < boundedTimeoutMs)
    {
        const int remainingMs = boundedTimeoutMs - static_cast<int> (timeoutTimer.elapsed ());
        const int waitMs      = qBound (1, remainingMs, 50);
        if (m_serialPort->waitForReadyRead (waitMs))
        {
            response.append (m_serialPort->readAll ());

            // 检查是否收到完整响应
            if (response.size () >= 3)
            {
                // 错误响应 (功能码 | 0x80)
                if (response.at (1) == (char)(0x03 | 0x80))
                {
                    cout << "读取状态出错，错误码: " << QString ("0x%1").arg ((unsigned char)response.at (2), 2, 16, QChar ('0'));
                    response.clear ();
                    break;
                }

                // 正常响应格式检查
                if (response.at (1) == 0x03 && response.size () >= 5)
                {
                    int expectedDataBytes  = (uint8_t)response.at (2);  // 数据字节数
                    int expectedTotalBytes = 3 + expectedDataBytes + 2; // 头部 + 数据 + CRC

                    if (response.size () >= expectedTotalBytes)
                    {
                        // 验证CRC
                        QByteArray dataForCRC    = response.left (3 + expectedDataBytes);
                        QByteArray receivedCRC   = response.mid (3 + expectedDataBytes, 2);
                        QByteArray calculatedCRC = calculateCRC (dataForCRC);

                        if ((uint8_t)receivedCRC[0] == (uint8_t)calculatedCRC[0] && (uint8_t)receivedCRC[1] == (uint8_t)calculatedCRC[1])
                        {
                            // 返回数据部分（不包含头部和CRC）
                            QByteArray data = response.mid (3, expectedDataBytes);

                            result = data;
                            break;
                        }
                        else
                        {
                            cout << "CRC校验失败";
                            response.clear ();
                            break;
                        }
                    }
                }
            }
        }
    }

    if (result.isEmpty () && response.isEmpty ())
    {
        cout << "读取状态超时";
    }

    // 恢复轮询定时器
    if (timerWasActive)
    {
        m_timer->start ();
    }

    return result;
}

// 便捷函数：读取当前运行模式 (H02.02)
QByteArray MotorController::readCurrentMode ()
{
    return readMotorStatus (0x02, 0x02, 2); // 读取H02.02寄存器，2字长
}

// 便捷函数：读取当前速度值 (H06.03)
QByteArray MotorController::readMotorSpeed ()
{
    return readMotorStatus (0x06, 0x03, 2); // 读取H06.03寄存器，2字长
}

// 便捷函数：读取当前位置值 (H05.07)
QByteArray MotorController::readMotorPosition ()
{
    return readMotorStatus (0x05, 0x07, 2); // 读取H05.07寄存器，2字长（32位值需要2个字长）
}

// 便捷函数：读取实际电机转速 (H0b.00)
QByteArray MotorController::readActualSpeed ()
{
    return readMotorStatus (0x0B, 0x00, 1); // 读取H0b.00寄存器，1字长（16位有符号值）
}

QByteArray MotorController::readActualSpeedFast (int timeoutMs)
{
    return readMotorStatus (0x0B, 0x00, 1, timeoutMs);
}

// 便捷函数：读取绝对位置计数器 (H0b.07)
QByteArray MotorController::readAbsolutePosition ()
{
    return readMotorStatus (0x0B, 0x07, 2); // 读取H0b.07寄存器，2字长（32位有符号值）
}

QByteArray MotorController::readAbsolutePositionFast (int timeoutMs)
{
    return readMotorStatus (0x0B, 0x07, 2, timeoutMs);
}

// 便捷函数：读取故障记录 (H0b.33, 地址0x0B33)
QByteArray MotorController::readFaultRecord ()
{
    return readMotorStatus (0x0B, 0x33, 1); // 读取H0b.33寄存器，地址0x0B33，1字长（16位无符号值）
}

// 便捷函数：读取内部故障码 (H0b.45, 地址0x0B45)
QByteArray MotorController::readInternalFaultCode ()
{
    return readMotorStatus (0x0B, 0x45, 1); // 读取H0b.45寄存器，地址0x0B45，1字长（16位无符号值）
}

// 便捷函数：读取高精度实际转速 (H0b.55, 地址0x0B37)
QByteArray MotorController::readHighPrecisionSpeed ()
{
    return readMotorStatus (0x0B, 0x37, 2); // 读取H0b.55寄存器，地址0x0B37，2字长（32位有符号值）
}

QByteArray MotorController::readHighPrecisionSpeedFast (int timeoutMs)
{
    return readMotorStatus (0x0B, 0x37, 2, timeoutMs);
}

// 便捷函数：读取DI输入信号状态 (H0b.03, 地址0x0B03)
QByteArray MotorController::readDIInputStatus ()
{
    return readMotorStatus (0x0B, 0x03, 1); // 读取H0b.03寄存器，地址0x0B03，1字长（16位无符号值）
}

// 便捷函数：读取系统状态 (H0b.05, 地址0x0B05)
QByteArray MotorController::readSystemStatus ()
{
    return readMotorStatus (0x0B, 0x05, 1); // 读取H0b.05寄存器，地址0x0B05，1字长（16位无符号值）
}

// 便捷函数：读取编码器温度 (H0b.42, 地址0x0B42)
QByteArray MotorController::readEncoderTemperature ()
{
    return readMotorStatus (0x0B, 0x42, 1); // 读取H0b.42寄存器，地址0x0B42，1字长（16位有符号值）
}

// 便捷函数：解析转速数据为rpm值
int16_t MotorController::parseSpeedToRpm (const QByteArray &speedData)
{
    if (speedData.size () < 2)
    {
        cout << "转速数据长度不足";
        return 0;
    }

    // 将字节数据转换为有符号16位整数
    // 按照Modbus协议，高字节在前，低字节在后
    int16_t rpm = (static_cast<int16_t> (static_cast<uint8_t> (speedData.at (0))) << 8) | static_cast<uint8_t> (speedData.at (1));

    // cout << "解析转速: " << rpm << " rpm";
    return rpm;
}

// 便捷函数：解析高精度转速数据（32位，0.1rpm精度）
float MotorController::parseHighPrecisionSpeedToRpm (const QByteArray &speedData)
{
    if (speedData.size () < 4)
    {
        cout << "高精度转速数据长度不足";
        return 0.0f;
    }

    // 设备返回32位为“低字在前、高字在后”，每个16位字内部是高字节在前
    // 组合成 32 位有符号值（0.1 rpm 精度）
    uint16_t lowWord  = (static_cast<uint16_t> (static_cast<uint8_t> (speedData.at (0))) << 8) | static_cast<uint8_t> (speedData.at (1));
    uint16_t highWord = (static_cast<uint16_t> (static_cast<uint8_t> (speedData.at (2))) << 8) | static_cast<uint8_t> (speedData.at (3));
    int32_t  rawValue = static_cast<int32_t> ((static_cast<uint32_t> (highWord) << 16) | lowWord);

    // 转换为实际转速值：原始值除以10得到0.1rpm精度的转速
    float rpm = static_cast<float> (rawValue) / 10.0f;

    // cout << "解析高精度转速: " << rpm << " rpm (精度0.1rpm)";
    return rpm;
}

// 便捷函数：解析32位位置数据
int32_t MotorController::parsePositionToUnits (const QByteArray &positionData)
{
    if (positionData.size () < 4)
    {
        cout << "位置数据长度不足";
        return -1;
    }

    // 设备返回32位为“低字在前，高字在后”，每个16位字内部是高字节在前
    // 示例: 原始字节 "97 4A 05 6E" 应解析为 0x056E974A ≈ 91,133,770
    uint16_t lowWord  = (static_cast<uint16_t> (static_cast<uint8_t> (positionData.at (0))) << 8) | static_cast<uint8_t> (positionData.at (1));
    uint16_t highWord = (static_cast<uint16_t> (static_cast<uint8_t> (positionData.at (2))) << 8) | static_cast<uint8_t> (positionData.at (3));
    int32_t  position = (static_cast<int32_t> (highWord) << 16) | lowWord;

    // cout << "解析绝对位置: " << position << " 指令单位";
    return position;
}

// 便捷函数：解析故障记录数据
uint16_t MotorController::parseFaultRecord (const QByteArray &faultData)
{
    if (faultData.size () < 2)
    {
        cout << "故障记录数据长度不足";
        return 0;
    }

    // 将字节数据转换为无符号16位整数
    // 按照Modbus协议，高字节在前，低字节在后
    uint16_t faultIndex = (static_cast<uint16_t> (static_cast<uint8_t> (faultData.at (0))) << 8) | static_cast<uint8_t> (faultData.at (1));

    // cout << "解析故障记录索引: " << faultIndex;
    return faultIndex;
}

// 便捷函数：解析内部故障码数据
uint16_t MotorController::parseInternalFaultCode (const QByteArray &faultCodeData)
{
    if (faultCodeData.size () < 2)
    {
        cout << "内部故障码数据长度不足";
        return 0;
    }

    // 将字节数据转换为无符号16位整数
    // 按照Modbus协议，高字节在前，低字节在后
    uint16_t faultCode = (static_cast<uint16_t> (static_cast<uint8_t> (faultCodeData.at (0))) << 8) | static_cast<uint8_t> (faultCodeData.at (1));

    // cout << "解析内部故障码: 0x" << QString ("%1").arg (faultCode, 4, 16, QChar ('0')).toUpper ();
    return faultCode;
}

// 便捷函数：解析DI输入状态数据
uint16_t MotorController::parseDIInputStatus (const QByteArray &diData)
{
    if (diData.size () < 2)
    {
        cout << "DI输入状态数据长度不足";
        return 0;
    }

    // 响应为高8位在前、低8位在后。多数伺服DI为“有效为低”，因此做归一化：触发=1
    uint16_t raw      = (static_cast<uint16_t> (static_cast<uint8_t> (diData.at (0))) << 8) | static_cast<uint8_t> (diData.at (1));
    uint16_t diStatus = (~raw) & 0x00FF; // 仅保留低8位（DI1~DI8），并取反为“1=触发”

    return diStatus;
}

// 便捷函数：解析系统状态数据
uint16_t MotorController::parseSystemStatus (const QByteArray &statusData)
{
    if (statusData.size () < 2)
    {
        cout << "系统状态数据长度不足";
        return 0;
    }

    // 响应为高8位在前、低8位在后
    uint16_t status = (static_cast<uint16_t> (static_cast<uint8_t> (statusData.at (0))) << 8) | static_cast<uint8_t> (statusData.at (1));

    // qDebug() << QTime::currentTime().toString("HH:mm:ss") << "解析系统状态: " << m_systemStatus << " (0x" << QString::number(m_systemStatus, 16).toUpper().rightJustified(4, '0')
    // << ")";
    return status;
}

// 直接获取当前转速rpm值
int16_t MotorController::getCurrentSpeedRpm ()
{
    QByteArray speedData = readActualSpeed ();
    if (speedData.isEmpty ())
    {
        cout << "读取转速失败";
        return 0;
    }

    return parseSpeedToRpm (speedData);
}

int16_t MotorController::getCurrentSpeedRpmFast (int timeoutMs, bool *ok)
{
    QByteArray speedData = readActualSpeedFast (timeoutMs);
    if (speedData.isEmpty ())
    {
        if (ok)
        {
            *ok = false;
        }
        return 0;
    }

    if (ok)
    {
        *ok = true;
    }
    return parseSpeedToRpm (speedData);
}

// 直接获取当前高精度转速rpm值（0.1rpm精度）
float MotorController::getCurrentHighPrecisionSpeedRpm ()
{
    QByteArray speedData = readHighPrecisionSpeed ();
    if (speedData.isEmpty ())
    {
        cout << "读取高精度转速失败";
        return 0.0f;
    }

    return parseHighPrecisionSpeedToRpm (speedData);
}

float MotorController::getCurrentHighPrecisionSpeedRpmFast (int timeoutMs, bool *ok)
{
    QByteArray speedData = readHighPrecisionSpeedFast (timeoutMs);
    if (speedData.isEmpty ())
    {
        if (ok)
        {
            *ok = false;
        }
        return 0.0f;
    }

    if (ok)
    {
        *ok = true;
    }
    return parseHighPrecisionSpeedToRpm (speedData);
}

// 直接获取当前绝对位置值
int32_t MotorController::getCurrentAbsolutePosition ()
{
    QByteArray positionData = readAbsolutePosition ();
    if (positionData.isEmpty ())
    {
        cout << "读取绝对位置失败";
        return -1;
    }

    int32_t currentPosition = parsePositionToUnits (positionData);

    // 计算当前速度（基于位置变化）
    static int32_t lastPosition  = -1;
    static qint64  lastTimeStamp = -1;
    static bool    firstCall     = true;

    qint64 currentTime = QDateTime::currentMSecsSinceEpoch ();

    if (!firstCall && lastPosition != -1 && lastTimeStamp != -1)
    {
        // 计算位置差和时间差
        int32_t positionDiff = currentPosition - lastPosition;
        qint64  timeDiff     = currentTime - lastTimeStamp; // 毫秒

        if (timeDiff > 0) // 避免除零
        {
            // 计算速度：位置差(指令单位) / 时间差(秒)
            double timeDiffSeconds  = timeDiff / 1000.0;
            double speedUnitsPerSec = static_cast<double> (positionDiff) / timeDiffSeconds;

            // 转换为 L/s（1升 = 40700个编码器单位，使用配置值）
            uint32_t oneCricle = getOneCricleValue ();
            if (oneCricle > 0)
            {
                double speedLitersPerSec = speedUnitsPerSec / static_cast<double> (oneCricle);
                // cout << QString ("计算当前速度: %1 单位/s (%2 L/s), 位置变化: %3, 时间差: %4 ms")
                //             .arg (speedUnitsPerSec, 0, 'f', 2)
                //             .arg (speedLitersPerSec, 0, 'f', 3)
                //             .arg (positionDiff)
                //             .arg (timeDiff);
            }
            else
            {
                // cout << QString ("计算当前速度: %1 单位/s, 位置变化: %2, 时间差: %3 ms").arg (speedUnitsPerSec, 0, 'f', 2).arg (positionDiff).arg (timeDiff);
            }
        }
    }

    // 更新上次位置和时间戳
    lastPosition  = currentPosition;
    lastTimeStamp = currentTime;
    firstCall     = false;

    return currentPosition;
}

int32_t MotorController::getCurrentAbsolutePositionFast (int timeoutMs, bool *ok)
{
    QByteArray positionData = readAbsolutePositionFast (timeoutMs);
    if (positionData.isEmpty ())
    {
        if (ok)
        {
            *ok = false;
        }
        return -1;
    }

    if (ok)
    {
        *ok = true;
    }
    return parsePositionToUnits (positionData);
}

// 获取优化后的位置值（使用高精度转速进行补偿）
int64_t MotorController::getOptimizedPosition ()
{
    // 1. 读取编码器绝对位置（主传感器）
    int32_t encoderPos = getCurrentAbsolutePosition ();

    if (encoderPos == -1)
    {
        return -1;
    }

    // 2. 读取高精度转速（0.1rpm精度）
    float highPrecSpeed = getCurrentHighPrecisionSpeedRpm ();

    // 3. 使用高精度转速进行位置插值补偿
    static float   lastHighPrecSpeed = 0.0f;
    static qint64  lastUpdateTime    = QDateTime::currentMSecsSinceEpoch ();
    static int32_t lastEncoderPos    = encoderPos;

    qint64 currentTime = QDateTime::currentMSecsSinceEpoch ();

    // 计算位置增量（基于高精度转速积分）
    double positionIncrement = 0.0;

    if (lastUpdateTime > 0 && lastUpdateTime != currentTime)
    {
        double timeDiff = (currentTime - lastUpdateTime) / 1000.0; // 秒

        // 使用平均速度进行积分（梯形积分法，提高精度）
        double avgSpeed = (highPrecSpeed + lastHighPrecSpeed) / 2.0; // rpm

        // 转换为位置单位增量
        // 转速(rpm) × 时间(秒) × (60秒/分钟) × (one_cricle/圈) = 位置增量
        uint32_t oneCricle = getOneCricleValue ();
        positionIncrement  = avgSpeed * timeDiff / 60.0 * static_cast<double> (oneCricle);
    }

    // 4. 融合编码器位置和速度积分位置
    // 如果编码器位置没有变化但速度不为0，使用速度积分
    int32_t encoderPosDiff = encoderPos - lastEncoderPos;

    double optimizedPos = static_cast<double> (encoderPos);

    // 如果编码器位置更新延迟，使用速度积分补偿
    if (std::abs (encoderPosDiff) < 10 && std::abs (highPrecSpeed) > 0.1)
    {
        // 编码器位置可能未及时更新，使用速度积分
        optimizedPos += positionIncrement;
    }
    else
    {
        // 编码器位置已更新，以编码器为主，速度积分为辅助
        optimizedPos = encoderPos + positionIncrement * 0.1; // 10%权重
    }

    // 5. 更新历史数据
    lastHighPrecSpeed = highPrecSpeed;
    lastUpdateTime    = currentTime;
    lastEncoderPos    = encoderPos;

    // 返回64位精度位置值
    int64_t result = static_cast<int64_t> (optimizedPos);

    // 调试输出（可选）
    static int debugCounter = 0;
    if (++debugCounter % 50 == 0) // 每50次输出一次
    {
        cout << QString ("优化位置: 编码器=%1, 速度积分=%2, 优化后=%3 (精度提升)").arg (encoderPos).arg (positionIncrement, 0, 'f', 2).arg (result);
    }

    return result;
}

// 直接获取当前故障记录值
uint16_t MotorController::getCurrentFaultRecord ()
{
    QByteArray faultData = readFaultRecord ();
    if (faultData.isEmpty ())
    {
        cout << "读取故障记录失败";
        return 0;
    }

    return parseFaultRecord (faultData);
}

// 直接获取当前内部故障码值
uint16_t MotorController::getCurrentInternalFaultCode ()
{
    QByteArray faultCodeData = readInternalFaultCode ();
    if (faultCodeData.isEmpty ())
    {
        cout << "读取内部故障码失败";
        return 0;
    }

    return parseInternalFaultCode (faultCodeData);
}

// 直接获取当前DI输入状态值
uint16_t MotorController::getCurrentDIInputStatus ()
{
    QByteArray diData = readDIInputStatus ();
    if (diData.isEmpty ())
    {
        cout << "读取DI输入状态失败";
        return 0;
    }

    return parseDIInputStatus (diData);
}

// 直接获取当前系统状态值
uint16_t MotorController::getCurrentSystemStatus ()
{
    QByteArray statusData = readSystemStatus ();
    if (statusData.isEmpty ())
    {
        cout << "读取系统状态失败";
        return 0;
    }

    return parseSystemStatus (statusData);
}

// 直接获取当前编码器温度值
int16_t MotorController::getCurrentEncoderTemperature ()
{
    QByteArray tempData = readEncoderTemperature ();
    if (tempData.isEmpty ())
    {
        cout << "读取编码器温度失败";
        return -999; // 返回无效温度值
    }

    // 解析为有符号16位整数
    int16_t temperature = (static_cast<int16_t> (static_cast<uint8_t> (tempData.at (0))) << 8) | static_cast<uint8_t> (tempData.at (1));

    // qDebug() << QTime::currentTime().toString("HH:mm:ss") << "编码器温度: " << temperature << "°C";
    // cout << "编码器温度: " << temperature << "°C";
    return temperature;
}

// 获取故障记录描述
QString MotorController::getFaultRecordDescription (uint16_t faultIndex)
{
    QString description;

    switch (faultIndex)
    {
    case 0:
        description = "第1次故障";
        break;
    case 1:
        description = "第2次故障";
        break;
    case 2:
        description = "第3次故障";
        break;
    case 3:
        description = "第4次故障";
        break;
    case 4:
        description = "第5次故障";
        break;
    case 5:
        description = "第6次故障";
        break;
    case 6:
        description = "上6次故障";
        break;
    case 7:
        description = "上7次故障（过温度值，可作为当前驱动器实际温度的参考值）";
        break;
    case 8:
        description = "上8次故障";
        break;
    case 9:
        description = "上9次故障";
        break;
    case 10:
        description = "上10次故障";
        break;
    case 11:
        description = "上11次故障";
        break;
    case 12:
        description = "上12次故障";
        break;
    case 13:
        description = "上13次故障";
        break;
    case 14:
        description = "上14次故障";
        break;
    case 15:
        description = "上15次故障";
        break;
    case 16:
        description = "上16次故障";
        break;
    case 17:
        description = "上17次故障";
        break;
    case 18:
        description = "上18次故障";
        break;
    case 19:
        description = "上19次故障";
        break;
    default:
        description = QString ("未知故障索引: %1").arg (faultIndex);
        break;
    }

    cout << "故障记录描述: " << description;
    return description;
}

// 获取内部故障码的详细信息
QString MotorController::getInternalFaultCodeInfo (uint16_t faultCode)
{
    QString info;

    if (faultCode == 0x0)
    {
        info = "无故障";
    }
    else
    {
        // 分离主码和子码
        uint8_t mainCode = (faultCode >> 8) & 0xFF; // 高字节：故障主码
        uint8_t subCode  = faultCode & 0xFF;        // 低字节：故障子码

        info = QString ("故障主码: 0x%1, 故障子码: 0x%2").arg (mainCode, 2, 16, QChar ('0')).arg (subCode, 2, 16, QChar ('0')).toUpper ();
    }

    cout << "内部故障码详情: " << info;
    return info;
}

// 获取当前故障记录的完整信息
QString MotorController::getCurrentFaultInfo ()
{
    uint16_t faultIndex = getCurrentFaultRecord ();
    if (faultIndex == 0 && readFaultRecord ().isEmpty ())
    {
        return "无法读取故障记录";
    }

    QString description = getFaultRecordDescription (faultIndex);
    QString info        = QString ("故障记录索引: %1, 描述: %2").arg (faultIndex).arg (description);

    cout << "当前故障信息: " << info;
    return info;
}

// 获取当前内部故障码的完整信息
QString MotorController::getCurrentInternalFaultInfo ()
{
    uint16_t faultCode = getCurrentInternalFaultCode ();
    if (faultCode == 0 && readInternalFaultCode ().isEmpty ())
    {
        return "无法读取内部故障码";
    }

    QString codeInfo = getInternalFaultCodeInfo (faultCode);
    QString info     = QString ("内部故障码: 0x%1, %2").arg (faultCode, 4, 16, QChar ('0')).arg (codeInfo).toUpper ();

    cout << "当前内部故障码信息: " << info;
    return info;
}

// DI状态分析函数
QString MotorController::getDIStatusInfo (uint16_t diStatus)
{
    QString binaryStr = getDIBinaryString (diStatus);
    QString info      = QString ("DI状态: %1 (二进制: %2, 十六进制: 0x%3)").arg (diStatus).arg (binaryStr).arg (diStatus, 4, 16, QChar ('0')).toUpper ();

    // 添加各个DI端子的详细状态
    QStringList diDetails;
    for (int i = 1; i <= 8; i++) // DI1到DI8
    {
        bool active = isDIActive (diStatus, i);
        diDetails << QString ("DI%1:%2").arg (i).arg (active ? "1" : "0");
    }

    info += QString (" [%1]").arg (diDetails.join (", "));

    cout << "DI状态信息: " << info;
    return info;
}

QString MotorController::getCurrentDIStatusInfo ()
{
    uint16_t diStatus = getCurrentDIInputStatus ();
    if (diStatus == 0 && readDIInputStatus ().isEmpty ())
    {
        return "无法读取DI输入状态";
    }

    return getDIStatusInfo (diStatus);
}

// 检查指定DI是否激活
bool MotorController::isDIActive (uint16_t diStatus, int diNumber)
{
    if (diNumber < 1 || diNumber > 8)
    {
        cout << "DI端子号无效: " << diNumber << " (有效范围: 1-8)";
        return false;
    }

    // DI1对应bit0，DI2对应bit1，依此类推
    int  bitPosition = diNumber - 1;
    bool active      = (diStatus & (1 << bitPosition)) != 0;

    return active;
}

// 获取DI状态的二进制字符串
QString MotorController::getDIBinaryString (uint16_t diStatus)
{
    QString binaryStr;

    // 从DI8到DI1的顺序显示（从高位到低位）
    for (int i = 7; i >= 0; i--) // bit7到bit0
    {
        bool bitSet = (diStatus & (1 << i)) != 0;
        binaryStr += (bitSet ? "1" : "0");
    }

    return binaryStr;
}

// 限位开关检测函数
bool MotorController::isPositiveLimitActive ()
{
    uint16_t diStatus = getCurrentDIInputStatus ();
    bool     active   = isDIActive (diStatus, 1); // DI1是正向限位开关

    if (active)
    {
        cout << "警告：正向限位开关激活！";
    }

    return active;
}

bool MotorController::isNegativeLimitActive ()
{
    uint16_t diStatus = getCurrentDIInputStatus ();
    bool     active   = isDIActive (diStatus, 2); // DI2是反向限位开关

    if (active)
    {
        cout << "警告：反向限位开关激活！";
    }

    return active;
}

bool MotorController::isAnyLimitActive ()
{
    bool posLimit = isPositiveLimitActive ();
    bool negLimit = isNegativeLimitActive ();

    return posLimit || negLimit;
}

QString MotorController::getLimitSwitchStatus ()
{
    uint16_t diStatus = getCurrentDIInputStatus ();
    bool     posLimit = isDIActive (diStatus, 1); // DI1正向限位
    bool     negLimit = isDIActive (diStatus, 2); // DI2反向限位

    QString status;
    if (!posLimit && !negLimit)
    {
        status = "限位开关状态: 正常 (无限位激活)";
    }
    else
    {
        QStringList activeLimits;
        if (posLimit)
            activeLimits << "正向限位";
        if (negLimit)
            activeLimits << "反向限位";

        status = QString ("限位开关状态: 警告 (%1激活)").arg (activeLimits.join (", "));
    }

    cout << "限位开关状态: " << status;
    return status;
}

// 位置安全检查函数
bool MotorController::isPositionSafe (int32_t position)
{
    int32_t minPosition = 0;
    int32_t maxPosition = 0;
    readMotorSafePositionRange (minPosition, maxPosition);

    bool safe = (position >= minPosition && position <= maxPosition);

    if (!safe)
    {
        cout << "警告：位置 " << position << " 超出安全范围 [" << minPosition << ", " << maxPosition << "]";
    }
    else
    {
        // cout << "位置 " << position << " 在安全范围内";
    }

    return safe;
}

bool MotorController::isCurrentPositionSafe ()
{
    int32_t currentPosition = getCurrentAbsolutePosition ();
    bool    softwareSafe    = isPositionSafe (currentPosition);
    bool    hardwareSafe    = !isAnyLimitActive (); // 硬件限位开关检查

    if (!hardwareSafe)
    {
        cout << "硬件限位开关激活，位置不安全！";
    }

    return softwareSafe && hardwareSafe;
}

QString MotorController::getPositionSafetyInfo (int32_t position)
{
    int32_t minPosition = 0;
    int32_t maxPosition = 0;
    readMotorSafePositionRange (minPosition, maxPosition);

    bool softwareSafe = isPositionSafe (position);
    bool hardwareSafe = !isAnyLimitActive ();

    QString info;
    if (softwareSafe && hardwareSafe)
    {
        info = QString ("位置安全 - 当前位置: %1, 安全范围: [%2, %3], 限位开关: 正常").arg (position).arg (minPosition).arg (maxPosition);
    }
    else
    {
        QStringList issues;
        if (!softwareSafe)
        {
            issues << QString ("软件超限: %1").arg (position > maxPosition ? "正向超限" : "负向超限");
        }
        if (!hardwareSafe)
        {
            issues << "硬件限位激活";
        }

        info = QString ("位置危险！当前位置: %1, 安全范围: [%2, %3], 问题: %4").arg (position).arg (minPosition).arg (maxPosition).arg (issues.join (", "));
    }

    cout << "位置安全信息: " << info;
    return info;
}

// 传入段位，生成指令（多段运行必须设置）
QByteArray MotorController::getParagraphCommand (int32_t paragraph)
{
    // 创建一个指令字节数组，用于设置多段位
    QByteArray command;
    command.resize (8);

    // 设置Modbus基本帧格式
    command.resize (8);
    command[0] = 0x01; // 从站地址
    command[1] = 0x06; // 功能码：写单个寄存器
    command[2] = 0x11; // 寄存器地址高字节
    command[3] = 0x01; // 寄存器地址低字节 (H1101寄存器 - 段号设置寄存器)

    // 将段位数据拆分为2个字节
    command[4] = (paragraph >> 8) & 0xFF; // 高字节
    command[5] = (paragraph) & 0xFF;      // 低字节 (设置段位号，范围1-16)

    // 以十六进制格式打印字节值
    cout << "段位数 字节值(十六进制): " << QString ("0x%1 ").arg ((unsigned char)command[4], 2, 16, QChar ('0'))
         << QString ("0x%1 ").arg ((unsigned char)command[5], 2, 16, QChar ('0'));

    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (command.left (6));
    command[6]          = crcBytes[0]; // CRC低字节
    command[7]          = crcBytes[1]; // CRC高字节

    cout << "生成段位指令: 段位号 = " << paragraph;
    sendCommandWithClearBuffer (command);
    return command;
}

// 获取位移段位地址码
QVector<QByteArray> MotorController::getPositionData ()
{
    QVector<QByteArray> indexs;

    // 1号段的地址 0x0C
    QByteArray indexData_1;
    indexData_1.append (static_cast<char> (0x0C));
    indexs.push_back (indexData_1);

    // 2号段的地址 0x11
    QByteArray indexData_2;
    indexData_2.append (static_cast<char> (0x11));
    indexs.push_back (indexData_2);

    // 3号段的地址 0x16
    QByteArray indexData_3;
    indexData_3.append (static_cast<char> (0x16));
    indexs.push_back (indexData_3);

    // 4号段的地址 0x1B
    QByteArray indexData_4;
    indexData_4.append (static_cast<char> (0x1B));
    indexs.push_back (indexData_4);

    // 5号段的地址 0x20
    QByteArray indexData_5;
    indexData_5.append (static_cast<char> (0x20));
    indexs.push_back (indexData_5);

    // 6号段的地址 0x25
    QByteArray indexData_6;
    indexData_6.append (static_cast<char> (0x25));
    indexs.push_back (indexData_6);

    // 7号段的地址 0x2A
    QByteArray indexData_7;
    indexData_7.append (static_cast<char> (0x2A));
    indexs.push_back (indexData_7);

    // 8号段的地址 0x2F
    QByteArray indexData_8;
    indexData_8.append (static_cast<char> (0x2F));
    indexs.push_back (indexData_8);

    // 9号段的地址 0x34
    QByteArray indexData_9;
    indexData_9.append (static_cast<char> (0x34));
    indexs.push_back (indexData_9);

    // 10号段的地址 0x39
    QByteArray indexData_10;
    indexData_10.append (static_cast<char> (0x39));
    indexs.push_back (indexData_10);

    // 11号段的地址 0x3E
    QByteArray indexData_11;
    indexData_11.append (static_cast<char> (0x3E));
    indexs.push_back (indexData_11);

    // 12号段的地址 0x43
    QByteArray indexData_12;
    indexData_12.append (static_cast<char> (0x43));
    indexs.push_back (indexData_12);

    // 13号段的地址 0x48
    QByteArray indexData_13;
    indexData_13.append (static_cast<char> (0x48));
    indexs.push_back (indexData_13);

    // 14号段的地址 0x4D
    QByteArray indexData_14;
    indexData_14.append (static_cast<char> (0x4D));
    indexs.push_back (indexData_14);

    // 15号段的地址 0x52
    QByteArray indexData_15;
    indexData_15.append (static_cast<char> (0x52));
    indexs.push_back (indexData_15);

    // 16号段的地址 0x57
    QByteArray indexData_16;
    indexData_16.append (static_cast<char> (0x57));
    indexs.push_back (indexData_16);

    return indexs;
}

// 获取位移速度段位地址码
QVector<QByteArray> MotorController::getPositionSpeedData ()
{
    QVector<QByteArray> indexs;

    // 1号段的速度地址 0x0E
    QByteArray indexData_1;
    indexData_1.append (static_cast<char> (0x0E));
    indexs.push_back (indexData_1);

    // 2号段的速度地址 0x13
    QByteArray indexData_2;
    indexData_2.append (static_cast<char> (0x13));
    indexs.push_back (indexData_2);

    // 3号段的速度地址 0x18
    QByteArray indexData_3;
    indexData_3.append (static_cast<char> (0x18));
    indexs.push_back (indexData_3);

    // 4号段的速度地址 0x1D
    QByteArray indexData_4;
    indexData_4.append (static_cast<char> (0x1D));
    indexs.push_back (indexData_4);

    // 5号段的速度地址 0x22
    QByteArray indexData_5;
    indexData_5.append (static_cast<char> (0x22));
    indexs.push_back (indexData_5);

    // 6号段的速度地址 0x27
    QByteArray indexData_6;
    indexData_6.append (static_cast<char> (0x27));
    indexs.push_back (indexData_6);

    // 7号段的速度地址 0x2C
    QByteArray indexData_7;
    indexData_7.append (static_cast<char> (0x2C));
    indexs.push_back (indexData_7);

    // 8号段的速度地址 0x31
    QByteArray indexData_8;
    indexData_8.append (static_cast<char> (0x31));
    indexs.push_back (indexData_8);

    // 9号段的速度地址 0x36
    QByteArray indexData_9;
    indexData_9.append (static_cast<char> (0x36));
    indexs.push_back (indexData_9);

    // 10号段的速度地址 0x3B
    QByteArray indexData_10;
    indexData_10.append (static_cast<char> (0x3B));
    indexs.push_back (indexData_10);

    // 11号段的速度地址 0x40
    QByteArray indexData_11;
    indexData_11.append (static_cast<char> (0x40));
    indexs.push_back (indexData_11);

    // 12号段的速度地址 0x45
    QByteArray indexData_12;
    indexData_12.append (static_cast<char> (0x45));
    indexs.push_back (indexData_12);

    // 13号段的速度地址 0x4A
    QByteArray indexData_13;
    indexData_13.append (static_cast<char> (0x4A));
    indexs.push_back (indexData_13);

    // 14号段的速度地址 0x4F
    QByteArray indexData_14;
    indexData_14.append (static_cast<char> (0x4F));
    indexs.push_back (indexData_14);

    // 15号段的速度地址 0x54
    QByteArray indexData_15;
    indexData_15.append (static_cast<char> (0x54));
    indexs.push_back (indexData_15);

    // 16号段的速度地址 0x59
    QByteArray indexData_16;
    indexData_16.append (static_cast<char> (0x59));
    indexs.push_back (indexData_16);

    return indexs;
}

// 获取位移加减速时间段地址码
QVector<QByteArray> MotorController::getDisplacementAccelerationAndDecelerationTimeData ()
{
    QVector<QByteArray> indexs;

    // 1号段的加减速时间地址 0x0F
    QByteArray indexData_1;
    indexData_1.append (static_cast<char> (0x0F));
    indexs.push_back (indexData_1);

    // 2号段的加减速时间地址 0x14
    QByteArray indexData_2;
    indexData_2.append (static_cast<char> (0x14));
    indexs.push_back (indexData_2);

    // 3号段的加减速时间地址 0x19
    QByteArray indexData_3;
    indexData_3.append (static_cast<char> (0x19));
    indexs.push_back (indexData_3);

    // 4号段的加减速时间地址 0x1E
    QByteArray indexData_4;
    indexData_4.append (static_cast<char> (0x1E));
    indexs.push_back (indexData_4);

    // 5号段的加减速时间地址 0x23
    QByteArray indexData_5;
    indexData_5.append (static_cast<char> (0x23));
    indexs.push_back (indexData_5);

    // 6号段的加减速时间地址 0x28
    QByteArray indexData_6;
    indexData_6.append (static_cast<char> (0x28));
    indexs.push_back (indexData_6);

    // 7号段的加减速时间地址 0x2D
    QByteArray indexData_7;
    indexData_7.append (static_cast<char> (0x2D));
    indexs.push_back (indexData_7);

    // 8号段的加减速时间地址 0x32
    QByteArray indexData_8;
    indexData_8.append (static_cast<char> (0x32));
    indexs.push_back (indexData_8);

    // 9号段的加减速时间地址 0x37
    QByteArray indexData_9;
    indexData_9.append (static_cast<char> (0x37));
    indexs.push_back (indexData_9);

    // 10号段的加减速时间地址 0x3C
    QByteArray indexData_10;
    indexData_10.append (static_cast<char> (0x3C));
    indexs.push_back (indexData_10);

    // 11号段的加减速时间地址 0x41
    QByteArray indexData_11;
    indexData_11.append (static_cast<char> (0x41));
    indexs.push_back (indexData_11);

    // 12号段的加减速时间地址 0x46
    QByteArray indexData_12;
    indexData_12.append (static_cast<char> (0x46));
    indexs.push_back (indexData_12);

    // 13号段的加减速时间地址 0x4B
    QByteArray indexData_13;
    indexData_13.append (static_cast<char> (0x4B));
    indexs.push_back (indexData_13);

    // 14号段的加减速时间地址 0x50
    QByteArray indexData_14;
    indexData_14.append (static_cast<char> (0x50));
    indexs.push_back (indexData_14);

    // 15号段的加减速时间地址 0x55
    QByteArray indexData_15;
    indexData_15.append (static_cast<char> (0x55));
    indexs.push_back (indexData_15);

    // 16号段的加减速时间地址 0x5A
    QByteArray indexData_16;
    indexData_16.append (static_cast<char> (0x5A));
    indexs.push_back (indexData_16);

    return indexs;
}

// 获取位移完成后等待时间段地址码
QVector<QByteArray> MotorController::getWaitingAfterCompletionMigrationTimeData ()
{
    QVector<QByteArray> indexs;

    // 1号段的等待时间地址 0x10
    QByteArray indexData_1;
    indexData_1.append (static_cast<char> (0x10));
    indexs.push_back (indexData_1);

    // 2号段的等待时间地址 0x15
    QByteArray indexData_2;
    indexData_2.append (static_cast<char> (0x15));
    indexs.push_back (indexData_2);

    // 3号段的等待时间地址 0x1A
    QByteArray indexData_3;
    indexData_3.append (static_cast<char> (0x1A));
    indexs.push_back (indexData_3);

    // 4号段的等待时间地址 0x1F
    QByteArray indexData_4;
    indexData_4.append (static_cast<char> (0x1F));
    indexs.push_back (indexData_4);

    // 5号段的等待时间地址 0x24
    QByteArray indexData_5;
    indexData_5.append (static_cast<char> (0x24));
    indexs.push_back (indexData_5);

    // 6号段的等待时间地址 0x29
    QByteArray indexData_6;
    indexData_6.append (static_cast<char> (0x29));
    indexs.push_back (indexData_6);

    // 7号段的等待时间地址 0x2E
    QByteArray indexData_7;
    indexData_7.append (static_cast<char> (0x2E));
    indexs.push_back (indexData_7);

    // 8号段的等待时间地址 0x33
    QByteArray indexData_8;
    indexData_8.append (static_cast<char> (0x33));
    indexs.push_back (indexData_8);

    // 9号段的等待时间地址 0x38
    QByteArray indexData_9;
    indexData_9.append (static_cast<char> (0x38));
    indexs.push_back (indexData_9);

    // 10号段的等待时间地址 0x3D
    QByteArray indexData_10;
    indexData_10.append (static_cast<char> (0x3D));
    indexs.push_back (indexData_10);

    // 11号段的等待时间地址 0x42
    QByteArray indexData_11;
    indexData_11.append (static_cast<char> (0x42));
    indexs.push_back (indexData_11);

    // 12号段的等待时间地址 0x47
    QByteArray indexData_12;
    indexData_12.append (static_cast<char> (0x47));
    indexs.push_back (indexData_12);

    // 13号段的等待时间地址 0x4C
    QByteArray indexData_13;
    indexData_13.append (static_cast<char> (0x4C));
    indexs.push_back (indexData_13);

    // 14号段的等待时间地址 0x51
    QByteArray indexData_14;
    indexData_14.append (static_cast<char> (0x51));
    indexs.push_back (indexData_14);

    // 15号段的等待时间地址 0x56
    QByteArray indexData_15;
    indexData_15.append (static_cast<char> (0x56));
    indexs.push_back (indexData_15);

    // 16号段的等待时间地址 0x5B
    QByteArray indexData_16;
    indexData_16.append (static_cast<char> (0x5B));
    indexs.push_back (indexData_16);

    return indexs;
}

// 获取电机推动气缸一升所需圈数
uint32_t MotorController::getOneCricleValue ()
{
    QString  oneCricle = getConfigItem ("/config.ini", "System", "one_cricle");
    uint32_t value     = oneCricle.toUInt ();

    // 如果配置值为0或无效，使用默认值32596（防止闭环控制失效）
    if (value == 0)
    {
        value = 32596;
    }

    return value;
}

// 获取每秒一升所需要速度
uint16_t MotorController::getOneSpeedValue ()
{
    bool refSpeedOk = false;
    double referenceOneSpeed = getConfigItem ("/config.ini", "Calibration", "curve_reference_one_speed_value").toDouble (&refSpeedOk);
    if (!refSpeedOk || referenceOneSpeed <= 0.0)
    {
        referenceOneSpeed = getConfigItem ("/config.ini", "System", "one_speed").toDouble (&refSpeedOk);
    }

    bool refDiameterOk = false;
    const double referenceDiameterMm = getConfigItem ("/config.ini", "Calibration", "curve_reference_cylinder_diameter_mm").toDouble (&refDiameterOk);
    bool currentDiameterOk = false;
    const double currentDiameterMm = getConfigItem ("/config.ini", "Calibration", "cylinder_diameter_mm").toDouble (&currentDiameterOk);

    uint16_t value = 0;
    if (refSpeedOk && referenceOneSpeed > 0.0 && refDiameterOk && referenceDiameterMm > 0.0 && currentDiameterOk && currentDiameterMm > 0.0)
    {
        value = roundedCurveOneSpeedValue (
            calculateCurveOneSpeedFromReferenceCylinder (referenceOneSpeed, referenceDiameterMm, currentDiameterMm));
    }

    if (value == 0)
    {
        value = getConfigItem ("/config.ini", "System", "one_speed").toUInt ();
    }

    if (value == 0)
    {
        value = 543;
    }

    return value;
}

// 传入移动位置，生成指令[移动位置 | 段位号]
void MotorController::getPositionCommand (int32_t position, uint8_t index)
{
    //    cout << "⚙️ 设置电机位置参数 - 位置:" << position << ", 段位:" << index;

    // 获取段位地址码
    QVector<QByteArray> indexs = getPositionData ();

    // 创建一个指令字节数组，用于设置电机位移量
    QByteArray command;
    command.resize (13);

    // 设置Modbus基本帧格式
    command[0] = 0x01;                         // 从站地址
    command[1] = 0x10;                         // 功能码：写多个寄存器
    command[2] = 0x11;                         // 寄存器起始地址高字节
    command[3] = indexs.at (index - 1).at (0); // 从QByteArray中提取第一个字节
    command[4] = 0x00;                         // 寄存器数量高字节
    command[5] = 0x02;                         // 寄存器数量低字节（2个寄存器=4字节）
    command[6] = 0x04;                         // 后续字节数

    // 将位置数据拆分为4个字节
    command[7]  = (position >> 8) & 0xFF;  // 高字节
    command[8]  = (position) & 0xFF;       // 低字节
    command[9]  = (position >> 24) & 0xFF; // +1高字节
    command[10] = (position >> 16) & 0xFF; // +1低字节

    // 以十六进制格式打印字节值
    cout << "移动圈数 字节值(十六进制): " << QString ("0x%1 ").arg ((unsigned char)command[7], 2, 16, QChar ('0'))
         << QString ("0x%1 ").arg ((unsigned char)command[8], 2, 16, QChar ('0')) << QString ("0x%1 ").arg ((unsigned char)command[9], 2, 16, QChar ('0'))
         << QString ("0x%1 ").arg ((unsigned char)command[10], 2, 16, QChar ('0'));

    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (command.left (11));
    command[11]         = crcBytes[0]; // CRC低字节
    command[12]         = crcBytes[1]; // CRC高字节

    cout << "生成位置指令: 位置 = " << position;
    cout << sendCommandWithClearBuffer (command);
}

// 传入位移速度，生成指令[移动速度 | 段位号]
void MotorController::getPositionSpeedCommeand (int32_t position, uint8_t index)
{
    //    cout << "⚙️ 设置电机速度参数 - 速度:" << position << ", 段位:" << index;

    // 获取段位速度地址码
    QVector<QByteArray> indexs = getPositionSpeedData ();

    // 创建一个指令字节数组，用于设置电机速度
    QByteArray command;
    command.resize (8);

    // 设置Modbus基本帧格式
    command[0] = 0x01;                         // 从站地址
    command[1] = 0x06;                         // 功能码：写单个寄存器
    command[2] = 0x11;                         // 寄存器起始地址高字节
    command[3] = indexs.at (index - 1).at (0); // 从QByteArray中提取第一个字节

    // 将速度数据拆分为2个字节
    command[4] = (position >> 8) & 0xFF; // 高字节
    command[5] = (position) & 0xFF;      // 低字节

    // 以十六进制格式打印字节值
    //    cout << "移动速度 字节值(十六进制): "
    //         << QString("0x%1 ").arg((unsigned char)command[4], 2, 16, QChar('0'))
    //         << QString("0x%1 ").arg((unsigned char)command[5], 2, 16, QChar('0'));

    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (command.left (6));
    command[6]          = crcBytes[0]; // CRC低字节
    command[7]          = crcBytes[1]; // CRC高字节

    //    cout << "生成速度指令: 速度 = " << position;
    sendCommandWithClearBuffer (command);
}

// 传入位移加减速时间，生成指令[加减速时间 | 段位号]
void MotorController::getDisplacementAccelerationAndDecelerationTimeCommand (int32_t position, uint8_t index)
{
    // 获取段位加减速时间地址码
    QVector<QByteArray> indexs = getDisplacementAccelerationAndDecelerationTimeData ();

    // 创建一个指令字节数组，用于设置电机加减速时间
    QByteArray command;
    command.resize (8);

    // 设置Modbus基本帧格式
    command[0] = 0x01;                         // 从站地址
    command[1] = 0x06;                         // 功能码：写单个寄存器
    command[2] = 0x11;                         // 寄存器起始地址高字节
    command[3] = indexs.at (index - 1).at (0); // 从QByteArray中提取第一个字节

    // 将加减速时间数据拆分为2个字节
    command[4] = (position >> 8) & 0xFF; // 高字节
    command[5] = (position) & 0xFF;      // 低字节

    // 以十六进制格式打印字节值
    cout << "移动减速时间 字节值(十六进制): " << QString ("0x%1 ").arg ((unsigned char)command[4], 2, 16, QChar ('0'))
         << QString ("0x%1 ").arg ((unsigned char)command[5], 2, 16, QChar ('0'));

    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (command.left (6));
    command[6]          = crcBytes[0]; // CRC低字节
    command[7]          = crcBytes[1]; // CRC高字节

    cout << "生成加减速时间指令: 时间 = " << position << "ms";
    cout << sendCommandWithClearBuffer (command);
}

// 传入位移完成后等待时间，生成指令[完成后等待时间 | 段位号]
void MotorController::getWaitingAfterCompletionMigrationTimeCommand (int32_t position, uint8_t index)
{
    // 获取段位等待时间地址码
    QVector<QByteArray> indexs = getWaitingAfterCompletionMigrationTimeData ();

    // 创建一个指令字节数组，用于设置电机等待时间
    QByteArray command;
    command.resize (8);

    // 设置Modbus基本帧格式
    command[0] = 0x01;                         // 从站地址
    command[1] = 0x06;                         // 功能码：写单个寄存器
    command[2] = 0x11;                         // 寄存器起始地址高字节
    command[3] = indexs.at (index - 1).at (0); // 从QByteArray中提取第一个字节

    // 将等待时间数据拆分为2个字节
    command[4] = (position >> 8) & 0xFF; // 高字节
    command[5] = (position) & 0xFF;      // 低字节

    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (command.left (6));
    command[6]          = crcBytes[0]; // CRC低字节
    command[7]          = crcBytes[1]; // CRC高字节

    cout << "生成等待时间指令: 时间 = " << position << "ms";
    cout << sendCommandWithClearBuffer (command);
}

// 发送指令
bool MotorController::sendCommand (const QByteArray &cmd)
{
    QByteArray data = cmd;
    if (m_serialPort->write (data) != data.size ())
    {
        return false;
    }
    return true;
}

bool MotorController::sendCommandAndWaitWriteAck (const QByteArray &cmd, uint8_t expectedFunction, int timeoutMs, QString *errorMessage)
{
    if (!m_serialPort->isOpen ())
    {
        if (errorMessage)
            *errorMessage = "串口未连接";
        return false;
    }

    QSignalBlocker signalBlocker (m_serialPort.get ());
    m_serialPort->clear ();
    m_serialPort->readAll ();

    if (m_serialPort->write (cmd) != cmd.size ())
    {
        if (errorMessage)
            *errorMessage = "写入串口失败";
        return false;
    }
    m_serialPort->waitForBytesWritten (100);
    m_serialPort->flush ();

    QByteArray response;
    QElapsedTimer timer;
    timer.start ();
    while (timer.elapsed () < timeoutMs)
    {
        const int remainingMs = timeoutMs - static_cast<int> (timer.elapsed ());
        if (m_serialPort->waitForReadyRead (qBound (1, remainingMs, 50)))
        {
            response.append (m_serialPort->readAll ());
            if (response.size () >= 5)
            {
                const uint8_t functionCode = static_cast<uint8_t> (response.at (1));
                if (functionCode == static_cast<uint8_t> (expectedFunction | 0x80) || functionCode == 0x80)
                {
                    if (errorMessage)
                    {
                        *errorMessage = QString ("驱动器异常响应: 功能码0x%1 异常码0x%2 原始=%3")
                                            .arg (functionCode, 2, 16, QChar ('0'))
                                            .arg (static_cast<uint8_t> (response.at (2)), 2, 16, QChar ('0'))
                                            .arg (QString (response.toHex (' ')));
                    }
                    return false;
                }
            }

            if (response.size () >= 8 && static_cast<uint8_t> (response.at (1)) == expectedFunction)
            {
                const QByteArray frame = response.left (8);
                const QByteArray crc = calculateCRC (frame.left (6));
                if (static_cast<uint8_t> (frame.at (6)) == static_cast<uint8_t> (crc.at (0))
                    && static_cast<uint8_t> (frame.at (7)) == static_cast<uint8_t> (crc.at (1)))
                {
                    return true;
                }
                if (errorMessage)
                    *errorMessage = "驱动器应答CRC校验失败: " + QString (frame.toHex (' '));
                return false;
            }
        }
    }

    if (errorMessage)
        *errorMessage = "等待驱动器写入应答超时，原始=" + QString (response.toHex (' '));
    return false;
}

// 发送指令并清空缓冲区
bool MotorController::sendCommandWithClearBuffer (const QByteArray &cmd, int delayTime)
{
    if (!m_serialPort->isOpen ())
    {
        return false;
    }

    m_serialPort->clear ();
    m_serialPort->readAll ();

    bool result = sendCommand (cmd);

    m_serialPort->flush ();
    m_serialPort->waitForBytesWritten (5);

    if (delayTime > 0)
    {
        QThread::msleep (delayTime);
    }

    return result;
}

bool MotorController::writeRegister16 (uint8_t regHighByte, uint8_t regLowByte, uint16_t value, int delayTime)
{
    QByteArray cmd;
    cmd.resize (8);
    cmd[0] = 0x01;
    cmd[1] = 0x06;
    cmd[2] = static_cast<char> (regHighByte);
    cmd[3] = static_cast<char> (regLowByte);
    cmd[4] = (value >> 8) & 0xFF;
    cmd[5] = value & 0xFF;

    QByteArray crcBytes = calculateCRC (cmd.left (6));
    cmd[6]              = crcBytes[0];
    cmd[7]              = crcBytes[1];
    return sendCommandWithClearBuffer (cmd, delayTime);
}

bool MotorController::writeRegister16Checked (uint8_t regHighByte, uint8_t regLowByte, uint16_t value, QString *errorMessage)
{
    QByteArray cmd;
    cmd.resize (8);
    cmd[0] = 0x01;
    cmd[1] = 0x06;
    cmd[2] = static_cast<char> (regHighByte);
    cmd[3] = static_cast<char> (regLowByte);
    cmd[4] = (value >> 8) & 0xFF;
    cmd[5] = value & 0xFF;

    QByteArray crcBytes = calculateCRC (cmd.left (6));
    cmd[6]              = crcBytes[0];
    cmd[7]              = crcBytes[1];
    return sendCommandAndWaitWriteAck (cmd, 0x06, 500, errorMessage);
}

bool MotorController::writeRegister32LowWordFirst (uint8_t regHighByte, uint8_t regLowByte, int32_t value, int delayTime)
{
    QByteArray cmd;
    cmd.resize (13);
    cmd[0] = 0x01;
    cmd[1] = 0x10;
    cmd[2] = static_cast<char> (regHighByte);
    cmd[3] = static_cast<char> (regLowByte);
    cmd[4] = 0x00;
    cmd[5] = 0x02;
    cmd[6] = 0x04;
    cmd[7] = (value >> 8) & 0xFF;
    cmd[8] = value & 0xFF;
    cmd[9] = (value >> 24) & 0xFF;
    cmd[10] = (value >> 16) & 0xFF;

    QByteArray crcBytes = calculateCRC (cmd.left (11));
    cmd[11]             = crcBytes[0];
    cmd[12]             = crcBytes[1];
    return sendCommandWithClearBuffer (cmd, delayTime);
}

bool MotorController::writeRegister32LowWordFirstChecked (uint8_t regHighByte, uint8_t regLowByte, int32_t value, QString *errorMessage)
{
    QByteArray cmd;
    cmd.resize (13);
    cmd[0] = 0x01;
    cmd[1] = 0x10;
    cmd[2] = static_cast<char> (regHighByte);
    cmd[3] = static_cast<char> (regLowByte);
    cmd[4] = 0x00;
    cmd[5] = 0x02;
    cmd[6] = 0x04;
    cmd[7] = (value >> 8) & 0xFF;
    cmd[8] = value & 0xFF;
    cmd[9] = (value >> 24) & 0xFF;
    cmd[10] = (value >> 16) & 0xFF;

    QByteArray crcBytes = calculateCRC (cmd.left (11));
    cmd[11]             = crcBytes[0];
    cmd[12]             = crcBytes[1];
    return sendCommandAndWaitWriteAck (cmd, 0x10, 500, errorMessage);
}

bool MotorController::configureDriveSoftwareLimits (int32_t positiveLimit, int32_t negativeLimit, bool enableImmediately)
{
    if (!isConnected ())
    {
        cout << "软件限位下发失败: 串口未连接";
        return false;
    }

    QString servoOffError;
    const bool servoOffOk = writeRegister16Checked (0x31, 0x00, 0, &servoOffError);
    QThread::msleep (300);

    // H0A.40 是生效方式选择：0=无操作，1=立即生效，2=原点复位结束生效。
    // 不写 0，避免把“无操作”误当作关闭指令；先写限位值，再写 1 让新值立即生效。
    QString positiveError;
    QString negativeError;
    QString enableError;
    const bool positiveOk     = writeRegister32LowWordFirstChecked (0x0A, 0x29, positiveLimit, &positiveError);
    const bool negativeOk     = writeRegister32LowWordFirstChecked (0x0A, 0x2B, negativeLimit, &negativeError);
    const bool enableOk       = writeRegister16Checked (0x0A, 0x28, enableImmediately ? 1 : 0, &enableError);

    const QByteArray modeData = readMotorStatus (0x0A, 0x28, 1, 300);
    const QByteArray posData  = readMotorStatus (0x0A, 0x29, 2, 300);
    const QByteArray negData  = readMotorStatus (0x0A, 0x2B, 2, 300);
    const bool modeReadOk     = modeData.size () >= 2;
    const bool posReadOk      = posData.size () >= 4;
    const bool negReadOk      = negData.size () >= 4;
    const uint16_t readMode   = modeReadOk ? ((static_cast<uint16_t> (static_cast<uint8_t> (modeData.at (0))) << 8) | static_cast<uint8_t> (modeData.at (1))) : 0;
    const int32_t readPos     = posReadOk ? parsePositionToUnits (posData) : 0;
    const int32_t readNeg     = negReadOk ? parsePositionToUnits (negData) : 0;
    const uint16_t expectedMode = enableImmediately ? 1 : 0;
    const bool readbackOk = modeReadOk && posReadOk && negReadOk
                            && readMode == expectedMode
                            && readPos == positiveLimit
                            && readNeg == negativeLimit;
    const bool result = servoOffOk && positiveOk && negativeOk && enableOk && readbackOk;
    cout << "驱动器软件限位配置:"
         << "H31.00失能=" << servoOffOk
         << servoOffError
         << "H0A.41正向=" << positiveOk << positiveLimit
         << positiveError
         << "H0A.43反向=" << negativeOk << negativeLimit
         << negativeError
         << "H0A.40启用=" << enableOk
         << enableError
         << "回读H0A.40=" << (modeReadOk ? QString::number (readMode) : QString ("读取失败"))
         << "回读H0A.41=" << (posReadOk ? QString::number (readPos) : QString ("读取失败"))
         << "回读H0A.43=" << (negReadOk ? QString::number (readNeg) : QString ("读取失败"))
         << "结果=" << result;
    return result;
}

bool MotorController::configureDriveSpeedDynamics (int accelMs, int decelMs)
{
    if (!isConnected ())
    {
        cout << "驱动器速度加减速参数下发失败: 串口未连接";
        return false;
    }

    const uint16_t accelValue = static_cast<uint16_t> (qBound (0, accelMs, 65535));
    const uint16_t decelValue = static_cast<uint16_t> (qBound (0, decelMs, 65535));

    QString accelError;
    QString decelError;
    const bool accelOk = writeRegister16Checked (0x06, 0x05, accelValue, &accelError);
    const bool decelOk = writeRegister16Checked (0x06, 0x06, decelValue, &decelError);

    const QByteArray accelData = readMotorStatus (0x06, 0x05, 1, 300);
    const QByteArray decelData = readMotorStatus (0x06, 0x06, 1, 300);
    bool accelReadOk = false;
    bool decelReadOk = false;
    uint16_t readAccel = 0;
    uint16_t readDecel = 0;
    if (accelData.size () >= 2)
    {
        readAccel = (static_cast<uint16_t> (static_cast<uint8_t> (accelData.at (0))) << 8)
                    | static_cast<uint8_t> (accelData.at (1));
        accelReadOk = true;
    }
    if (decelData.size () >= 2)
    {
        readDecel = (static_cast<uint16_t> (static_cast<uint8_t> (decelData.at (0))) << 8)
                    | static_cast<uint8_t> (decelData.at (1));
        decelReadOk = true;
    }

    const bool result = accelOk && decelOk
                        && accelReadOk && decelReadOk
                        && readAccel == accelValue
                        && readDecel == decelValue;
    cout << "驱动器速度加减速参数配置:"
         << "H06.05加速=" << accelOk << accelValue
         << "H06.06减速=" << decelOk << decelValue
         << "回读H06.05=" << (accelReadOk ? QString::number (readAccel) : QString ("读取失败"))
         << "回读H06.06=" << (decelReadOk ? QString::number (readDecel) : QString ("读取失败"))
         << "加速错误=" << accelError
         << "减速错误=" << decelError
         << "结果=" << result;

    return result;
}

bool MotorController::configureMultiPositionReference (int32_t pulsesPerMotorRev)
{
    // H05.00=2: 主位置指令来源切到多段位置指令；H05.02: 每转位置指令数。
    const bool sourceOk = writeRegister16 (0x05, 0x00, 2, 20);
    const bool pulseOk  = writeRegister32LowWordFirst (0x05, 0x02, pulsesPerMotorRev, 20);

    // H0C.09=1: 允许通信VDI；H17.06=28: VDI4分配为PosInSen（多段位置使能）。
    const bool vdiEnableOk = writeRegister16 (0x0C, 0x09, 1, 20);
    const bool vdi4FuncOk  = writeRegister16 (0x17, 0x06, 28, 20);

    cout << "多段位置配置:"
         << "H05.00=" << sourceOk
         << "H05.02=" << pulseOk
         << "H0C.09=" << vdiEnableOk
         << "H17.06=" << vdi4FuncOk;
    return sourceOk && pulseOk && vdiEnableOk && vdi4FuncOk;
}

bool MotorController::startMultiPositionTurn ()
{
    // 当前驱动器已验证 H31.00=3 会完成伺服使能并启动运行。
    // 不使用0x0009位组合，避免覆盖现有使能逻辑导致驱动器不使能。
    bool result1 = enableMotor ();
    QThread::msleep (100);
    bool result2 = writeRegister16 (0x31, 0x00, 0x0003, MOTOR_DELAY);

    if (result1 && result2)
    {
        m_isRunning = true;
        emit motorStatusChanged (true);
        m_buffer.clear ();
    }
    else
    {
        cout << "多段位置启动失败! 使能结果:" << result1 << ", 运行命令结果:" << result2;
    }

    QThread::msleep (100);
    return result1 && result2;
}

// 开始转动指令
bool MotorController::startTurn ()
{
    // 使能电机
    bool result1 = enableMotor ();

    // 添加短暂延时，确保使能命令被处理
    QThread::msleep (100);

    // 开始运动
    QByteArray cmd3;
    cmd3.resize (8);
    cmd3[0] = 0x01;
    cmd3[1] = 0x06;
    cmd3[2] = 0x31;
    cmd3[3] = 0x00;
    cmd3[4] = 0x00;
    cmd3[5] = 0x03;
    // 计算CRC校验码
    QByteArray crcBytes3 = calculateCRC (cmd3.left (6));
    cmd3[6]              = crcBytes3[0]; // CRC低字节
    cmd3[7]              = crcBytes3[1]; // CRC高字节
    bool result2         = sendCommandWithClearBuffer (cmd3, MOTOR_DELAY);

    // 设置运行状态
    if (result1 && result2)
    {
        m_isRunning = true;
        //        cout << "电机开始运行，准备监控状态... 使能结果:" << result1 << ", 运动命令结果:" << result2;

        // 发射状态变化信号
        emit motorStatusChanged (true);

        // 清空接收缓冲区
        m_buffer.clear ();
    }
    else
    {
        cout << "电机启动失败! 使能结果:" << result1 << ", 运动命令结果:" << result2;
    }

    // 添加额外的延时，确保运动命令被完全处理
    QThread::msleep (100);

    return result1 && result2;
}

// 处理接收到的数据
void MotorController::handleReadData ()
{
    // 读取数据
    QByteArray data = m_serialPort->readAll ();
    // 将新数据添加到缓冲区
    m_buffer.append (data);

    // 打印接收到的原始数据（调试用）
    QString hexString;
    for (int i = 0; i < data.size (); i++)
    {
        hexString += QString ("%1 ").arg ((unsigned char)data.at (i), 2, 16, QChar ('0'));
    }
    //    cout << "接收到数据: " << hexString;

    // 检查缓冲区是否包含完整的响应
    if (m_buffer.size () >= 7) // Modbus最小响应: 地址(1) + 功能码(1) + 字节数(1) + 数据(至少2字节) + CRC(2)
    {
        // 打印缓冲区内容（调试用）
        QString bufferHex;
        for (int i = 0; i < m_buffer.size (); i++)
        {
            bufferHex += QString ("%1 ").arg ((unsigned char)m_buffer.at (i), 2, 16, QChar ('0'));
        }
        //        cout << "缓冲区内容: " << bufferHex;

        // 检查是否是读取H17.32寄存器的响应
        if (m_buffer.at (0) == 0x01 && // 从站地址
            m_buffer.at (1) == 0x03)   // 功能码：读保持寄存器
        {
            int byteCount = m_buffer.at (2); // 响应中的字节数

            // 确保缓冲区至少包含完整的数据
            if (m_buffer.size () >= (3 + byteCount + 2)) // 头部(3) + 数据(byteCount) + CRC(2)
            {
                // 提取数据段用于CRC校验
                QByteArray responseData  = m_buffer.mid (0, 3 + byteCount);
                QByteArray receivedCRC   = m_buffer.mid (3 + byteCount, 2);
                QByteArray calculatedCRC = calculateCRC (responseData);

                // 检查CRC校验
                if (receivedCRC[0] == calculatedCRC[0] && receivedCRC[1] == calculatedCRC[1])
                {
                    // 提取实际寄存器值（对于H17.32，是第4-5字节的数据）
                    if (byteCount >= 2) // 至少有一个完整的寄存器值
                    {
                        uint16_t registerValue = ((uint8_t)m_buffer.at (3) << 8) | (uint8_t)m_buffer.at (4);

                        // 根据SV660P协议检查电机是否完成运动
                        // 假设H17.32寄存器的bit0表示运动完成状态
                        if ((registerValue & 0x0001) == 0x0001)
                        {
                            // cout << "⚡ 电机运动已完成！寄存器值: " << QString("0x%1").arg(registerValue, 4, 16, QChar('0'));
                            bool wasRunning = m_isRunning;
                            m_isRunning     = false;
                            // 发射状态变化信号
                            if (wasRunning)
                            {
                                // cout << "🔄 发射电机停止信号和运动完成信号";
                                emit motorStatusChanged (false);
                                emit motorMovementCompleted ();
                            }
                            // 延时100毫秒后失能电机
                            QThread::msleep (100);
                            // 失能电机
                            disableMotor ();
                        }
                        else
                        {
                            // 增加详细的运行状态日志，但限制频率避免日志过多
                            static int logCounter = 0;
                            if (logCounter % 50 == 0)
                            { // 每5秒打印一次状态（100ms * 50）
                              // cout << "🔄 电机运动中... 寄存器值: " << QString("0x%1").arg(registerValue, 4, 16, QChar('0')) << " (每5秒显示一次)";
                            }
                            logCounter++;
                        }
                    }
                    // 提取实际寄存器值（对于H30.01，检测限位开关：对应H03.02 的正向超程）
                    // todo
                }
                else
                {
                    cout << "CRC校验失败！";
                }

                // 清除已处理的数据
                m_buffer.remove (0, 3 + byteCount + 2);
            }
        }
        else
        {
            // 如果不是期望的响应，可能是干扰数据，清除第一个字节继续处理
            m_buffer.remove (0, 1);
        }
    }
}

// 处理串口错误
void MotorController::handleSerialError (QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::ResourceError)
    {
        cout << "串口错误：" + m_serialPort->errorString ();
        disconnectPort ();
    }
}

// 读取寄存器值（检测电机运动是否完成）
void MotorController::readRegisterValue ()
{
    if (!m_serialPort->isOpen ())
    {
        cout << "串口未连接，无法读取状态";
        return;
    }

    // 如果电机未运行，则不需要查询状态
    if (!m_isRunning)
    {
        // 偶尔打印一次，确认定时器在正常工作
        static int idleCounter = 0;
        if (idleCounter % 100 == 0)
        { // 每10秒打印一次
          // cout << "📊 定时器运行中，但电机未运行状态 (每10秒显示一次)";
        }
        idleCounter++;
        return;
    }

    // 清空缓冲区
    m_serialPort->clear ();

    // 构建Modbus读取命令
    // 根据SV660P伺服用户手册，读取运动状态寄存器
    // 注意: 根据实际手册调整寄存器地址，下面示例使用H17.32
    QByteArray cmd;
    cmd.resize (8);
    cmd[0] = 0x01; // 从站地址
    cmd[1] = 0x03; // 功能码：读保持寄存器
    cmd[2] = 0x17; // 寄存器地址高字节
    cmd[3] = 0x20; // 寄存器地址低字节
    cmd[4] = 0x00; // 寄存器数量高字节
    cmd[5] = 0x01; // 寄存器数量低字节
    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (cmd.left (6));
    cmd[6]              = crcBytes[0]; // CRC低字节
    cmd[7]              = crcBytes[1]; // CRC高字节

    // 打印发送的命令（调试用）
    QString cmdHex;
    for (int i = 0; i < cmd.size (); i++)
    {
        cmdHex += QString ("%1 ").arg ((unsigned char)cmd.at (i), 2, 16, QChar ('0'));
    }
    // cout << "发送状态查询命令: " << cmdHex;

    // 发送命令
    if (m_serialPort->write (cmd) != cmd.size ())
    {
        cout << "发送读取命令失败";
    }

    // 确保数据发送完成
    m_serialPort->flush ();

    // 添加短暂延时，确保命令被处理
    QThread::msleep (10);
}

// CRC校验码计算
QByteArray MotorController::calculateCRC (const QByteArray &data)
{
    uint16_t crc = 0xFFFF;

    for (int pos = 0; pos < data.length (); pos++)
    {
        crc ^= (uint8_t)data[pos];
        for (int i = 8; i != 0; i--)
        {
            if ((crc & 0x0001) != 0)
            {
                crc >>= 1;
                crc ^= 0xA001;
            }
            else
            {
                crc >>= 1;
            }
        }
    }

    QByteArray crcBytes;
    crcBytes.append (crc & 0xFF);        // 低字节
    crcBytes.append ((crc >> 8) & 0xFF); // 高字节
    return crcBytes;
}

// ==================== 速度模式控制函数 ====================

// 设置运行模式为速度模式
bool MotorController::setSpeedMode ()
{
    // 设置运行模式为速度模式：H02.00 = 0
    QByteArray cmd;
    cmd.resize (8);
    cmd[0] = 0x01; // 设备地址
    cmd[1] = 0x06; // 功能码：写单个寄存器
    cmd[2] = 0x02; // 寄存器地址高字节 (H02.00)
    cmd[3] = 0x00; // 寄存器地址低字节
    cmd[4] = 0x00; // 数据高字节
    cmd[5] = 0x00; // 数据低字节 (0 = 速度模式)

    // 计算CRC校验码
    QByteArray crcBytes = calculateCRC (cmd.left (6));
    cmd[6]              = crcBytes[0]; // CRC低字节
    cmd[7]              = crcBytes[1]; // CRC高字节

    bool result = sendCommandWithClearBuffer (cmd, MOTOR_DELAY);
    if (result)
    {
        result = writeRegister16 (0x06, 0x02, 4, MOTOR_DELAY);
    }
    if (result)
    {
        // cout << "设置速度模式成功，速度来源=通讯给定";
    }
    else
    {
        cout << "设置速度模式失败";
    }
    return result;
}

// 设置目标速度
bool MotorController::setMotorSpeed (int16_t speed)
{
    return setMotorSpeedMilliRpm (static_cast<int32_t> (speed) * 1000);
}

bool MotorController::setMotorSpeedMilliRpm (int32_t milliRpm)
{
    const int32_t boundedMilliRpm = qBound (-CURVE_MOTOR_SPEED_COMMAND_MAX_MILLI_RPM,
                                            milliRpm,
                                            CURVE_MOTOR_SPEED_COMMAND_MAX_MILLI_RPM);
    bool result = writeRegister32LowWordFirst (0x31, 0x09, boundedMilliRpm, MOTOR_DELAY);
    if (result)
    {
        // cout << "设置电机速度成功，速度值(0.001rpm):" << boundedMilliRpm;
    }
    else
    {
        cout << "设置电机速度失败";
    }
    return result;
}

// 基于速度模式的位置控制
bool MotorController::moveToPosition (int32_t targetPosition)
{
    // cout << "开始移动到目标位置:" << targetPosition;

    // 首先检查目标位置是否安全
    if (!isPositionSafe (targetPosition))
    {
        cout << "目标位置不安全，取消移动操作";
        return false;
    }

    // 读取当前绝对位置
    int32_t currentPosition = getCurrentAbsolutePosition ();
    if (currentPosition == -1)
    {
        cout << "无法读取当前位置，取消移动操作";
        return false;
    }

    // cout << "当前位置:" << currentPosition << ", 目标位置:" << targetPosition;

    // 计算位置差和移动方向
    int32_t positionDiff = targetPosition - currentPosition;
    if (abs (positionDiff) < 100) // 位置差小于100，认为已到达目标
    {
        cout << "已接近目标位置，无需移动";
        return true;
    }

    // 设置为速度模式
    if (!setSpeedMode ())
    {
        cout << "设置速度模式失败";
        return false;
    }

    // 动态调速函数：根据距离计算基础速度（不含方向）
    auto calculateBaseSpeed = [] (int32_t distanceAbs) -> int16_t
    {
        if (distanceAbs > 5000)
            return 200; // 超远距离：最高速度
        else if (distanceAbs > 1000)
            return 200; // 近距离：中速
        else if (distanceAbs > 500)
            return 150; // 较近：中低速
        else
            return 80; // 非常接近：最低速
    };

    // 根据位置差和方向确定初始速度
    int32_t absDiff   = abs (positionDiff);
    int16_t baseSpeed = calculateBaseSpeed (absDiff);
    int16_t speed     = (positionDiff < 0) ? -baseSpeed : baseSpeed;

    // 设置移动速度
    if (!setMotorSpeed (speed))
    {
        cout << "设置移动速度失败";
        return false;
    }

    // 启用电机
    if (!enableMotor ())
    {
        cout << "电机使能失败";
        return false;
    }

    // cout << "开始移动，速度:" << speed;

    // 监控移动过程（简化版本，实际应用中需要更复杂的控制逻辑）
    const int maxWaitTime   = 30000; // 最大等待时间30秒
    const int checkInterval = 100;   // 检查间隔100ms
    int       waitTime      = 0;

    int       consecutiveReadFails = 0;
    const int maxReadFails         = 20; // 允许连续20次读取失败 (原为5次，用户要求放宽)

    while (waitTime < maxWaitTime)
    {
        QThread::msleep (checkInterval);
        waitTime += checkInterval;

        // 检查安全状态（限位开关）
        // 如果正在进行恢复操作（从不安全区域回到安全区域），则只检查硬件限位
        // 否则进行全面检查
        bool isSoftwareSafe = isPositionSafe(getCurrentAbsolutePosition());
        bool isHardwareSafe = !isAnyLimitActive();
        
        if (!isHardwareSafe) {
             cout << "检测到硬件限位触发，停止移动";
             setMotorSpeed (0); // 先停止速度
             QThread::msleep (50);
             disableMotor ();
             return false;
        }

        // 如果软件限位触发，检查是否正在恢复
        if (!isSoftwareSafe) {
            // 只有当移动方向是使情况恶化时才停止
            // speed > 0 表示向正方向移动，speed < 0 表示向负方向移动
            int32_t currentPos = getCurrentAbsolutePosition();
            bool gettingWorse = false;
            
            int32_t minPosition = 0;
            int32_t maxPosition = 0;
            readMotorSafePositionRange (minPosition, maxPosition);

            if (currentPos > maxPosition && speed > 0) gettingWorse = true; // 正向超限且继续正向移动
            if (currentPos < minPosition && speed < 0) gettingWorse = true; // 负向超限且继续负向移动
            
            if (gettingWorse) {
                 cout << "检测到软件限位触发且方向错误，停止移动";
                 setMotorSpeed (0); // 先停止速度
                 QThread::msleep (50);
                 disableMotor ();
                 return false;
            }
            // 否则允许继续移动（正在恢复中）
        }

        // 读取当前位置进行精确控制
        int32_t newPosition = getCurrentAbsolutePosition ();
        if (newPosition == -1)
        {
            consecutiveReadFails++;
            cout << "位置读取失败 (" << consecutiveReadFails << "/" << maxReadFails << ")";

            if (consecutiveReadFails >= maxReadFails)
            {
                cout << "连续位置读取失败，停止移动以确保安全";
                setMotorSpeed (0);
                QThread::msleep (50);
                disableMotor ();
                return false;
            }
            continue; // 跳过本次检查，但继续监控
        }
        consecutiveReadFails = 0; // 重置失败计数
        int32_t newDiff = abs (targetPosition - newPosition);
        // 动态调速：根据当前距离重新计算速度
        int16_t newBaseSpeed    = calculateBaseSpeed (newDiff);
        int32_t newPositionDiff = targetPosition - newPosition;
        int16_t newSpeed        = (newPositionDiff < 0) ? -newBaseSpeed : newBaseSpeed;
        // 仅在速度变化时才更新（避免频繁发送相同命令）
        if (newSpeed != speed)
        {
            speed = newSpeed;
            if (!setMotorSpeed (speed))
            {
                cout << "动态调速失败，当前速度:" << speed;
            }
            else
            {
                // qDebug() << QTime::currentTime().toString("HH:mm:ss") << "计算当前速度:" << QString::number(currentSpeed, 'f', 2) << "单位/s (" <<
                // QString::number(currentSpeedLPS, 'f', 3)
                //          << "L/s), 位置变化:" << deltaPos << ", 时间差:" << deltaTime << "ms";, 速度:" << speed;
                // cout << "动态调速：位置" << newPosition << ", 距离目标:" << newDiff << ", 新速度:" << speed;
            }
        }
        else
        {
            // cout << "当前位置:" << newPosition << ", 距离目标:" << newDiff << ", 速度:" << speed;
        }

        if (newDiff < 150) // 到达目标位置附近（收紧停止阈值）
        {
            cout << "已到达目标位置，当前位置:" << newPosition;
            setMotorSpeed (0);     // 先停止速度
            QThread::msleep (100); // 等待速度收敛
            disableMotor ();
            return true;
        }

        // 检查是否过冲（移动方向改变）
        if ((positionDiff > 0 && newPositionDiff < 0) || (positionDiff < 0 && newPositionDiff > 0))
        {
            // cout << "检测到过冲，停止移动，当前位置:" << newPosition;
            setMotorSpeed (0);
            QThread::msleep (100);
            disableMotor ();
            return true;
        }
    }

    cout << "移动超时，停止电机";
    disableMotor ();
    return false;
}

// 移动到中间位置
bool MotorController::moveToMiddlePosition ()
{
    return moveToPosition (readMotorMiddlePosition ());
}

// 启动实时监控
void MotorController::startMotorMonitoring ()
{
    if (m_serialPort->isOpen () && !m_monitorTimer->isActive ())
    {
        m_monitorTimer->setInterval (m_monitorCommunicationFailureCount >= MONITOR_FAILURES_BEFORE_BACKOFF
                                         ? MONITOR_BACKOFF_INTERVAL_MS
                                         : MONITOR_NORMAL_INTERVAL_MS);
        m_monitorTimer->start ();
        cout << "已启动电机实时监控（1秒间隔）";
    }
}

// 停止实时监控
void MotorController::stopMotorMonitoring ()
{
    if (m_monitorTimer->isActive ())
    {
        m_monitorTimer->stop ();
        cout << "已停止电机实时监控";
    }
}

void MotorController::recordMonitorCommunicationFailure ()
{
    ++m_monitorCommunicationFailureCount;
    if (m_monitorCommunicationFailureCount >= MONITOR_FAILURES_BEFORE_BACKOFF)
    {
        if (m_monitorTimer->interval () != MONITOR_BACKOFF_INTERVAL_MS)
        {
            m_monitorTimer->setInterval (MONITOR_BACKOFF_INTERVAL_MS);
        }
        if (!m_monitorBackoffLogged)
        {
            cout << "电机监控通信无响应，降低监控频率避免界面卡顿";
            m_monitorBackoffLogged = true;
        }
    }
}

void MotorController::recordMonitorCommunicationSuccess ()
{
    if (m_monitorCommunicationFailureCount != 0 || m_monitorTimer->interval () != MONITOR_NORMAL_INTERVAL_MS)
    {
        cout << "电机监控通信恢复，恢复正常监控频率";
    }
    m_monitorCommunicationFailureCount = 0;
    m_monitorBackoffLogged             = false;
    if (m_monitorTimer->interval () != MONITOR_NORMAL_INTERVAL_MS)
    {
        m_monitorTimer->setInterval (MONITOR_NORMAL_INTERVAL_MS);
    }
}

// 实时监控槽函数
void MotorController::monitorMotorStatus ()
{
    if (!m_serialPort->isOpen ())
    {
        return;
    }

    // 只在空闲时进行监控（不与运动控制冲突）
    if (m_isRunning)
    {
        return;
    }

    static int monitorCount = 0;
    monitorCount++;

    // cout << "=== 电机实时监控 #" << monitorCount << " ===";

    bool speedOk = false;
    // 1. 读取实际转速。监控读必须短超时，否则驱动器未响应时会拖住UI线程。
    int16_t currentSpeed = getCurrentSpeedRpmFast (MONITOR_READ_TIMEOUT_MS, &speedOk);
    if (!speedOk)
    {
        recordMonitorCommunicationFailure ();
        return;
    }
    // cout << "当前转速: " << currentSpeed << " rpm";

    // 2. 读取绝对位置
    bool    positionOk      = false;
    int32_t currentPosition = getCurrentAbsolutePositionFast (MONITOR_READ_TIMEOUT_MS, &positionOk);
    if (!positionOk)
    {
        recordMonitorCommunicationFailure ();
        return;
    }
    if (currentPosition != -1)
    {
        // qDebug() << QTime::currentTime().toString("HH:mm:ss") << "解析绝对位置: " << m_currentAbsPosition << " 指令单位";
        // cout << "绝对位置: " << currentPosition << " (距中心:" << (currentPosition - MIDDLE_POSITION) << ")";
    }

    // 3. 读取系统状态 H0B.05（包含超程信息）
    QByteArray systemStatusData = readMotorStatus (0x0B, 0x05, 1, MONITOR_READ_TIMEOUT_MS);
    if (systemStatusData.isEmpty ())
    {
        recordMonitorCommunicationFailure ();
        return;
    }
    uint16_t systemStatus = parseSystemStatus (systemStatusData);

    // 解析系统状态位
    bool posOverLimit = (systemStatus & 0x0001) != 0; // bit0: 正向超程
    bool negOverLimit = (systemStatus & 0x0002) != 0;
    QByteArray encoderTemperatureData = readMotorStatus (0x0B, 0x42, 1, MONITOR_READ_TIMEOUT_MS);
    if (encoderTemperatureData.isEmpty ())
    {
        recordMonitorCommunicationFailure ();
        return;
    }

    // 5. 读取DI状态（限位开关）
    QByteArray diStatusData = readMotorStatus (0x0B, 0x03, 1, MONITOR_READ_TIMEOUT_MS);
    if (diStatusData.isEmpty ())
    {
        recordMonitorCommunicationFailure ();
        return;
    }
    uint16_t diStatus  = parseDIInputStatus (diStatusData);
    bool     di1Active = isDIActive (diStatus, 1);
    bool     di2Active = isDIActive (diStatus, 2);
    Q_UNUSED (currentSpeed)
    Q_UNUSED (posOverLimit)
    Q_UNUSED (negOverLimit)
    Q_UNUSED (di1Active)
    Q_UNUSED (di2Active)

    recordMonitorCommunicationSuccess ();
}
