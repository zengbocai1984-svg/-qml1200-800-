#include "Form_Customize.h"
#include "ui_Form_Customize.h"
#include <QDebug>
#include <QTimer>            // Added for QTimer
#include <QStackedWidget>    // Added for QStackedWidget
#include <QMainWindow>       // Added for QMainWindow
#include <QNetworkInterface> // Added for IP address
#include <QMessageBox>       // Added for message box
#include "./Module_Home/Form_Home.h"
#include "./Dialog_CalibrationSettings.h"
#include "./Common/MotorController.h" // Added for driver parameters

Form_Customize::Form_Customize (QWidget *parent) : QWidget (parent), ui (new Ui::Form_Customize)
{
    ui->setupUi (this);

    ObjectPool *objectPool = ObjectPool::Instance ();
    objectPool->insertObject ("Form_Customize", this);

    // 尝试通过父级MainWindow获取Form_Home对象（更可靠的方式）
    Form_Home *form_Home = nullptr;

    // 首先尝试通过ObjectPool获取
    form_Home = (Form_Home *)objectPool->getObject ("Form_Home");

    // 如果ObjectPool获取失败，尝试通过UI结构获取
    if (!form_Home)
    {
        // 向上查找MainWindow
        QWidget *currentParent = this->parentWidget ();
        while (currentParent && !qobject_cast<QMainWindow *> (currentParent))
        {
            currentParent = currentParent->parentWidget ();
        }

        if (currentParent)
        {
            // 通过MainWindow查找stackedWidget并获取Form_Home
            QStackedWidget *stackedWidget = currentParent->findChild<QStackedWidget *> ("stackedWidget_home");
            if (stackedWidget)
            {
                form_Home = stackedWidget->findChild<Form_Home *> ("page_home");
                qDebug () << "Form_Customize: 通过UI结构找到Form_Home对象";
            }
        }
    }

    // 添加安全检查并连接信号
    if (form_Home)
    {
        connect (this, &Form_Customize::signal_setSimulateType, form_Home, &Form_Home::slot_recvSimulateType, Qt::QueuedConnection);
        connect (this, &Form_Customize::signal_setCustomizeData, form_Home, &Form_Home::slot_recvCustomizeData, Qt::QueuedConnection);
        connect (this, &Form_Customize::signal_setHomeTitle, form_Home, &Form_Home::slot_recvQChartTitle, Qt::QueuedConnection);
        connect (this, &Form_Customize::signgl_fault_reset, form_Home, &Form_Home::slot_fault_reset, Qt::QueuedConnection);
        connect (this, &Form_Customize::signal_soft_reset, form_Home, &Form_Home::slot_soft_reset, Qt::QueuedConnection);
        connect (this, &Form_Customize::signal_enableMotor, form_Home, &Form_Home::slot_enableMotor, Qt::QueuedConnection);
        connect (this, &Form_Customize::signal_disabledMotor, form_Home, &Form_Home::slot_disabledMotor, Qt::QueuedConnection);
        qDebug () << "Form_Customize: 已成功连接到Form_Home的所有信号";
    }
    else
    {
        qWarning () << "Form_Customize: 无法获取Form_Home对象，信号连接失败！";
    }
}

Form_Customize::~Form_Customize ()
{
    delete ui;
}

// 容积
void Form_Customize::on_horizontalSliderc_customize_volume_valueChanged (int value)
{
    ui->label_customize_volume_value->setText (QString ("%1").arg (value));
}

// 次数
void Form_Customize::on_horizontalSliderc_customize_number_valueChanged (int value)
{
    ui->label_customize_number_value->setText (QString ("%1").arg (value));
}

// 速度
void Form_Customize::on_horizontalSliderc_customize_speed_valueChanged (int value)
{
    ui->label_customize_speed_value->setText (QString ("%1").arg (value));
}

// 确认
void Form_Customize::on_pushButton_customize_yes_clicked ()
{
    CalibrationData data;
    data.volume = ui->horizontalSliderc_customize_volume->value ();
    data.number = ui->horizontalSliderc_customize_number->value ();
    data.speed  = ui->horizontalSliderc_customize_speed->value ();

    qDebug () << "Form_Customize: ===== 确认按钮被点击 =====";
    qDebug () << "Form_Customize: 准备发送数据 - 容积:" << data.volume << " 次数:" << data.number << " 速度:" << data.speed;

    // 先发送曲线类型
    emit signal_setSimulateType (Type_Calibration);
    qDebug () << "Form_Customize: ✅ 已发送信号 signal_setSimulateType(Type_Calibration)";

    // 再发送校准数据
    emit signal_setCustomizeData (data);
    qDebug () << "Form_Customize: ✅ 已发送信号 signal_setCustomizeData";

    // 延迟一段时间确保数据处理完成后再跳转
    QTimer::singleShot (100, this,
                        [this] ()
                        {
                            // 设置跳转到首页
                            emit signal_setHome ();
                            qDebug () << "Form_Customize: ✅ 已发送信号 signal_setHome，跳转到首页";
                            qDebug () << "Form_Customize: ===== 确认流程完成 =====";
                        });
}

// 关闭软件
void Form_Customize::on_pushButton_customize_system_close_clicked ()
{
    QApplication::quit ();
}

// 系统调试 - 显示IP地址和驱动器参数
void Form_Customize::on_pushButton_customize_system_debug_clicked ()
{
    qDebug () << "Form_Customize: 系统调试按钮被点击";

    QString debugInfo;

    // ========== 1. 获取IP地址信息 ==========
    debugInfo += "【设备IP地址信息】\n";

    QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces ();
    bool                     foundIP    = false;
    for (const QNetworkInterface &interface : interfaces)
    {
        // 跳过回环接口和未启用的接口
        if (interface.flags ().testFlag (QNetworkInterface::IsLoopBack) || !interface.flags ().testFlag (QNetworkInterface::IsUp)
            || !interface.flags ().testFlag (QNetworkInterface::IsRunning))
        {
            continue;
        }

        QList<QNetworkAddressEntry> entries = interface.addressEntries ();
        for (const QNetworkAddressEntry &entry : entries)
        {
            // 只显示IPv4地址
            if (entry.ip ().protocol () == QAbstractSocket::IPv4Protocol)
            {
                debugInfo += QString ("  %1: %2\n").arg (interface.humanReadableName ()).arg (entry.ip ().toString ());
                foundIP = true;
            }
        }
    }

    if (!foundIP)
    {
        debugInfo += "  未找到有效的网络接口\n";
    }

    // ========== 2. 获取驱动器参数 ==========
    debugInfo += "\n【SV660P驱动器参数】\n";

    // 通过 ObjectPool 获取 Form_Home，再获取 MotorController
    ObjectPool *objectPool = ObjectPool::Instance ();
    Form_Home  *formHome   = (Form_Home *)objectPool->getObject ("Form_Home");

    if (formHome && formHome->m_motorController && formHome->m_motorController->isConnected ())
    {
        MotorController *motorController = formHome->m_motorController;

        // 读取绝对位置
        int32_t position = motorController->getCurrentAbsolutePosition ();
        debugInfo += QString ("  绝对位置: %1\n").arg (position);

        // 读取当前转速
        float speed = motorController->getCurrentHighPrecisionSpeedRpm ();
        debugInfo += QString ("  当前转速: %1 rpm\n").arg (speed, 0, 'f', 1);

        // 读取编码器温度
        int16_t temp = motorController->getCurrentEncoderTemperature ();
        debugInfo += QString ("  编码器温度: %1 °C\n").arg (temp);

        // 读取系统状态
        uint16_t status = motorController->getCurrentSystemStatus ();
        debugInfo += QString ("  系统状态: 0x%1\n").arg (status, 4, 16, QChar ('0')).toUpper ();

        // 读取DI状态
        QString diInfo = motorController->getCurrentDIStatusInfo ();
        debugInfo += QString ("  DI状态: %1\n").arg (diInfo);

        // ========== SV660P位置相关参数 (H05组) ==========
        // H05.02 - 每转脉冲数 (地址: 0x0502)
        QByteArray pprData = motorController->readMotorStatus (0x05, 0x02, 1);
        if (!pprData.isEmpty ())
        {
            uint16_t pulsesPerRev = ((uint8_t)pprData[0] << 8) | (uint8_t)pprData[1];
            debugInfo += QString ("  H05.02 每转脉冲数: %1\n").arg (pulsesPerRev);
        }
        else
        {
            debugInfo += "  H05.02 每转脉冲数: 读取失败\n";
        }

        // H05.09 - 电子齿轮比分子 (地址: 0x0509)
        QByteArray gearNumData = motorController->readMotorStatus (0x05, 0x09, 2);
        // H05.11 - 电子齿轮比分母 (地址: 0x050B)
        QByteArray gearDenData = motorController->readMotorStatus (0x05, 0x0B, 2);

        if (!gearNumData.isEmpty () && gearNumData.size () >= 4 && !gearDenData.isEmpty () && gearDenData.size () >= 4)
        {
            uint16_t numLow  = ((uint8_t)gearNumData[0] << 8) | (uint8_t)gearNumData[1];
            uint16_t numHigh = ((uint8_t)gearNumData[2] << 8) | (uint8_t)gearNumData[3];
            uint32_t gearNum = ((uint32_t)numHigh << 16) | numLow;
            uint16_t denLow  = ((uint8_t)gearDenData[0] << 8) | (uint8_t)gearDenData[1];
            uint16_t denHigh = ((uint8_t)gearDenData[2] << 8) | (uint8_t)gearDenData[3];
            uint32_t gearDen = ((uint32_t)denHigh << 16) | denLow;
            debugInfo += QString ("  H05.09 电子齿轮分子: %1\n").arg (gearNum);
            debugInfo += QString ("  H05.11 电子齿轮分母: %1\n").arg (gearDen);

            // 计算实际齿轮比
            if (gearDen != 0)
            {
                double ratio = (double)gearNum / gearDen;
                debugInfo += QString ("  电子齿轮比值: %1\n").arg (ratio, 0, 'f', 6);
            }
        }
        else
        {
            debugInfo += "  电子齿轮比: 读取失败（尝试H05.09/H05.11）\n";
        }

        // H05.05 - 编码器分辨率（编码器单位）(地址: 0x0505)
        QByteArray encoderData = motorController->readMotorStatus (0x05, 0x05, 2);
        if (!encoderData.isEmpty () && encoderData.size () >= 4)
        {
            uint16_t lowWord    = ((uint8_t)encoderData[0] << 8) | (uint8_t)encoderData[1];
            uint16_t highWord   = ((uint8_t)encoderData[2] << 8) | (uint8_t)encoderData[3];
            uint32_t encoderRes = ((uint32_t)highWord << 16) | lowWord;
            debugInfo += QString ("  H05.05 编码器分辨率: %1\n").arg (encoderRes);
        }
        else
        {
            debugInfo += "  H05.05 编码器分辨率: 读取失败\n";
        }
    }
    else
    {
        debugInfo += "  驱动器未连接或Form_Home不可用\n";
    }

    // ========== 3. 显示配置参数 ==========
    debugInfo += "\n【当前配置参数】\n";
    // 从 System 节读取（实际使用的配置）
    QString oneCricle = getConfigItem ("/config.ini", "System", "one_cricle");
    QString oneSpeed  = getConfigItem ("/config.ini", "System", "one_speed");
    debugInfo += QString ("  one_cricle: %1\n").arg (oneCricle);
    debugInfo += QString ("  one_speed: %1\n").arg (oneSpeed);

    // ========== 4. 显示电缸参数 ==========
    debugInfo += "\n【电缸理论参数】\n";
    debugInfo += "  型号: FSKSD250-250-L25\n";
    debugInfo += "  缸径: 250mm\n";
    debugInfo += "  行程: 250mm\n";
    debugInfo += "  导程: 25mm\n";
    debugInfo += "  减速比: 4:1\n";
    debugInfo += "  最大容积: 12.27 L\n";
    double radius         = 125.0;                        // 半径 mm
    double area           = 3.14159265 * radius * radius; // π×r² = 49087.39 mm²
    double strokeFor1L    = 1000000.0 / area;             // 推1升需要的行程 mm = 20.37mm
    double screwRotsFor1L = strokeFor1L / 25.0;           // 丝杠圈数 = 0.815
    double motorRotsFor1L = screwRotsFor1L * 4.0;         // 电机圈数 (减速比4:1) = 3.26
    debugInfo += QString ("  截面积: %1 mm²\n").arg (area, 0, 'f', 2);
    debugInfo += QString ("  推1升需行程: %1 mm\n").arg (strokeFor1L, 0, 'f', 2);
    debugInfo += QString ("  丝杠圈数: %1 圈\n").arg (screwRotsFor1L, 0, 'f', 3);
    debugInfo += QString ("  电机圈数: %1 圈\n").arg (motorRotsFor1L, 0, 'f', 3);
    debugInfo += QString ("  理论one_cricle: %1 (10000脉冲/圈)\n").arg ((int)(motorRotsFor1L * 10000));

    // 显示消息框
    QMessageBox msgBox (this);
    msgBox.setWindowTitle ("系统调试信息");
    msgBox.setText (debugInfo);
    msgBox.setIcon (QMessageBox::Information);
    msgBox.setStyleSheet ("QMessageBox { background-color: white; }"
                          "QMessageBox QLabel { color: black; font-size: 16px; font-family: monospace; }"
                          "QPushButton { background-color: #00B4EB; color: white; "
                          "font-size: 16px; padding: 8px 20px; border-radius: 5px; }");
    msgBox.exec ();

    qDebug () << "Form_Customize:" << debugInfo;
}

// 系统校准
void Form_Customize::on_pushButton_customize_system_setup_clicked ()
{
    // 打开系统校准面板
    Dialog_CalibrationSettings *dialog = new Dialog_CalibrationSettings (this);
    dialog->setAttribute (Qt::WA_DeleteOnClose);
    dialog->exec ();
}

// 软件复位
void Form_Customize::on_pushButton_customize_fault_reset_clicked ()
{
    emit signgl_fault_reset ();
}

// 软件复位
void Form_Customize::on_pushButton_customize_soft_reset_clicked ()
{
    emit signal_soft_reset ();
}

// 使能电机
void Form_Customize::on_pushButton_customize_enable_motor_clicked ()
{
    emit signal_enableMotor ();
}

// 使能电机
void Form_Customize::on_pushButton_customize_disable_motor_clicked ()
{
    emit signal_disabledMotor ();
}
