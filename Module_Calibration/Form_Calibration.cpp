#include "Form_Calibration.h"
#include "ui_Form_Calibration.h"
#include <QDateTime>
#include <QMessageBox>

// 全局校准参数实例
CalibrationParams g_calibrationParams = CalibrationParams::getDefault ();

Form_Calibration::Form_Calibration (QWidget *parent)
    : QWidget (parent), ui (new Ui::Form_Calibration), m_motorController (nullptr), m_statusTimer (nullptr), m_isTestRunning (false)
{
    ui->setupUi (this);

    // 注册到对象池
    ObjectPool *objectPool = ObjectPool::Instance ();
    objectPool->insertObject ("Form_Calibration", this);

    // 获取电机控制器
    m_motorController = static_cast<MotorController *> (objectPool->getObject ("MotorController"));

    // 初始化UI
    initUI ();

    // 加载配置
    loadConfigToUI ();

    // 创建状态更新定时器
    m_statusTimer = new QTimer (this);
    connect (m_statusTimer, &QTimer::timeout, this, &Form_Calibration::updateMotorStatus);
    m_statusTimer->start (500); // 500ms更新一次状态

    appendLog ("校准模式已启动");
}

Form_Calibration::~Form_Calibration ()
{
    if (m_statusTimer)
    {
        m_statusTimer->stop ();
        delete m_statusTimer;
    }
    delete ui;
}

void Form_Calibration::initUI ()
{
    // 设置SpinBox的工具提示
    ui->spinBox_oneSpeedValue->setToolTip ("每秒1升流量对应的电机速度单位\n建议范围: 1100-1300");
    ui->spinBox_oneCricleValue->setToolTip ("1升容积对应的编码器单位\n默认值: 40700");
    ui->spinBox_controlPeriod->setToolTip ("控制循环周期\n建议值: 10ms (100Hz)");
    ui->doubleSpinBox_positionKp->setToolTip ("位置闭环校正的比例增益\n值越大校正越快，但可能振荡");
    ui->doubleSpinBox_maxCorrection->setToolTip ("位置校正的最大补偿量\n防止过度修正");
    ui->spinBox_positionReadInterval->setToolTip ("每隔多少个控制周期读取一次位置\n值越小精度越高，但通信负担增加");
    ui->doubleSpinBox_lookAheadTime->setToolTip ("速度前馈补偿时间\n用于补偿系统延迟");
    ui->doubleSpinBox_smoothingNormal->setToolTip ("常规区域的平滑滤波系数\n值越大越平滑，但响应越慢");
    ui->doubleSpinBox_smoothingCritical->setToolTip ("峰值区域的平滑滤波系数\n峰值区域需要更快响应");
}

void Form_Calibration::loadConfigToUI ()
{
    // 从文件加载配置
    CalibrationParams params = loadConfigFromFile ();

    // 更新UI
    ui->spinBox_oneSpeedValue->setValue (params.oneSpeedValue);
    ui->spinBox_oneCricleValue->setValue (params.oneCricleValue);
    ui->spinBox_controlPeriod->setValue (params.controlPeriod);
    ui->doubleSpinBox_positionKp->setValue (params.positionKp);
    ui->doubleSpinBox_maxCorrection->setValue (params.maxCorrection);
    ui->spinBox_positionReadInterval->setValue (params.positionReadInterval);
    ui->doubleSpinBox_lookAheadTime->setValue (params.lookAheadTime);
    ui->doubleSpinBox_smoothingNormal->setValue (params.smoothingNormal);
    ui->doubleSpinBox_smoothingCritical->setValue (params.smoothingCritical);

    // 更新全局参数
    g_calibrationParams = params;

    appendLog (QString ("配置已加载: 速度系数=%1, 位置Kp=%2, 前馈时间=%3s").arg (params.oneSpeedValue).arg (params.positionKp, 0, 'f', 5).arg (params.lookAheadTime, 0, 'f', 2));
}

CalibrationParams Form_Calibration::readConfigFromUI ()
{
    CalibrationParams params;
    params.oneSpeedValue        = ui->spinBox_oneSpeedValue->value ();
    params.oneCricleValue       = ui->spinBox_oneCricleValue->value ();
    params.controlPeriod        = ui->spinBox_controlPeriod->value ();
    params.positionKp           = ui->doubleSpinBox_positionKp->value ();
    params.maxCorrection        = ui->doubleSpinBox_maxCorrection->value ();
    params.positionReadInterval = ui->spinBox_positionReadInterval->value ();
    params.lookAheadTime        = ui->doubleSpinBox_lookAheadTime->value ();
    params.smoothingNormal      = ui->doubleSpinBox_smoothingNormal->value ();
    params.smoothingCritical    = ui->doubleSpinBox_smoothingCritical->value ();
    return params;
}

void Form_Calibration::saveConfigToFile (const CalibrationParams &params)
{
    QString configPath = QCoreApplication::applicationDirPath () + "/config.ini";

    // 保存速度控制参数
    setConfigItem (configPath, "Calibration", "one_speed_value", QString::number (params.oneSpeedValue));
    setConfigItem (configPath, "Calibration", "one_cricle_value", QString::number (params.oneCricleValue));
    setConfigItem (configPath, "Calibration", "control_period", QString::number (params.controlPeriod));

    // 保存位置控制参数
    setConfigItem (configPath, "Calibration", "position_kp", QString::number (params.positionKp, 'f', 6));
    setConfigItem (configPath, "Calibration", "max_correction", QString::number (params.maxCorrection, 'f', 2));
    setConfigItem (configPath, "Calibration", "position_read_interval", QString::number (params.positionReadInterval));

    // 保存前馈补偿参数
    setConfigItem (configPath, "Calibration", "look_ahead_time", QString::number (params.lookAheadTime, 'f', 2));
    setConfigItem (configPath, "Calibration", "smoothing_normal", QString::number (params.smoothingNormal, 'f', 2));
    setConfigItem (configPath, "Calibration", "smoothing_critical", QString::number (params.smoothingCritical, 'f', 2));

    // 同时更新System节的旧参数以保持兼容
    setConfigItem (configPath, "System", "one_speed", QString::number (params.oneSpeedValue));
    setConfigItem (configPath, "System", "one_cricle", QString::number (params.oneCricleValue));
}

CalibrationParams Form_Calibration::loadConfigFromFile ()
{
    CalibrationParams params     = CalibrationParams::getDefault ();
    QString           configPath = QCoreApplication::applicationDirPath () + "/config.ini";

    // 读取速度控制参数
    QString val;
    val = getConfigItem (configPath, "Calibration", "one_speed_value");
    if (!val.isEmpty ())
        params.oneSpeedValue = val.toUInt ();

    val = getConfigItem (configPath, "Calibration", "one_cricle_value");
    if (!val.isEmpty ())
        params.oneCricleValue = val.toUInt ();

    val = getConfigItem (configPath, "Calibration", "control_period");
    if (!val.isEmpty ())
        params.controlPeriod = val.toInt ();

    // 读取位置控制参数
    val = getConfigItem (configPath, "Calibration", "position_kp");
    if (!val.isEmpty ())
        params.positionKp = val.toDouble ();

    val = getConfigItem (configPath, "Calibration", "max_correction");
    if (!val.isEmpty ())
        params.maxCorrection = val.toDouble ();

    val = getConfigItem (configPath, "Calibration", "position_read_interval");
    if (!val.isEmpty ())
        params.positionReadInterval = val.toInt ();

    // 读取前馈补偿参数
    val = getConfigItem (configPath, "Calibration", "look_ahead_time");
    if (!val.isEmpty ())
        params.lookAheadTime = val.toDouble ();

    val = getConfigItem (configPath, "Calibration", "smoothing_normal");
    if (!val.isEmpty ())
        params.smoothingNormal = val.toDouble ();

    val = getConfigItem (configPath, "Calibration", "smoothing_critical");
    if (!val.isEmpty ())
        params.smoothingCritical = val.toDouble ();

    return params;
}

CalibrationParams Form_Calibration::getCalibrationParams () const
{
    return g_calibrationParams;
}

void Form_Calibration::setCalibrationParams (const CalibrationParams &params)
{
    g_calibrationParams = params;

    // 更新UI
    ui->spinBox_oneSpeedValue->setValue (params.oneSpeedValue);
    ui->spinBox_oneCricleValue->setValue (params.oneCricleValue);
    ui->spinBox_controlPeriod->setValue (params.controlPeriod);
    ui->doubleSpinBox_positionKp->setValue (params.positionKp);
    ui->doubleSpinBox_maxCorrection->setValue (params.maxCorrection);
    ui->spinBox_positionReadInterval->setValue (params.positionReadInterval);
    ui->doubleSpinBox_lookAheadTime->setValue (params.lookAheadTime);
    ui->doubleSpinBox_smoothingNormal->setValue (params.smoothingNormal);
    ui->doubleSpinBox_smoothingCritical->setValue (params.smoothingCritical);
}

void Form_Calibration::appendLog (const QString &message)
{
    QString timestamp = QDateTime::currentDateTime ().toString ("hh:mm:ss.zzz");
    ui->textEdit_log->append (QString ("[%1] %2").arg (timestamp).arg (message));
}

void Form_Calibration::updateMotorStatus ()
{
    if (!m_motorController || !m_motorController->isConnected ())
    {
        ui->label_currentPosition->setText ("当前位置: 未连接");
        ui->label_currentSpeed->setText ("当前转速: 未连接");
        return;
    }

    // 读取当前位置
    int32_t position = m_motorController->getCurrentAbsolutePosition ();
    if (position != -1)
    {
        int32_t offset = position - MIDDLE_POSITION;
        ui->label_currentPosition->setText (QString ("当前位置: %1 (偏移: %2)").arg (position).arg (offset));
    }

    // 读取当前转速
    int16_t speed = m_motorController->getCurrentSpeedRpm ();
    ui->label_currentSpeed->setText (QString ("当前转速: %1 rpm").arg (speed));

    // 检查限位状态
    bool posLimit = m_motorController->isPositiveLimitActive ();
    bool negLimit = m_motorController->isNegativeLimitActive ();

    if (posLimit || negLimit)
    {
        QString limitStr;
        if (posLimit && negLimit)
            limitStr = "正向+反向限位触发!";
        else if (posLimit)
            limitStr = "正向限位触发!";
        else
            limitStr = "反向限位触发!";

        ui->label_limitStatus->setText (QString ("限位状态: %1").arg (limitStr));
        ui->label_limitStatus->setStyleSheet ("color: red; font-weight: bold;");
    }
    else
    {
        ui->label_limitStatus->setText ("限位状态: 正常");
        ui->label_limitStatus->setStyleSheet ("color: green;");
    }
}

// 按钮事件实现
void Form_Calibration::on_pushButton_readStatus_clicked ()
{
    if (!m_motorController || !m_motorController->isConnected ())
    {
        appendLog ("错误: 电机控制器未连接");
        return;
    }

    appendLog ("--- 读取电机状态 ---");

    // 读取位置
    int32_t position = m_motorController->getCurrentAbsolutePosition ();
    appendLog (QString ("绝对位置: %1 (中间位置: %2, 偏移: %3)").arg (position).arg (MIDDLE_POSITION).arg (position - MIDDLE_POSITION));

    // 读取转速
    int16_t speed = m_motorController->getCurrentSpeedRpm ();
    appendLog (QString ("当前转速: %1 rpm").arg (speed));

    // 读取高精度转速
    float hpSpeed = m_motorController->getCurrentHighPrecisionSpeedRpm ();
    appendLog (QString ("高精度转速: %1 rpm").arg (hpSpeed, 0, 'f', 1));

    // 读取DI状态
    QString diInfo = m_motorController->getCurrentDIStatusInfo ();
    appendLog (QString ("DI状态: %1").arg (diInfo));

    // 读取限位状态
    QString limitInfo = m_motorController->getLimitSwitchStatus ();
    appendLog (limitInfo);

    appendLog ("--- 状态读取完成 ---");
}

void Form_Calibration::on_pushButton_moveToMiddle_clicked ()
{
    if (!m_motorController || !m_motorController->isConnected ())
    {
        appendLog ("错误: 电机控制器未连接");
        return;
    }

    appendLog ("开始移动到中间位置...");

    // 读取当前位置
    int32_t currentPos = m_motorController->getCurrentAbsolutePosition ();
    appendLog (QString ("当前位置: %1, 目标位置: %2").arg (currentPos).arg (MIDDLE_POSITION));

    // 执行移动
    bool result = m_motorController->moveToMiddlePosition ();

    if (result)
    {
        int32_t newPos = m_motorController->getCurrentAbsolutePosition ();
        appendLog (QString ("移动完成! 新位置: %1, 误差: %2").arg (newPos).arg (newPos - MIDDLE_POSITION));
    }
    else
    {
        appendLog ("移动失败!");
    }
}

void Form_Calibration::on_pushButton_testRun_clicked ()
{
    if (!m_motorController || !m_motorController->isConnected ())
    {
        appendLog ("错误: 电机控制器未连接");
        return;
    }

    if (m_isTestRunning)
    {
        appendLog ("测试已在运行中");
        return;
    }

    // 读取当前UI参数
    CalibrationParams params = readConfigFromUI ();

    appendLog ("--- 开始测试运行 ---");
    appendLog (QString ("参数: 速度系数=%1, 位置Kp=%2, 前馈=%3s").arg (params.oneSpeedValue).arg (params.positionKp, 0, 'f', 5).arg (params.lookAheadTime, 0, 'f', 2));

    // 更新全局参数
    g_calibrationParams = params;
    emit signal_paramsUpdated (params);

    // 设置速度模式
    m_motorController->setSpeedMode ();
    m_motorController->enableMotor ();

    // 简单测试: 以固定速度运行2秒
    int16_t testSpeed = 500; // 测试速度
    appendLog (QString ("设置测试速度: %1").arg (testSpeed));
    m_motorController->setMotorSpeed (testSpeed);

    m_isTestRunning = true;

    // 2秒后停止
    QTimer::singleShot (2000, this,
                        [this] ()
                        {
                            m_motorController->setMotorSpeed (0);
                            m_motorController->disableMotor ();
                            m_isTestRunning = false;
                            appendLog ("测试运行完成");
                        });
}

void Form_Calibration::on_pushButton_stopMotor_clicked ()
{
    if (!m_motorController)
    {
        appendLog ("错误: 电机控制器未初始化");
        return;
    }

    appendLog ("紧急停止电机!");
    m_motorController->setMotorSpeed (0);
    m_motorController->disableMotor ();
    m_isTestRunning = false;
    appendLog ("电机已停止");
}

void Form_Calibration::on_pushButton_loadConfig_clicked ()
{
    loadConfigToUI ();
    appendLog ("配置已从文件重新加载");
}

void Form_Calibration::on_pushButton_saveConfig_clicked ()
{
    CalibrationParams params = readConfigFromUI ();

    // 保存到文件
    saveConfigToFile (params);

    // 更新全局参数
    g_calibrationParams = params;

    // 发送更新信号
    emit signal_paramsUpdated (params);

    appendLog ("--- 配置已保存 ---");
    appendLog (QString ("速度转换系数: %1").arg (params.oneSpeedValue));
    appendLog (QString ("容积转换系数: %1").arg (params.oneCricleValue));
    appendLog (QString ("控制周期: %1 ms").arg (params.controlPeriod));
    appendLog (QString ("位置校正Kp: %1").arg (params.positionKp, 0, 'f', 6));
    appendLog (QString ("最大补偿: %1 L/s").arg (params.maxCorrection, 0, 'f', 2));
    appendLog (QString ("位置读取间隔: %1 周期").arg (params.positionReadInterval));
    appendLog (QString ("前馈补偿时间: %1 s").arg (params.lookAheadTime, 0, 'f', 2));
    appendLog (QString ("平滑系数(常规): %1").arg (params.smoothingNormal, 0, 'f', 2));
    appendLog (QString ("平滑系数(峰值): %1").arg (params.smoothingCritical, 0, 'f', 2));

    QMessageBox::information (this, "保存成功", "校准参数已保存到配置文件!\n\n参数将在下次运行曲线时生效。");
}

void Form_Calibration::on_pushButton_resetDefault_clicked ()
{
    int ret = QMessageBox::question (this, "确认", "确定要恢复默认参数吗?", QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (ret == QMessageBox::Yes)
    {
        CalibrationParams defaultParams = CalibrationParams::getDefault ();
        setCalibrationParams (defaultParams);
        saveConfigToFile (defaultParams);
        emit signal_paramsUpdated (defaultParams);

        appendLog ("已恢复默认参数");
    }
}
