#ifndef APPCONTROLLER_CPP
#define APPCONTROLLER_CPP
#include "AppController.h"
#include "ATS24CurveGenerator.h"
#include "ATS26CurveGenerator.h"
#include "C1C13CurveGenerator.h"
#include <QDebug>
#include <QVariantList>
#include <QVariantMap>
#include <QPointF>
#include <QCoreApplication>
#include <QVariantMap>
#include <QVariantList>
#include <QDateTime>

#include <QTimer>
#include <QDateTime>
#include <QFile>
#include <QTextStream>

namespace {
const int GPIO_PL10 = 362;
const int GPIO_PL11 = 363;
}

AppController::AppController(QObject *parent)
    : QObject(parent),
      m_motorController(new MotorController(this)),
      m_lungCalculator(new LungFunctionCalculator(this)),
      m_simTimer(new QTimer(this)),
      m_currentTime(0.0),
      m_totalSimTime(0.0),
      m_currentWaveIndex(0)
{
    connect(m_simTimer, &QTimer::timeout, this, &AppController::onSimulationTimeout);
}

AppController::~AppController()
{
}

bool AppController::isConnected() const
{
    if (m_motorController) {
        return m_motorController->isConnected();
    }
    return false;
}

double AppController::currentVolume() const
{
    return 0.0;
}

double AppController::currentFlow() const
{
    return 0.0;
}

void AppController::startMotor(int type, int param)
{
    qDebug() << "QML request startMotor: type=" << type << "param=" << param;
    
    m_currentWaveIndex = param - 1; // 1-based to 0-based
    m_currentTime = 0.0;
    
    if (type == 26) {
        m_totalSimTime = 18.0; // ATS-26 延长到 18s 以包含 11s 潮汐呼吸
    } else if (type == 13) {
        C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(param);
        m_totalSimTime = C1C13CurveGenerator::getExpirationStartTime(params) + params.totalTime;
    } else {
        ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(param);
        m_totalSimTime = params.totalTime;
    }
    
    m_simStartTime = QDateTime::currentMSecsSinceEpoch();
    m_simTimer->start(50); // 50ms interval
    
    // Switch motor to speed mode and enable
    if (m_motorController) {
        m_motorController->setProperty("simType", type); // Store type for onSimulationTimeout
        m_motorController->modeChange2Speed();
        m_motorController->enableMotor();
    }
    
    emit currentTimeChanged(m_currentTime);
}

void AppController::onSimulationTimeout()
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_currentTime = (now - m_simStartTime) / 1000.0;
    
    if (m_currentTime >= m_totalSimTime) {
        m_currentTime = m_totalSimTime;
        m_simTimer->stop();
        if (m_motorController) {
            m_motorController->setMotorSpeed(0);
            // m_motorController->disableMotor(); // Keep enabled for reset? Or disable.
        }
        emit currentTimeChanged(m_currentTime);
        emit simulationFinished();
        qDebug() << "Simulation completed.";
        return;
    }
    
    // Calculate target flow and update motor
    double targetFlow = 0.0;
    int type = m_motorController ? m_motorController->property("simType").toInt() : 0;
    
    if (type == 26) {
         ATS26CurveGenerator gen;
         targetFlow = gen.calculateFlow(m_currentWaveIndex + 1, m_currentTime);
    } else if (type == 13) {
         C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(m_currentWaveIndex + 1);
         targetFlow = C1C13CurveGenerator::calculateFlow(m_currentTime, params);
    } else {
         ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(m_currentWaveIndex + 1);
         targetFlow = ATS24CurveGenerator::calculateFlow(m_currentTime, params);
    }
    
    if (m_motorController) {
        // Simple conversion: Flow (L/s) to RPM. 
        // Need to check the actual ratio. For now, use a plausible mockup value.
        // Assuming 1 L/s => 1000 RPM (placeholder)
        int16_t speedRpm = static_cast<int16_t>(targetFlow * 2500); // Higher multiplier for realistic movement
        m_motorController->setMotorSpeed(speedRpm);
    }
    
    emit currentTimeChanged(m_currentTime);
}

void AppController::stopMotor()
{
    qDebug() << "QML Request stopMotor";
    m_simTimer->stop();
    if (m_motorController) {
        m_motorController->setMotorSpeed(0);
        m_motorController->disableMotor();
    }
    emit simulationFinished();
}

void AppController::requestCalibration()
{
    qDebug() << "QML Request reset (requestCalibration)";
    m_currentTime = 0.0;
    emit currentTimeChanged(m_currentTime);
    if (m_motorController) {
        m_motorController->moveToPosition(0); // Reset position
    }
}

void AppController::onMotorStatusUpdated()
{
    emit connectionChanged(isConnected());
    emit volumeChanged(currentVolume());
    emit flowChanged(currentFlow());
}

QVariantList AppController::getATS24PreviewData(int waveIndex, int mode)
{
    QVariantList list;
    ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(waveIndex + 1);
    std::vector<std::pair<double, double>> data;

    // mode: 0: Flow-Time, 1: Flow-Volume, 2: Volume-Time
    if (mode == 0) {
        data = ATS24CurveGenerator::generateFlowTimeData(params, 0.05); // High density for smooth charts
    } else if (mode == 1) {
        data = ATS24CurveGenerator::generateFlowVolumeData(params, 0.05);
    } else {
        data = ATS24CurveGenerator::generateVolumeTimeData(params, 0.05);
    }

    for (const auto& point : data) {
        list.append(QPointF(point.first, point.second));
    }
    return list;
}

QVariantMap AppController::getATS24CurveParams(int waveIndex)
{
    QVariantMap map;
    ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(waveIndex + 1);
    map["FVC"] = params.FVC;
    map["FEV1"] = params.FEV1;
    map["PEF"] = params.FEFmax;
    map["FEF2575"] = params.FEF2575;
    return map;
}

QVariantList AppController::getATS26PreviewData(int waveIndex, int mode)
{
    QVariantList list;
    ATS26CurveGenerator gen;
    std::vector<std::pair<double, double>> data;

    // mode: 0: Flow-Time, 1: Flow-Volume, 2: Volume-Time
    if (mode == 0) {
        data = gen.generateFlowTimeData(waveIndex + 1, 0.0, 18.0, 0.05);
    } else if (mode == 1) {
        data = gen.generateFlowVolumeData(waveIndex + 1, 0.0, 18.0, 0.05);
    } else {
        data = gen.generateVolumeTimeData(waveIndex + 1, 0.0, 18.0, 0.05);
    }

    for (const auto& point : data) {
        list.append(QPointF(point.first, point.second));
    }
    return list;
}

QVariantMap AppController::getATS26CurveParams(int waveIndex)
{
    QVariantMap map;
    ATS26CurveGenerator gen;
    CurveParamsATS26 params = gen.getCurveParams(waveIndex + 1);
    map["FVC"] = params.FVC;
    map["FEV1"] = params.FEV1;
    map["PEF"] = params.PEF;
    map["FEF2575"] = 0.0; // ATS-26 table typically focuses on PEF/FEV1/FVC
    return map;
}

QVariantList AppController::getC1C13PreviewData(int waveIndex, int mode)
{
    QVariantList list;
    C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(waveIndex + 1);
    std::vector<std::pair<double, double>> data;

    // mode: 0: Flow-Time, 1: Flow-Volume, 2: Volume-Time
    if (mode == 0) {
        data = C1C13CurveGenerator::generateFlowTimeData(params, 0.05);
    } else if (mode == 1) {
        data = C1C13CurveGenerator::generateFlowVolumeData(params, 0.05);
    } else {
        data = C1C13CurveGenerator::generateVolumeTimeData(params, 0.05);
    }

    for (const auto& point : data) {
        list.append(QPointF(point.first, point.second));
    }
    return list;
}

QVariantMap AppController::getC1C13CurveParams(int waveIndex)
{
    QVariantMap map;
    C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(waveIndex + 1);
    map["FVC"] = params.FVC;
    map["FEV1"] = params.FEV1;
    map["PEF"] = params.PEF;
    map["FEF2575"] = params.FEF2575;
    return map;
}

Q_INVOKABLE QVariantMap AppController::getCalibrationParams()
{
    QString configPath = QCoreApplication::applicationDirPath() + "/config.ini";
    CalibrationParams params = CalibrationParams::getDefault();

    QString val;
    val = getConfigItem(configPath, "Calibration", "one_speed_value");
    if (!val.isEmpty()) params.oneSpeedValue = val.toUInt();
    val = getConfigItem(configPath, "Calibration", "one_cricle_value");
    if (!val.isEmpty()) params.oneCricleValue = val.toUInt();
    val = getConfigItem(configPath, "Calibration", "control_period");
    if (!val.isEmpty()) params.controlPeriod = val.toInt();
    val = getConfigItem(configPath, "Calibration", "position_kp");
    if (!val.isEmpty()) params.positionKp = val.toDouble();
    val = getConfigItem(configPath, "Calibration", "max_correction");
    if (!val.isEmpty()) params.maxCorrection = val.toDouble();
    val = getConfigItem(configPath, "Calibration", "position_read_interval");
    if (!val.isEmpty()) params.positionReadInterval = val.toInt();
    val = getConfigItem(configPath, "Calibration", "look_ahead_time");
    if (!val.isEmpty()) params.lookAheadTime = val.toDouble();
    val = getConfigItem(configPath, "Calibration", "smoothing_normal");
    if (!val.isEmpty()) params.smoothingNormal = val.toDouble();
    val = getConfigItem(configPath, "Calibration", "smoothing_critical");
    if (!val.isEmpty()) params.smoothingCritical = val.toDouble();

    QVariantMap map;
    map["oneSpeedValue"] = params.oneSpeedValue;
    map["oneCricleValue"] = params.oneCricleValue;
    map["controlPeriod"] = params.controlPeriod;
    map["positionKp"] = params.positionKp;
    map["maxCorrection"] = params.maxCorrection;
    map["positionReadInterval"] = params.positionReadInterval;
    map["lookAheadTime"] = params.lookAheadTime;
    map["smoothingNormal"] = params.smoothingNormal;
    map["smoothingCritical"] = params.smoothingCritical;
    return map;
}

Q_INVOKABLE void AppController::saveCalibrationParams(QVariantMap paramsMap)
{
    QString configPath = QCoreApplication::applicationDirPath() + "/config.ini";
    
    setConfigItem(configPath, "Calibration", "one_speed_value", paramsMap["oneSpeedValue"].toString());
    setConfigItem(configPath, "Calibration", "one_cricle_value", paramsMap["oneCricleValue"].toString());
    setConfigItem(configPath, "Calibration", "control_period", paramsMap["controlPeriod"].toString());
    setConfigItem(configPath, "Calibration", "position_kp", QString::number(paramsMap["positionKp"].toDouble(), 'f', 6));
    setConfigItem(configPath, "Calibration", "max_correction", QString::number(paramsMap["maxCorrection"].toDouble(), 'f', 2));
    setConfigItem(configPath, "Calibration", "position_read_interval", paramsMap["positionReadInterval"].toString());
    setConfigItem(configPath, "Calibration", "look_ahead_time", QString::number(paramsMap["lookAheadTime"].toDouble(), 'f', 2));
    setConfigItem(configPath, "Calibration", "smoothing_normal", QString::number(paramsMap["smoothingNormal"].toDouble(), 'f', 2));
    setConfigItem(configPath, "Calibration", "smoothing_critical", QString::number(paramsMap["smoothingCritical"].toDouble(), 'f', 2));

    // For compatibility
    setConfigItem(configPath, "System", "one_speed", paramsMap["oneSpeedValue"].toString());
    setConfigItem(configPath, "System", "one_cricle", paramsMap["oneCricleValue"].toString());
    
    emit calibrationLogAdded("配置已保存到文件");
}

Q_INVOKABLE void AppController::moveToMiddle()
{
    if (m_motorController && m_motorController->isConnected()) {
        emit calibrationLogAdded("开始移动到中间位置...");
        bool result = m_motorController->moveToMiddlePosition();
        if (result) emit calibrationLogAdded("移动指令已发送");
        else emit calibrationLogAdded("移动指令发送失败");
    } else {
        emit calibrationLogAdded("错误: 电机控制器未连接");
    }
}

Q_INVOKABLE void AppController::testRun()
{
    if (m_motorController && m_motorController->isConnected()) {
        emit calibrationLogAdded("开始测试运行 (500 RPM, 2秒)...");
        m_motorController->modeChange2Speed();
        m_motorController->enableMotor();
        m_motorController->setMotorSpeed(500);
        QTimer::singleShot(2000, this, [this](){
            if (m_motorController) {
                m_motorController->setMotorSpeed(0);
                m_motorController->disableMotor();
                emit calibrationLogAdded("测试运行完成");
            }
        });
    } else {
        emit calibrationLogAdded("错误: 电机控制器未连接");
    }
}

Q_INVOKABLE QVariantMap AppController::getMotorStatus()
{
    QVariantMap map;
    if (m_motorController && m_motorController->isConnected()) {
        map["position"] = m_motorController->getCurrentAbsolutePosition();
        map["speed"] = m_motorController->getCurrentSpeedRpm();
        map["posLimit"] = m_motorController->isPositiveLimitActive();
        map["negLimit"] = m_motorController->isNegativeLimitActive();
        map["connected"] = true;
    } else {
        map["connected"] = false;
    }
    return map;
}

Q_INVOKABLE void AppController::resetDefaultCalibration()
{
     CalibrationParams params = CalibrationParams::getDefault();
     QVariantMap map;
     map["oneSpeedValue"] = params.oneSpeedValue;
     map["oneCricleValue"] = params.oneCricleValue;
     map["controlPeriod"] = params.controlPeriod;
     map["positionKp"] = params.positionKp;
     map["maxCorrection"] = params.maxCorrection;
     map["positionReadInterval"] = params.positionReadInterval;
     map["lookAheadTime"] = params.lookAheadTime;
     map["smoothingNormal"] = params.smoothingNormal;
     map["smoothingCritical"] = params.smoothingCritical;
     saveCalibrationParams(map);
     emit calibrationLogAdded("已恢复默认配置");
}

Q_INVOKABLE void AppController::motorForward(int speed)
{
    qDebug() << "QML Request motorForward, speed:" << speed;
    if (m_motorController && m_motorController->isConnected()) {
        m_motorController->modeChange2Speed();
        m_motorController->enableMotor();
        m_motorController->setMotorSpeed(qAbs(speed));
    } else {
        qDebug() << "motorForward: 串口未连接";
    }
}

Q_INVOKABLE void AppController::motorBackward(int speed)
{
    qDebug() << "QML Request motorBackward, speed:" << speed;
    if (m_motorController && m_motorController->isConnected()) {
        m_motorController->modeChange2Speed();
        m_motorController->enableMotor();
        m_motorController->setMotorSpeed(-qAbs(speed));
    } else {
        qDebug() << "motorBackward: 串口未连接";
    }
}

Q_INVOKABLE void AppController::motorReset()
{
    qDebug() << "QML Request motorReset";
    if (m_motorController && m_motorController->isConnected()) {
        m_motorController->setMotorSpeed(0);
        m_motorController->disableMotor();
        m_motorController->modeChange2Position();
        m_motorController->moveToPosition(0);
    } else {
        qDebug() << "motorReset: 串口未连接";
    }
}

Q_INVOKABLE void AppController::actuatorExtend()
{
    qDebug() << "QML Request actuatorExtend";
    if (setActuatorPins(1, 0)) {
        emit calibrationLogAdded("推杆伸出: PL11=1, PL10=0");
    } else {
        emit calibrationLogAdded("推杆伸出失败: GPIO不可用");
    }
}

Q_INVOKABLE void AppController::actuatorRetract()
{
    qDebug() << "QML Request actuatorRetract";
    if (setActuatorPins(0, 1)) {
        emit calibrationLogAdded("推杆收缩: PL11=0, PL10=1");
    } else {
        emit calibrationLogAdded("推杆收缩失败: GPIO不可用");
    }
}

Q_INVOKABLE void AppController::actuatorStop()
{
    qDebug() << "QML Request actuatorStop";
    if (setActuatorPins(0, 0)) {
        emit calibrationLogAdded("推杆停止: PL11=0, PL10=0");
    } else {
        emit calibrationLogAdded("推杆停止失败: GPIO不可用");
    }
}

bool AppController::setActuatorPins(int pl11Value, int pl10Value)
{
    const bool pl11Ok = writeGpioValue(GPIO_PL11, pl11Value);
    const bool pl10Ok = writeGpioValue(GPIO_PL10, pl10Value);
    return pl11Ok && pl10Ok;
}

bool AppController::writeGpioValue(int gpioNumber, int value)
{
    const QString gpioPath = QString("/sys/class/gpio/gpio%1").arg(gpioNumber);
    const QString directionPath = gpioPath + "/direction";
    const QString valuePath = gpioPath + "/value";

    if (!QFile::exists(valuePath)) {
        QFile exportFile("/sys/class/gpio/export");
        if (!exportFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qWarning() << "GPIO export unavailable:" << gpioNumber << exportFile.errorString();
            return false;
        }
        QTextStream exportStream(&exportFile);
        exportStream << gpioNumber;
        exportFile.close();
    }

    QFile directionFile(directionPath);
    if (directionFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream directionStream(&directionFile);
        directionStream << "out";
        directionFile.close();
    }

    QFile valueFile(valuePath);
    if (!valueFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "GPIO value write failed:" << gpioNumber << valueFile.errorString();
        return false;
    }

    QTextStream valueStream(&valueFile);
    valueStream << (value ? "1" : "0");
    return true;
}

#endif // APPCONTROLLER_CPP
