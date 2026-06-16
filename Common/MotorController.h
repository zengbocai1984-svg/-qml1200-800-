#pragma once

#include <QObject>
#include "./Common.h"
#include <QtSerialPort/QSerialPort>
#include <QtSerialPort/QSerialPortInfo>
#include <QTimer>
#include <QByteArray>
#include <QList>
#include <QVector>
#include <QDebug>
#include <QThread>
#include <QDateTime>
#include <memory>
#include <QDebug>

// 高频速度指令不做固定阻塞等待，避免卡住UI线程。
#define MOTOR_DELAY 0

// 位置限制兜底值；实际设备限位必须优先使用 /config.ini 中的 Calibration.pos_limit/neg_limit。
#define MAX_POSITIVE_POSITION 655819551 // 正向（吸气）硬件限位绝对编码器位置 fallback
#define MIN_NEGATIVE_POSITION 655292362 // 反向（呼气）硬件限位绝对编码器位置 fallback
#define MIDDLE_POSITION 655555956       // 中间位置 fallback

// DI输入逻辑：多数伺服为“有效为低”（NPN下拉），置1表示未触发
#define DI_ACTIVE_LOW 1

// 指令集结构体
struct Instructions
{
    QByteArray cmdTurns;
    QByteArray cmdSpeed;
    QByteArray cmdRate;
};

class MotorController : public QObject
{
    Q_OBJECT

  signals:
    // 电机运动完成信号
    void motorMovementCompleted ();

    // 电机状态变化信号
    void motorStatusChanged (bool isRunning);

  public:
    explicit MotorController (QObject *parent = nullptr);
    ~MotorController ();

    // 连接串口
    bool connectPort (const QString &portName, QSerialPort::BaudRate baudRate = QSerialPort::Baud115200, QSerialPort::DataBits dataBits = QSerialPort::Data8,
                      QSerialPort::Parity parity = QSerialPort::NoParity, QSerialPort::StopBits stopBits = QSerialPort::TwoStop);

    // 断开串口
    void disconnectPort ();

    // 电机模式切换-切换为速度模式
    bool modeChange2Speed ();

    // 电机模式切换-切换为位置模式
    bool modeChange2Position ();

    // 使能电机
    bool enableMotor ();

    // 失能电机
    bool disableMotor ();

    // 软件复位
    bool softwareReset ();

    // 故障复位
    bool faultReset ();

    // 汽缸是否复位
    bool isReset ();

    // 获取汽缸当前位置
    QString getPosition ();

    // 初始化电机到0圈位置
    void initializeMotor ();

    // 初始化电机到中间位置
    void initializeMotorToMiddle ();

    // 发送指令并清空缓冲区
    bool sendCommandWithClearBuffer (const QByteArray &cmd, int delayTime = MOTOR_DELAY);

    // 获取当前状态
    bool isConnected () const;
    bool isRunning () const;

    // 读取电机状态值（通用函数）
    QByteArray readMotorStatus (uint8_t regHighByte, uint8_t regLowByte, uint16_t wordCount = 2, int timeoutMs = 1500);

    // 便捷函数：读取常用寄存器
    QByteArray readCurrentMode ();        // 读取当前运行模式 (H02.02)
    QByteArray readMotorSpeed ();         // 读取当前速度值 (H06.03)
    QByteArray readMotorPosition ();      // 读取当前位置值 (H05.07)
    QByteArray readActualSpeed ();        // 读取实际电机转速 (H0b.00)
    QByteArray readActualSpeedFast (int timeoutMs);
    QByteArray readAbsolutePosition ();   // 读取绝对位置计数器 (H0b.07)
    QByteArray readAbsolutePositionFast (int timeoutMs);
    QByteArray readFaultRecord ();        // 读取故障记录 (H0b.33, 地址0x0B33)
    QByteArray readInternalFaultCode ();  // 读取内部故障码 (H0b.45, 地址0x0B45)
    QByteArray readHighPrecisionSpeed (); // 读取高精度实际转速 (H0b.55, 地址0x0B37)
    QByteArray readHighPrecisionSpeedFast (int timeoutMs);
    QByteArray readDIInputStatus ();      // 读取DI输入信号状态 (H0b.03, 地址0x0B03)
    QByteArray readSystemStatus ();       // 读取系统状态 (H0b.05, 地址0x0B05)
    QByteArray readEncoderTemperature (); // 读取编码器温度 (H0b.42, 地址0x0B42)

    // 便捷函数：解析转速数据为rpm值
    int16_t parseSpeedToRpm (const QByteArray &speedData);

    // 便捷函数：解析高精度转速数据（32位，0.1rpm精度）
    float parseHighPrecisionSpeedToRpm (const QByteArray &speedData);

    // 便捷函数：解析32位位置数据
    int32_t parsePositionToUnits (const QByteArray &positionData);

    // 便捷函数：解析故障记录数据
    uint16_t parseFaultRecord (const QByteArray &faultData);

    // 便捷函数：解析内部故障码数据
    uint16_t parseInternalFaultCode (const QByteArray &faultCodeData);

    // 便捷函数：解析DI输入状态数据
    uint16_t parseDIInputStatus (const QByteArray &diData);

    // 便捷函数：解析系统状态数据
    uint16_t parseSystemStatus (const QByteArray &statusData);

    // 直接获取当前转速rpm值
    int16_t getCurrentSpeedRpm ();
    int16_t getCurrentSpeedRpmFast (int timeoutMs, bool *ok = nullptr);

    // 直接获取当前高精度转速rpm值（0.1rpm精度）
    float getCurrentHighPrecisionSpeedRpm ();
    float getCurrentHighPrecisionSpeedRpmFast (int timeoutMs, bool *ok = nullptr);

    // 直接获取当前绝对位置值
    int32_t getCurrentAbsolutePosition ();
    int32_t getCurrentAbsolutePositionFast (int timeoutMs, bool *ok = nullptr);

    // 获取优化后的位置值（使用高精度转速进行补偿）
    int64_t getOptimizedPosition ();

    // 直接获取当前故障记录值
    uint16_t getCurrentFaultRecord ();

    // 直接获取当前内部故障码值
    uint16_t getCurrentInternalFaultCode ();

    // 直接获取当前DI输入状态值
    uint16_t getCurrentDIInputStatus ();

    // 监控相关函数
    void     startMotorMonitoring ();         // 启动实时监控
    void     stopMotorMonitoring ();          // 停止实时监控
    uint16_t getCurrentSystemStatus ();       // 获取当前系统状态
    int16_t  getCurrentEncoderTemperature (); // 获取当前编码器温度

    // 获取故障记录描述
    QString getFaultRecordDescription (uint16_t faultIndex);

    // 获取内部故障码的详细信息
    QString getInternalFaultCodeInfo (uint16_t faultCode);

    // 获取当前故障记录的完整信息
    QString getCurrentFaultInfo ();

    // 获取当前内部故障码的完整信息
    QString getCurrentInternalFaultInfo ();

    // DI状态分析函数
    QString getDIStatusInfo (uint16_t diStatus);
    QString getCurrentDIStatusInfo ();
    bool    isDIActive (uint16_t diStatus, int diNumber); // 检查指定DI是否激活
    QString getDIBinaryString (uint16_t diStatus);        // 获取DI状态的二进制字符串

    // 限位开关检测函数
    bool    isPositiveLimitActive (); // 检查正向限位开关是否激活
    bool    isNegativeLimitActive (); // 检查反向限位开关是否激活
    bool    isAnyLimitActive ();      // 检查是否有任意限位开关激活
    QString getLimitSwitchStatus ();  // 获取限位开关状态信息

    // 位置安全检查函数
    bool    isPositionSafe (int32_t position);
    bool    isCurrentPositionSafe ();
    QString getPositionSafetyInfo (int32_t position);

    // 传入段位，生成指令（多段运行必须设置）
    QByteArray getParagraphCommand (int32_t paragraph);

    // 获取位移段位地址码
    QVector<QByteArray> getPositionData ();

    // 获取位移速度段位地址码
    QVector<QByteArray> getPositionSpeedData ();

    // 获取位移加减速时间段地址码
    QVector<QByteArray> getDisplacementAccelerationAndDecelerationTimeData ();

    // 获取位移完成后等待时间段地址码
    QVector<QByteArray> getWaitingAfterCompletionMigrationTimeData ();

    // 获取电机推动气缸一升所需圈数
    uint32_t getOneCricleValue ();

    // 获取每秒一升所需要速度
    uint16_t getOneSpeedValue ();

    // 传入移动位置，执行指令[移动位置 | 段位号]
    void getPositionCommand (int32_t position, uint8_t index);

    // 传入位移速度，执行指令[移动速度 | 段位号]
    void getPositionSpeedCommeand (int32_t position, uint8_t index);

    // 传入位移加减速时间，执行指令[加减速时间 | 段位号]
    void getDisplacementAccelerationAndDecelerationTimeCommand (int32_t position, uint8_t index);

    // 传入位移完成后等待时间，执行指令[完成后等待时间 | 段位号]
    void getWaitingAfterCompletionMigrationTimeCommand (int32_t position, uint8_t index);

    // CRC校验码计算
    QByteArray calculateCRC (const QByteArray &data);

    // 开始转动指令
    bool startTurn ();

    // 多段位置模式配置/启动（容积校准使用）
    bool configureMultiPositionReference (int32_t pulsesPerMotorRev);
    bool startMultiPositionTurn ();

    // 速度模式控制函数
    bool setSpeedMode ();               // 设置运行模式为速度模式 (H02.00 = 0, H06.02 = 4)
    bool setMotorSpeed (int16_t speed); // 设置目标速度，单位rpm
    bool setMotorSpeedMilliRpm (int32_t milliRpm); // 设置目标速度，单位0.001rpm (H31.09)
    bool configureDriveSpeedDynamics (int accelMs, int decelMs);
    bool configureDriveSoftwareLimits (int32_t positiveLimit, int32_t negativeLimit, bool enableImmediately = true);
    // enableMotor() 和 disableMotor() 已在上面声明 (第67行和第70行)
    bool moveToPosition (int32_t targetPosition); // 基于速度模式的位置控制
    bool moveToMiddlePosition ();                 // 移动到中间位置

  private slots:
    // 处理接收到的数据
    void handleReadData ();

    // 处理串口错误
    void handleSerialError (QSerialPort::SerialPortError error);

    // 读取寄存器值（检测电机运动是否完成）
    void readRegisterValue ();

    // 实时监控槽函数
    void monitorMotorStatus ();

  private:
    // 发送指令
    bool sendCommand (const QByteArray &cmd);
    bool sendCommandAndWaitWriteAck (const QByteArray &cmd, uint8_t expectedFunction, int timeoutMs, QString *errorMessage);
    bool writeRegister16 (uint8_t regHighByte, uint8_t regLowByte, uint16_t value, int delayTime = MOTOR_DELAY);
    bool writeRegister32LowWordFirst (uint8_t regHighByte, uint8_t regLowByte, int32_t value, int delayTime = MOTOR_DELAY);
    bool writeRegister16Checked (uint8_t regHighByte, uint8_t regLowByte, uint16_t value, QString *errorMessage);
    bool writeRegister32LowWordFirstChecked (uint8_t regHighByte, uint8_t regLowByte, int32_t value, QString *errorMessage);
    void recordMonitorCommunicationFailure ();
    void recordMonitorCommunicationSuccess ();

    // 串口句柄
    std::unique_ptr<QSerialPort> m_serialPort;

    // 定时器句柄
    std::unique_ptr<QTimer> m_timer;
    std::unique_ptr<QTimer> m_monitorTimer; // 实时监控定时器

    // 是否正在运行
    bool m_isRunning;

    // 接收数据缓冲区
    QByteArray m_buffer;
    int        m_monitorCommunicationFailureCount;
    bool       m_monitorBackoffLogged;
};
