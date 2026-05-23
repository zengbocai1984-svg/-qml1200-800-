#ifndef APPCONTROLLER_CPP
#define APPCONTROLLER_CPP
#include "AppController.h"
#include "ATS24CurveGenerator.h"
#include "ATS26CurveGenerator.h"
#include "ATS26HardcodedCurves.h"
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
#include <QSettings>
#include <QElapsedTimer>
#include <QThread>
#include <QtGlobal>
#include <cmath>

namespace {
const int GPIO_PL10 = 362;
const int GPIO_PL11 = 363;
const int GPIO_PH11_EXTENDED_LIMIT = 235;
const int GPIO_PH19_RETRACTED_LIMIT = 243;
const int GPIO_LIMIT_ACTIVE_LEVEL = 0;
const int ACTUATOR_SAFETY_TIMEOUT_MS = 16000;
const double DEFAULT_SCREW_LEAD_MM = 25.0;
const double DEFAULT_TOTAL_REDUCTION_RATIO = 3.0 * 1.33;
const double DEFAULT_POSITION_PULSES_PER_MOTOR_REV = 10000.0;
const int DEFAULT_VOLUME_POSITION_SPEED_RPM = 200;
const int VOLUME_POSITION_SEGMENT = 1;
const int VOLUME_POSITION_ACCEL_DECEL_MS = 200;
const double DEFAULT_PEF_CORRECTION_FACTOR = 1.0;
const double MIN_PEF_CORRECTION_FACTOR = 0.5;
const double MAX_PEF_CORRECTION_FACTOR = 1.5;
}

AppController::AppController(QObject *parent)
    : QObject(parent),
      m_motorController(new MotorController(this)),
      m_lungCalculator(new LungFunctionCalculator(this)),
      m_simTimer(new QTimer(this)),
      m_actuatorSafetyTimer(new QTimer(this)),
      m_actuatorPrepareTimer(new QTimer(this)),
      m_actuatorLimitPollTimer(new QTimer(this)),
      m_currentTime(0.0),
      m_currentTargetFlow(0.0),
      m_totalSimTime(0.0),
      m_currentWaveIndex(0),
      m_currentSimType(0),
      m_lastCommandedSpeed(0),
      m_startupCalibrationInProgress(false),
      m_startupCalibrationCompleted(false),
      m_actuatorDirection(0),
      m_actuatorCoverExtended(false),
      m_waitingActuatorForMotorStart(false),
      m_volumeCalibrationRunning(false),
      m_actuatorPrepareStartTime(0),
      m_pefCorrectionFactor(DEFAULT_PEF_CORRECTION_FACTOR)
{
    m_pefCorrectionFactor = readPefCorrectionFactor();

    connect(m_simTimer, &QTimer::timeout, this, &AppController::onSimulationTimeout);
    m_actuatorSafetyTimer->setSingleShot(true);
    connect(m_actuatorSafetyTimer, &QTimer::timeout, this, [this]() {
        if (m_actuatorDirection == 0) {
            return;
        }

        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        m_actuatorLimitPollTimer->stop();
        if (m_waitingActuatorForMotorStart) {
            abortPendingMotorStart("推杆伸出超时: 16秒内未检测到伸出限位，已取消运行");
            return;
        }
        emit calibrationLogAdded("推杆运行超过16秒未检测到限位: 已自动停止");
    });
    m_actuatorPrepareTimer->setInterval(200);
    connect(m_actuatorPrepareTimer, &QTimer::timeout, this, &AppController::pollActuatorExtendedForMotorRun);
    m_actuatorLimitPollTimer->setInterval(200);
    connect(m_actuatorLimitPollTimer, &QTimer::timeout, this, &AppController::pollActuatorLimitStatus);

    QTimer::singleShot(1000, this, [this]() {
        const QString configPath = QCoreApplication::applicationDirPath() + "/config.ini";
        QSettings settings(configPath, QSettings::IniFormat);
        settings.beginGroup("System");
        const bool autoConnect = settings.value("motor_auto_connect", true).toBool();
        settings.endGroup();
        if (autoConnect) {
            autoConnectMotor();
        } else {
            qDebug() << "AppController: motor auto connect disabled";
        }
    });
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
    return m_currentTargetFlow;
}

bool AppController::startMotor(int type, int param)
{
    qDebug() << "QML request startMotor: type=" << type << "param=" << param;

    if (m_startupCalibrationInProgress) {
        qWarning() << "startMotor ignored: startup auto calibration in progress";
        emit calibrationLogAdded("启动自动标定中，暂不能运行曲线");
        return false;
    }

    return ensureActuatorExtendedBeforeMotorRun(QString("曲线运行 %1-%2").arg(type).arg(param), [this, type, param]() {
        startMotorAfterActuatorReady(type, param);
    });
}

void AppController::startMotorAfterActuatorReady(int type, int param)
{
    qDebug() << "startMotorAfterActuatorReady: type=" << type << "param=" << param;
    autoConnectMotor();
    
    m_currentWaveIndex = param - 1; // 1-based to 0-based
    m_currentSimType = type;
    m_currentTime = 0.0;
    m_currentTargetFlow = 0.0;
    m_lastCommandedSpeed = 0;
    
    if (type == 26) {
        if (param == 1 && ATS26HardcodedCurves::instance()->hasCurve(param)) {
            m_totalSimTime = ATS26HardcodedCurves::instance()->getTotalTime(param);
            qDebug() << "ATS26-1 hardcoded Flow-Time control enabled, totalTime:" << m_totalSimTime;
        } else {
            m_totalSimTime = 18.0; // 后续曲线暂保留原简化控制路径
        }
    } else if (type == 13) {
        C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(param);
        m_totalSimTime = C1C13CurveGenerator::getExpirationStartTime(params) + params.totalTime;
    } else {
        ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(param);
        m_totalSimTime = params.totalTime;
    }
    
    m_simStartTime = QDateTime::currentMSecsSinceEpoch();
    
    // Switch motor to speed mode and enable
    if (m_motorController) {
        m_motorController->stopMotorMonitoring();
        m_motorController->setProperty("simType", type); // Store type for onSimulationTimeout
        m_motorController->modeChange2Speed();
        m_motorController->setMotorSpeed(0);
        if (!m_motorController->startTurn()) {
            qWarning() << "Curve run startTurn failed";
        }
    }

    m_simTimer->start(50); // 50ms interval
    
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
            m_motorController->startMotorMonitoring();
        }
        m_currentTargetFlow = 0.0;
        m_lastCommandedSpeed = 0;
        emit currentTimeChanged(m_currentTime);
        emit flowChanged(m_currentTargetFlow);
        emit simulationFinished();
        qDebug() << "Simulation completed.";
        return;
    }

    if (shouldUseATS26HardcodedControl()) {
        executeATS26Curve1FlowTimeControl();
        emit currentTimeChanged(m_currentTime);
        emit flowChanged(m_currentTargetFlow);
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
        uint16_t oneSpeedValue = m_motorController->getOneSpeedValue();
        if (oneSpeedValue == 0) {
            oneSpeedValue = 195;
        }

        const double correctedTargetFlow = applyPefCorrection(targetFlow);
        int motorSpeed = static_cast<int>(std::abs(correctedTargetFlow) * oneSpeedValue);
        if (correctedTargetFlow < 0.0) {
            motorSpeed = -motorSpeed;
        }
        motorSpeed = qBound(-32767, motorSpeed, 32767);

        m_motorController->setMotorSpeed(static_cast<int16_t>(motorSpeed));
        m_lastCommandedSpeed = motorSpeed;
    }

    m_currentTargetFlow = applyPefCorrection(targetFlow);
    
    emit currentTimeChanged(m_currentTime);
    emit flowChanged(m_currentTargetFlow);
}

void AppController::stopMotor()
{
    qDebug() << "QML Request stopMotor";
    m_volumeCalibrationRunning = false;
    if (m_waitingActuatorForMotorStart) {
        abortPendingMotorStart("运行前推杆准备已手动停止");
        return;
    }

    m_simTimer->stop();
    if (m_motorController) {
        m_motorController->setMotorSpeed(0);
        m_motorController->disableMotor();
        m_motorController->startMotorMonitoring();
    }
    m_currentTargetFlow = 0.0;
    m_lastCommandedSpeed = 0;
    emit flowChanged(m_currentTargetFlow);
    emit simulationFinished();
}

bool AppController::runCalibrationVolume(double volumeLiters, double diameterMm, int speedRpm)
{
    qDebug() << "QML request runCalibrationVolume: volume=" << volumeLiters << "L, diameter=" << diameterMm << "mm, speed=" << speedRpm << "rpm";

    if (m_startupCalibrationInProgress) {
        qWarning() << "runCalibrationVolume ignored: startup auto calibration in progress";
        return false;
    }

    return ensureActuatorExtendedBeforeMotorRun(QString("容积校准 %1L").arg(volumeLiters, 0, 'f', 3), [this, volumeLiters, diameterMm, speedRpm]() {
        runCalibrationVolumeAfterActuatorReady(volumeLiters, diameterMm, speedRpm);
    });
}

void AppController::runCalibrationVolumeAfterActuatorReady(double volumeLiters, double diameterMm, int speedRpm)
{
    qDebug() << "runCalibrationVolumeAfterActuatorReady: volume=" << volumeLiters << "L, diameter=" << diameterMm << "mm, speed=" << speedRpm << "rpm";
    autoConnectMotor();

    if (!m_motorController) {
        qWarning() << "Motor controller not available";
        return;
    }

    const QString configPath = "/config.ini";
    auto readCalibrationDouble = [&configPath](const QString &key, double fallback) {
        bool ok = false;
        const QString text = getConfigItem(configPath, "Calibration", key);
        const double value = text.toDouble(&ok);
        return (ok && value > 0.0) ? value : fallback;
    };

    const double screwLeadMm = readCalibrationDouble("screw_lead_mm", DEFAULT_SCREW_LEAD_MM);
    const double reductionRatio = readCalibrationDouble("total_reduction_ratio", DEFAULT_TOTAL_REDUCTION_RATIO);
    const double pulsesPerMotorRev = readCalibrationDouble("position_pulses_per_motor_rev", DEFAULT_POSITION_PULSES_PER_MOTOR_REV);
    if (diameterMm <= 0.0 || volumeLiters <= 0.0 || screwLeadMm <= 0.0 || reductionRatio <= 0.0 || pulsesPerMotorRev <= 0.0) {
        qWarning() << "Calibration volume aborted: invalid geometry or drive parameters";
        emit calibrationLogAdded("容积校准失败: 缸径、容积、导程、减速比或位置脉冲参数无效");
        return;
    }

    // Volume -> piston travel -> screw revolutions -> motor revolutions -> position command pulses.
    const double distanceMm = (volumeLiters * 1000000.0) / (M_PI * pow(diameterMm / 2.0, 2));
    const double screwRevolutions = distanceMm / screwLeadMm;
    const double motorRevolutions = screwRevolutions * reductionRatio;
    const int32_t positionPulses = static_cast<int32_t>(std::lround(motorRevolutions * pulsesPerMotorRev));
    const int boundedSpeedRpm = qBound(1, speedRpm > 0 ? speedRpm : DEFAULT_VOLUME_POSITION_SPEED_RPM, 6000);

    QString encoderUnitsText = getConfigItem(configPath, "Calibration", "encoder_units_per_mm");
    if (encoderUnitsText.isEmpty()) {
        encoderUnitsText = getConfigItem(configPath, "System", "encoder_units_per_mm");
    }
    bool encoderUnitsOk = false;
    double encoderUnitsPerMm = encoderUnitsText.toDouble(&encoderUnitsOk);
    if (!encoderUnitsOk || encoderUnitsPerMm <= 0.0) {
        encoderUnitsPerMm = pulsesPerMotorRev * reductionRatio / screwLeadMm;
        encoderUnitsOk = encoderUnitsPerMm > 0.0;
        qWarning() << "encoder_units_per_mm unavailable; use calculated motor command units per mm:" << encoderUnitsPerMm;
    }
    const int32_t currentPosition = m_motorController->getCurrentAbsolutePosition();
    if (currentPosition == -1) {
        qWarning() << "Calibration volume aborted: cannot read current absolute position";
        emit calibrationLogAdded("容积校准失败: 无法读取当前位置");
        return;
    }

    const int64_t expectedAbsTarget64 = static_cast<int64_t>(currentPosition) + static_cast<int64_t>(std::lround(distanceMm * encoderUnitsPerMm));
    const int32_t targetPosition = static_cast<int32_t>(expectedAbsTarget64);

    qDebug() << "Calibration volume speed closed-loop:"
             << "DistanceMm:" << distanceMm
             << "ScrewRev:" << screwRevolutions
             << "MotorRev:" << motorRevolutions
             << "Pulses:" << positionPulses
             << "Current:" << currentPosition
             << "Target:" << targetPosition
             << "UnitsPerMm:" << encoderUnitsPerMm
             << "SpeedRpm:" << boundedSpeedRpm;

    emit calibrationLogAdded(QString("容积校准: %1L, 内径%2mm, 行程%3mm, 丝杆%4圈, 电机%5圈, 目标位置%6, 速度%7rpm")
                             .arg(volumeLiters, 0, 'f', 3)
                             .arg(diameterMm, 0, 'f', 2)
                             .arg(distanceMm, 0, 'f', 2)
                             .arg(screwRevolutions, 0, 'f', 4)
                             .arg(motorRevolutions, 0, 'f', 4)
                             .arg(targetPosition)
                             .arg(boundedSpeedRpm));

    const int direction = (targetPosition >= currentPosition) ? 1 : -1;
    const int coarseSpeed = qBound(20, boundedSpeedRpm, 6000);
    const int fineSpeed = qBound(10, coarseSpeed / 4, 120);
    const int toleranceUnits = qMax(20, static_cast<int>(std::lround(0.05 * encoderUnitsPerMm)));
    const int slowWindowUnits = qMax(toleranceUnits * 8, static_cast<int>(std::lround(1.0 * encoderUnitsPerMm)));
    const int timeoutMs = qMax(8000, static_cast<int>(std::ceil((std::abs(motorRevolutions) / qMax(1, coarseSpeed)) * 60.0 * 1000.0 + 5000.0)));

    if (!m_motorController->setSpeedMode()) {
        emit calibrationLogAdded("容积校准失败: 驱动器切换速度模式失败");
        return;
    }

    if (!m_motorController->setMotorSpeed(static_cast<int16_t>(direction * coarseSpeed))) {
        emit calibrationLogAdded("容积校准失败: 速度指令发送失败");
        return;
    }

    if (!m_motorController->startTurn()) {
        emit calibrationLogAdded("容积校准失败: 驱动器使能/启动失败");
        return;
    }

    m_volumeCalibrationRunning = true;
    QElapsedTimer timer;
    timer.start();
    int lastSpeed = direction * coarseSpeed;
    bool reached = false;
    bool failed = false;

    while (m_volumeCalibrationRunning && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents();

        const int32_t pos = m_motorController->getCurrentAbsolutePosition();
        if (pos == -1) {
            failed = true;
            emit calibrationLogAdded("容积校准失败: 运行中无法读取当前位置");
            break;
        }

        const int remaining = std::abs(targetPosition - pos);
        if (remaining <= toleranceUnits) {
            reached = true;
            break;
        }

        if (m_motorController->isAnyLimitActive()) {
            failed = true;
            emit calibrationLogAdded("容积校准失败: 检测到硬件限位触发");
            break;
        }

        const int desiredSpeed = direction * ((remaining <= slowWindowUnits) ? fineSpeed : coarseSpeed);
        if (desiredSpeed != lastSpeed) {
            m_motorController->setMotorSpeed(static_cast<int16_t>(desiredSpeed));
            lastSpeed = desiredSpeed;
        }

        QThread::msleep(20);
    }

    m_motorController->setMotorSpeed(0);
    QThread::msleep(50);
    m_motorController->disableMotor();
    m_motorController->startMotorMonitoring();
    m_volumeCalibrationRunning = false;

    if (reached) {
        emit calibrationLogAdded(QString("容积校准完成: 目标%1, 误差<=%2编码器单位")
                                 .arg(targetPosition)
                                 .arg(toleranceUnits));
    } else if (!failed) {
        emit calibrationLogAdded(QString("容积校准失败: %1ms超时未到位").arg(timeoutMs));
    }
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

void AppController::autoConnectMotor()
{
    if (!m_motorController || m_motorController->isConnected()) {
        return;
    }

#ifdef Q_OS_WIN
    qDebug() << "AppController: skip auto motor connect on Windows";
    return;
#else
    const QString configPath = QCoreApplication::applicationDirPath() + "/config.ini";
    const QString configuredPort = getConfigItem(configPath, "System", "motor_port");
    const QString portName = configuredPort.isEmpty() ? QString("ttyS2") : configuredPort;
    if (m_motorController->connectPort(portName)) {
        qDebug() << "AppController: motor connected:" << portName;
        emit connectionChanged(true);
        emit calibrationLogAdded(QString("电机串口已连接: %1").arg(portName));
    } else {
        qWarning() << "AppController: motor auto connect failed:" << portName;
        emit calibrationLogAdded(QString("电机串口连接失败: %1").arg(portName));
    }
#endif
}

void AppController::startStartupAutoCalibration()
{
    m_startupCalibrationCompleted = false;
    scheduleStartupAutoCalibration();
}

void AppController::scheduleStartupAutoCalibration()
{
    const QString configPath = QCoreApplication::applicationDirPath() + "/config.ini";
    if (QFile::exists(configPath)) {
        QSettings settings(configPath, QSettings::IniFormat);
        settings.beginGroup("Calibration");
        const bool enabled = settings.value("startup_auto_calibration", false).toBool();
        settings.endGroup();
        if (!enabled) {
            qDebug() << "AppController: startup auto calibration disabled by config";
            m_startupCalibrationCompleted = true;
            return;
        }
    }

    if (m_startupCalibrationInProgress || m_startupCalibrationCompleted) {
        return;
    }

    if (!m_motorController || !m_motorController->isConnected()) {
        qDebug() << "AppController: startup auto calibration skipped, motor not connected";
        return;
    }

    m_startupCalibrationInProgress = true;
    emit calibrationLogAdded("启动自动标定: 将依次学习正向和反向硬件限位");
    QTimer::singleShot(500, this, [this]() { runStartupAutoCalibration(); });
}

void AppController::runStartupAutoCalibration()
{
    if (!m_startupCalibrationInProgress || !m_motorController || !m_motorController->isConnected()) {
        finishStartupAutoCalibration(false, "自动标定前置条件不满足");
        return;
    }

    int32_t positiveLimit = 0;
    int32_t negativeLimit = 0;
    QString errorMessage;

    emit calibrationLogAdded("自动标定步骤 1/2: 寻找正向硬件限位");
    if (!captureStartupLimitPosition(true, positiveLimit, errorMessage)) {
        finishStartupAutoCalibration(false, "正向限位学习失败: " + errorMessage);
        return;
    }

    emit calibrationLogAdded(QString("正向限位学习完成: %1").arg(positiveLimit));
    QThread::msleep(200);

    emit calibrationLogAdded("自动标定步骤 2/2: 寻找反向硬件限位");
    if (!captureStartupLimitPosition(false, negativeLimit, errorMessage)) {
        finishStartupAutoCalibration(false, "反向限位学习失败: " + errorMessage);
        return;
    }

    emit calibrationLogAdded(QString("反向限位学习完成: %1").arg(negativeLimit));

    const qint64 resetTarget = (static_cast<qint64>(positiveLimit) + static_cast<qint64>(negativeLimit)) / 2;
    setConfigItem("/config.ini", "Calibration", "pos_limit", QString::number(positiveLimit));
    setConfigItem("/config.ini", "Calibration", "neg_limit", QString::number(negativeLimit));
    setConfigItem("/config.ini", "Calibration", "reset_pos", QString::number(resetTarget));

    emit calibrationLogAdded(QString("自动标定结果已保存: pos=%1, neg=%2, reset=%3")
                                 .arg(positiveLimit)
                                 .arg(negativeLimit)
                                 .arg(resetTarget));

    m_startupCalibrationInProgress = false;
    m_startupCalibrationCompleted = true;

    QTimer::singleShot(200, this, [this]() {
        if (!m_motorController || !m_motorController->isConnected()) {
            return;
        }
        const int32_t resetTargetPos = getConfiguredResetPosition();
        emit calibrationLogAdded(QString("自动标定完成，移动到复位位置: %1").arg(resetTargetPos));
        m_motorController->disableMotor();
        QThread::msleep(100);
        m_motorController->faultReset();
        QThread::msleep(80);
        if (!m_motorController->moveToPosition(resetTargetPos)) {
            emit calibrationLogAdded("自动复位失败，请手动复位");
        } else {
            emit calibrationLogAdded("自动复位完成");
        }
    });
}

bool AppController::captureStartupLimitPosition(bool targetPositiveLimit, int32_t &limitPosition, QString &errorMessage)
{
    const QList<int16_t> preferredSpeeds = targetPositiveLimit ? QList<int16_t>{300, -300} : QList<int16_t>{-300, 300};

    for (int16_t speed : preferredSpeeds) {
        if (driveToStartupLimit(targetPositiveLimit, speed, limitPosition, errorMessage)) {
            return true;
        }

        emit calibrationLogAdded(QString("速度 %1 未命中%2，尝试反向")
                                     .arg(speed)
                                     .arg(targetPositiveLimit ? "正向限位" : "反向限位"));
        QThread::msleep(150);
    }

    return false;
}

bool AppController::driveToStartupLimit(bool targetPositiveLimit, int16_t speed, int32_t &limitPosition, QString &errorMessage)
{
    auto stopMotion = [this]() {
        m_motorController->setMotorSpeed(0);
        QThread::msleep(80);
        m_motorController->disableMotor();
        QThread::msleep(80);
    };

    stopMotion();
    m_motorController->faultReset();
    QThread::msleep(80);

    if (!m_motorController->setSpeedMode()) {
        errorMessage = "设置速度模式失败";
        return false;
    }

    if (!m_motorController->setMotorSpeed(speed)) {
        errorMessage = "设置电机速度失败";
        return false;
    }

    if (!m_motorController->startTurn()) {
        errorMessage = "启动电机失败";
        return false;
    }

    emit calibrationLogAdded(QString("正在以速度 %1 搜索%2")
                                 .arg(speed)
                                 .arg(targetPositiveLimit ? "正向限位" : "反向限位"));

    QElapsedTimer timer;
    timer.start();

    const int32_t startPosition = m_motorController->getCurrentAbsolutePosition();
    int32_t lastPosition = startPosition;
    int stagnantCount = 0;
    int oppositeLimitHits = 0;
    const int maxWaitMs = 25000;

    while (timer.elapsed() < maxWaitMs) {
        QThread::msleep(100);
        QCoreApplication::processEvents();

        const bool posLimit = m_motorController->isPositiveLimitActive();
        const bool negLimit = m_motorController->isNegativeLimitActive();
        const bool hitTargetLimit = targetPositiveLimit ? posLimit : negLimit;
        const bool hitOppositeLimit = targetPositiveLimit ? negLimit : posLimit;

        int32_t currentPosition = m_motorController->getCurrentAbsolutePosition();
        if (currentPosition == -1) {
            continue;
        }

        if (hitTargetLimit) {
            stopMotion();
            limitPosition = currentPosition;
            return true;
        }

        if (std::abs(currentPosition - lastPosition) <= 20) {
            stagnantCount++;
        } else {
            stagnantCount = 0;
        }

        if (hitOppositeLimit && std::abs(currentPosition - startPosition) <= 300) {
            oppositeLimitHits++;
        } else {
            oppositeLimitHits = 0;
        }

        if (stagnantCount >= 12) {
            stopMotion();
            errorMessage = "电机无位移";
            return false;
        }

        if (oppositeLimitHits >= 8) {
            stopMotion();
            errorMessage = "方向错误，仍停留在对侧限位";
            return false;
        }

        lastPosition = currentPosition;
    }

    stopMotion();
    errorMessage = "搜索限位超时";
    return false;
}

void AppController::finishStartupAutoCalibration(bool success, const QString &message)
{
    m_startupCalibrationCompleted = true;
    m_startupCalibrationInProgress = false;
    if (m_motorController && m_motorController->isConnected()) {
        m_motorController->setMotorSpeed(0);
        m_motorController->disableMotor();
    }
    qDebug() << "AppController startup auto calibration" << (success ? "success:" : "failed:") << message;
    emit calibrationLogAdded((success ? "成功: " : "失败: ") + message);
}

int32_t AppController::getConfiguredResetPosition() const
{
    bool ok = false;
    const qint64 resetPos = getConfigItem("/config.ini", "Calibration", "reset_pos").toLongLong(&ok);
    return ok ? static_cast<int32_t>(resetPos) : MIDDLE_POSITION;
}

bool AppController::shouldUseATS26HardcodedControl() const
{
    return m_currentSimType == 26 && (m_currentWaveIndex + 1) == 1;
}

void AppController::executeATS26Curve1FlowTimeControl()
{
    const int curveIndex = 1;
    const double targetFlow = ATS26HardcodedCurves::instance()->getFlow(curveIndex, m_currentTime);
    const double correctedTargetFlow = applyPefCorrection(targetFlow);
    uint16_t oneSpeedValue = m_motorController ? m_motorController->getOneSpeedValue() : 0;
    if (oneSpeedValue == 0) {
        oneSpeedValue = 543;
    }

    int motorSpeed = static_cast<int>(std::abs(correctedTargetFlow) * oneSpeedValue);
    if (correctedTargetFlow < 0.0) {
        motorSpeed = -motorSpeed;
    }
    motorSpeed = qBound(-32767, motorSpeed, 32767);

    if (m_motorController) {
        m_motorController->setMotorSpeed(static_cast<int16_t>(motorSpeed));
    }

    m_currentTargetFlow = correctedTargetFlow;
    m_lastCommandedSpeed = motorSpeed;
}

double AppController::readPefCorrectionFactor() const
{
    bool ok = false;
    const double value = getConfigItem("/config.ini", "Calibration", "pef_correction_factor").toDouble(&ok);
    if (!ok || value <= 0.0) {
        return DEFAULT_PEF_CORRECTION_FACTOR;
    }
    return qBound(MIN_PEF_CORRECTION_FACTOR, value, MAX_PEF_CORRECTION_FACTOR);
}

double AppController::applyPefCorrection(double targetFlow) const
{
    if (targetFlow <= 0.0) {
        return targetFlow;
    }
    return targetFlow * m_pefCorrectionFactor;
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
        const int curveIndex = waveIndex + 1;
        if (curveIndex == 1 && ATS26HardcodedCurves::instance()->hasCurve(curveIndex)) {
            const double totalTime = ATS26HardcodedCurves::instance()->getTotalTime(curveIndex);
            for (double t = 0.0; t <= totalTime + 0.025; t += 0.05) {
                data.push_back({t, ATS26HardcodedCurves::instance()->getFlow(curveIndex, t)});
            }
        } else {
            data = gen.generateFlowTimeData(curveIndex, 0.0, 18.0, 0.05);
        }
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

    // mode: 0: Flow-Time, 1: Flow-Volume, 2: Volume-Time, 3: Volume
    if (mode == 0) {
        data = C1C13CurveGenerator::generateFlowTimeData(params, 0.05);
    } else if (mode == 1) {
        data = C1C13CurveGenerator::generateFlowVolumeData(params, 0.05);
    } else if (mode == 2) {
        data = C1C13CurveGenerator::generateVolumeTimeData(params, 0.05);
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

Q_INVOKABLE double AppController::getPefCorrectionFactor() const
{
    return m_pefCorrectionFactor;
}

Q_INVOKABLE void AppController::savePefCorrectionFactor(double factor)
{
    m_pefCorrectionFactor = qBound(MIN_PEF_CORRECTION_FACTOR, factor, MAX_PEF_CORRECTION_FACTOR);
    setConfigItem("/config.ini", "Calibration", "pef_correction_factor",
                  QString::number(m_pefCorrectionFactor, 'f', 3));
    emit calibrationLogAdded(QString("PEF修正系数已保存: %1").arg(m_pefCorrectionFactor, 0, 'f', 3));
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

Q_INVOKABLE void AppController::motorEnable()
{
    autoConnectMotor();
    if (m_motorController && m_motorController->isConnected()) {
        const bool modeOk = m_motorController->modeChange2Speed();
        const bool speedOk = modeOk && m_motorController->setMotorSpeed(0);
        const bool enableOk = speedOk && m_motorController->enableMotor();
        emit calibrationLogAdded(enableOk ? "电机已使能" : "电机使能失败");
    } else {
        emit calibrationLogAdded("电机使能失败: 串口未连接");
    }
}

Q_INVOKABLE void AppController::motorDisable()
{
    autoConnectMotor();
    if (m_motorController && m_motorController->isConnected()) {
        m_motorController->setMotorSpeed(0);
        const bool disableOk = m_motorController->disableMotor();
        emit calibrationLogAdded(disableOk ? "电机已失能" : "电机失能失败");
    } else {
        emit calibrationLogAdded("电机失能失败: 串口未连接");
    }
}

Q_INVOKABLE void AppController::motorForward(int speed)
{
    qDebug() << "QML Request motorForward, speed:" << speed;
    autoConnectMotor();
    if (m_motorController && m_motorController->isConnected()) {
        const bool modeOk = m_motorController->modeChange2Speed();
        const bool speedOk = modeOk && m_motorController->setMotorSpeed(qAbs(speed));
        const bool startOk = speedOk && m_motorController->startTurn();
        qDebug() << "motorForward command result mode/speed/start:" << modeOk << speedOk << startOk;
    } else {
        qDebug() << "motorForward: 串口未连接";
    }
}

Q_INVOKABLE void AppController::motorBackward(int speed)
{
    qDebug() << "QML Request motorBackward, speed:" << speed;
    autoConnectMotor();
    if (m_motorController && m_motorController->isConnected()) {
        const bool modeOk = m_motorController->modeChange2Speed();
        const bool speedOk = modeOk && m_motorController->setMotorSpeed(-qAbs(speed));
        const bool startOk = speedOk && m_motorController->startTurn();
        qDebug() << "motorBackward command result mode/speed/start:" << modeOk << speedOk << startOk;
    } else {
        qDebug() << "motorBackward: 串口未连接";
    }
}

Q_INVOKABLE void AppController::motorReset()
{
    qDebug() << "QML Request motorReset";
    autoConnectMotor();
    if (m_motorController && m_motorController->isConnected()) {
        m_motorController->setMotorSpeed(0);
        m_motorController->disableMotor();
        m_motorController->modeChange2Position();
        m_motorController->moveToPosition(0);
    } else {
        qDebug() << "motorReset: 串口未连接";
    }
}

bool AppController::ensureActuatorExtendedBeforeMotorRun(const QString &runName, const std::function<void()> &action)
{
#ifdef Q_OS_WIN
    qDebug() << "Windows runtime: skip actuator extended limit precheck for" << runName;
    action();
    return true;
#else
    if (m_actuatorCoverExtended) {
        emit calibrationLogAdded(QString("%1: 保护罩已记录为伸出状态，开始运行电机").arg(runName));
        action();
        return true;
    }

    int extendedRaw = -1;
    if (readGpioValue(GPIO_PH11_EXTENDED_LIMIT, extendedRaw) && extendedRaw == GPIO_LIMIT_ACTIVE_LEVEL) {
        m_actuatorCoverExtended = true;
        emit calibrationLogAdded(QString("%1: 推杆已在伸出限位，开始运行电机").arg(runName));
        action();
        return true;
    }

    const QString message = extendedRaw != -1
                                ? QString("%1: 检测到推杆未伸出，请先点击“伸出推杆”，到位后再运行").arg(runName)
                                : QString("%1: 无法确认推杆伸出限位，请先点击“伸出推杆”，到位后再运行").arg(runName);
    qWarning() << message;
    emit calibrationLogAdded(message);
    emit actuatorRunBlocked("请先点击“伸出推杆”，确认推杆伸出到位后再点击运行。");
    return false;
#endif
}

void AppController::pollActuatorExtendedForMotorRun()
{
    if (!m_waitingActuatorForMotorStart) {
        m_actuatorPrepareTimer->stop();
        return;
    }

    int extendedRaw = -1;
    if (readGpioValue(GPIO_PH11_EXTENDED_LIMIT, extendedRaw) && extendedRaw == GPIO_LIMIT_ACTIVE_LEVEL) {
        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        m_actuatorCoverExtended = true;
        m_actuatorSafetyTimer->stop();
        m_actuatorPrepareTimer->stop();
        m_waitingActuatorForMotorStart = false;
        emit calibrationLogAdded("推杆伸出限位已到位: 开始运行电机");

        const std::function<void()> action = m_pendingMotorStartAction;
        m_pendingMotorStartAction = nullptr;
        if (action) {
            action();
        }
        return;
    }

    const qint64 elapsedMs = QDateTime::currentMSecsSinceEpoch() - m_actuatorPrepareStartTime;
    if (elapsedMs >= ACTUATOR_SAFETY_TIMEOUT_MS) {
        abortPendingMotorStart("推杆伸出超时: 16秒内未检测到伸出限位，已取消运行");
    }
}

void AppController::abortPendingMotorStart(const QString &message)
{
    setActuatorPins(0, 0);
    m_actuatorDirection = 0;
    m_actuatorCoverExtended = false;
    m_waitingActuatorForMotorStart = false;
    m_pendingMotorStartAction = nullptr;
    m_actuatorSafetyTimer->stop();
    m_actuatorPrepareTimer->stop();
    m_actuatorLimitPollTimer->stop();
    qWarning() << message;
    emit calibrationLogAdded(message);
    emit simulationFinished();
}

void AppController::pollActuatorLimitStatus()
{
    if (m_actuatorDirection == 0) {
        m_actuatorLimitPollTimer->stop();
        return;
    }

    int extendedRaw = -1;
    int retractedRaw = -1;
    const bool extendedActive = readGpioValue(GPIO_PH11_EXTENDED_LIMIT, extendedRaw) && extendedRaw == GPIO_LIMIT_ACTIVE_LEVEL;
    const bool retractedActive = readGpioValue(GPIO_PH19_RETRACTED_LIMIT, retractedRaw) && retractedRaw == GPIO_LIMIT_ACTIVE_LEVEL;

    if (m_actuatorDirection == 1 && extendedActive) {
        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        m_actuatorCoverExtended = true;
        m_actuatorSafetyTimer->stop();
        m_actuatorLimitPollTimer->stop();
        emit calibrationLogAdded("检测到保护罩伸出到位: 推杆已自动停止");
    } else if (m_actuatorDirection == -1 && retractedActive) {
        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        m_actuatorCoverExtended = false;
        m_actuatorSafetyTimer->stop();
        m_actuatorLimitPollTimer->stop();
        emit calibrationLogAdded("检测到保护罩收回到位: 推杆已自动停止");
    }
}

Q_INVOKABLE void AppController::actuatorExtend()
{
    qDebug() << "QML Request actuatorExtend";
    int extendedRaw = -1;
    if (readGpioValue(GPIO_PH11_EXTENDED_LIMIT, extendedRaw) && extendedRaw == GPIO_LIMIT_ACTIVE_LEVEL) {
        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        m_actuatorCoverExtended = true;
        m_actuatorSafetyTimer->stop();
        emit calibrationLogAdded("推杆伸出已到位: 禁止继续伸出");
        return;
    }

    if (setActuatorPins(1, 0)) {
        m_actuatorDirection = 1;
        m_actuatorSafetyTimer->start(ACTUATOR_SAFETY_TIMEOUT_MS);
        m_actuatorLimitPollTimer->start();
        emit calibrationLogAdded("推杆伸出: PL11=1, PL10=0");
    } else {
        m_actuatorDirection = 0;
        m_actuatorSafetyTimer->stop();
        emit calibrationLogAdded("推杆伸出失败: GPIO不可用");
    }
}

Q_INVOKABLE void AppController::actuatorRetract()
{
    qDebug() << "QML Request actuatorRetract";
    int retractedRaw = -1;
    if (readGpioValue(GPIO_PH19_RETRACTED_LIMIT, retractedRaw) && retractedRaw == GPIO_LIMIT_ACTIVE_LEVEL) {
        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        m_actuatorCoverExtended = false;
        m_actuatorSafetyTimer->stop();
        emit calibrationLogAdded("推杆收缩已到位: 禁止继续收缩");
        return;
    }

    if (setActuatorPins(0, 1)) {
        m_actuatorDirection = -1;
        m_actuatorSafetyTimer->start(ACTUATOR_SAFETY_TIMEOUT_MS);
        m_actuatorLimitPollTimer->start();
        emit calibrationLogAdded("推杆收缩: PL11=0, PL10=1");
    } else {
        m_actuatorDirection = 0;
        m_actuatorSafetyTimer->stop();
        emit calibrationLogAdded("推杆收缩失败: GPIO不可用");
    }
}

Q_INVOKABLE void AppController::actuatorStop()
{
    qDebug() << "QML Request actuatorStop";
    if (setActuatorPins(0, 0)) {
        m_actuatorDirection = 0;
        m_actuatorSafetyTimer->stop();
        m_actuatorLimitPollTimer->stop();
        if (m_waitingActuatorForMotorStart) {
            abortPendingMotorStart("推杆准备过程已手动停止，已取消运行");
            return;
        }
        emit calibrationLogAdded("推杆停止: PL11=0, PL10=0");
    } else {
        emit calibrationLogAdded("推杆停止失败: GPIO不可用");
    }
}

bool AppController::actuatorToggleCover()
{
    qDebug() << "QML Request actuatorToggleCover, current extended:" << m_actuatorCoverExtended;
    if (m_actuatorCoverExtended) {
        actuatorRetract();
        return false;
    }

    actuatorExtend();
    return true;
}

bool AppController::isActuatorCoverExtended() const
{
    return m_actuatorCoverExtended;
}

QVariantMap AppController::getActuatorLimitStatus()
{
    int extendedRaw = -1;
    int retractedRaw = -1;
    const bool extendedOk = readGpioValue(GPIO_PH11_EXTENDED_LIMIT, extendedRaw);
    const bool retractedOk = readGpioValue(GPIO_PH19_RETRACTED_LIMIT, retractedRaw);

    QVariantMap status;
    status["ok"] = extendedOk && retractedOk;
    status["extendedRaw"] = extendedRaw;
    status["retractedRaw"] = retractedRaw;
    status["extendedActive"] = extendedOk && extendedRaw == GPIO_LIMIT_ACTIVE_LEVEL;
    status["retractedActive"] = retractedOk && retractedRaw == GPIO_LIMIT_ACTIVE_LEVEL;
    status["extendedGpio"] = GPIO_PH11_EXTENDED_LIMIT;
    status["retractedGpio"] = GPIO_PH19_RETRACTED_LIMIT;
    status["activeLevel"] = GPIO_LIMIT_ACTIVE_LEVEL;

    if (status["extendedActive"].toBool()) {
        m_actuatorCoverExtended = true;
    } else if (status["retractedActive"].toBool()) {
        m_actuatorCoverExtended = false;
    }
    status["coverExtended"] = m_actuatorCoverExtended;

    if (m_actuatorDirection == 1 && status["extendedActive"].toBool()) {
        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        m_actuatorCoverExtended = true;
        m_actuatorSafetyTimer->stop();
        m_actuatorLimitPollTimer->stop();
        emit calibrationLogAdded("检测到伸出限位: 推杆已自动停止");
    } else if (m_actuatorDirection == -1 && status["retractedActive"].toBool()) {
        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        m_actuatorCoverExtended = false;
        m_actuatorSafetyTimer->stop();
        m_actuatorLimitPollTimer->stop();
        emit calibrationLogAdded("检测到收缩限位: 推杆已自动停止");
    }

    return status;
}

bool AppController::setActuatorPins(int pl11Value, int pl10Value)
{
    const bool pl11Ok = writeGpioValue(GPIO_PL11, pl11Value);
    const bool pl10Ok = writeGpioValue(GPIO_PL10, pl10Value);
    qDebug() << "setActuatorPins PL11(GPIO" << GPIO_PL11 << ")=" << pl11Value
             << "PL10(GPIO" << GPIO_PL10 << ")=" << pl10Value
             << "ok:" << pl11Ok << pl10Ok;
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

bool AppController::readGpioValue(int gpioNumber, int &value)
{
    value = -1;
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
        directionStream << "in";
        directionFile.close();
    }

    QFile valueFile(valuePath);
    if (!valueFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "GPIO value read failed:" << gpioNumber << valueFile.errorString();
        return false;
    }

    QTextStream valueStream(&valueFile);
    valueStream >> value;
    return value == 0 || value == 1;
}

#endif // APPCONTROLLER_CPP
