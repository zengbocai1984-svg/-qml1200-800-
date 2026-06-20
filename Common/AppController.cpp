#ifndef APPCONTROLLER_CPP
#define APPCONTROLLER_CPP
#include "AppController.h"
#include "ATS24CurveGenerator.h"
#include "ATS26CurveGenerator.h"
#include "ATS26CurveSource.h"
#include "ATS26HardcodedCurves.h"
#include "C1C13CurveGenerator.h"
#include "MVVCurveGenerator.h"
#include "MVVDriftCompensation.h"
#include "CurveSpeedCalibration.h"
#include "CurveMotorCommand.h"
#include "CurveResetPlanner.h"
#include "ResetTargetSelection.h"
#include "VolumeTravelCompensation.h"
#include "VolumeStartPosition.h"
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
#include <QDir>
#include <QTextStream>
#include <QSettings>
#include <QElapsedTimer>
#include <QThread>
#include <QtGlobal>
#include <algorithm>
#include <cmath>
#include <limits>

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
const int DEFAULT_DRIVE_SPEED_ACCEL_MS = 200;
const int DEFAULT_DRIVE_SPEED_DECEL_MS = 200;
const int MIN_DRIVE_SPEED_DYNAMICS_MS = 0;
const int MAX_DRIVE_SPEED_DYNAMICS_MS = 65535;
const int DEFAULT_VOLUME_POSITION_READ_INTERVAL_MS = 10;
const int MIN_VOLUME_POSITION_READ_INTERVAL_MS = 10;
const int MAX_VOLUME_POSITION_READ_INTERVAL_MS = 100;
const int VOLUME_POSITION_SEGMENT = 1;
const int VOLUME_POSITION_ACCEL_DECEL_MS = 200;
const int DEFAULT_CURVE_CONTROL_PERIOD_MS = 10;
const int MIN_CURVE_CONTROL_PERIOD_MS = 5;
const int MAX_CURVE_CONTROL_PERIOD_MS = 50;
const int DEFAULT_CURVE_SPEED_COMMAND_INTERVAL_MS = 10;
const int MIN_CURVE_SPEED_COMMAND_INTERVAL_MS = 10;
const int MAX_CURVE_SPEED_COMMAND_INTERVAL_MS = 50;
const int DEFAULT_CURVE_UI_UPDATE_INTERVAL_MS = 50;
const int MIN_CURVE_UI_UPDATE_INTERVAL_MS = 20;
const int MAX_CURVE_UI_UPDATE_INTERVAL_MS = 200;
const int DEFAULT_MEASURED_FLOW_SAMPLE_INTERVAL_MS = 150;
const int MIN_MEASURED_FLOW_SAMPLE_INTERVAL_MS = 100;
const int MAX_MEASURED_FLOW_SAMPLE_INTERVAL_MS = 2000;
const int MEASURED_FLOW_READ_TIMEOUT_MS = 20;
const int DEFAULT_CURVE_PEAK_SPEED_DIAG_INTERVAL_MS = 120;
const int MIN_CURVE_PEAK_SPEED_DIAG_INTERVAL_MS = 80;
const int MAX_CURVE_PEAK_SPEED_DIAG_INTERVAL_MS = 1000;
const int DEFAULT_CURVE_PEAK_SPEED_DIAG_TIMEOUT_MS = 12;
const int MIN_CURVE_PEAK_SPEED_DIAG_TIMEOUT_MS = 5;
const int MAX_CURVE_PEAK_SPEED_DIAG_TIMEOUT_MS = 20;
const int DEFAULT_CURVE_PEF_HOLD_MS = 80;
const int MIN_CURVE_PEF_HOLD_MS = 0;
const int MAX_CURVE_PEF_HOLD_MS = 1000;
const int DEFAULT_CURVE_PEF_RAMP_MS = 40;
const int MIN_CURVE_PEF_RAMP_MS = 0;
const int MAX_CURVE_PEF_RAMP_MS = 1000;
const double DEFAULT_CURVE_PEF_HOLD_THRESHOLD_RATIO = 0.90;
const double MIN_CURVE_PEF_HOLD_THRESHOLD_RATIO = 0.50;
const double MAX_CURVE_PEF_HOLD_THRESHOLD_RATIO = 1.00;
const int DEFAULT_CURVE_PEF_MIN_PEAK_WRITES = 0;
const int DEFAULT_ATS26_PEF_MIN_PEAK_WRITES = 10;
const int MIN_CURVE_PEF_MIN_PEAK_WRITES = 0;
const int MAX_CURVE_PEF_MIN_PEAK_WRITES = 30;
const double ATS26_FIXED_PEF_WINDOW_SECONDS = 0.20;
const double ATS26_FIXED_PEF_MISSED_WINDOW_GRACE_SECONDS = 0.50;
const double DEFAULT_MEASURED_FLOW_SPEED_TO_COMMAND_SCALE = 1.0;
const double MIN_MEASURED_FLOW_SPEED_TO_COMMAND_SCALE = 0.1;
const double MAX_MEASURED_FLOW_SPEED_TO_COMMAND_SCALE = 20.0;
const int DEFAULT_MVV_DRIFT_SAMPLE_INTERVAL_MS = 200;
const int MIN_MVV_DRIFT_SAMPLE_INTERVAL_MS = 100;
const int MAX_MVV_DRIFT_SAMPLE_INTERVAL_MS = 1000;
const int DEFAULT_MVV_DRIFT_READ_TIMEOUT_MS = 20;
const int MIN_MVV_DRIFT_READ_TIMEOUT_MS = 5;
const int MAX_MVV_DRIFT_READ_TIMEOUT_MS = 50;
const double DEFAULT_MVV_DRIFT_GAIN_PER_SECOND = 0.5;
const double MIN_MVV_DRIFT_GAIN_PER_SECOND = 0.0;
const double MAX_MVV_DRIFT_GAIN_PER_SECOND = 2.0;
const double DEFAULT_MVV_DRIFT_MAX_BIAS_LPS = 0.20;
const double MIN_MVV_DRIFT_MAX_BIAS_LPS = 0.0;
const double MAX_MVV_DRIFT_MAX_BIAS_LPS = 1.0;
const double DEFAULT_MVV_DRIFT_DEADBAND_LITERS = 0.02;
const double MIN_MVV_DRIFT_DEADBAND_LITERS = 0.0;
const double MAX_MVV_DRIFT_DEADBAND_LITERS = 0.20;
const int CURVE_SPEED_DIAG_INTERVAL_MS = 1000;
const double VOLUME_START_DEADBAND_MM = 0.10;
const double DEFAULT_VOLUME_START_PROMPT_TOLERANCE_MM = 2.00;
const double MIN_VOLUME_START_PROMPT_TOLERANCE_MM = 0.50;
const double MAX_VOLUME_START_PROMPT_TOLERANCE_MM = 20.00;
const double DEFAULT_CURVE_START_RESET_TOLERANCE_MM = 3.00;
const double MIN_CURVE_START_RESET_TOLERANCE_MM = 0.10;
const double MAX_CURVE_START_RESET_TOLERANCE_MM = 10.00;
const double CURVE_START_AUTO_RESET_MIN_ACCEPT_MM = 6.00;
const int DEFAULT_CURVE_START_POST_RESET_SETTLE_MS = 1500;
const int MIN_CURVE_START_POST_RESET_SETTLE_MS = 0;
const int MAX_CURVE_START_POST_RESET_SETTLE_MS = 5000;
const double DEFAULT_CURVE_RESET_INHALE_OFFSET_MM = 20.0;
const double MIN_CURVE_RESET_INHALE_OFFSET_MM = 0.0;
const double CURVE_RESET_INHALE_OFFSET_FALLBACK_MAX_MM = 120.0;
const double VOLUME_START_LIMIT_MARGIN_MM = SAFE_VOLUME_START_LIMIT_MARGIN_MM;
const double DEFAULT_VOLUME_START_FORWARD_OFFSET_MM = 0.0;
const double MIN_VOLUME_START_FORWARD_OFFSET_MM = 0.0;
const double MAX_VOLUME_START_FORWARD_OFFSET_MM = 120.0;
const double VOLUME_TARGET_TOLERANCE_MM = 0.05;
const double ABSOLUTE_POSITION_LIMIT_GUARD_MM = 12.0;
const double CURVE_RESET_LIMIT_GUARD_LITERS = 1.5;
const int ABSOLUTE_POSITION_SAMPLE_COUNT = 3;
const int ABSOLUTE_POSITION_SAMPLE_DELAY_MS = 30;
const int ABSOLUTE_POSITION_MAX_SAMPLE_SPREAD_UNITS = 1200;
const int LIMIT_RELEASE_SPEED_RPM = 80;
const int LIMIT_RELEASE_TIMEOUT_MS = 3500;
const int LIMIT_RELEASE_POLL_MS = 50;
const int CURVE_RESET_CONFIRM_MAX_ATTEMPTS = 1;
const int CURVE_RESET_CONFIRM_SPEED_RPM = 30;
const char ACTUATOR_STATE_FILE[] = "/actuator_state.ini";
const int DEFAULT_SCREEN_BRIGHTNESS_PERCENT = 100;
const double DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR = 1.0;
const double MIN_VOLUME_TRAVEL_CORRECTION_FACTOR = 0.2;
const double MAX_VOLUME_TRAVEL_CORRECTION_FACTOR = 5.0;
const double DEFAULT_VOLUME_TRAVEL_LINEAR_SLOPE = 1.0;
const double MIN_VOLUME_TRAVEL_LINEAR_SLOPE = 0.2;
const double MAX_VOLUME_TRAVEL_LINEAR_SLOPE = 5.0;
const double DEFAULT_VOLUME_TRAVEL_LINEAR_OFFSET_MM = 0.0;
const double MIN_VOLUME_TRAVEL_LINEAR_OFFSET_MM = -100.0;
const double MAX_VOLUME_TRAVEL_LINEAR_OFFSET_MM = 100.0;
const double DEFAULT_PEF_CORRECTION_FACTOR = 0.6;
const int MVV_SIM_TYPE = 60;
const int MVV_MANUAL_PARAM = 1000;

bool isInt32Position(qint64 position)
{
    return position >= std::numeric_limits<int32_t>::min()
            && position <= std::numeric_limits<int32_t>::max();
}

bool readConfiguredLimitPair(const QString &positiveKey,
                             const QString &negativeKey,
                             qint64 &positiveLimit,
                             qint64 &negativeLimit)
{
    bool positiveOk = false;
    bool negativeOk = false;
    positiveLimit = getConfigItem("/config.ini", "Calibration", positiveKey).toLongLong(&positiveOk);
    negativeLimit = getConfigItem("/config.ini", "Calibration", negativeKey).toLongLong(&negativeOk);
    return positiveOk
            && negativeOk
            && positiveLimit != negativeLimit
            && isInt32Position(positiveLimit)
            && isInt32Position(negativeLimit);
}

bool readPreferredPositionLimitPair(qint64 &positiveLimit, qint64 &negativeLimit)
{
    if (readConfiguredLimitPair(QStringLiteral("soft_pos_limit"),
                                QStringLiteral("soft_neg_limit"),
                                positiveLimit,
                                negativeLimit)) {
        return true;
    }

    return readConfiguredLimitPair(QStringLiteral("pos_limit"),
                                   QStringLiteral("neg_limit"),
                                   positiveLimit,
                                   negativeLimit);
}

bool isConfiguredPositionUsable(qint64 position, bool hasLimits, int32_t minLimit, int32_t maxLimit)
{
    if (!isInt32Position(position)) {
        return false;
    }

    const int32_t intPosition = static_cast<int32_t>(position);
    return !hasLimits || (intPosition >= minLimit && intPosition <= maxLimit);
}

QString pefCorrectionConfigKey(int type, int param)
{
    if (type <= 0 || param <= 0) {
        return QStringLiteral("pef_correction_factor");
    }
    return QStringLiteral("pef_correction_factor_%1_%2").arg(type).arg(param);
}

QString curvePefTimingConfigKey(const QString &baseKey, int type, int param)
{
    if (type <= 0 || param <= 0) {
        return baseKey;
    }
    if (baseKey == QStringLiteral("curve_pef_hold_ms")) {
        return QStringLiteral("curve_pef_hold_ms_%1_%2").arg(type).arg(param);
    }
    if (baseKey == QStringLiteral("curve_pef_ramp_ms")) {
        return QStringLiteral("curve_pef_ramp_ms_%1_%2").arg(type).arg(param);
    }
    return QStringLiteral("%1_%2_%3").arg(baseKey).arg(type).arg(param);
}

double sanitizePefCorrectionFactor(double factor)
{
    return (std::isfinite(factor) && factor > 0.0) ? factor : DEFAULT_PEF_CORRECTION_FACTOR;
}

QString volumeTravelCorrectionConfigKey(double volumeLiters)
{
    if (!std::isfinite(volumeLiters) || volumeLiters <= 0.0) {
        return QStringLiteral("volume_travel_correction_factor");
    }

    const double roundedVolume = std::round(volumeLiters);
    if (std::abs(volumeLiters - roundedVolume) < 0.001) {
        return QStringLiteral("volume_travel_correction_factor_%1l").arg(static_cast<int>(roundedVolume));
    }

    QString keyVolume = QString::number(volumeLiters, 'f', 3);
    while (keyVolume.endsWith('0')) {
        keyVolume.chop(1);
    }
    if (keyVolume.endsWith('.')) {
        keyVolume.chop(1);
    }
    keyVolume.replace('.', '_');
    return QStringLiteral("volume_travel_correction_factor_%1l").arg(keyVolume);
}

double sanitizeVolumeTravelCorrectionFactor(double factor)
{
    if (!std::isfinite(factor) || factor <= 0.0) {
        return DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR;
    }
    return qBound(MIN_VOLUME_TRAVEL_CORRECTION_FACTOR, factor, MAX_VOLUME_TRAVEL_CORRECTION_FACTOR);
}

double readEffectiveEncoderUnitsPerMm(const QString &configPath)
{
    bool encoderUnitsOk = false;
    double encoderUnitsPerMm = getConfigItem(configPath, "Calibration", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    if (!encoderUnitsOk || encoderUnitsPerMm <= 0.0) {
        encoderUnitsPerMm = getConfigItem(configPath, "System", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    }
    if (!encoderUnitsOk || encoderUnitsPerMm <= 0.0) {
        encoderUnitsPerMm = DEFAULT_POSITION_PULSES_PER_MOTOR_REV * DEFAULT_TOTAL_REDUCTION_RATIO / DEFAULT_SCREW_LEAD_MM;
    }
    return encoderUnitsPerMm;
}

double readVolumeTravelCorrectionFactorFromConfig(const QString &configPath)
{
    bool volumeCorrectionOk = false;
    const double configuredVolumeCorrectionFactor = getConfigItem(configPath, "Calibration", "volume_travel_correction_factor").toDouble(&volumeCorrectionOk);
    return qBound(MIN_VOLUME_TRAVEL_CORRECTION_FACTOR,
                  (volumeCorrectionOk && configuredVolumeCorrectionFactor > 0.0)
                      ? configuredVolumeCorrectionFactor
                      : DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR,
                  MAX_VOLUME_TRAVEL_CORRECTION_FACTOR);
}

double curveResetInhaleOffsetMaxMm(const QString &configPath)
{
    qint64 positiveLimit = 0;
    qint64 negativeLimit = 0;
    if (!readPreferredPositionLimitPair(positiveLimit, negativeLimit)) {
        return CURVE_RESET_INHALE_OFFSET_FALLBACK_MAX_MM;
    }

    const double unitsPerMm = readEffectiveEncoderUnitsPerMm(configPath) * readVolumeTravelCorrectionFactorFromConfig(configPath);
    if (!std::isfinite(unitsPerMm) || unitsPerMm <= 0.0) {
        return CURVE_RESET_INHALE_OFFSET_FALLBACK_MAX_MM;
    }

    const double limitSpanMm = std::abs(positiveLimit - negativeLimit) / unitsPerMm;
    if (!std::isfinite(limitSpanMm) || limitSpanMm <= 0.0) {
        return CURVE_RESET_INHALE_OFFSET_FALLBACK_MAX_MM;
    }
    return qMax(CURVE_RESET_INHALE_OFFSET_FALLBACK_MAX_MM, limitSpanMm);
}

double readVolumeStartForwardOffsetMm(const QString &configPath)
{
    bool offsetOk = false;
    const double configuredOffsetMm = getConfigItem(configPath, "Calibration", "volume_start_forward_offset_mm").toDouble(&offsetOk);
    return qBound(MIN_VOLUME_START_FORWARD_OFFSET_MM,
                  (offsetOk && std::isfinite(configuredOffsetMm))
                      ? configuredOffsetMm
                      : DEFAULT_VOLUME_START_FORWARD_OFFSET_MM,
                  MAX_VOLUME_START_FORWARD_OFFSET_MM);
}

double readCurveResetInhaleOffsetMm(const QString &configPath)
{
    const QString configuredOffset = getConfigItem(configPath, "Calibration", "curve_reset_inhale_offset_mm").trimmed();

    bool offsetOk = false;
    const double parsedOffsetMm = configuredOffset.toDouble(&offsetOk);
    return qBound(MIN_CURVE_RESET_INHALE_OFFSET_MM,
                  (offsetOk && std::isfinite(parsedOffsetMm))
                      ? parsedOffsetMm
                      : DEFAULT_CURVE_RESET_INHALE_OFFSET_MM,
                  curveResetInhaleOffsetMaxMm(configPath));
}

double readVolumeStartLimitMarginMm(const QString &configPath)
{
    return VOLUME_START_LIMIT_MARGIN_MM + readVolumeStartForwardOffsetMm(configPath);
}

qint64 calculateVolumeStartTargetFromLimits(qint64 positiveLimit,
                                            qint64 negativeLimit,
                                            double encoderUnitsPerMm,
                                            double volumeTravelCorrectionFactor,
                                            double marginMm)
{
    bool clamped = false;
    return clampVolumeStartPositionToLimitGuard(static_cast<int32_t>(positiveLimit),
                                                static_cast<int32_t>(negativeLimit),
                                                static_cast<int32_t>(positiveLimit),
                                                encoderUnitsPerMm,
                                                volumeTravelCorrectionFactor,
                                                marginMm,
                                                &clamped);
}

QString backlightDirectory()
{
    const QDir backlightRoot("/sys/class/backlight");
    const QStringList entries = backlightRoot.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    if (entries.isEmpty()) {
        return QString();
    }

    for (const QString &entry : entries) {
        const QString dir = backlightRoot.filePath(entry);
        if (QFile::exists(dir + "/brightness") && QFile::exists(dir + "/max_brightness")) {
            return dir;
        }
    }
    return QString();
}

bool readIntFile(const QString &path, int &value)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    bool ok = false;
    const int parsed = QString::fromUtf8(file.readAll()).trimmed().toInt(&ok);
    if (!ok) {
        return false;
    }

    value = parsed;
    return true;
}

}

AppController::AppController(QObject *parent)
    : QObject(parent),
      m_motorController(new MotorController(this)),
      m_lungCalculator(new LungFunctionCalculator(this)),
      m_simTimer(new QTimer(this)),
      m_actuatorSafetyTimer(new QTimer(this)),
      m_actuatorPrepareTimer(new QTimer(this)),
      m_actuatorLimitPollTimer(new QTimer(this)),
      m_measuredFlowTimer(new QTimer(this)),
      m_currentTime(0.0),
      m_volumeCalibrationProgress(0.0),
      m_currentTargetFlow(0.0),
      m_currentMeasuredFlow(0.0),
      m_totalSimTime(0.0),
      m_currentWaveIndex(0),
      m_currentSimType(0),
      m_lastCommandedSpeed(0),
      m_lastCurveSpeedCommandMs(0),
      m_lastCurveSpeedDiagMs(0),
      m_curveSpeedDiagSamples(0),
      m_lastCurvePeakCommandDiagMs(0),
      m_curvePeakCommandDiagSamples(0),
      m_lastCurveUiUpdateMs(0),
      m_lastCurveFlowUpdateMs(0),
      m_startupCalibrationInProgress(false),
      m_startupCalibrationCompleted(false),
      m_actuatorDirection(0),
      m_actuatorCoverExtended(false),
      m_waitingActuatorForMotorStart(false),
      m_volumeCalibrationRunning(false),
      m_resetMotionInProgress(false),
      m_curveStartResetInProgress(false),
      m_actuatorPrepareStartTime(0),
      m_pefCorrectionFactor(DEFAULT_PEF_CORRECTION_FACTOR),
      m_volumeTravelLinearSlope(DEFAULT_VOLUME_TRAVEL_LINEAR_SLOPE),
      m_curvePefPeakFlow(0.0),
      m_curvePefFixedWindowStartTime(0.0),
      m_conditionedTargetFlow(0.0),
      m_conditionedPeakFlow(0.0),
      m_curvePefPeakHoldUntilTime(0.0),
      m_lastPefConditioningTime(-1.0),
      m_curvePefHoldMs(DEFAULT_CURVE_PEF_HOLD_MS),
      m_curvePefRampMs(DEFAULT_CURVE_PEF_RAMP_MS),
      m_curvePefFallMs(0),
      m_curvePefHoldThresholdRatio(DEFAULT_CURVE_PEF_HOLD_THRESHOLD_RATIO),
      m_rawPefMaxFlow(0.0),
      m_conditionedPefMaxFlow(0.0),
      m_pefHoldTriggeredSamples(0),
      m_pefRampLimitedSamples(0),
      m_curvePeakMinCommandWrites(DEFAULT_CURVE_PEF_MIN_PEAK_WRITES),
      m_curvePeakForceWritesRemaining(0),
      m_curvePeakMinCommandWritesActivated(false),
      m_curvePefBypassRampInFixedWindow(true),
      m_curvePefHoldAfterRamp(false),
      m_curvePefSpeedTableEnabled(false),
      m_lastCurveTimerTickMs(0),
      m_curveTimerSamples(0),
      m_curveMaxTimerIntervalMs(0),
      m_curveSpeedCommandAttempts(0),
      m_curveSpeedCommandWrites(0),
      m_curveSpeedCommandFailures(0),
      m_lastCurveSpeedCommandWriteMs(0),
      m_curveMaxSpeedCommandIntervalMs(0),
      m_curvePeakWindowCommandWrites(0),
      m_lastCurvePeakActualSpeedDiagMs(0),
      m_curvePeakActualSpeedSamples(0),
      m_curvePeakActualSpeedFailures(0),
      m_curvePeakActualCommandRpmSum(0.0),
      m_curvePeakActualRpmSum(0.0),
      m_curvePeakActualMaxAbsErrorRpm(0.0),
      m_curvePeakActualMaxReadMs(0),
      m_measuredFlowActualSamples(0),
      m_measuredFlowActualFailures(0),
      m_measuredFlowPeakWindowSamples(0),
      m_measuredFlowPeakWindowFailures(0),
      m_measuredFlowPeakWindowFlowSum(0.0),
      m_measuredFlowPeakFlow(0.0),
      m_measuredFlowPeakRpm(0.0),
      m_measuredFlowPeakTime(0.0),
      m_measuredFlowTargetAtPeak(0.0),
      m_measuredFlowMaxReadMs(0),
      m_mvvDriftCompensationActive(false),
      m_standardMvvCycleCountOverride(0),
      m_mvvDriftOriginPosition(0),
      m_mvvDriftLastPosition(0),
      m_mvvDriftPositiveLimitDirection(1),
      m_mvvDriftBiasFlow(0.0),
      m_mvvDriftUnitsPerLiter(0.0),
      m_lastMvvDriftSampleMs(0),
      m_lastMvvDriftLogMs(0),
      m_mvvDriftSamples(0),
      m_mvvDriftReadFailures(0),
      m_manualMvvConfigured(false),
      m_manualMvvParams(MVVCurveGenerator::createCustomParams(3.0, 1.0, 6))
{
    m_pefCorrectionFactor = readPefCorrectionFactor();
    m_volumeTravelLinearSlope = readVolumeTravelLinearSlope();
    m_actuatorCoverExtended = readPersistedActuatorCoverExtended(false);
    setConfigItem(ACTUATOR_STATE_FILE, "Actuator", "cover_extended", m_actuatorCoverExtended ? "true" : "false");
    qDebug() << "AppController: persisted actuator cover state extended =" << m_actuatorCoverExtended;
#if defined(Q_OS_LINUX) || defined(Q_OS_UNIX)
    setScreenBrightness(DEFAULT_SCREEN_BRIGHTNESS_PERCENT);
#endif

    m_simTimer->setTimerType(Qt::PreciseTimer);
    connect(m_simTimer, &QTimer::timeout, this, &AppController::onSimulationTimeout);
    m_measuredFlowTimer->setTimerType(Qt::CoarseTimer);
    connect(m_measuredFlowTimer, &QTimer::timeout, this, &AppController::onMeasuredFlowSampleTimeout);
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

    QTimer::singleShot(300, this, [this]() {
        getActuatorLimitStatus();
    });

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

double AppController::volumeCalibrationProgress() const
{
    return m_volumeCalibrationProgress;
}

double AppController::currentFlow() const
{
    return m_currentMeasuredFlow;
}

void AppController::setVolumeCalibrationProgress(double progress)
{
    const double boundedProgress = qBound(0.0, progress, 1.0);
    if (qAbs(m_volumeCalibrationProgress - boundedProgress) < 0.001) {
        return;
    }
    m_volumeCalibrationProgress = boundedProgress;
    emit volumeCalibrationProgressChanged();
}

bool AppController::startMotor(int type, int param)
{
    qDebug() << "QML request startMotor: type=" << type << "param=" << param;

    if (m_startupCalibrationInProgress) {
        qWarning() << "startMotor ignored: startup auto calibration in progress";
        emit calibrationLogAdded("启动自动标定中，暂不能运行曲线");
        return false;
    }
    if (m_resetMotionInProgress) {
        qWarning() << "startMotor ignored: reset motion in progress";
        emit calibrationLogAdded("复位尚未完成，暂不能运行曲线");
        return false;
    }

    bool started = false;
    const bool accepted = ensureActuatorExtendedBeforeMotorRun(QString("曲线运行 %1-%2").arg(type).arg(param), [this, type, param, &started]() {
        started = startMotorAfterActuatorReady(type, param);
    });
    return accepted && started;
}

bool AppController::startManualMVV(double tidalVolumeLiters, double averageFlowLps, int cycleCount)
{
    setManualMvvParams(tidalVolumeLiters, averageFlowLps, cycleCount);
    qDebug() << "QML request startManualMVV:"
             << "volume=" << m_manualMvvParams.tidalVolumeLiters
             << "speed=" << m_manualMvvParams.averageFlowLps
             << "cycles=" << m_manualMvvParams.cycleCount;
    return startMotor(MVV_SIM_TYPE, MVV_MANUAL_PARAM);
}

bool AppController::startMotorAfterActuatorReady(int type, int param)
{
    qDebug() << "startMotorAfterActuatorReady: type=" << type << "param=" << param;
    if (m_resetMotionInProgress) {
        qWarning() << "startMotorAfterActuatorReady ignored: reset motion in progress";
        emit calibrationLogAdded("复位尚未完成，已取消曲线启动");
        emit simulationFinished();
        return false;
    }
    autoConnectMotor();

    if (!ensureCurveResetPositionBeforeStart(type, param)) {
        qWarning() << "startMotorAfterActuatorReady aborted: curve reset position not reached";
        emit simulationFinished();
        return false;
    }
    
    m_currentWaveIndex = param - 1; // 1-based to 0-based
    m_currentSimType = type;
    m_currentTime = 0.0;
    m_currentTargetFlow = 0.0;
    m_pefCorrectionFactor = readPefCorrectionFactor(type, param);
    resetMeasuredFlowTracking();
    resetMvvDriftCompensation();
    resetCurveSpeedCommandTracking();
    resetCurveTimingStats();
    m_lastCurveUiUpdateMs = 0;
    m_lastCurveFlowUpdateMs = 0;
    m_volumeTravelLinearSlope = readVolumeTravelLinearSlope();
    resetPefPeakConditioning(type, param);
    m_lastCurveSpeedDiagMs = 0;
    m_curveSpeedDiagSamples = 0;
    m_lastCurvePeakCommandDiagMs = 0;
    m_curvePeakCommandDiagSamples = 0;

    uint16_t startOneSpeedValue = m_motorController ? m_motorController->getOneSpeedValue() : 0;
    const double estimatedCorrectedPeakFlow = applyCurveSpeedTravelCorrection(m_curvePefPeakFlow);
    const double estimatedPeakCommandRpm = startOneSpeedValue > 0
        ? std::abs(estimatedCorrectedPeakFlow) * static_cast<double>(startOneSpeedValue)
        : 0.0;
    qDebug().noquote()
        << QString("CurveStartConfig type=%1 curve=%2 pefFactor=%3 peakFlow=%4L/s correctedPeakFlow=%5L/s oneSpeed=%6 slope=%7 estimatedPeakCommandRpm=%8")
               .arg(type)
               .arg(param)
               .arg(m_pefCorrectionFactor, 0, 'f', 3)
               .arg(m_curvePefPeakFlow, 0, 'f', 3)
               .arg(estimatedCorrectedPeakFlow, 0, 'f', 3)
               .arg(startOneSpeedValue)
               .arg(m_volumeTravelLinearSlope, 0, 'f', 4)
               .arg(estimatedPeakCommandRpm, 0, 'f', 3);
    if (type == MVV_SIM_TYPE) {
        initializeMvvDriftCompensation();
    }
    
    if (type == 26) {
        if (shouldUseATS26HardcodedCurve(type, param, ATS26HardcodedCurves::instance()->hasCurve(param))) {
            m_totalSimTime = ATS26HardcodedCurves::instance()->getTotalTime(param);
            qDebug() << "ATS26 hardcoded Flow-Time control enabled, curve:" << param << "totalTime:" << m_totalSimTime;
        } else {
            m_totalSimTime = 18.0; // 后续曲线暂保留原简化控制路径
        }
    } else if (type == MVV_SIM_TYPE) {
        const MVVCurveParams params = activeMvvParams(param);
        m_totalSimTime = params.totalTime;
    } else if (type == 13) {
        C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(param);
        m_totalSimTime = C1C13CurveGenerator::getExpirationStartTime(params) + params.totalTime;
    } else {
        ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(param);
        m_totalSimTime = params.totalTime;
    }
    
    // Switch motor to speed mode and enable
    if (m_motorController) {
        m_motorController->stopMotorMonitoring();
        m_motorController->setProperty("simType", type); // Store type for onSimulationTimeout
        if (!m_motorController->modeChange2Speed()) {
            qWarning() << "Curve run modeChange2Speed failed";
            emit calibrationLogAdded("曲线启动失败: 驱动器切换速度模式失败");
            m_motorController->startMotorMonitoring();
            emit simulationFinished();
            return false;
        }
        if (!m_motorController->setMotorSpeed(0)) {
            qWarning() << "Curve run zero speed command failed";
            emit calibrationLogAdded("曲线启动失败: 零速指令发送失败");
            m_motorController->startMotorMonitoring();
            emit simulationFinished();
            return false;
        }
        if (!m_motorController->startTurn()) {
            qWarning() << "Curve run startTurn failed";
            emit calibrationLogAdded("曲线启动失败: 驱动器使能/启动失败");
            m_motorController->startMotorMonitoring();
            emit simulationFinished();
            return false;
        }
    } else {
        emit calibrationLogAdded("曲线启动失败: 电机控制器不可用");
        emit simulationFinished();
        return false;
    }

    bool controlPeriodOk = false;
    const int configuredControlPeriod = getConfigItem("/config.ini", "Calibration", "control_period").toInt(&controlPeriodOk);
    const int curveControlPeriodMs = qBound(MIN_CURVE_CONTROL_PERIOD_MS,
                                            (controlPeriodOk && configuredControlPeriod > 0) ? configuredControlPeriod : DEFAULT_CURVE_CONTROL_PERIOD_MS,
                                            MAX_CURVE_CONTROL_PERIOD_MS);
    qDebug() << "Curve speed control period:" << curveControlPeriodMs << "ms";
    m_simStartTime = QDateTime::currentMSecsSinceEpoch();
    emit simulationStarted();
    m_simTimer->start(curveControlPeriodMs);
    startMeasuredFlowSampling();
    
    emitCurveUiUpdateIfDue(QDateTime::currentMSecsSinceEpoch(), true);
    return true;
}

void AppController::onSimulationTimeout()
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    updateCurveTimingStats(false, false, true);
    m_currentTime = (now - m_simStartTime) / 1000.0;
    
    if (m_currentTime >= m_totalSimTime) {
        m_currentTime = m_totalSimTime;
        m_simTimer->stop();
        stopMeasuredFlowSampling();
        if (m_motorController) {
            m_motorController->setMotorSpeed(0);
            // m_motorController->disableMotor(); // Keep enabled for reset? Or disable.
            m_motorController->startMotorMonitoring();
        }
        m_currentTargetFlow = 0.0;
        logCurveTimingSummary("finished");
        logPefPeakConditioningSummary("finished");
        logCurvePeakActualSpeedSummary("finished");
        logMeasuredFlowActualSpeedSummary("finished");
        logMvvDriftCompensationSummary("finished");
        resetCurveSpeedCommandTracking();
        resetMeasuredFlowTracking();
        resetMvvDriftCompensation();
        emitCurveUiUpdateIfDue(now, true);
        emitCurveFlowUpdateIfDue(now, true);
        emit simulationFinished();
        qDebug() << "Simulation completed.";
        return;
    }

    emitCurveUiUpdateIfDue(now, false);

    if (shouldUseATS26HardcodedControl()) {
        executeATS26HardcodedFlowTimeControl(now);
        return;
    }
    
    // Calculate target flow and update motor
    double targetFlow = 0.0;
    int type = m_motorController ? m_motorController->property("simType").toInt() : 0;
    
    if (type == 26) {
         const int curveIndex = m_currentWaveIndex + 1;
         if (shouldUseATS26HardcodedControl()) {
             targetFlow = ATS26HardcodedCurves::instance()->getFlow(curveIndex, m_currentTime);
         } else {
             ATS26CurveGenerator gen;
             targetFlow = gen.calculateFlow(curveIndex, m_currentTime);
         }
    } else if (type == MVV_SIM_TYPE) {
         const MVVCurveParams params = activeMvvParams(m_currentWaveIndex + 1);
         targetFlow = MVVCurveGenerator::calculateFlow(m_currentTime, params);
    } else if (type == 13) {
         C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(m_currentWaveIndex + 1);
         targetFlow = C1C13CurveGenerator::calculateFlow(m_currentTime, params);
    } else {
         ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(m_currentWaveIndex + 1);
         targetFlow = ATS24CurveGenerator::calculateFlow(m_currentTime, params);
    }
    
    m_currentTargetFlow = targetFlow;
    const double displayTargetFlow = applyPefCorrection(targetFlow);
    const double conditionedDisplayFlow = (type == MVV_SIM_TYPE)
        ? displayTargetFlow
        : applyPefPeakConditioning(displayTargetFlow);
    double commandDisplayFlow = conditionedDisplayFlow;
    if (type == MVV_SIM_TYPE) {
        commandDisplayFlow += updateMvvDriftCompensation(now);
    }

    if (m_motorController) {
        uint16_t oneSpeedValue = m_motorController->getOneSpeedValue();
        if (oneSpeedValue == 0) {
            oneSpeedValue = 195;
        }

        const double correctedTargetFlow = applyCurveSpeedTravelCorrection(commandDisplayFlow);
        const int32_t motorSpeedMilliRpm = calculateCurveMotorSpeedMilliRpmCommand(correctedTargetFlow, oneSpeedValue);

        sendCurveMotorSpeedCommand(motorSpeedMilliRpm);
        const bool actualSpeedSamplingActive = m_measuredFlowTimer && m_measuredFlowTimer->isActive();
        if (!actualSpeedSamplingActive) {
            m_currentMeasuredFlow = targetFlow;
            emitCurveFlowUpdateIfDue(now, false);
        }
        logCurveSpeedDiagnostic(commandDisplayFlow, correctedTargetFlow, oneSpeedValue, motorSpeedMilliRpm);
        logCurvePeakActualSpeedDiagnostic(commandDisplayFlow, oneSpeedValue, motorSpeedMilliRpm);
    } else {
        m_currentMeasuredFlow = targetFlow;
        emitCurveFlowUpdateIfDue(now, false);
    }
}

void AppController::stopMotor()
{
    qDebug() << "QML Request stopMotor";
    m_volumeCalibrationRunning = false;
    setCurveStartResetInProgress(false);
    if (m_waitingActuatorForMotorStart) {
        abortPendingMotorStart("运行前推杆准备已手动停止");
        return;
    }

    m_simTimer->stop();
    stopMeasuredFlowSampling();
    logCurveTimingSummary("stopped");
    logPefPeakConditioningSummary("stopped");
    logCurvePeakActualSpeedSummary("stopped");
    logMeasuredFlowActualSpeedSummary("stopped");
    logMvvDriftCompensationSummary("stopped");
    if (m_motorController) {
        m_motorController->setMotorSpeed(0);
        m_motorController->disableMotor();
        m_motorController->startMotorMonitoring();
    }
    m_currentTargetFlow = 0.0;
    resetMeasuredFlowTracking();
    resetMvvDriftCompensation();
    resetCurveSpeedCommandTracking();
    emitCurveFlowUpdateIfDue(QDateTime::currentMSecsSinceEpoch(), true);
    emit simulationFinished();
}

bool AppController::runCalibrationVolume(double volumeLiters, double diameterMm, int speedRpm)
{
    qDebug() << "QML request runCalibrationVolume: volume=" << volumeLiters << "L, diameter=" << diameterMm << "mm, speed=" << speedRpm << "rpm";
    setVolumeCalibrationProgress(0.0);

    if (m_startupCalibrationInProgress) {
        qWarning() << "runCalibrationVolume ignored: startup auto calibration in progress";
        return false;
    }
    if (m_resetMotionInProgress) {
        qWarning() << "runCalibrationVolume ignored: reset motion in progress";
        emit calibrationLogAdded("复位尚未完成，暂不能运行容积模式");
        return false;
    }
    if (m_volumeCalibrationRunning) {
        qWarning() << "runCalibrationVolume ignored: volume calibration already running";
        return false;
    }

    m_volumeCalibrationRunning = true;
    const bool accepted = ensureActuatorExtendedBeforeMotorRun(QString("容积校准 %1L").arg(volumeLiters, 0, 'f', 3), [this, volumeLiters, diameterMm, speedRpm]() {
        QTimer::singleShot(0, this, [this, volumeLiters, diameterMm, speedRpm]() {
            if (!m_volumeCalibrationRunning) {
                return;
            }
            runCalibrationVolumeAfterActuatorReady(volumeLiters, diameterMm, speedRpm);
        });
    });
    if (!accepted) {
        m_volumeCalibrationRunning = false;
        return false;
    }
    return true;
}

void AppController::runCalibrationVolumeAfterActuatorReady(double volumeLiters, double diameterMm, int speedRpm)
{
    qDebug() << "runCalibrationVolumeAfterActuatorReady: volume=" << volumeLiters << "L, diameter=" << diameterMm << "mm, speed=" << speedRpm << "rpm";
    bool volumeMotorMonitoringStopped = false;
    auto resumeVolumeMotorMonitoring = [this, &volumeMotorMonitoringStopped]() {
        if (volumeMotorMonitoringStopped && m_motorController) {
            m_motorController->startMotorMonitoring();
            volumeMotorMonitoringStopped = false;
        }
    };
    auto finishVolumeCalibration = [this, &resumeVolumeMotorMonitoring]() {
        resumeVolumeMotorMonitoring();
        m_volumeCalibrationRunning = false;
        QTimer::singleShot(0, this, [this]() {
            emit simulationFinished();
        });
    };

    if (m_resetMotionInProgress) {
        qWarning() << "runCalibrationVolumeAfterActuatorReady ignored: reset motion in progress";
        emit calibrationLogAdded("复位尚未完成，已取消容积模式启动");
        finishVolumeCalibration();
        return;
    }

    autoConnectMotor();

    if (!m_motorController) {
        qWarning() << "Motor controller not available";
        finishVolumeCalibration();
        return;
    }
    m_motorController->stopMotorMonitoring();
    volumeMotorMonitoringStopped = true;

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
        finishVolumeCalibration();
        return;
    }

    // Volume -> piston travel -> linear compensation -> screw revolutions -> motor revolutions -> position command pulses.
    const double requestedDistanceMm = (volumeLiters * 1000000.0) / (M_PI * pow(diameterMm / 2.0, 2));
    bool linearSlopeOk = false;
    const double configuredLinearSlope = getConfigItem(configPath, "Calibration", "volume_travel_linear_slope").toDouble(&linearSlopeOk);
    const double volumeTravelLinearSlope = qBound(MIN_VOLUME_TRAVEL_LINEAR_SLOPE,
                                                  (linearSlopeOk && configuredLinearSlope > 0.0) ? configuredLinearSlope : DEFAULT_VOLUME_TRAVEL_LINEAR_SLOPE,
                                                  MAX_VOLUME_TRAVEL_LINEAR_SLOPE);
    bool linearOffsetOk = false;
    const double configuredLinearOffsetMm = getConfigItem(configPath, "Calibration", "volume_travel_linear_offset_mm").toDouble(&linearOffsetOk);
    const double volumeTravelLinearOffsetMm = qBound(MIN_VOLUME_TRAVEL_LINEAR_OFFSET_MM,
                                                     linearOffsetOk ? configuredLinearOffsetMm : DEFAULT_VOLUME_TRAVEL_LINEAR_OFFSET_MM,
                                                     MAX_VOLUME_TRAVEL_LINEAR_OFFSET_MM);
    const double distanceMm = applyVolumeTravelLinearCompensation(requestedDistanceMm,
                                                                  volumeTravelLinearSlope,
                                                                  volumeTravelLinearOffsetMm);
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
    const double volumeTravelCorrectionFactor = readVolumeTravelCorrectionFactor(volumeLiters);
    const double effectiveEncoderUnitsPerMm = encoderUnitsPerMm * volumeTravelCorrectionFactor;
    const double volumeStartUnitsPerMm = encoderUnitsPerMm * readVolumeTravelCorrectionFactorFromConfig(configPath);
    auto readConfiguredInt = [&configPath](const QString &key, int32_t &value) {
        bool ok = false;
        const qint64 parsed = getConfigItem(configPath, "Calibration", key).toLongLong(&ok);
        if (!ok) {
            return false;
        }
        value = static_cast<int32_t>(parsed);
        return true;
    };
    int32_t configuredPositiveLimit = 0;
    int32_t configuredNegativeLimit = 0;
    bool hasPositiveLimit = readConfiguredInt("soft_pos_limit", configuredPositiveLimit);
    if (!hasPositiveLimit) {
        hasPositiveLimit = readConfiguredInt("pos_limit", configuredPositiveLimit);
    }
    bool hasNegativeLimit = readConfiguredInt("soft_neg_limit", configuredNegativeLimit);
    if (!hasNegativeLimit) {
        hasNegativeLimit = readConfiguredInt("neg_limit", configuredNegativeLimit);
    }
    const bool hasConfiguredLimits = hasPositiveLimit && hasNegativeLimit;
    const int32_t minConfiguredPosition = hasConfiguredLimits ? qMin(configuredPositiveLimit, configuredNegativeLimit) : 0;
    const int32_t maxConfiguredPosition = hasConfiguredLimits ? qMax(configuredPositiveLimit, configuredNegativeLimit) : 0;

    auto isWithinConfiguredLimits = [&](int32_t position) {
        return !hasConfiguredLimits || (position >= minConfiguredPosition && position <= maxConfiguredPosition);
    };

    int32_t startPosition = 0;
    QString startPositionError;
    if (!readConfiguredVolumeStartPosition(startPosition, startPositionError)) {
        qWarning() << "Calibration volume aborted:" << startPositionError;
        emit calibrationLogAdded("容积校准失败: " + startPositionError);
        finishVolumeCalibration();
        return;
    }

    if (!isWithinConfiguredLimits(startPosition)) {
        emit calibrationLogAdded(QString("容积校准失败: 起始位置%1超出配置限位[%2, %3]")
                                 .arg(startPosition)
                                 .arg(minConfiguredPosition)
                                 .arg(maxConfiguredPosition));
        finishVolumeCalibration();
        return;
    }

    const int coarseSpeed = qMin(boundedSpeedRpm, 6000);
    const int targetToleranceUnits = qMax(20, static_cast<int>(std::lround(VOLUME_TARGET_TOLERANCE_MM * effectiveEncoderUnitsPerMm)));
    const int startDeadbandUnits = qMax(targetToleranceUnits, static_cast<int>(std::lround(VOLUME_START_DEADBAND_MM * volumeStartUnitsPerMm)));
    const int moveTimeoutMs = qMax(8000, static_cast<int>(std::ceil((std::abs(motorRevolutions) / qMax(1, coarseSpeed)) * 60.0 * 1000.0 + 5000.0)));
    bool positionReadIntervalOk = false;
    const int configuredPositionReadIntervalMs = getConfigItem(configPath, "Calibration", "volume_position_read_interval_ms").toInt(&positionReadIntervalOk);
    const int volumePositionReadIntervalMs = qBound(MIN_VOLUME_POSITION_READ_INTERVAL_MS,
                                                    (positionReadIntervalOk && configuredPositionReadIntervalMs > 0)
                                                        ? configuredPositionReadIntervalMs
                                                        : DEFAULT_VOLUME_POSITION_READ_INTERVAL_MS,
                                                    MAX_VOLUME_POSITION_READ_INTERVAL_MS);

    int32_t currentPosition = 0;
    QString currentPositionError;
    if (!readStableAbsolutePosition("容积校准启动", currentPosition, currentPositionError, startDeadbandUnits)) {
        qWarning() << "Calibration volume aborted: invalid current absolute position:" << currentPositionError;
        emit calibrationLogAdded("容积校准失败: " + currentPositionError);
        finishVolumeCalibration();
        return;
    }

    bool startPromptToleranceOk = false;
    const double configuredStartPromptToleranceMm = getConfigItem(configPath, "Calibration", "volume_start_prompt_tolerance_mm").toDouble(&startPromptToleranceOk);
    const double startPromptToleranceMm = qBound(MIN_VOLUME_START_PROMPT_TOLERANCE_MM,
                                                 (startPromptToleranceOk && configuredStartPromptToleranceMm > 0.0)
                                                     ? configuredStartPromptToleranceMm
                                                     : DEFAULT_VOLUME_START_PROMPT_TOLERANCE_MM,
                                                 MAX_VOLUME_START_PROMPT_TOLERANCE_MM);
    const int startPromptToleranceUnits = qMax(startDeadbandUnits,
                                               static_cast<int>(std::lround(startPromptToleranceMm * volumeStartUnitsPerMm)));
    const qint64 startErrorUnits = qAbs(static_cast<qint64>(currentPosition) - static_cast<qint64>(startPosition));
    const double startErrorMm = volumeStartUnitsPerMm > 0.0
                                    ? static_cast<double>(startErrorUnits) / volumeStartUnitsPerMm
                                    : 0.0;
    const int volumeStartHardwareLimitGuardUnits = absolutePositionGuardUnits(startPromptToleranceUnits);
    const bool atVolumeStartPositiveHardwareLimit = hasPositiveLimit
                                                    && startPosition == configuredPositiveLimit
                                                    && m_motorController
                                                    && m_motorController->isPositiveLimitActive()
                                                    && startErrorUnits <= volumeStartHardwareLimitGuardUnits;
    if (atVolumeStartPositiveHardwareLimit && startErrorUnits > startPromptToleranceUnits) {
        emit calibrationLogAdded(QString("容积校准启动: 正向硬件限位已触发，按容积复位端处理，当前位置%1，复位%2，偏差%3mm")
                                 .arg(currentPosition)
                                 .arg(startPosition)
                                 .arg(startErrorMm, 0, 'f', 1));
    }
    if (startErrorUnits > startPromptToleranceUnits && !atVolumeStartPositiveHardwareLimit) {
        const QString message = QString("当前位置距离容积复位位置约%1mm，超过允许%2mm。请先点击复位，复位完成后再开始容积测量。")
                                    .arg(startErrorMm, 0, 'f', 1)
                                    .arg(startPromptToleranceMm, 0, 'f', 1);
        emit calibrationLogAdded(QString("容积校准启动取消: 当前%1，复位%2，偏差%3mm，超过%4mm，仅提示复位")
                                 .arg(currentPosition)
                                 .arg(startPosition)
                                 .arg(startErrorMm, 0, 'f', 1)
                                 .arg(startPromptToleranceMm, 0, 'f', 1));
        emit volumeResetPromptRequested(message);
        finishVolumeCalibration();
        return;
    }

    const int volumeExhaleDirection = hasConfiguredLimits
                                          ? volumeExhaleDirectionFromLimits(configuredPositiveLimit, configuredNegativeLimit)
                                          : 1;
    const qint64 travelUnits = static_cast<qint64>(std::llround(distanceMm * effectiveEncoderUnitsPerMm));
    const qint64 expectedAbsTarget64 = static_cast<qint64>(currentPosition) + static_cast<qint64>(volumeExhaleDirection) * travelUnits;
    if (!isInt32Position(expectedAbsTarget64)) {
        emit calibrationLogAdded(QString("容积校准失败: 目标位置%1超出32位编码范围").arg(expectedAbsTarget64));
        finishVolumeCalibration();
        return;
    }
    const int32_t targetPosition = static_cast<int32_t>(expectedAbsTarget64);
    const bool runToDriveSoftwareLimit = std::abs(volumeLiters - 10.0) < 0.001
                                         && hasPositiveLimit
                                         && hasNegativeLimit
                                         && !isWithinConfiguredLimits(targetPosition);
    if (hasPositiveLimit && hasNegativeLimit) {
        if (!runToDriveSoftwareLimit && !isWithinConfiguredLimits(targetPosition)) {
            const QString message = QString("容积校准失败: 目标位置%1超出配置限位[%2, %3]")
                                        .arg(targetPosition)
                                        .arg(minConfiguredPosition)
                                        .arg(maxConfiguredPosition);
            emit calibrationLogAdded(message);
            emit actuatorRunBlocked(message);
            finishVolumeCalibration();
            return;
        }
        if (runToDriveSoftwareLimit) {
            emit calibrationLogAdded(QString("10L目标超出配置限位，按同速运行到驱动器软件限位: 目标%1, 限位[%2, %3]")
                                     .arg(targetPosition)
                                     .arg(minConfiguredPosition)
                                     .arg(maxConfiguredPosition));
        }
    }

    qDebug() << "Calibration volume speed closed-loop:"
             << "RequestedDistanceMm:" << requestedDistanceMm
             << "CommandDistanceMm:" << distanceMm
             << "ScrewRev:" << screwRevolutions
             << "MotorRev:" << motorRevolutions
             << "Pulses:" << positionPulses
             << "Current:" << currentPosition
             << "Start:" << startPosition
             << "Target:" << targetPosition
             << "UnitsPerMm:" << encoderUnitsPerMm
             << "VolumeCorrection:" << volumeTravelCorrectionFactor
             << "LinearSlope:" << volumeTravelLinearSlope
             << "LinearOffsetMm:" << volumeTravelLinearOffsetMm
             << "EffectiveUnitsPerMm:" << effectiveEncoderUnitsPerMm
             << "SpeedRpm:" << boundedSpeedRpm
             << "ExhaleDirection:" << volumeExhaleDirection
             << "PositionReadIntervalMs:" << volumePositionReadIntervalMs;

    emit calibrationLogAdded(QString("容积校准: %1L, 复位%2, 从当前位置%3按呼气方向到目标%4, 内径%5mm, 理论%6mm, 下发%7mm, 修正%8, 线性%9/%10mm, 速度%11rpm")
                             .arg(volumeLiters, 0, 'f', 3)
                             .arg(startPosition)
                             .arg(currentPosition)
                             .arg(targetPosition)
                             .arg(diameterMm, 0, 'f', 2)
                             .arg(requestedDistanceMm, 0, 'f', 2)
                             .arg(distanceMm, 0, 'f', 2)
                             .arg(volumeTravelCorrectionFactor, 0, 'f', 4)
                             .arg(volumeTravelLinearSlope, 0, 'f', 4)
                             .arg(volumeTravelLinearOffsetMm, 0, 'f', 2)
                             .arg(boundedSpeedRpm));

    auto driveToPosition = [&](int32_t fromPosition, int32_t target, const QString &stageName, int timeoutMs, int stopToleranceUnits, int maxSpeedRpm, bool allowDriveSoftwareLimitRun) {
        const int direction = (target >= fromPosition) ? 1 : -1;
        const qint64 totalTravelUnits = qMax<qint64>(1, qAbs(static_cast<qint64>(target) - static_cast<qint64>(fromPosition)));
        if (std::abs(target - fromPosition) <= stopToleranceUnits) {
            emit calibrationLogAdded(QString("%1: 已在目标附近，当前位置%2，目标%3")
                                     .arg(stageName)
                                     .arg(fromPosition)
                                     .arg(target));
            setVolumeCalibrationProgress(1.0);
            return true;
        }
        if (!allowDriveSoftwareLimitRun && !isWithinConfiguredLimits(target)) {
            emit calibrationLogAdded(QString("%1失败: 目标位置%2超出配置限位[%3, %4]")
                                     .arg(stageName)
                                     .arg(target)
                                     .arg(minConfiguredPosition)
                                     .arg(maxConfiguredPosition));
            return false;
        }

        if (!m_motorController->setSpeedMode()) {
            emit calibrationLogAdded(stageName + "失败: 驱动器切换速度模式失败");
            return false;
        }
        const int stageSpeed = qMin(maxSpeedRpm, 6000);
        if (!m_motorController->setMotorSpeed(static_cast<int16_t>(direction * stageSpeed))) {
            emit calibrationLogAdded(stageName + "失败: 速度指令发送失败");
            return false;
        }
        if (!m_motorController->startTurn()) {
            emit calibrationLogAdded(stageName + "失败: 驱动器使能/启动失败");
            return false;
        }

        QElapsedTimer timer;
        timer.start();
        QElapsedTimer progressTimer;
        progressTimer.start();
        int32_t lastProgressPosition = fromPosition;
        int32_t finalPosition = fromPosition;
        int positionReadSamples = 0;
        int positionReadFailures = 0;
        qint64 maxPositionReadMs = 0;
        bool reached = false;
        bool reachedDriveSoftwareLimit = false;
        bool failed = false;

        while (m_volumeCalibrationRunning && timer.elapsed() < timeoutMs) {
            QCoreApplication::processEvents();

            QElapsedTimer readTimer;
            readTimer.start();
            const int32_t pos = m_motorController->getCurrentAbsolutePosition();
            const qint64 readMs = readTimer.elapsed();
            maxPositionReadMs = qMax(maxPositionReadMs, readMs);
            ++positionReadSamples;
            if (pos == -1) {
                ++positionReadFailures;
                failed = true;
                emit calibrationLogAdded(stageName + "失败: 运行中无法读取当前位置");
                break;
            }
            finalPosition = pos;
            const double progress = qBound(0.0,
                                           static_cast<double>(qAbs(static_cast<qint64>(pos) - static_cast<qint64>(fromPosition))) / static_cast<double>(totalTravelUnits),
                                           1.0);
            setVolumeCalibrationProgress(progress);
            QString positionError;
            if (!isAbsolutePositionUsable(pos, positionError, stopToleranceUnits, false, false)) {
                failed = true;
                emit calibrationLogAdded(stageName + "失败: " + positionError);
                break;
            }

            const bool nearConfiguredLimit = (direction > 0 && hasPositiveLimit && pos >= configuredPositiveLimit - stopToleranceUnits)
                                             || (direction < 0 && hasNegativeLimit && pos <= configuredNegativeLimit + stopToleranceUnits);
            if (allowDriveSoftwareLimitRun && nearConfiguredLimit) {
                reached = true;
                reachedDriveSoftwareLimit = true;
                break;
            }

            if (std::abs(pos - lastProgressPosition) >= qMax(200, stopToleranceUnits / 8)) {
                lastProgressPosition = pos;
                progressTimer.restart();
            } else if (progressTimer.elapsed() > 1500) {
                failed = true;
                emit calibrationLogAdded(QString("%1失败: 位置读数长时间无有效变化，已停止以避免撞限位")
                                         .arg(stageName));
                break;
            }

            const int signedRemaining = (target - pos) * direction;
            if (signedRemaining <= stopToleranceUnits) {
                reached = true;
                break;
            }

            if (nearConfiguredLimit) {
                failed = true;
                emit calibrationLogAdded(direction > 0
                                             ? stageName + "失败: 已接近配置正向限位，提前停止"
                                             : stageName + "失败: 已接近配置反向限位，提前停止");
                break;
            }

            QThread::msleep(static_cast<unsigned long>(volumePositionReadIntervalMs));
        }

        m_motorController->setMotorSpeed(0);
        QThread::msleep(50);
        m_motorController->disableMotor();

        qDebug().noquote()
            << QString("VolumePositionReadSummary stage=%1 result=%2 samples=%3 failures=%4 maxReadMs=%5 readIntervalMs=%6 target=%7 finalPosition=%8 finalError=%9 durationMs=%10")
                   .arg(stageName)
                   .arg(reached ? QStringLiteral("reached") : (failed ? QStringLiteral("failed") : QStringLiteral("timeout")))
                   .arg(positionReadSamples)
                   .arg(positionReadFailures)
                   .arg(maxPositionReadMs)
                   .arg(volumePositionReadIntervalMs)
                   .arg(target)
                   .arg(finalPosition)
                   .arg(std::abs(target - finalPosition))
                   .arg(timer.elapsed());

        if (reached) {
            setVolumeCalibrationProgress(1.0);
            if (reachedDriveSoftwareLimit) {
                emit calibrationLogAdded(QString("%1完成: 已运行到驱动器软件限位附近，目标%2")
                                         .arg(stageName)
                                         .arg(target));
            } else {
                emit calibrationLogAdded(QString("%1完成: 目标%2, 误差<=%3编码器单位")
                                         .arg(stageName)
                                         .arg(target)
                                         .arg(stopToleranceUnits));
            }
            return true;
        }
        if (!failed) {
            emit calibrationLogAdded(QString("%1失败: %2ms超时未到位")
                                     .arg(stageName)
                                     .arg(timeoutMs));
        }
        return false;
    };

    if (!m_volumeCalibrationRunning) {
        finishVolumeCalibration();
        return;
    }

    driveToPosition(currentPosition,
                    targetPosition,
                    runToDriveSoftwareLimit ? QStringLiteral("容积校准推进到软件限位") : QStringLiteral("容积校准推进"),
                    moveTimeoutMs,
                    targetToleranceUnits,
                    coarseSpeed,
                    runToDriveSoftwareLimit);
    finishVolumeCalibration();
}

void AppController::requestCalibration(int speedRpm)
{
    qDebug() << "QML Request volume reset (requestCalibration), speed:" << speedRpm;
    m_currentTime = 0.0;
    emit currentTimeChanged(m_currentTime);

    if (m_volumeCalibrationRunning) {
        emit calibrationLogAdded("复位失败: 容积校准运行中");
        return;
    }

    autoConnectMotor();
    if (!m_motorController) {
        emit calibrationLogAdded("复位失败: 电机控制器不可用");
        return;
    }

    int32_t startPosition = 0;
    QString errorMessage;
    if (!readConfiguredVolumeStartPosition(startPosition, errorMessage)) {
        emit calibrationLogAdded("复位失败: " + errorMessage);
        return;
    }

    requestResetToPosition(startPosition, "容积复位", speedRpm);
}

void AppController::requestCurveCalibration(int speedRpm)
{
    qDebug() << "QML Request curve reset (requestCurveCalibration), speed:" << speedRpm;
    m_currentTime = 0.0;
    emit currentTimeChanged(m_currentTime);

    if (m_volumeCalibrationRunning) {
        emit calibrationLogAdded("复位失败: 容积校准运行中");
        return;
    }

    autoConnectMotor();
    if (!m_motorController) {
        emit calibrationLogAdded("复位失败: 电机控制器不可用");
        return;
    }

    int32_t resetPosition = 0;
    QString errorMessage;
    if (!readConfiguredCurveResetPosition(resetPosition, errorMessage)) {
        emit calibrationLogAdded("曲线复位失败: " + errorMessage);
        return;
    }

    requestResetToPosition(resetPosition, "曲线复位", speedRpm);
}

void AppController::requestSelectedCurveCalibration(int type, int param, int speedRpm)
{
    qDebug() << "QML Request selected curve reset, type:" << type << "param:" << param << "speed:" << speedRpm;
    m_currentTime = 0.0;
    emit currentTimeChanged(m_currentTime);

    if (m_volumeCalibrationRunning) {
        emit calibrationLogAdded("复位失败: 容积校准运行中");
        return;
    }

    autoConnectMotor();
    if (!m_motorController) {
        emit calibrationLogAdded("复位失败: 电机控制器不可用");
        return;
    }

    int32_t resetPosition = 0;
    QString message;
    if (calculateSelectedCurveResetPosition(type, param, resetPosition, message)) {
        if (!message.isEmpty()) {
            emit calibrationLogAdded(message);
        }
        requestResetToPosition(resetPosition, QString("曲线%1-%2复位").arg(type).arg(param), speedRpm);
        return;
    }

    emit calibrationLogAdded(QString("曲线动态复位点计算失败: %1，使用配置复位点").arg(message));
    requestCurveCalibration(speedRpm);
}

void AppController::requestManualMVVCalibration(double tidalVolumeLiters, double averageFlowLps, int cycleCount, int speedRpm)
{
    setManualMvvParams(tidalVolumeLiters, averageFlowLps, cycleCount);
    qDebug() << "QML request manual MVV reset:"
             << "volume=" << m_manualMvvParams.tidalVolumeLiters
             << "speed=" << m_manualMvvParams.averageFlowLps
             << "cycles=" << m_manualMvvParams.cycleCount
             << "speedRpm=" << speedRpm;
    requestSelectedCurveCalibration(MVV_SIM_TYPE, MVV_MANUAL_PARAM, speedRpm);
}

void AppController::requestResetToPosition(int32_t targetPosition, const QString &resetName, int speedRpm)
{
    if (m_resetMotionInProgress) {
        qWarning() << resetName << "ignored: reset motion already in progress";
        emit calibrationLogAdded("复位失败: 上一次复位尚未完成");
        return;
    }
    if (m_simTimer && m_simTimer->isActive()) {
        emit calibrationLogAdded(resetName + ": 先停止当前曲线运行");
        stopMotor();
    }

    struct ResetMotionGuard {
        bool &flag;
        explicit ResetMotionGuard(bool &value) : flag(value) { flag = true; }
        ~ResetMotionGuard() { flag = false; }
    } resetGuard(m_resetMotionInProgress);
    setCurveStartResetInProgress(true);
    QCoreApplication::processEvents();

    const QString configPath = "/config.ini";
    bool encoderUnitsOk = false;
    double encoderUnitsPerMm = getConfigItem(configPath, "Calibration", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    if (!encoderUnitsOk || encoderUnitsPerMm <= 0.0) {
        encoderUnitsPerMm = getConfigItem(configPath, "System", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    }
    bool volumeCorrectionOk = false;
    const double configuredVolumeCorrectionFactor = getConfigItem(configPath, "Calibration", "volume_travel_correction_factor").toDouble(&volumeCorrectionOk);
    const double volumeTravelCorrectionFactor = qBound(MIN_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                       (volumeCorrectionOk && configuredVolumeCorrectionFactor > 0.0) ? configuredVolumeCorrectionFactor : DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                       MAX_VOLUME_TRAVEL_CORRECTION_FACTOR);
    const double unitsPerMm = (encoderUnitsOk && encoderUnitsPerMm > 0.0 ? encoderUnitsPerMm : 653.8816) * volumeTravelCorrectionFactor;
    bool curveStartToleranceOk = false;
    const double configuredCurveStartToleranceMm = getConfigItem(configPath, "Calibration", "curve_start_reset_tolerance_mm").toDouble(&curveStartToleranceOk);
    const double curveStartResetToleranceMm = qBound(MIN_CURVE_START_RESET_TOLERANCE_MM,
                                                     (curveStartToleranceOk && configuredCurveStartToleranceMm > 0.0) ? configuredCurveStartToleranceMm : DEFAULT_CURVE_START_RESET_TOLERANCE_MM,
                                                     MAX_CURVE_START_RESET_TOLERANCE_MM);
    bool volumeResetToleranceOk = false;
    const double configuredVolumeResetToleranceMm = getConfigItem(configPath, "Calibration", "volume_start_prompt_tolerance_mm").toDouble(&volumeResetToleranceOk);
    const double volumeResetToleranceMm = qBound(MIN_VOLUME_START_PROMPT_TOLERANCE_MM,
                                                 (volumeResetToleranceOk && configuredVolumeResetToleranceMm > 0.0)
                                                     ? configuredVolumeResetToleranceMm
                                                     : DEFAULT_VOLUME_START_PROMPT_TOLERANCE_MM,
                                                 MAX_VOLUME_START_PROMPT_TOLERANCE_MM);
    const double resetToleranceMm = resetName.contains(QStringLiteral("容积复位"))
        ? qMin(curveStartResetToleranceMm, volumeResetToleranceMm)
        : curveStartResetToleranceMm;
    const int toleranceUnits = qMax(100, static_cast<int>(std::lround(resetToleranceMm * unitsPerMm)));

    bool speedOk = false;
    const int configuredSpeed = getConfigItem(configPath, "Calibration", "volume_position_speed_rpm").toInt(&speedOk);
    const int requestedSpeed = speedRpm > 0 ? speedRpm : (speedOk && configuredSpeed > 0 ? configuredSpeed : DEFAULT_VOLUME_POSITION_SPEED_RPM);
    const bool isVolumeReset = resetName.contains(QStringLiteral("容积复位"));
    const int resetSpeed = isVolumeReset ? qMin(requestedSpeed, 6000) : qBound(20, requestedSpeed, 6000);
    emit calibrationLogAdded(QString("%1速度: %2 rpm").arg(resetName).arg(resetSpeed));

    m_motorController->stopMotorMonitoring();
    if (!recoverFromActiveLimitForReset(resetName, resetSpeed, toleranceUnits)) {
        m_motorController->startMotorMonitoring();
        setCurveStartResetInProgress(false);
        return;
    }

    int32_t currentPosition = 0;
    QString currentPositionError;
    if (!readStableAbsolutePosition(resetName + "超时计算", currentPosition, currentPositionError, toleranceUnits, false)) {
        emit calibrationLogAdded("复位失败: " + currentPositionError);
        m_motorController->startMotorMonitoring();
        setCurveStartResetInProgress(false);
        return;
    }

    bool screwLeadOk = false;
    const double configuredScrewLeadMm = getConfigItem(configPath, "Calibration", "screw_lead_mm").toDouble(&screwLeadOk);
    const double screwLeadMm = (screwLeadOk && configuredScrewLeadMm > 0.0) ? configuredScrewLeadMm : DEFAULT_SCREW_LEAD_MM;
    bool reductionRatioOk = false;
    const double configuredReductionRatio = getConfigItem(configPath, "Calibration", "total_reduction_ratio").toDouble(&reductionRatioOk);
    const double reductionRatio = (reductionRatioOk && configuredReductionRatio > 0.0) ? configuredReductionRatio : DEFAULT_TOTAL_REDUCTION_RATIO;
    const double resetDistanceMm = std::abs(static_cast<double>(currentPosition - targetPosition)) / qMax(1.0, unitsPerMm);
    const double estimatedMotorRevolutions = resetDistanceMm / screwLeadMm * reductionRatio;
    const int resetTimeoutMs = qMax(30000, static_cast<int>(std::ceil((estimatedMotorRevolutions / qMax(1, resetSpeed)) * 60.0 * 1000.0 + 10000.0)));
    qDebug() << resetName << "dynamic timeout:"
             << "current=" << currentPosition
             << "target=" << targetPosition
             << "distanceMm=" << resetDistanceMm
             << "speedRpm=" << resetSpeed
             << "timeoutMs=" << resetTimeoutMs;
    emit calibrationLogAdded(QString("%1超时保护: %2秒").arg(resetName).arg(resetTimeoutMs / 1000));

    moveMotorToAbsolutePosition(targetPosition, resetName + "到目标位", resetSpeed, resetTimeoutMs, toleranceUnits);
    m_motorController->startMotorMonitoring();
    setCurveStartResetInProgress(false);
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
    const QString configPath = "/config.ini";
    const double encoderUnitsPerMm = readEffectiveEncoderUnitsPerMm(configPath);
    const double volumeTravelCorrectionFactor = readVolumeTravelCorrectionFactorFromConfig(configPath);
    const double marginMm = readVolumeStartLimitMarginMm(configPath);
    const qint64 volumeStartTarget = calculateVolumeStartTargetFromLimits(positiveLimit,
                                                                          negativeLimit,
                                                                          encoderUnitsPerMm,
                                                                          volumeTravelCorrectionFactor,
                                                                          marginMm);
    setConfigItem("/config.ini", "Calibration", "pos_limit", QString::number(positiveLimit));
    setConfigItem("/config.ini", "Calibration", "neg_limit", QString::number(negativeLimit));
    setConfigItem("/config.ini", "Calibration", "reset_pos", QString::number(resetTarget));
    setConfigItem("/config.ini", "Calibration", "volume_start_pos", QString::number(volumeStartTarget));

    emit calibrationLogAdded(QString("自动标定结果已保存: pos=%1, neg=%2, reset=%3, volumeStart=正向限位留余量%4")
                                  .arg(positiveLimit)
                                  .arg(negativeLimit)
                                  .arg(resetTarget)
                                  .arg(volumeStartTarget));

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
    int32_t minLimit = 0;
    int32_t maxLimit = 0;
    if (readConfiguredPositionLimits(minLimit, maxLimit)) {
        return static_cast<int32_t>((static_cast<int64_t>(minLimit) + static_cast<int64_t>(maxLimit)) / 2);
    }

    bool ok = false;
    const qint64 resetPos = getConfigItem("/config.ini", "Calibration", "reset_pos").toLongLong(&ok);
    return ok ? static_cast<int32_t>(resetPos) : MIDDLE_POSITION;
}

bool AppController::readConfiguredCurveResetPosition(int32_t &resetPosition, QString &errorMessage) const
{
    const QString configPath = "/config.ini";
    int32_t minLimit = 0;
    int32_t maxLimit = 0;
    const bool hasLimits = readConfiguredPositionLimits(minLimit, maxLimit);
    if (hasLimits) {
        resetPosition = static_cast<int32_t>((static_cast<int64_t>(minLimit) + static_cast<int64_t>(maxLimit)) / 2);
        return true;
    }

    bool curveOk = false;
    const qint64 curveReset = getConfigItem(configPath, "Calibration", "curve_reset_pos").toLongLong(&curveOk);
    bool resetOk = false;
    const qint64 resetPos = getConfigItem(configPath, "Calibration", "reset_pos").toLongLong(&resetOk);
    const bool curveResetUsable = curveOk && isConfiguredPositionUsable(curveReset, hasLimits, minLimit, maxLimit);
    const bool resetPosUsable = resetOk && isConfiguredPositionUsable(resetPos, hasLimits, minLimit, maxLimit);

    if (!curveResetUsable && !hasLimits && !resetPosUsable) {
        errorMessage = "未配置有效曲线复位位置(curve_reset_pos/soft_pos_limit/soft_neg_limit/pos_limit/neg_limit/reset_pos)";
        return false;
    }

    resetPosition = selectCurveResetTarget(curveResetUsable,
                                           static_cast<int32_t>(curveReset),
                                           hasLimits,
                                           minLimit,
                                           maxLimit,
                                           resetPosUsable,
                                           static_cast<int32_t>(resetPos),
                                           MIDDLE_POSITION);
    return true;
}

bool AppController::calculateSelectedCurveResetPosition(int type, int param, int32_t &resetPosition, QString &message) const
{
    int32_t minLimit = 0;
    int32_t maxLimit = 0;
    if (!readConfiguredPositionLimits(minLimit, maxLimit)) {
        message = "未配置正反限位";
        return false;
    }

    const CurveMotionExtents extents = calculateCurveMotionExtents(type, param);
    if (extents.inhaleLiters <= 0.0 && extents.exhaleLiters <= 0.0) {
        message = "曲线位移积分无效";
        return false;
    }

    const double unitsPerLiter = readCurveResetUnitsPerLiter();
    const int guardUnits = qMax(absolutePositionGuardUnits(0),
                                static_cast<int>(std::ceil(CURVE_RESET_LIMIT_GUARD_LITERS * unitsPerLiter)));
    bool fullyFits = false;
    resetPosition = planCurveResetPosition(minLimit, maxLimit, extents, unitsPerLiter, guardUnits, &fullyFits);

    const QString configPath = "/config.ini";
    const double offsetMm = readCurveResetInhaleOffsetMm(configPath);
    if (!qFuzzyIsNull(offsetMm)) {
        bool encoderUnitsOk = false;
        double encoderUnitsPerMm = getConfigItem(configPath, "Calibration", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
        if (!encoderUnitsOk || encoderUnitsPerMm <= 0.0) {
            encoderUnitsPerMm = getConfigItem(configPath, "System", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
        }
        bool volumeCorrectionOk = false;
        const double configuredVolumeCorrectionFactor = getConfigItem(configPath, "Calibration", "volume_travel_correction_factor").toDouble(&volumeCorrectionOk);
        const double volumeTravelCorrectionFactor = qBound(MIN_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                           (volumeCorrectionOk && configuredVolumeCorrectionFactor > 0.0) ? configuredVolumeCorrectionFactor : DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                           MAX_VOLUME_TRAVEL_CORRECTION_FACTOR);
        if (encoderUnitsOk && encoderUnitsPerMm > 0.0) {
            const double unitsPerMm = encoderUnitsPerMm * volumeTravelCorrectionFactor;
            const qint64 offsetUnits = static_cast<qint64>(std::lround(offsetMm * unitsPerMm));
            resetPosition = shiftCurveResetTowardPositiveLimit(resetPosition,
                                                               minLimit,
                                                               maxLimit,
                                                               extents,
                                                               unitsPerLiter,
                                                               guardUnits,
                                                               offsetUnits,
                                                               fullyFits);
        }
    }

    message = QString("曲线%1-%2动态复位点: %3, 吸气预留%4L, 呼气预留%5L, 安全余量%6")
                  .arg(type)
                  .arg(param)
                  .arg(resetPosition)
                  .arg(extents.inhaleLiters, 0, 'f', 2)
                  .arg(extents.exhaleLiters, 0, 'f', 2)
                  .arg(guardUnits);
    if (!qFuzzyIsNull(offsetMm)) {
        message += QString("，吸气偏移%1mm").arg(offsetMm, 0, 'f', 1);
    }
    if (!fullyFits) {
        message += "，当前机械行程无法完整覆盖该曲线理论极值，已选择折中位置";
    }
    return true;
}

bool AppController::readConfiguredVolumeStartPosition(int32_t &startPosition, QString &errorMessage) const
{
    const QString configPath = "/config.ini";
    qint64 positiveLimit = 0;
    qint64 negativeLimit = 0;
    const bool hasLimits = readPreferredPositionLimitPair(positiveLimit, negativeLimit);
    const int32_t minLimit = hasLimits ? static_cast<int32_t>(qMin(positiveLimit, negativeLimit)) : 0;
    const int32_t maxLimit = hasLimits ? static_cast<int32_t>(qMax(positiveLimit, negativeLimit)) : 0;

    if (hasLimits) {
        const double encoderUnitsPerMm = readEffectiveEncoderUnitsPerMm(configPath);
        const double volumeTravelCorrectionFactor = readVolumeTravelCorrectionFactorFromConfig(configPath);
        const double marginMm = readVolumeStartLimitMarginMm(configPath);
        startPosition = static_cast<int32_t>(calculateVolumeStartTargetFromLimits(positiveLimit,
                                                                                  negativeLimit,
                                                                                  encoderUnitsPerMm,
                                                                                  volumeTravelCorrectionFactor,
                                                                                  marginMm));
        return true;
    }

    bool ok = false;
    qint64 parsed = getConfigItem(configPath, "Calibration", "volume_start_pos").toLongLong(&ok);
    ok = ok && isConfiguredPositionUsable(parsed, hasLimits, minLimit, maxLimit);
    if (!ok) {
        parsed = getConfigItem(configPath, "Calibration", "reset_pos").toLongLong(&ok);
        ok = ok && isConfiguredPositionUsable(parsed, hasLimits, minLimit, maxLimit);
    }
    if (!ok) {
        errorMessage = "未配置有效起始位置(volume_start_pos/soft_neg_limit/neg_limit/reset_pos)";
        return false;
    }

    startPosition = static_cast<int32_t>(parsed);
    return true;
}

bool AppController::readConfiguredPositionLimits(int32_t &minPosition, int32_t &maxPosition) const
{
    qint64 positiveLimit = 0;
    qint64 negativeLimit = 0;
    if (!readPreferredPositionLimitPair(positiveLimit, negativeLimit)) {
        return false;
    }

    minPosition = static_cast<int32_t>(qMin(positiveLimit, negativeLimit));
    maxPosition = static_cast<int32_t>(qMax(positiveLimit, negativeLimit));
    return true;
}

void AppController::updateDerivedLimitTargetsFromLimits(const QString &configPath,
                                                        qint64 positiveLimit,
                                                        qint64 negativeLimit,
                                                        double volumeTravelCorrectionFactor)
{
    if (positiveLimit == negativeLimit) {
        return;
    }

    const qint64 resetTarget = (positiveLimit + negativeLimit) / 2;
    setConfigItem(configPath, "Calibration", "reset_pos", QString::number(resetTarget));
    setConfigItem(configPath, "Calibration", "curve_reset_pos", QString::number(resetTarget));

    const double encoderUnitsPerMm = readEffectiveEncoderUnitsPerMm(configPath);
    const double marginMm = readVolumeStartLimitMarginMm(configPath);
    const qint64 volumeStartTarget = calculateVolumeStartTargetFromLimits(positiveLimit,
                                                                          negativeLimit,
                                                                          encoderUnitsPerMm,
                                                                          volumeTravelCorrectionFactor,
                                                                          marginMm);
    setConfigItem(configPath, "Calibration", "volume_start_pos", QString::number(volumeStartTarget));

    emit calibrationLogAdded(QString("限位已更新: reset=%1, curveReset=%2, volumeStart=软件正向限位留余量%3")
                                  .arg(resetTarget)
                                  .arg(resetTarget)
                                  .arg(volumeStartTarget));
}

int AppController::absolutePositionGuardUnits(int fallbackToleranceUnits) const
{
    bool encoderUnitsOk = false;
    double encoderUnitsPerMm = getConfigItem("/config.ini", "Calibration", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    if (!encoderUnitsOk || encoderUnitsPerMm <= 0.0) {
        encoderUnitsPerMm = getConfigItem("/config.ini", "System", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    }
    if (!encoderUnitsOk || encoderUnitsPerMm <= 0.0) {
        encoderUnitsPerMm = DEFAULT_POSITION_PULSES_PER_MOTOR_REV * DEFAULT_TOTAL_REDUCTION_RATIO / DEFAULT_SCREW_LEAD_MM;
    }

    bool volumeCorrectionOk = false;
    const double configuredVolumeCorrectionFactor = getConfigItem("/config.ini", "Calibration", "volume_travel_correction_factor").toDouble(&volumeCorrectionOk);
    const double volumeTravelCorrectionFactor = qBound(MIN_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                       (volumeCorrectionOk && configuredVolumeCorrectionFactor > 0.0) ? configuredVolumeCorrectionFactor : DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                       MAX_VOLUME_TRAVEL_CORRECTION_FACTOR);
    return qMax(qMax(1000, fallbackToleranceUnits), static_cast<int>(std::lround(ABSOLUTE_POSITION_LIMIT_GUARD_MM * encoderUnitsPerMm * volumeTravelCorrectionFactor)));
}

bool AppController::isAbsolutePositionUsable(int32_t position, QString &errorMessage, int toleranceUnits, bool rejectSuspiciousZero, bool checkHardwareLimits)
{
    if (position == -1) {
        errorMessage = "无法读取绝对位置";
        return false;
    }

    int32_t minPosition = 0;
    int32_t maxPosition = 0;
    if (!readConfiguredPositionLimits(minPosition, maxPosition)) {
        return true;
    }

    const int guardUnits = absolutePositionGuardUnits(toleranceUnits);
    if (position < minPosition - guardUnits || position > maxPosition + guardUnits) {
        errorMessage = QString("绝对位置%1超出配置限位[%2, %3]")
                           .arg(position)
                           .arg(minPosition)
                           .arg(maxPosition);
        return false;
    }

    if (rejectSuspiciousZero
        && position == 0
        && (qMax(std::abs(minPosition), std::abs(maxPosition)) > 100000)) {
        errorMessage = "绝对位置读数为0，疑似驱动器位置未初始化，禁止按0计算";
        return false;
    }

    if (checkHardwareLimits && m_motorController) {
        if (m_motorController->isPositiveLimitActive() && std::abs(maxPosition - position) > guardUnits) {
            errorMessage = QString("正向硬件限位已触发，但绝对位置%1不接近配置正向限位%2")
                               .arg(position)
                               .arg(maxPosition);
            return false;
        }
        if (m_motorController->isNegativeLimitActive() && std::abs(position - minPosition) > guardUnits) {
            errorMessage = QString("反向硬件限位已触发，但绝对位置%1不接近配置反向限位%2")
                               .arg(position)
                               .arg(minPosition);
            return false;
        }
    }

    return true;
}

bool AppController::readStableAbsolutePosition(const QString &stageName, int32_t &position, QString &errorMessage, int toleranceUnits, bool checkHardwareLimits)
{
    if (!m_motorController) {
        errorMessage = "电机控制器不可用";
        return false;
    }

    bool hasSample = false;
    int32_t minSample = 0;
    int32_t maxSample = 0;
    int32_t lastSample = 0;

    for (int i = 0; i < ABSOLUTE_POSITION_SAMPLE_COUNT; ++i) {
        const int32_t sample = m_motorController->getCurrentAbsolutePosition();
        qDebug() << stageName << "absolute position sample" << (i + 1) << "=" << sample;
        if (sample != -1) {
            if (!hasSample) {
                minSample = sample;
                maxSample = sample;
                hasSample = true;
            } else {
                minSample = qMin(minSample, sample);
                maxSample = qMax(maxSample, sample);
            }
            lastSample = sample;
        }
        if (i + 1 < ABSOLUTE_POSITION_SAMPLE_COUNT) {
            QThread::msleep(ABSOLUTE_POSITION_SAMPLE_DELAY_MS);
        }
    }

    if (!hasSample) {
        errorMessage = "无法读取绝对位置";
        return false;
    }

    if (maxSample - minSample > qMax(ABSOLUTE_POSITION_MAX_SAMPLE_SPREAD_UNITS, toleranceUnits / 4)) {
        errorMessage = QString("绝对位置采样不稳定(%1~%2)")
                           .arg(minSample)
                           .arg(maxSample);
        return false;
    }

    QString usableError;
    if (!isAbsolutePositionUsable(lastSample, usableError, toleranceUnits, true, checkHardwareLimits)) {
        errorMessage = usableError;
        return false;
    }

    position = lastSample;
    return true;
}

bool AppController::recoverFromActiveLimitForReset(const QString &resetName, int speedRpm, int toleranceUnits)
{
    if (!m_motorController) {
        emit calibrationLogAdded(resetName + "失败: 电机控制器不可用");
        return false;
    }

    const bool positiveLimitActive = m_motorController->isPositiveLimitActive();
    const bool negativeLimitActive = m_motorController->isNegativeLimitActive();
    if (!positiveLimitActive && !negativeLimitActive) {
        return true;
    }
    if (positiveLimitActive && negativeLimitActive) {
        emit calibrationLogAdded(resetName + "失败: 正反硬件限位同时触发，禁止自动复位");
        m_motorController->setMotorSpeed(0);
        m_motorController->disableMotor();
        return false;
    }

    int32_t startPosition = 0;
    QString startPositionError;
    if (!readStableAbsolutePosition(resetName + "限位退出", startPosition, startPositionError, toleranceUnits, false)) {
        emit calibrationLogAdded(resetName + "失败: " + startPositionError);
        return false;
    }

    const int releaseSpeed = qBound(20, qMin(qMax(20, speedRpm), LIMIT_RELEASE_SPEED_RPM), 300);
    const int commandSpeed = positiveLimitActive ? -releaseSpeed : releaseSpeed;
    emit calibrationLogAdded(QString("%1: 检测到%2硬件限位，先以%3rpm退出限位")
                                 .arg(resetName)
                                 .arg(positiveLimitActive ? "正向" : "反向")
                                 .arg(commandSpeed));

    m_motorController->setMotorSpeed(0);
    m_motorController->disableMotor();
    QThread::msleep(100);
    m_motorController->faultReset();

    if (!m_motorController->setSpeedMode()) {
        emit calibrationLogAdded(resetName + "失败: 限位退出时切换速度模式失败");
        return false;
    }
    if (!m_motorController->setMotorSpeed(static_cast<int16_t>(commandSpeed))) {
        emit calibrationLogAdded(resetName + "失败: 限位退出速度指令发送失败");
        return false;
    }
    if (!m_motorController->startTurn()) {
        emit calibrationLogAdded(resetName + "失败: 限位退出时驱动器启动失败");
        return false;
    }

    QElapsedTimer timer;
    timer.start();
    bool released = false;
    bool failed = false;
    int32_t lastPosition = startPosition;
    QElapsedTimer progressTimer;
    progressTimer.start();

    while (timer.elapsed() < LIMIT_RELEASE_TIMEOUT_MS) {
        QCoreApplication::processEvents();

        const bool stillBlocked = positiveLimitActive
                                      ? m_motorController->isPositiveLimitActive()
                                      : m_motorController->isNegativeLimitActive();
        const bool oppositeBlocked = positiveLimitActive
                                         ? m_motorController->isNegativeLimitActive()
                                         : m_motorController->isPositiveLimitActive();
        if (!stillBlocked) {
            released = true;
            break;
        }
        if (oppositeBlocked) {
            failed = true;
            emit calibrationLogAdded(resetName + "失败: 限位退出时触发另一侧硬件限位");
            break;
        }

        const int32_t currentPosition = m_motorController->getCurrentAbsolutePosition();
        if (currentPosition == -1) {
            failed = true;
            emit calibrationLogAdded(resetName + "失败: 限位退出时无法读取当前位置");
            break;
        }
        if (std::abs(currentPosition - lastPosition) >= qMax(200, toleranceUnits / 8)) {
            lastPosition = currentPosition;
            progressTimer.restart();
        } else if (progressTimer.elapsed() > 1500) {
            failed = true;
            emit calibrationLogAdded(resetName + "失败: 限位退出时位置无有效变化");
            break;
        }

        QThread::msleep(LIMIT_RELEASE_POLL_MS);
    }

    m_motorController->setMotorSpeed(0);
    QThread::msleep(50);
    m_motorController->disableMotor();

    if (released) {
        const int32_t endPosition = m_motorController->getCurrentAbsolutePosition();
        emit calibrationLogAdded(QString("%1: 限位已释放，位置%2 -> %3")
                                     .arg(resetName)
                                     .arg(startPosition)
                                     .arg(endPosition));
        return true;
    }
    if (!failed) {
        emit calibrationLogAdded(resetName + "失败: 限位退出超时");
    }
    return false;
}

bool AppController::moveMotorToAbsolutePosition(int32_t targetPosition, const QString &stageName, int speedRpm, int timeoutMs, int toleranceUnits)
{
    if (!m_motorController) {
        emit calibrationLogAdded(stageName + "失败: 电机控制器不可用");
        return false;
    }

    int32_t fromPosition = 0;
    QString fromPositionError;
    if (!readStableAbsolutePosition(stageName, fromPosition, fromPositionError, toleranceUnits, false)) {
        emit calibrationLogAdded(stageName + "失败: " + fromPositionError);
        return false;
    }

    const int direction = (targetPosition >= fromPosition) ? 1 : -1;
    qDebug() << stageName << "position check:"
             << "current=" << fromPosition
             << "target=" << targetPosition
             << "diff=" << std::abs(targetPosition - fromPosition)
             << "tolerance=" << toleranceUnits;
    if (std::abs(targetPosition - fromPosition) <= toleranceUnits) {
        emit calibrationLogAdded(QString("%1: 已在起点附近，当前位置%2，起点%3")
                                 .arg(stageName)
                                 .arg(fromPosition)
                                 .arg(targetPosition));
        return true;
    }

    if (!m_motorController->setSpeedMode()) {
        emit calibrationLogAdded(stageName + "失败: 驱动器切换速度模式失败");
        return false;
    }

    const int coarseSpeed = qMin(speedRpm > 0 ? speedRpm : DEFAULT_VOLUME_POSITION_SPEED_RPM, 6000);
    const int commandSpeed = direction * coarseSpeed;
    if (!m_motorController->setMotorSpeed(static_cast<int16_t>(commandSpeed))) {
        emit calibrationLogAdded(stageName + "失败: 速度指令发送失败");
        return false;
    }
    if (!m_motorController->startTurn()) {
        emit calibrationLogAdded(stageName + "失败: 驱动器使能/启动失败");
        return false;
    }

    QElapsedTimer timer;
    timer.start();
    QElapsedTimer progressTimer;
    progressTimer.start();
    int32_t lastProgressPosition = fromPosition;
    bool reached = false;
    bool failed = false;

    while (timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents();

        const int32_t position = m_motorController->getCurrentAbsolutePosition();
        if (position == -1) {
            failed = true;
            emit calibrationLogAdded(stageName + "失败: 运行中无法读取当前位置");
            break;
        }
        QString positionError;
        if (!isAbsolutePositionUsable(position, positionError, toleranceUnits, false, false)) {
            failed = true;
            emit calibrationLogAdded(stageName + "失败: " + positionError);
            break;
        }

        if (std::abs(position - lastProgressPosition) >= qMax(200, toleranceUnits / 8)) {
            lastProgressPosition = position;
            progressTimer.restart();
        } else if (progressTimer.elapsed() > 1500) {
            failed = true;
            emit calibrationLogAdded(QString("%1失败: 位置读数长时间无有效变化，已停止以避免撞限位")
                                     .arg(stageName));
            break;
        }

        const int signedRemaining = (targetPosition - position) * direction;
        if (signedRemaining <= toleranceUnits) {
            reached = true;
            break;
        }

        qint64 configuredPositiveLimit = 0;
        qint64 configuredNegativeLimit = 0;
        const bool limitsOk = readPreferredPositionLimitPair(configuredPositiveLimit, configuredNegativeLimit);
        const bool nearConfiguredLimit = limitsOk
                                         && ((direction > 0 && position >= configuredPositiveLimit - toleranceUnits)
                                             || (direction < 0 && position <= configuredNegativeLimit + toleranceUnits));
        if (nearConfiguredLimit) {
            failed = true;
            emit calibrationLogAdded(direction > 0
                                         ? stageName + "失败: 已接近配置正向限位，提前停止"
                                         : stageName + "失败: 已接近配置反向限位，提前停止");
            break;
        }

        const bool blockingLimitActive = direction > 0
                                             ? m_motorController->isPositiveLimitActive()
                                             : m_motorController->isNegativeLimitActive();
        if (blockingLimitActive) {
            qint64 configuredPositiveLimit = 0;
            qint64 configuredNegativeLimit = 0;
            const bool limitsOk = readPreferredPositionLimitPair(configuredPositiveLimit, configuredNegativeLimit);
            const bool volumeResetReachedPositiveHardwareLimit = direction > 0
                                                                 && stageName.contains(QStringLiteral("容积复位"))
                                                                 && limitsOk
                                                                 && targetPosition == configuredPositiveLimit
                                                                 && qAbs(static_cast<qint64>(targetPosition) - static_cast<qint64>(position)) <= absolutePositionGuardUnits(toleranceUnits);
            if (volumeResetReachedPositiveHardwareLimit) {
                reached = true;
                emit calibrationLogAdded(QString("容积复位: 正向硬件限位已触发，按容积复位端完成，当前位置%1，目标%2")
                                         .arg(position)
                                         .arg(targetPosition));
                break;
            }
            failed = true;
            qWarning() << stageName << "blocking hardware limit active:"
                       << "direction=" << direction
                       << "position=" << position
                       << "target=" << targetPosition;
            emit calibrationLogAdded(direction > 0
                                         ? stageName + "失败: 检测到正向硬件限位触发"
                                         : stageName + "失败: 检测到反向硬件限位触发");
            break;
        }

        QThread::msleep(20);
    }

    m_motorController->setMotorSpeed(0);
    QThread::msleep(50);
    m_motorController->disableMotor();

    if (reached) {
        emit calibrationLogAdded(QString("%1完成: 起点%2, 误差<=%3编码器单位")
                                 .arg(stageName)
                                 .arg(targetPosition)
                                 .arg(toleranceUnits));
        return true;
    }
    if (!failed) {
        emit calibrationLogAdded(QString("%1失败: %2ms超时未到位")
                                 .arg(stageName)
                                 .arg(timeoutMs));
    }
    return false;
}

bool AppController::ensureCurveResetPositionBeforeStart(int type, int param)
{
    if (m_resetMotionInProgress) {
        emit calibrationLogAdded("曲线启动失败: 复位动作尚未完成");
        return false;
    }

    autoConnectMotor();
    if (!m_motorController || !m_motorController->isConnected()) {
        emit calibrationLogAdded("曲线启动失败: 电机控制器未连接，无法检查复位位置");
        return false;
    }

    int32_t resetPosition = 0;
    QString resetMessage;
    if (!calculateSelectedCurveResetPosition(type, param, resetPosition, resetMessage)) {
        QString fallbackError;
        if (!readConfiguredCurveResetPosition(resetPosition, fallbackError)) {
            emit calibrationLogAdded(QString("曲线启动失败: 未能计算复位位置，%1，%2")
                                         .arg(resetMessage)
                                         .arg(fallbackError));
            return false;
        }
        emit calibrationLogAdded(QString("曲线%1-%2动态复位点计算失败: %3，使用配置复位点%4")
                                     .arg(type)
                                     .arg(param)
                                     .arg(resetMessage)
                                     .arg(resetPosition));
    }
    if (!resetMessage.isEmpty()) {
        qDebug().noquote() << resetMessage;
        emit calibrationLogAdded(resetMessage);
    }

    const QString configPath = "/config.ini";
    bool encoderUnitsOk = false;
    double encoderUnitsPerMm = getConfigItem(configPath, "Calibration", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    if (!encoderUnitsOk || encoderUnitsPerMm <= 0.0) {
        encoderUnitsPerMm = getConfigItem(configPath, "System", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    }
    bool volumeCorrectionOk = false;
    const double configuredVolumeCorrectionFactor = getConfigItem(configPath, "Calibration", "volume_travel_correction_factor").toDouble(&volumeCorrectionOk);
    const double volumeTravelCorrectionFactor = qBound(MIN_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                       (volumeCorrectionOk && configuredVolumeCorrectionFactor > 0.0) ? configuredVolumeCorrectionFactor : DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                       MAX_VOLUME_TRAVEL_CORRECTION_FACTOR);
    const double unitsPerMm = (encoderUnitsOk && encoderUnitsPerMm > 0.0 ? encoderUnitsPerMm : 653.8816) * volumeTravelCorrectionFactor;
    bool curveStartToleranceOk = false;
    const double configuredCurveStartToleranceMm = getConfigItem(configPath, "Calibration", "curve_start_reset_tolerance_mm").toDouble(&curveStartToleranceOk);
    const double curveStartResetToleranceMm = qBound(MIN_CURVE_START_RESET_TOLERANCE_MM,
                                                     (curveStartToleranceOk && configuredCurveStartToleranceMm > 0.0) ? configuredCurveStartToleranceMm : DEFAULT_CURVE_START_RESET_TOLERANCE_MM,
                                                     MAX_CURVE_START_RESET_TOLERANCE_MM);
    const double autoStartResetToleranceMm = qMax(curveStartResetToleranceMm, CURVE_START_AUTO_RESET_MIN_ACCEPT_MM);
    const int toleranceUnits = qMax(100, static_cast<int>(std::lround(autoStartResetToleranceMm * unitsPerMm)));

    int32_t currentPosition = 0;
    QString currentPositionError;
    m_motorController->stopMotorMonitoring();
    if (!readStableAbsolutePosition(QString("曲线%1-%2启动复位检查").arg(type).arg(param),
                                    currentPosition,
                                    currentPositionError,
                                    toleranceUnits,
                                    false)) {
        m_motorController->startMotorMonitoring();
        emit calibrationLogAdded("曲线启动失败: " + currentPositionError);
        return false;
    }

    const int32_t positionError = std::abs(resetPosition - currentPosition);
    if (positionError <= toleranceUnits) {
        emit calibrationLogAdded(QString("曲线%1-%2启动检查: 已在复位位置，误差%3")
                                     .arg(type)
                                     .arg(param)
                                     .arg(positionError));
        return true;
    }

    bool speedOk = false;
    const int configuredSpeed = getConfigItem(configPath, "Calibration", "volume_position_speed_rpm").toInt(&speedOk);
    const int resetSpeed = qBound(20,
                                  (speedOk && configuredSpeed > 0) ? configuredSpeed : DEFAULT_VOLUME_POSITION_SPEED_RPM,
                                  6000);

    bool screwLeadOk = false;
    const double configuredScrewLeadMm = getConfigItem(configPath, "Calibration", "screw_lead_mm").toDouble(&screwLeadOk);
    const double screwLeadMm = (screwLeadOk && configuredScrewLeadMm > 0.0) ? configuredScrewLeadMm : DEFAULT_SCREW_LEAD_MM;
    bool reductionRatioOk = false;
    const double configuredReductionRatio = getConfigItem(configPath, "Calibration", "total_reduction_ratio").toDouble(&reductionRatioOk);
    const double reductionRatio = (reductionRatioOk && configuredReductionRatio > 0.0) ? configuredReductionRatio : DEFAULT_TOTAL_REDUCTION_RATIO;
    const double resetDistanceMm = static_cast<double>(positionError) / qMax(1.0, unitsPerMm);
    const double estimatedMotorRevolutions = resetDistanceMm / screwLeadMm * reductionRatio;
    const int resetTimeoutMs = qMax(30000, static_cast<int>(std::ceil((estimatedMotorRevolutions / qMax(1, resetSpeed)) * 60.0 * 1000.0 + 10000.0)));

    struct ResetMotionGuard {
        bool &flag;
        explicit ResetMotionGuard(bool &value) : flag(value) { flag = true; }
        ~ResetMotionGuard() { flag = false; }
    } resetGuard(m_resetMotionInProgress);

    emit calibrationLogAdded(QString("曲线%1-%2启动前自动复位: 当前%3，目标%4，速度%5 rpm")
                                 .arg(type)
                                 .arg(param)
                                 .arg(currentPosition)
                                 .arg(resetPosition)
                                 .arg(resetSpeed));
    setCurveStartResetInProgress(true);
    QCoreApplication::processEvents();

    bool reached = false;
    int32_t finalPosition = currentPosition;
    int finalError = positionError;
    for (int attempt = 0; attempt < CURVE_RESET_CONFIRM_MAX_ATTEMPTS; ++attempt) {
        const bool correctionAttempt = attempt > 0;
        const int attemptSpeed = correctionAttempt
                                     ? qMin(resetSpeed, CURVE_RESET_CONFIRM_SPEED_RPM)
                                     : resetSpeed;
        const QString stageName = correctionAttempt
                                      ? QString("曲线%1-%2启动前自动复位二次校正%3").arg(type).arg(param).arg(attempt)
                                      : QString("曲线%1-%2启动前自动复位").arg(type).arg(param);
        const bool moveReached = moveMotorToAbsolutePosition(resetPosition,
                                                             stageName,
                                                             attemptSpeed,
                                                             resetTimeoutMs,
                                                             toleranceUnits);
        if (!moveReached) {
            break;
        }

        QString finalPositionError;
        if (!readStableAbsolutePosition("曲线启动复位完成确认",
                                        finalPosition,
                                        finalPositionError,
                                        toleranceUnits,
                                        false)) {
            emit calibrationLogAdded("曲线启动失败: " + finalPositionError);
            break;
        }

        finalError = std::abs(resetPosition - finalPosition);
        qDebug() << "Curve reset final position:"
                 << "type=" << type
                 << "param=" << param
                 << "attempt=" << (attempt + 1)
                 << "target=" << resetPosition
                 << "final=" << finalPosition
                 << "finalError=" << finalError
                 << "tolerance=" << toleranceUnits;
        if (finalError <= toleranceUnits) {
            reached = true;
            break;
        }

        emit calibrationLogAdded(QString("曲线%1-%2启动前自动复位最终误差%3，超过启动接受范围")
                                     .arg(type)
                                     .arg(param)
                                     .arg(finalError));
    }

    if (!reached) {
        setCurveStartResetInProgress(false);
        m_motorController->startMotorMonitoring();
        emit calibrationLogAdded(QString("曲线启动失败: 自动复位最终误差%1，已取消运行").arg(finalError));
        return false;
    }

    bool settleOk = false;
    const int configuredSettleMs = getConfigItem(configPath, "Calibration", "curve_start_post_reset_settle_ms").toInt(&settleOk);
    const int settleMs = qBound(MIN_CURVE_START_POST_RESET_SETTLE_MS,
                                (settleOk && configuredSettleMs >= 0)
                                    ? configuredSettleMs
                                    : DEFAULT_CURVE_START_POST_RESET_SETTLE_MS,
                                MAX_CURVE_START_POST_RESET_SETTLE_MS);
    if (settleMs > 0) {
        emit calibrationLogAdded(QString("曲线%1-%2启动前自动复位完成，等待%3ms稳定")
                                     .arg(type)
                                     .arg(param)
                                     .arg(settleMs));
        qDebug() << "Curve start post-reset settle:"
                 << "type=" << type
                 << "param=" << param
                 << "settleMs=" << settleMs
                 << "finalError=" << finalError;
        QElapsedTimer settleTimer;
        settleTimer.start();
        while (settleTimer.elapsed() < settleMs) {
            QCoreApplication::processEvents();
            const int remainingMs = settleMs - static_cast<int>(settleTimer.elapsed());
            if (remainingMs <= 0) {
                break;
            }
            QThread::msleep(static_cast<unsigned long>(qMin(50, remainingMs)));
        }
    }

    setCurveStartResetInProgress(false);

    emit calibrationLogAdded(QString("曲线%1-%2启动前自动复位完成，最终误差%3，开始曲线运行")
                                 .arg(type)
                                 .arg(param)
                                 .arg(finalError));
    return true;
}

void AppController::setCurveStartResetInProgress(bool inProgress)
{
    if (m_curveStartResetInProgress == inProgress) {
        return;
    }
    m_curveStartResetInProgress = inProgress;
    emit curveStartResetInProgressChanged(inProgress);
}

bool AppController::moveMotorToReverseLimitBeforeActuatorRetract()
{
    if (m_resetMotionInProgress) {
        qWarning() << "actuator retract pre-move ignored: reset motion in progress";
        emit calibrationLogAdded("推杆收缩失败: 电机复位动作尚未完成");
        return false;
    }

    if (m_simTimer && m_simTimer->isActive()) {
        emit calibrationLogAdded("推杆收缩前先停止当前曲线运行");
        stopMotor();
    }

    autoConnectMotor();
    if (!m_motorController || !m_motorController->isConnected()) {
        emit calibrationLogAdded("推杆收缩失败: 电机控制器未连接，无法先退到后退限位");
        return false;
    }

    if (m_motorController->isPositiveLimitActive() && m_motorController->isNegativeLimitActive()) {
        emit calibrationLogAdded("推杆收缩失败: 正反硬件限位同时触发");
        return false;
    }
    if (m_motorController->isNegativeLimitActive()) {
        emit calibrationLogAdded("推杆收缩前检查: 电机已在后退硬件限位");
        return true;
    }

    qint64 configuredPositiveLimit = 0;
    qint64 configuredNegativeLimit = 0;
    if (!readPreferredPositionLimitPair(configuredPositiveLimit, configuredNegativeLimit)) {
        emit calibrationLogAdded("推杆收缩失败: 未配置有效后退软件限位/硬件限位(soft_neg_limit/neg_limit)");
        return false;
    }

    bool encoderUnitsOk = false;
    double encoderUnitsPerMm = getConfigItem("/config.ini", "Calibration", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    if (!encoderUnitsOk || encoderUnitsPerMm <= 0.0) {
        encoderUnitsPerMm = getConfigItem("/config.ini", "System", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    }

    bool volumeCorrectionOk = false;
    const double configuredVolumeCorrectionFactor = getConfigItem("/config.ini", "Calibration", "volume_travel_correction_factor").toDouble(&volumeCorrectionOk);
    const double volumeTravelCorrectionFactor = qBound(MIN_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                       (volumeCorrectionOk && configuredVolumeCorrectionFactor > 0.0) ? configuredVolumeCorrectionFactor : DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                       MAX_VOLUME_TRAVEL_CORRECTION_FACTOR);
    const double unitsPerMm = (encoderUnitsOk && encoderUnitsPerMm > 0.0 ? encoderUnitsPerMm : 653.8816) * volumeTravelCorrectionFactor;
    const int toleranceUnits = qMax(100, static_cast<int>(std::lround(VOLUME_START_DEADBAND_MM * unitsPerMm)));

    bool speedOk = false;
    const int configuredSpeed = getConfigItem("/config.ini", "Calibration", "volume_position_speed_rpm").toInt(&speedOk);
    const int retractPrepareSpeed = qBound(20, (speedOk && configuredSpeed > 0) ? configuredSpeed : DEFAULT_VOLUME_POSITION_SPEED_RPM, 6000);

    int32_t currentPosition = 0;
    QString currentPositionError;
    if (!readStableAbsolutePosition("推杆收缩前位置检查", currentPosition, currentPositionError, toleranceUnits, false)) {
        emit calibrationLogAdded("推杆收缩失败: " + currentPositionError);
        return false;
    }

    bool screwLeadOk = false;
    const double configuredScrewLeadMm = getConfigItem("/config.ini", "Calibration", "screw_lead_mm").toDouble(&screwLeadOk);
    const double screwLeadMm = (screwLeadOk && configuredScrewLeadMm > 0.0) ? configuredScrewLeadMm : DEFAULT_SCREW_LEAD_MM;
    bool reductionRatioOk = false;
    const double configuredReductionRatio = getConfigItem("/config.ini", "Calibration", "total_reduction_ratio").toDouble(&reductionRatioOk);
    const double reductionRatio = (reductionRatioOk && configuredReductionRatio > 0.0) ? configuredReductionRatio : DEFAULT_TOTAL_REDUCTION_RATIO;
    const double moveDistanceMm = std::abs(static_cast<double>(currentPosition - configuredNegativeLimit)) / qMax(1.0, unitsPerMm);
    const double estimatedMotorRevolutions = moveDistanceMm / screwLeadMm * reductionRatio;
    const int timeoutMs = qMax(30000, static_cast<int>(std::ceil((estimatedMotorRevolutions / qMax(1, retractPrepareSpeed)) * 60.0 * 1000.0 + 10000.0)));

    struct ResetMotionGuard {
        bool &flag;
        explicit ResetMotionGuard(bool &value) : flag(value) { flag = true; }
        ~ResetMotionGuard() { flag = false; }
    } resetGuard(m_resetMotionInProgress);

    emit calibrationLogAdded(QString("推杆收缩前: 电机先退到后退软件限位%1，速度%2 rpm")
                                 .arg(configuredNegativeLimit)
                                 .arg(retractPrepareSpeed));
    m_motorController->stopMotorMonitoring();
    const bool reached = moveMotorToAbsolutePosition(static_cast<int32_t>(configuredNegativeLimit),
                                                     "推杆收缩前退到后退软件限位",
                                                     retractPrepareSpeed,
                                                     timeoutMs,
                                                     toleranceUnits);
    m_motorController->startMotorMonitoring();

    if (reached) {
        return true;
    }
    if (m_motorController->isNegativeLimitActive()) {
        emit calibrationLogAdded("推杆收缩前: 已检测到后退硬件限位，允许收缩推杆");
        return true;
    }

    emit calibrationLogAdded("推杆收缩失败: 电机未能退到后退软件限位，已取消推杆收缩");
    return false;
}

bool AppController::shouldUseATS26HardcodedControl() const
{
    const int curveIndex = m_currentWaveIndex + 1;
    return shouldUseATS26HardcodedCurve(m_currentSimType,
                                        curveIndex,
                                        ATS26HardcodedCurves::instance()->hasCurve(curveIndex));
}

void AppController::executeATS26HardcodedFlowTimeControl(qint64 nowMs)
{
    const int curveIndex = m_currentWaveIndex + 1;
    const double targetFlow = ATS26HardcodedCurves::instance()->getFlow(curveIndex, m_currentTime);
    m_currentTargetFlow = targetFlow;
    const double displayTargetFlow = applyPefCorrection(targetFlow);
    const double conditionedDisplayFlow = applyPefPeakConditioning(displayTargetFlow);
    const double correctedTargetFlow = applyCurveSpeedTravelCorrection(conditionedDisplayFlow);
    uint16_t oneSpeedValue = m_motorController ? m_motorController->getOneSpeedValue() : 0;
    if (oneSpeedValue == 0) {
        oneSpeedValue = 543;
    }

    int32_t motorSpeedMilliRpm = calculateCurveMotorSpeedMilliRpmCommand(correctedTargetFlow, oneSpeedValue);
    const bool speedTableOverride = lookupCurvePefSpeedOverrideMilliRpm(motorSpeedMilliRpm);

    sendCurveMotorSpeedCommand(motorSpeedMilliRpm);
    const bool actualSpeedSamplingActive = m_measuredFlowTimer && m_measuredFlowTimer->isActive();
    if (!actualSpeedSamplingActive) {
        m_currentMeasuredFlow = targetFlow;
        emitCurveFlowUpdateIfDue(nowMs, false);
    }
    if (m_motorController) {
        logCurveSpeedDiagnostic(conditionedDisplayFlow, correctedTargetFlow, oneSpeedValue, motorSpeedMilliRpm);
        logCurvePeakActualSpeedDiagnostic(conditionedDisplayFlow, oneSpeedValue, motorSpeedMilliRpm);
        if (speedTableOverride && m_curveSpeedDiagSamples <= 2) {
            qDebug() << "Curve PEF speed table override active:"
                     << "type" << m_currentSimType
                     << "curve" << curveIndex
                     << "points" << m_curvePefSpeedTable.size();
        }
    }
}

int AppController::curveSpeedCommandIntervalMs() const
{
    bool ok = false;
    const int configuredInterval = getConfigItem("/config.ini", "Calibration", "curve_speed_command_interval_ms").toInt(&ok);
    return qBound(MIN_CURVE_SPEED_COMMAND_INTERVAL_MS,
                  (ok && configuredInterval > 0) ? configuredInterval : DEFAULT_CURVE_SPEED_COMMAND_INTERVAL_MS,
                  MAX_CURVE_SPEED_COMMAND_INTERVAL_MS);
}

bool AppController::sendCurveMotorSpeedCommand(int32_t motorSpeedMilliRpm)
{
    const bool peakWindowActive = m_curvePefPeakFlow > 0.0
                                  && m_conditionedTargetFlow >= m_curvePefPeakFlow * m_curvePefHoldThresholdRatio;
    const bool forcePeakCommand = m_curvePeakForceWritesRemaining > 0;
    if (!m_motorController) {
        updateCurveTimingStats(true, false, false);
        return false;
    }
    if (motorSpeedMilliRpm == m_lastCommandedSpeed && !peakWindowActive && !forcePeakCommand) {
        updateCurveTimingStats(true, false, true);
        return true;
    }

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const bool forceCommand = m_lastCurveSpeedCommandMs <= 0
                              || forcePeakCommand
                              || peakWindowActive
                              || m_lastCommandedSpeed == 0
                              || motorSpeedMilliRpm == 0
                              || ((motorSpeedMilliRpm > 0) != (m_lastCommandedSpeed > 0));
    if (!forceCommand && (nowMs - m_lastCurveSpeedCommandMs) < curveSpeedCommandIntervalMs()) {
        updateCurveTimingStats(true, false, true);
        return true;
    }

    if (!m_motorController->setMotorSpeedMilliRpm(motorSpeedMilliRpm)) {
        qWarning().noquote()
            << QString("CurveSpeedWriteFailed type=%1 curve=%2 t=%3s commandRpm=%4")
                   .arg(m_currentSimType)
                   .arg(m_currentWaveIndex + 1)
                   .arg(m_currentTime, 0, 'f', 3)
                   .arg(static_cast<double>(motorSpeedMilliRpm) / 1000.0, 0, 'f', 3);
        updateCurveTimingStats(true, true, false);
        return false;
    }

    const bool nominalDriveSpeedLimitExceeded = std::abs(motorSpeedMilliRpm) > 9000000;
    if (peakWindowActive || forcePeakCommand || nominalDriveSpeedLimitExceeded) {
        const bool shouldLogPeakCommand = m_curvePeakCommandDiagSamples < 8
                || m_lastCurvePeakCommandDiagMs <= 0
                || (nowMs - m_lastCurvePeakCommandDiagMs) >= 120;
        if (shouldLogPeakCommand) {
            m_lastCurvePeakCommandDiagMs = nowMs;
            ++m_curvePeakCommandDiagSamples;
            qDebug().noquote()
                << QString("CurvePeakCommandDiag sample=%1 type=%2 curve=%3 t=%4s targetFlow=%5L/s commandRpm=%6 exceeds9000rpm=%7 forcePeak=%8 peakWindow=%9")
                       .arg(m_curvePeakCommandDiagSamples)
                       .arg(m_currentSimType)
                       .arg(m_currentWaveIndex + 1)
                       .arg(m_currentTime, 0, 'f', 3)
                       .arg(m_conditionedTargetFlow, 0, 'f', 3)
                       .arg(static_cast<double>(motorSpeedMilliRpm) / 1000.0, 0, 'f', 3)
                       .arg(nominalDriveSpeedLimitExceeded ? "true" : "false")
                       .arg(forcePeakCommand ? "true" : "false")
                       .arg(peakWindowActive ? "true" : "false");
        }
    }

    updateCurveTimingStats(true, true, true);
    if (forcePeakCommand && m_curvePeakForceWritesRemaining > 0) {
        --m_curvePeakForceWritesRemaining;
    }
    m_lastCommandedSpeed = motorSpeedMilliRpm;
    m_lastCurveSpeedCommandMs = nowMs;
    return true;
}

void AppController::resetCurveSpeedCommandTracking()
{
    m_lastCommandedSpeed = 0;
    m_lastCurveSpeedCommandMs = 0;
    m_lastCurvePeakCommandDiagMs = 0;
    m_curvePeakCommandDiagSamples = 0;
}

void AppController::logCurveSpeedDiagnostic(double displayTargetFlow, double correctedTargetFlow, uint16_t oneSpeedValue, int32_t motorSpeedMilliRpm)
{
    if (!m_motorController) {
        return;
    }

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (m_lastCurveSpeedDiagMs > 0 && (nowMs - m_lastCurveSpeedDiagMs) < CURVE_SPEED_DIAG_INTERVAL_MS) {
        return;
    }

    m_lastCurveSpeedDiagMs = nowMs;
    ++m_curveSpeedDiagSamples;

    qDebug().noquote()
        << QString("CurveCommandDiag sample=%1 type=%2 curve=%3 t=%4s displayFlow=%5L/s commandFlow=%6L/s oneSpeed=%7 commandRpm=%8")
               .arg(m_curveSpeedDiagSamples)
               .arg(m_currentSimType)
               .arg(m_currentWaveIndex + 1)
               .arg(m_currentTime, 0, 'f', 3)
               .arg(displayTargetFlow, 0, 'f', 3)
               .arg(correctedTargetFlow, 0, 'f', 3)
               .arg(oneSpeedValue)
               .arg(static_cast<double>(motorSpeedMilliRpm) / 1000.0, 0, 'f', 3);
}

int AppController::curveUiUpdateIntervalMs() const
{
    bool ok = false;
    const int configuredInterval = getConfigItem("/config.ini", "Calibration", "curve_ui_update_interval_ms").toInt(&ok);
    return qBound(MIN_CURVE_UI_UPDATE_INTERVAL_MS,
                  (ok && configuredInterval > 0) ? configuredInterval : DEFAULT_CURVE_UI_UPDATE_INTERVAL_MS,
                  MAX_CURVE_UI_UPDATE_INTERVAL_MS);
}

void AppController::emitCurveUiUpdateIfDue(qint64 nowMs, bool force)
{
    if (force || m_lastCurveUiUpdateMs <= 0 || (nowMs - m_lastCurveUiUpdateMs) >= curveUiUpdateIntervalMs()) {
        m_lastCurveUiUpdateMs = nowMs;
        emit currentTimeChanged(m_currentTime);
    }
}

void AppController::emitCurveFlowUpdateIfDue(qint64 nowMs, bool force)
{
    if (force || m_lastCurveFlowUpdateMs <= 0 || (nowMs - m_lastCurveFlowUpdateMs) >= curveUiUpdateIntervalMs()) {
        m_lastCurveFlowUpdateMs = nowMs;
        emit flowChanged(m_currentMeasuredFlow);
        const double sampleTime = qBound(0.0, static_cast<double>(nowMs - m_simStartTime) / 1000.0, m_totalSimTime);
        emit measuredFlowSampled(sampleTime, m_currentMeasuredFlow);
    }
}

bool AppController::isCurvePeakActualSpeedDiagEnabled() const
{
    QString configured = getConfigItem("/config.ini",
                                       "Calibration",
                                       QStringLiteral("curve_peak_speed_diag_enabled_%1_%2")
                                           .arg(m_currentSimType)
                                           .arg(m_currentWaveIndex + 1)).trimmed().toLower();
    if (configured.isEmpty()) {
        configured = getConfigItem("/config.ini", "Calibration", "curve_peak_speed_diag_enabled").trimmed().toLower();
    }
    return configured == QStringLiteral("true") || configured == QStringLiteral("1")
            || configured == QStringLiteral("yes") || configured == QStringLiteral("on");
}

void AppController::resetCurvePeakActualSpeedDiagnostic()
{
    m_lastCurvePeakActualSpeedDiagMs = 0;
    m_curvePeakActualSpeedSamples = 0;
    m_curvePeakActualSpeedFailures = 0;
    m_curvePeakActualCommandRpmSum = 0.0;
    m_curvePeakActualRpmSum = 0.0;
    m_curvePeakActualMaxAbsErrorRpm = 0.0;
    m_curvePeakActualMaxReadMs = 0;
}

void AppController::logCurvePeakActualSpeedDiagnostic(double displayTargetFlow, uint16_t oneSpeedValue, int32_t motorSpeedMilliRpm)
{
    if (!isCurvePeakActualSpeedDiagEnabled()) {
        return;
    }
    if (!m_motorController || !m_motorController->isConnected() || oneSpeedValue == 0) {
        return;
    }
    if (m_curvePefPeakFlow <= 0.0
            || displayTargetFlow < m_curvePefPeakFlow * m_curvePefHoldThresholdRatio) {
        return;
    }

    bool intervalOk = false;
    const int configuredInterval = getConfigItem("/config.ini", "Calibration", "curve_peak_speed_diag_interval_ms").toInt(&intervalOk);
    const int intervalMs = qBound(MIN_CURVE_PEAK_SPEED_DIAG_INTERVAL_MS,
                                  (intervalOk && configuredInterval > 0) ? configuredInterval : DEFAULT_CURVE_PEAK_SPEED_DIAG_INTERVAL_MS,
                                  MAX_CURVE_PEAK_SPEED_DIAG_INTERVAL_MS);

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (m_lastCurvePeakActualSpeedDiagMs > 0 && (nowMs - m_lastCurvePeakActualSpeedDiagMs) < intervalMs) {
        return;
    }
    m_lastCurvePeakActualSpeedDiagMs = nowMs;

    bool timeoutOk = false;
    const int configuredTimeout = getConfigItem("/config.ini", "Calibration", "curve_peak_speed_diag_timeout_ms").toInt(&timeoutOk);
    const int timeoutMs = qBound(MIN_CURVE_PEAK_SPEED_DIAG_TIMEOUT_MS,
                                 (timeoutOk && configuredTimeout > 0) ? configuredTimeout : DEFAULT_CURVE_PEAK_SPEED_DIAG_TIMEOUT_MS,
                                 MAX_CURVE_PEAK_SPEED_DIAG_TIMEOUT_MS);

    bool speedOk = false;
    const qint64 readStartMs = QDateTime::currentMSecsSinceEpoch();
    const double actualRpm = m_motorController->getCurrentHighPrecisionSpeedRpmFast(timeoutMs, &speedOk);
    const qint64 readMs = QDateTime::currentMSecsSinceEpoch() - readStartMs;
    m_curvePeakActualMaxReadMs = qMax(m_curvePeakActualMaxReadMs, readMs);

    const double commandRpm = static_cast<double>(motorSpeedMilliRpm) / 1000.0;
    if (!speedOk) {
        ++m_curvePeakActualSpeedFailures;
        qDebug().noquote()
            << QString("CurvePeakActualSpeedDiag sample=%1 type=%2 curve=%3 t=%4s commandRpm=%5 readOk=false readMs=%6")
                   .arg(m_curvePeakActualSpeedSamples + m_curvePeakActualSpeedFailures)
                   .arg(m_currentSimType)
                   .arg(m_currentWaveIndex + 1)
                   .arg(m_currentTime, 0, 'f', 3)
                   .arg(commandRpm, 0, 'f', 3)
                   .arg(readMs);
        return;
    }

    const double actualFlow = (-actualRpm / static_cast<double>(oneSpeedValue)) * m_volumeTravelLinearSlope;
    const double errorRpm = actualRpm - commandRpm;
    ++m_curvePeakActualSpeedSamples;
    m_curvePeakActualCommandRpmSum += commandRpm;
    m_curvePeakActualRpmSum += actualRpm;
    m_curvePeakActualMaxAbsErrorRpm = qMax(m_curvePeakActualMaxAbsErrorRpm, std::abs(errorRpm));

    qDebug().noquote()
        << QString("CurvePeakActualSpeedDiag sample=%1 type=%2 curve=%3 t=%4s targetFlow=%5L/s commandRpm=%6 actualRpm=%7 actualFlow=%8L/s errorRpm=%9 readMs=%10")
               .arg(m_curvePeakActualSpeedSamples + m_curvePeakActualSpeedFailures)
               .arg(m_currentSimType)
               .arg(m_currentWaveIndex + 1)
               .arg(m_currentTime, 0, 'f', 3)
               .arg(displayTargetFlow, 0, 'f', 3)
               .arg(commandRpm, 0, 'f', 3)
               .arg(actualRpm, 0, 'f', 3)
               .arg(actualFlow, 0, 'f', 3)
               .arg(errorRpm, 0, 'f', 3)
               .arg(readMs);
}

void AppController::logCurvePeakActualSpeedSummary(const QString &reason)
{
    if (m_curvePeakActualSpeedSamples <= 0 && m_curvePeakActualSpeedFailures <= 0) {
        return;
    }

    const double avgCommandRpm = m_curvePeakActualSpeedSamples > 0
                                     ? m_curvePeakActualCommandRpmSum / static_cast<double>(m_curvePeakActualSpeedSamples)
                                     : 0.0;
    const double avgActualRpm = m_curvePeakActualSpeedSamples > 0
                                    ? m_curvePeakActualRpmSum / static_cast<double>(m_curvePeakActualSpeedSamples)
                                    : 0.0;
    const double avgErrorRpm = avgActualRpm - avgCommandRpm;
    qDebug().noquote()
        << QString("CurvePeakActualSpeedSummary reason=%1 type=%2 curve=%3 samples=%4 failures=%5 avgCommandRpm=%6 avgActualRpm=%7 avgErrorRpm=%8 maxAbsErrorRpm=%9 maxReadMs=%10")
               .arg(reason)
               .arg(m_currentSimType)
               .arg(m_currentWaveIndex + 1)
               .arg(m_curvePeakActualSpeedSamples)
               .arg(m_curvePeakActualSpeedFailures)
               .arg(avgCommandRpm, 0, 'f', 3)
               .arg(avgActualRpm, 0, 'f', 3)
               .arg(avgErrorRpm, 0, 'f', 3)
               .arg(m_curvePeakActualMaxAbsErrorRpm, 0, 'f', 3)
               .arg(m_curvePeakActualMaxReadMs);
}

double AppController::readPefCorrectionFactor() const
{
    bool ok = false;
    const double value = getConfigItem("/config.ini", "Calibration", "pef_correction_factor").toDouble(&ok);
    return ok ? sanitizePefCorrectionFactor(value) : DEFAULT_PEF_CORRECTION_FACTOR;
}

double AppController::readPefCorrectionFactor(int type, int param) const
{
    bool ok = false;
    const double value = getConfigItem("/config.ini", "Calibration", pefCorrectionConfigKey(type, param)).toDouble(&ok);
    if (ok) {
        return sanitizePefCorrectionFactor(value);
    }
    if (type == MVV_SIM_TYPE) {
        return DEFAULT_PEF_CORRECTION_FACTOR;
    }
    return readPefCorrectionFactor();
}

int AppController::readCurvePefTimingMs(const QString &baseKey,
                                        int type,
                                        int param,
                                        int defaultValue,
                                        int minValue,
                                        int maxValue) const
{
    bool ok = false;
    int configuredValue = getConfigItem("/config.ini", "Calibration", curvePefTimingConfigKey(baseKey, type, param)).toInt(&ok);
    if (!ok) {
        configuredValue = getConfigItem("/config.ini", "Calibration", baseKey).toInt(&ok);
    }
    return qBound(minValue,
                  (ok && configuredValue >= minValue) ? configuredValue : defaultValue,
                  maxValue);
}

int AppController::readCurvePeakMinCommandWrites(int type, int param) const
{
    bool ok = false;
    int configuredValue = getConfigItem("/config.ini", "Calibration", QStringLiteral("curve_pef_min_peak_writes_%1_%2").arg(type).arg(param)).toInt(&ok);
    if (!ok) {
        configuredValue = getConfigItem("/config.ini", "Calibration", "curve_pef_min_peak_writes").toInt(&ok);
    }

    const int defaultValue = (type == 26 && (param == 11 || param == 12))
                                 ? DEFAULT_ATS26_PEF_MIN_PEAK_WRITES
                                 : DEFAULT_CURVE_PEF_MIN_PEAK_WRITES;
    return qBound(MIN_CURVE_PEF_MIN_PEAK_WRITES,
                  (ok && configuredValue >= MIN_CURVE_PEF_MIN_PEAK_WRITES) ? configuredValue : defaultValue,
                  MAX_CURVE_PEF_MIN_PEAK_WRITES);
}

bool AppController::readCurvePefBypassRampInFixedWindow(int type, int param) const
{
    const bool defaultValue = !(type == 26 && param == 11);
    const QString perCurveKey = QStringLiteral("curve_pef_bypass_ramp_%1_%2").arg(type).arg(param);
    QString configuredValue = getConfigItem("/config.ini", "Calibration", perCurveKey).trimmed().toLower();
    if (configuredValue.isEmpty()) {
        configuredValue = getConfigItem("/config.ini", "Calibration", "curve_pef_bypass_ramp").trimmed().toLower();
    }
    if (configuredValue == QStringLiteral("true") || configuredValue == QStringLiteral("1")
            || configuredValue == QStringLiteral("yes") || configuredValue == QStringLiteral("on")) {
        return true;
    }
    if (configuredValue == QStringLiteral("false") || configuredValue == QStringLiteral("0")
            || configuredValue == QStringLiteral("no") || configuredValue == QStringLiteral("off")) {
        return false;
    }
    return defaultValue;
}

bool AppController::readCurvePefHoldAfterRamp(int type, int param) const
{
    const QString perCurveKey = QStringLiteral("curve_pef_hold_after_ramp_%1_%2").arg(type).arg(param);
    QString configuredValue = getConfigItem("/config.ini", "Calibration", perCurveKey).trimmed().toLower();
    if (configuredValue.isEmpty()) {
        configuredValue = getConfigItem("/config.ini", "Calibration", "curve_pef_hold_after_ramp").trimmed().toLower();
    }
    if (configuredValue == QStringLiteral("true") || configuredValue == QStringLiteral("1")
            || configuredValue == QStringLiteral("yes") || configuredValue == QStringLiteral("on")) {
        return true;
    }
    if (configuredValue == QStringLiteral("false") || configuredValue == QStringLiteral("0")
            || configuredValue == QStringLiteral("no") || configuredValue == QStringLiteral("off")) {
        return false;
    }
    return false;
}

bool AppController::readCurvePefSpeedTableEnabled(int type, int param) const
{
    QString configuredValue = getConfigItem("/config.ini",
                                            "Calibration",
                                            QStringLiteral("curve_pef_speed_table_enabled_%1_%2").arg(type).arg(param)).trimmed().toLower();
    if (configuredValue.isEmpty()) {
        configuredValue = getConfigItem("/config.ini", "Calibration", "curve_pef_speed_table_enabled").trimmed().toLower();
    }
    if (configuredValue == QStringLiteral("true") || configuredValue == QStringLiteral("1")
            || configuredValue == QStringLiteral("yes") || configuredValue == QStringLiteral("on")) {
        return true;
    }
    if (configuredValue == QStringLiteral("false") || configuredValue == QStringLiteral("0")
            || configuredValue == QStringLiteral("no") || configuredValue == QStringLiteral("off")) {
        return false;
    }
    return false;
}

QVector<AppController::CurvePefSpeedPoint> AppController::readCurvePefSpeedTable(int type, int param) const
{
    QString configuredValue = getConfigItem("/config.ini",
                                            "Calibration",
                                            QStringLiteral("curve_pef_speed_table_%1_%2").arg(type).arg(param)).trimmed();
    if (configuredValue.isEmpty()) {
        configuredValue = getConfigItem("/config.ini", "Calibration", "curve_pef_speed_table").trimmed();
    }

    configuredValue.replace(';', ',');
    QVector<CurvePefSpeedPoint> points;
    const QStringList entries = configuredValue.split(',', QString::SkipEmptyParts);
    for (const QString &entry : entries) {
        const QStringList parts = entry.trimmed().split(':');
        if (parts.size() != 2) {
            continue;
        }

        bool timeOk = false;
        bool speedOk = false;
        const double timeSeconds = parts.at(0).trimmed().toDouble(&timeOk);
        const double speedRpm = parts.at(1).trimmed().toDouble(&speedOk);
        if (!timeOk || !speedOk || !std::isfinite(timeSeconds) || !std::isfinite(speedRpm) || timeSeconds < 0.0) {
            continue;
        }

        const qint64 rawMilliRpm = static_cast<qint64>(std::llround(speedRpm * 1000.0));
        points.append({timeSeconds,
                       static_cast<int32_t>(qBound<qint64>(-CURVE_MOTOR_SPEED_COMMAND_MAX_MILLI_RPM,
                                                           rawMilliRpm,
                                                           CURVE_MOTOR_SPEED_COMMAND_MAX_MILLI_RPM))});
    }

    std::sort(points.begin(), points.end(), [](const CurvePefSpeedPoint &left, const CurvePefSpeedPoint &right) {
        return left.timeSeconds < right.timeSeconds;
    });
    return points;
}

bool AppController::lookupCurvePefSpeedOverrideMilliRpm(int32_t &motorSpeedMilliRpm) const
{
    if (!m_curvePefSpeedTableEnabled || m_curvePefSpeedTable.isEmpty()) {
        return false;
    }

    if (m_currentTime < m_curvePefSpeedTable.first().timeSeconds
            || m_currentTime > m_curvePefSpeedTable.last().timeSeconds) {
        return false;
    }

    if (m_curvePefSpeedTable.size() == 1 || m_currentTime <= m_curvePefSpeedTable.first().timeSeconds) {
        motorSpeedMilliRpm = m_curvePefSpeedTable.first().speedMilliRpm;
        return true;
    }

    for (int i = 1; i < m_curvePefSpeedTable.size(); ++i) {
        const CurvePefSpeedPoint &previous = m_curvePefSpeedTable.at(i - 1);
        const CurvePefSpeedPoint &next = m_curvePefSpeedTable.at(i);
        if (m_currentTime <= next.timeSeconds) {
            const double span = next.timeSeconds - previous.timeSeconds;
            const double ratio = (span > 0.0) ? (m_currentTime - previous.timeSeconds) / span : 0.0;
            const double interpolated = static_cast<double>(previous.speedMilliRpm)
                                        + (static_cast<double>(next.speedMilliRpm - previous.speedMilliRpm) * ratio);
            motorSpeedMilliRpm = static_cast<int32_t>(qBound<qint64>(-CURVE_MOTOR_SPEED_COMMAND_MAX_MILLI_RPM,
                                                                     static_cast<qint64>(std::llround(interpolated)),
                                                                     CURVE_MOTOR_SPEED_COMMAND_MAX_MILLI_RPM));
            return true;
        }
    }

    motorSpeedMilliRpm = m_curvePefSpeedTable.last().speedMilliRpm;
    return true;
}

double AppController::applyPefCorrection(double targetFlow) const
{
    return targetFlow * m_pefCorrectionFactor;
}

void AppController::resetPefPeakConditioning(int type, int param)
{
    m_curvePefHoldMs = readCurvePefTimingMs("curve_pef_hold_ms",
                                            type,
                                            param,
                                            DEFAULT_CURVE_PEF_HOLD_MS,
                                            MIN_CURVE_PEF_HOLD_MS,
                                            MAX_CURVE_PEF_HOLD_MS);

    m_curvePefRampMs = readCurvePefTimingMs("curve_pef_ramp_ms",
                                            type,
                                            param,
                                            DEFAULT_CURVE_PEF_RAMP_MS,
                                            MIN_CURVE_PEF_RAMP_MS,
                                            MAX_CURVE_PEF_RAMP_MS);
    m_curvePefFallMs = readCurvePefTimingMs("curve_pef_fall_ms",
                                            type,
                                            param,
                                            0,
                                            MIN_CURVE_PEF_RAMP_MS,
                                            MAX_CURVE_PEF_RAMP_MS);

    bool thresholdOk = false;
    const double configuredThreshold = getConfigItem("/config.ini", "Calibration", "curve_pef_hold_threshold_ratio").toDouble(&thresholdOk);
    m_curvePefHoldThresholdRatio = qBound(MIN_CURVE_PEF_HOLD_THRESHOLD_RATIO,
                                          (thresholdOk && configuredThreshold > 0.0) ? configuredThreshold : DEFAULT_CURVE_PEF_HOLD_THRESHOLD_RATIO,
                                          MAX_CURVE_PEF_HOLD_THRESHOLD_RATIO);

    m_curvePeakMinCommandWrites = readCurvePeakMinCommandWrites(type, param);
    m_curvePefBypassRampInFixedWindow = readCurvePefBypassRampInFixedWindow(type, param);
    m_curvePefHoldAfterRamp = readCurvePefHoldAfterRamp(type, param);
    m_curvePefSpeedTable = readCurvePefSpeedTable(type, param);
    m_curvePefSpeedTableEnabled = readCurvePefSpeedTableEnabled(type, param) && !m_curvePefSpeedTable.isEmpty();
    m_curvePefPeakFlow = estimateCurvePefPeakFlow(type, param);
    m_curvePefFixedWindowStartTime = readCurvePefFixedWindowStartTime(type, param, estimateCurvePefPeakTime(type, param));
    m_conditionedTargetFlow = 0.0;
    m_conditionedPeakFlow = 0.0;
    m_curvePefPeakHoldUntilTime = 0.0;
    m_lastPefConditioningTime = -1.0;
    m_rawPefMaxFlow = 0.0;
    m_conditionedPefMaxFlow = 0.0;
    m_pefHoldTriggeredSamples = 0;
    m_pefRampLimitedSamples = 0;
    m_curvePeakForceWritesRemaining = 0;
    m_curvePeakMinCommandWritesActivated = false;

    qDebug() << "Curve PEF conditioning:"
             << "type" << type
             << "param" << param
             << "peak" << m_curvePefPeakFlow
             << "fixedStart" << m_curvePefFixedWindowStartTime
             << "holdMs" << m_curvePefHoldMs
             << "rampMs" << m_curvePefRampMs
             << "fallMs" << m_curvePefFallMs
             << "minPeakWrites" << m_curvePeakMinCommandWrites
             << "bypassRamp" << m_curvePefBypassRampInFixedWindow
             << "holdAfterRamp" << m_curvePefHoldAfterRamp
             << "speedTable" << m_curvePefSpeedTableEnabled
             << "speedPoints" << m_curvePefSpeedTable.size()
             << "threshold" << m_curvePefHoldThresholdRatio;
}

double AppController::estimateCurvePefPeakFlow(int type, int param) const
{
    double totalTime = 0.0;
    if (type == 26) {
        if (shouldUseATS26HardcodedCurve(type, param, ATS26HardcodedCurves::instance()->hasCurve(param))) {
            totalTime = ATS26HardcodedCurves::instance()->getTotalTime(param);
        } else {
            totalTime = 18.0;
        }
    } else if (type == MVV_SIM_TYPE) {
        const MVVCurveParams params = activeMvvParams(param);
        totalTime = params.totalTime;
    } else if (type == 13) {
        const C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(param);
        totalTime = C1C13CurveGenerator::getExpirationStartTime(params) + params.totalTime;
    } else {
        const ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(param);
        totalTime = params.totalTime;
    }

    double peakFlow = 0.0;
    const double sampleStepSeconds = 0.005;
    for (double time = 0.0; time <= totalTime; time += sampleStepSeconds) {
        double flow = 0.0;
        if (type == 26) {
            if (shouldUseATS26HardcodedCurve(type, param, ATS26HardcodedCurves::instance()->hasCurve(param))) {
                flow = ATS26HardcodedCurves::instance()->getFlow(param, time);
            } else {
                ATS26CurveGenerator generator;
                flow = generator.calculateFlow(param, time);
            }
        } else if (type == MVV_SIM_TYPE) {
            const MVVCurveParams params = activeMvvParams(param);
            flow = MVVCurveGenerator::calculateFlow(time, params);
        } else if (type == 13) {
            const C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(param);
            flow = C1C13CurveGenerator::calculateFlow(time, params);
        } else {
            const ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(param);
            flow = ATS24CurveGenerator::calculateFlow(time, params);
        }
        peakFlow = qMax(peakFlow, applyPefCorrection(flow));
    }
    return peakFlow;
}

double AppController::estimateCurvePefPeakTime(int type, int param) const
{
    double totalTime = 0.0;
    if (type == 26) {
        totalTime = shouldUseATS26HardcodedCurve(type, param, ATS26HardcodedCurves::instance()->hasCurve(param))
                        ? ATS26HardcodedCurves::instance()->getTotalTime(param)
                        : 18.0;
    } else if (type == MVV_SIM_TYPE) {
        const MVVCurveParams params = activeMvvParams(param);
        totalTime = params.totalTime;
    } else if (type == 13) {
        const C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(param);
        totalTime = C1C13CurveGenerator::getExpirationStartTime(params) + params.totalTime;
    } else {
        const ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(param);
        totalTime = params.totalTime;
    }

    double peakFlow = 0.0;
    double peakTime = 0.0;
    const double sampleStepSeconds = 0.005;
    for (double time = 0.0; time <= totalTime; time += sampleStepSeconds) {
        double flow = 0.0;
        if (type == 26) {
            if (shouldUseATS26HardcodedCurve(type, param, ATS26HardcodedCurves::instance()->hasCurve(param))) {
                flow = ATS26HardcodedCurves::instance()->getFlow(param, time);
            } else {
                ATS26CurveGenerator generator;
                flow = generator.calculateFlow(param, time);
            }
        } else if (type == MVV_SIM_TYPE) {
            const MVVCurveParams params = activeMvvParams(param);
            flow = MVVCurveGenerator::calculateFlow(time, params);
        } else if (type == 13) {
            const C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(param);
            flow = C1C13CurveGenerator::calculateFlow(time, params);
        } else {
            const ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(param);
            flow = ATS24CurveGenerator::calculateFlow(time, params);
        }

        if (flow > peakFlow) {
            peakFlow = flow;
            peakTime = time;
        }
    }
    return peakTime;
}

double AppController::readCurvePefFixedWindowStartTime(int type, int param, double estimatedPeakTime) const
{
    bool ok = false;
    double configuredValue = getConfigItem("/config.ini", "Calibration", QStringLiteral("curve_pef_fixed_start_s_%1_%2").arg(type).arg(param)).toDouble(&ok);
    if (!ok) {
        configuredValue = getConfigItem("/config.ini", "Calibration", "curve_pef_fixed_start_s").toDouble(&ok);
    }
    return (ok && configuredValue > 0.0) ? configuredValue : estimatedPeakTime;
}

bool AppController::isAts26FixedPefWindowActive() const
{
    if (m_curvePefPeakHoldUntilTime > 0.0 || m_conditionedPeakFlow > 0.0) {
        return false;
    }

    if (m_currentSimType != 26) {
        return false;
    }

    const double fixedStartTime = m_curvePefFixedWindowStartTime;
    if (fixedStartTime <= 0.0) {
        return false;
    }

    const double fixedEndTime = fixedStartTime + ATS26_FIXED_PEF_WINDOW_SECONDS;
    if (m_currentTime >= fixedStartTime && m_currentTime <= fixedEndTime) {
        return true;
    }

    return m_lastPefConditioningTime < fixedStartTime && m_currentTime >= fixedStartTime
            && m_currentTime <= fixedEndTime + ATS26_FIXED_PEF_MISSED_WINDOW_GRACE_SECONDS;
}

double AppController::applyPefPeakConditioning(double displayTargetFlow)
{
    if (displayTargetFlow > m_rawPefMaxFlow) {
        m_rawPefMaxFlow = displayTargetFlow;
    }

    if (m_curvePefPeakFlow <= 0.0) {
        m_conditionedTargetFlow = displayTargetFlow;
        m_lastPefConditioningTime = m_currentTime;
        if (displayTargetFlow > m_conditionedPefMaxFlow) {
            m_conditionedPefMaxFlow = displayTargetFlow;
        }
        return displayTargetFlow;
    }

    const bool peakHoldActive = m_curvePefHoldMs > 0
                                && m_currentTime <= m_curvePefPeakHoldUntilTime
                                && m_conditionedPeakFlow > 0.0;
    const bool fixedPefWindowActive = isAts26FixedPefWindowActive();
    if (displayTargetFlow <= 0.0 && !peakHoldActive && !fixedPefWindowActive) {
        m_conditionedTargetFlow = displayTargetFlow;
        m_lastPefConditioningTime = m_currentTime;
        if (displayTargetFlow > m_conditionedPefMaxFlow) {
            m_conditionedPefMaxFlow = displayTargetFlow;
        }
        return displayTargetFlow;
    }

    double conditionedFlow = qMax(0.0, displayTargetFlow);
    const double peakThresholdFlow = m_curvePefPeakFlow * m_curvePefHoldThresholdRatio;
    if (m_curvePefHoldMs > 0 && (displayTargetFlow >= peakThresholdFlow || fixedPefWindowActive)) {
        if (!m_curvePeakMinCommandWritesActivated && m_curvePeakMinCommandWrites > 0) {
            m_curvePeakForceWritesRemaining = qMax(m_curvePeakForceWritesRemaining, m_curvePeakMinCommandWrites);
            m_curvePeakMinCommandWritesActivated = true;
        }
        m_conditionedPeakFlow = qMax(m_conditionedPeakFlow, m_curvePefPeakFlow);
        m_conditionedPeakFlow = qMax(m_conditionedPeakFlow, displayTargetFlow);
        const double holdDelaySeconds = m_curvePefHoldAfterRamp
                                            ? static_cast<double>(m_curvePefRampMs) / 1000.0
                                            : 0.0;
        const double holdUntilTime = m_currentTime
                                     + holdDelaySeconds
                                     + static_cast<double>(m_curvePefHoldMs) / 1000.0;
        if (m_curvePefHoldAfterRamp) {
            if (m_curvePefPeakHoldUntilTime <= 0.0) {
                m_curvePefPeakHoldUntilTime = holdUntilTime;
            }
        } else {
            m_curvePefPeakHoldUntilTime = qMax(m_curvePefPeakHoldUntilTime, holdUntilTime);
        }
    }

    if (m_curvePefHoldMs > 0
            && m_currentTime <= m_curvePefPeakHoldUntilTime
            && m_conditionedPeakFlow > conditionedFlow) {
        conditionedFlow = m_conditionedPeakFlow;
        ++m_pefHoldTriggeredSamples;
    }

    const double previousPositiveFlow = qMax(0.0, m_conditionedTargetFlow);
    const bool skipRiseLimit = fixedPefWindowActive && m_curvePefBypassRampInFixedWindow;
    const double fallbackDt = static_cast<double>(qMax(MIN_CURVE_CONTROL_PERIOD_MS, DEFAULT_CURVE_CONTROL_PERIOD_MS)) / 1000.0;
    const double dt = (m_lastPefConditioningTime >= 0.0 && m_currentTime > m_lastPefConditioningTime)
                          ? (m_currentTime - m_lastPefConditioningTime)
                          : fallbackDt;
    if (m_curvePefRampMs > 0 && conditionedFlow > previousPositiveFlow && !skipRiseLimit) {
        const double maxRise = m_curvePefPeakFlow * dt / (static_cast<double>(m_curvePefRampMs) / 1000.0);
        const double rampLimitedFlow = qMin(conditionedFlow, previousPositiveFlow + maxRise);
        if (rampLimitedFlow < conditionedFlow) {
            ++m_pefRampLimitedSamples;
        }
        conditionedFlow = rampLimitedFlow;
    }
    if (m_curvePefFallMs > 0
            && m_conditionedPeakFlow > 0.0
            && conditionedFlow < previousPositiveFlow
            && previousPositiveFlow > 0.0) {
        const double maxFall = m_curvePefPeakFlow * dt / (static_cast<double>(m_curvePefFallMs) / 1000.0);
        conditionedFlow = qMax(conditionedFlow, previousPositiveFlow - maxFall);
    }

    m_conditionedTargetFlow = conditionedFlow;
    m_lastPefConditioningTime = m_currentTime;
    if (conditionedFlow > m_conditionedPefMaxFlow) {
        m_conditionedPefMaxFlow = conditionedFlow;
    }
    return conditionedFlow;
}

void AppController::logPefPeakConditioningSummary(const QString &reason)
{
    if (m_currentSimType <= 0 || (m_rawPefMaxFlow <= 0.0 && m_conditionedPefMaxFlow <= 0.0)) {
        return;
    }

    qDebug().noquote()
        << QString("PefConditioningSummary reason=%1 type=%2 curve=%3 rawPeak=%4L/s conditionedPeak=%5L/s holdMs=%6 rampMs=%7 threshold=%8 holdSamples=%9 rampLimitedSamples=%10 minPeakWrites=%11 remainingPeakForceWrites=%12")
               .arg(reason)
               .arg(m_currentSimType)
               .arg(m_currentWaveIndex + 1)
               .arg(m_rawPefMaxFlow, 0, 'f', 3)
               .arg(m_conditionedPefMaxFlow, 0, 'f', 3)
               .arg(m_curvePefHoldMs)
               .arg(m_curvePefRampMs)
               .arg(m_curvePefHoldThresholdRatio, 0, 'f', 3)
               .arg(m_pefHoldTriggeredSamples)
               .arg(m_pefRampLimitedSamples)
               .arg(m_curvePeakMinCommandWrites)
               .arg(m_curvePeakForceWritesRemaining);
}

void AppController::resetCurveTimingStats()
{
    m_lastCurveTimerTickMs = 0;
    m_curveTimerSamples = 0;
    m_curveMaxTimerIntervalMs = 0;
    m_curveSpeedCommandAttempts = 0;
    m_curveSpeedCommandWrites = 0;
    m_curveSpeedCommandFailures = 0;
    m_lastCurveSpeedCommandWriteMs = 0;
    m_curveMaxSpeedCommandIntervalMs = 0;
    m_curvePeakWindowCommandWrites = 0;
    resetCurvePeakActualSpeedDiagnostic();
}

void AppController::updateCurveTimingStats(bool speedCommandAttempted, bool speedCommandSent, bool speedCommandOk)
{
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (!speedCommandAttempted) {
        if (m_lastCurveTimerTickMs > 0) {
            m_curveMaxTimerIntervalMs = qMax(m_curveMaxTimerIntervalMs, nowMs - m_lastCurveTimerTickMs);
        }
        m_lastCurveTimerTickMs = nowMs;
        ++m_curveTimerSamples;
        return;
    }

    ++m_curveSpeedCommandAttempts;
    if (speedCommandSent) {
        ++m_curveSpeedCommandWrites;
        if (m_lastCurveSpeedCommandWriteMs > 0) {
            m_curveMaxSpeedCommandIntervalMs = qMax(m_curveMaxSpeedCommandIntervalMs, nowMs - m_lastCurveSpeedCommandWriteMs);
        }
        m_lastCurveSpeedCommandWriteMs = nowMs;
        if (m_curvePefPeakFlow > 0.0 && m_conditionedTargetFlow >= m_curvePefPeakFlow * m_curvePefHoldThresholdRatio) {
            ++m_curvePeakWindowCommandWrites;
        }
    }
    if (!speedCommandOk) {
        ++m_curveSpeedCommandFailures;
    }
}

void AppController::logCurveTimingSummary(const QString &reason)
{
    if (m_currentSimType <= 0 || m_curveTimerSamples <= 0) {
        return;
    }

    qDebug().noquote()
        << QString("CurveTimingSummary reason=%1 type=%2 curve=%3 timerSamples=%4 maxTimerIntervalMs=%5 speedAttempts=%6 speedWrites=%7 speedFailures=%8 maxSpeedWriteIntervalMs=%9 peakWindowWrites=%10 commandIntervalMs=%11")
               .arg(reason)
               .arg(m_currentSimType)
               .arg(m_currentWaveIndex + 1)
               .arg(m_curveTimerSamples)
               .arg(m_curveMaxTimerIntervalMs)
               .arg(m_curveSpeedCommandAttempts)
               .arg(m_curveSpeedCommandWrites)
               .arg(m_curveSpeedCommandFailures)
               .arg(m_curveMaxSpeedCommandIntervalMs)
               .arg(m_curvePeakWindowCommandWrites)
               .arg(curveSpeedCommandIntervalMs());
}

double AppController::readVolumeTravelCorrectionFactor(double volumeLiters) const
{
    bool ok = false;
    const double pointFactor = getConfigItem("/config.ini", "Calibration", volumeTravelCorrectionConfigKey(volumeLiters)).toDouble(&ok);
    if (ok) {
        return sanitizeVolumeTravelCorrectionFactor(pointFactor);
    }
    return DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR;
}

double AppController::readVolumeTravelLinearSlope() const
{
    bool ok = false;
    const double configuredSlope = getConfigItem("/config.ini", "Calibration", "volume_travel_linear_slope").toDouble(&ok);
    return qBound(MIN_VOLUME_TRAVEL_LINEAR_SLOPE,
                  (ok && configuredSlope > 0.0) ? configuredSlope : DEFAULT_VOLUME_TRAVEL_LINEAR_SLOPE,
                  MAX_VOLUME_TRAVEL_LINEAR_SLOPE);
}

double AppController::applyCurveSpeedTravelCorrection(double targetFlow) const
{
    return applyVolumeFlowLinearCompensation(targetFlow, m_volumeTravelLinearSlope);
}

double AppController::readCurveResetUnitsPerLiter() const
{
    bool encoderUnitsOk = false;
    double encoderUnitsPerMm = getConfigItem("/config.ini", "Calibration", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    if (!encoderUnitsOk || encoderUnitsPerMm <= 0.0) {
        encoderUnitsPerMm = getConfigItem("/config.ini", "System", "encoder_units_per_mm").toDouble(&encoderUnitsOk);
    }

    bool diameterOk = false;
    const double cylinderDiameterMm = getConfigItem("/config.ini", "Calibration", "cylinder_diameter_mm").toDouble(&diameterOk);
    if (encoderUnitsOk && encoderUnitsPerMm > 0.0 && diameterOk && cylinderDiameterMm > 0.0) {
        bool volumeCorrectionOk = false;
        const double configuredVolumeCorrectionFactor = getConfigItem("/config.ini", "Calibration", "volume_travel_correction_factor").toDouble(&volumeCorrectionOk);
        const double volumeTravelCorrectionFactor = qBound(MIN_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                           (volumeCorrectionOk && configuredVolumeCorrectionFactor > 0.0) ? configuredVolumeCorrectionFactor : DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                           MAX_VOLUME_TRAVEL_CORRECTION_FACTOR);
        const double travelMmPerLiter = 1000000.0 / (M_PI * std::pow(cylinderDiameterMm / 2.0, 2));
        return encoderUnitsPerMm * volumeTravelCorrectionFactor * travelMmPerLiter / readVolumeTravelLinearSlope();
    }

    bool oneCircleOk = false;
    double unitsPerLiter = getConfigItem("/config.ini", "Calibration", "one_cricle_value").toDouble(&oneCircleOk);
    if (!oneCircleOk || unitsPerLiter <= 0.0) {
        unitsPerLiter = getConfigItem("/config.ini", "System", "one_cricle").toDouble(&oneCircleOk);
    }
    if (!oneCircleOk || unitsPerLiter <= 0.0) {
        unitsPerLiter = 32596.0;
    }
    return unitsPerLiter / readVolumeTravelLinearSlope();
}

bool AppController::isMeasuredFlowActualSpeedSamplingEnabled() const
{
    const QString configured = getConfigItem("/config.ini", "Calibration", "measured_flow_actual_speed_enabled").trimmed().toLower();
    if (configured.isEmpty()) {
        return true;
    }
    return configured == "true" || configured == "1" || configured == "yes";
}

int AppController::measuredFlowSampleIntervalMs() const
{
    bool ok = false;
    const int configuredInterval = getConfigItem("/config.ini", "Calibration", "measured_flow_sample_interval_ms").toInt(&ok);
    return qBound(MIN_MEASURED_FLOW_SAMPLE_INTERVAL_MS,
                  (ok && configuredInterval > 0) ? configuredInterval : DEFAULT_MEASURED_FLOW_SAMPLE_INTERVAL_MS,
                  MAX_MEASURED_FLOW_SAMPLE_INTERVAL_MS);
}

double AppController::measuredFlowSpeedToCommandScale() const
{
    bool ok = false;
    const double configuredScale = getConfigItem("/config.ini", "Calibration", "measured_flow_speed_to_command_scale").toDouble(&ok);
    return qBound(MIN_MEASURED_FLOW_SPEED_TO_COMMAND_SCALE,
                  (ok && configuredScale > 0.0) ? configuredScale : DEFAULT_MEASURED_FLOW_SPEED_TO_COMMAND_SCALE,
                  MAX_MEASURED_FLOW_SPEED_TO_COMMAND_SCALE);
}

void AppController::resetMeasuredFlowTracking()
{
    m_currentMeasuredFlow = 0.0;
    m_measuredFlowActualSamples = 0;
    m_measuredFlowActualFailures = 0;
    m_measuredFlowPeakWindowSamples = 0;
    m_measuredFlowPeakWindowFailures = 0;
    m_measuredFlowPeakWindowFlowSum = 0.0;
    m_measuredFlowPeakFlow = 0.0;
    m_measuredFlowPeakRpm = 0.0;
    m_measuredFlowPeakTime = 0.0;
    m_measuredFlowTargetAtPeak = 0.0;
    m_measuredFlowMaxReadMs = 0;
}

void AppController::logMeasuredFlowActualSpeedSummary(const QString &reason)
{
    if (m_measuredFlowActualSamples <= 0 && m_measuredFlowActualFailures <= 0) {
        return;
    }

    const double avgPeakWindowFlow = m_measuredFlowPeakWindowSamples > 0
                                         ? m_measuredFlowPeakWindowFlowSum / static_cast<double>(m_measuredFlowPeakWindowSamples)
                                         : 0.0;
    qDebug().noquote()
        << QString("MeasuredFlowActualSpeedSummary reason=%1 type=%2 curve=%3 samples=%4 failures=%5 peakWindowSamples=%6 peakWindowFailures=%7 peakFlow=%8L/s peakRpm=%9 peakTime=%10s targetAtPeak=%11L/s avgPeakWindowFlow=%12L/s maxReadMs=%13 sampleIntervalMs=%14")
               .arg(reason)
               .arg(m_currentSimType)
               .arg(m_currentWaveIndex + 1)
               .arg(m_measuredFlowActualSamples)
               .arg(m_measuredFlowActualFailures)
               .arg(m_measuredFlowPeakWindowSamples)
               .arg(m_measuredFlowPeakWindowFailures)
               .arg(m_measuredFlowPeakFlow, 0, 'f', 3)
               .arg(m_measuredFlowPeakRpm, 0, 'f', 3)
               .arg(m_measuredFlowPeakTime, 0, 'f', 3)
               .arg(m_measuredFlowTargetAtPeak, 0, 'f', 3)
               .arg(avgPeakWindowFlow, 0, 'f', 3)
               .arg(m_measuredFlowMaxReadMs)
               .arg(measuredFlowSampleIntervalMs());
}

void AppController::startMeasuredFlowSampling()
{
    if (!m_measuredFlowTimer) {
        return;
    }

    stopMeasuredFlowSampling();
    if (!m_motorController || !m_motorController->isConnected()) {
        return;
    }
    if (!isMeasuredFlowActualSpeedSamplingEnabled()) {
        qDebug() << "Measured flow actual-speed sampling disabled; using command-derived realtime flow";
        return;
    }

    const int intervalMs = measuredFlowSampleIntervalMs();
    m_measuredFlowTimer->setInterval(intervalMs);
    m_measuredFlowTimer->start();
    qDebug() << "Measured flow actual-speed sampling interval:" << intervalMs << "ms, read timeout:" << MEASURED_FLOW_READ_TIMEOUT_MS << "ms";
}

void AppController::stopMeasuredFlowSampling()
{
    if (m_measuredFlowTimer && m_measuredFlowTimer->isActive()) {
        m_measuredFlowTimer->stop();
    }
}

bool AppController::isMvvDriftCompensationEnabled() const
{
    const QString configured = getConfigItem("/config.ini", "Calibration", "mvv_drift_compensation_enabled").trimmed().toLower();
    if (configured.isEmpty()) {
        return true;
    }
    return configured == "true" || configured == "1" || configured == "yes";
}

int AppController::mvvDriftSampleIntervalMs() const
{
    bool ok = false;
    const int configured = getConfigItem("/config.ini", "Calibration", "mvv_drift_sample_interval_ms").toInt(&ok);
    return qBound(MIN_MVV_DRIFT_SAMPLE_INTERVAL_MS,
                  (ok && configured > 0) ? configured : DEFAULT_MVV_DRIFT_SAMPLE_INTERVAL_MS,
                  MAX_MVV_DRIFT_SAMPLE_INTERVAL_MS);
}

int AppController::mvvDriftReadTimeoutMs() const
{
    bool ok = false;
    const int configured = getConfigItem("/config.ini", "Calibration", "mvv_drift_read_timeout_ms").toInt(&ok);
    return qBound(MIN_MVV_DRIFT_READ_TIMEOUT_MS,
                  (ok && configured > 0) ? configured : DEFAULT_MVV_DRIFT_READ_TIMEOUT_MS,
                  MAX_MVV_DRIFT_READ_TIMEOUT_MS);
}

double AppController::mvvDriftGainPerSecond() const
{
    bool ok = false;
    const double configured = getConfigItem("/config.ini", "Calibration", "mvv_drift_gain_per_second").toDouble(&ok);
    return qBound(MIN_MVV_DRIFT_GAIN_PER_SECOND,
                  (ok && configured >= 0.0) ? configured : DEFAULT_MVV_DRIFT_GAIN_PER_SECOND,
                  MAX_MVV_DRIFT_GAIN_PER_SECOND);
}

double AppController::mvvDriftMaxBiasFlowLps() const
{
    bool ok = false;
    const double configured = getConfigItem("/config.ini", "Calibration", "mvv_drift_max_bias_lps").toDouble(&ok);
    return qBound(MIN_MVV_DRIFT_MAX_BIAS_LPS,
                  (ok && configured >= 0.0) ? configured : DEFAULT_MVV_DRIFT_MAX_BIAS_LPS,
                  MAX_MVV_DRIFT_MAX_BIAS_LPS);
}

double AppController::mvvDriftDeadbandLiters() const
{
    bool ok = false;
    const double configured = getConfigItem("/config.ini", "Calibration", "mvv_drift_deadband_liters").toDouble(&ok);
    return qBound(MIN_MVV_DRIFT_DEADBAND_LITERS,
                  (ok && configured >= 0.0) ? configured : DEFAULT_MVV_DRIFT_DEADBAND_LITERS,
                  MAX_MVV_DRIFT_DEADBAND_LITERS);
}

int AppController::mvvPositiveLimitDirection() const
{
    auto readLimitPair = [](const QString &positiveKey, const QString &negativeKey, qint64 &positiveLimit, qint64 &negativeLimit) {
        bool posOk = false;
        bool negOk = false;
        positiveLimit = getConfigItem("/config.ini", "Calibration", positiveKey).toLongLong(&posOk);
        negativeLimit = getConfigItem("/config.ini", "Calibration", negativeKey).toLongLong(&negOk);
        return posOk && negOk && positiveLimit != negativeLimit;
    };

    qint64 positiveLimit = 0;
    qint64 negativeLimit = 0;
    if (!readLimitPair("soft_pos_limit", "soft_neg_limit", positiveLimit, negativeLimit)
        && !readLimitPair("pos_limit", "neg_limit", positiveLimit, negativeLimit)) {
        return 1;
    }
    return positiveLimit >= negativeLimit ? 1 : -1;
}

void AppController::resetMvvDriftCompensation()
{
    m_mvvDriftCompensationActive = false;
    m_mvvDriftOriginPosition = 0;
    m_mvvDriftLastPosition = 0;
    m_mvvDriftPositiveLimitDirection = 1;
    m_mvvDriftBiasFlow = 0.0;
    m_mvvDriftUnitsPerLiter = 0.0;
    m_lastMvvDriftSampleMs = 0;
    m_lastMvvDriftLogMs = 0;
    m_mvvDriftSamples = 0;
    m_mvvDriftReadFailures = 0;
}

void AppController::initializeMvvDriftCompensation()
{
    resetMvvDriftCompensation();
    if (!isMvvDriftCompensationEnabled() || !m_motorController) {
        return;
    }

    const double unitsPerLiter = readCurveResetUnitsPerLiter();
    if (unitsPerLiter <= 0.0) {
        qWarning() << "MVV drift compensation disabled: invalid unitsPerLiter" << unitsPerLiter;
        return;
    }

    int32_t originPosition = 0;
    QString positionError;
    const int toleranceUnits = qMax(1000, static_cast<int>(std::ceil(unitsPerLiter * mvvDriftDeadbandLiters())));
    if (!readStableAbsolutePosition("MVV漂移补偿起点", originPosition, positionError, toleranceUnits, false)) {
        qWarning() << "MVV drift compensation disabled:" << positionError;
        return;
    }

    m_mvvDriftCompensationActive = true;
    m_mvvDriftOriginPosition = originPosition;
    m_mvvDriftLastPosition = originPosition;
    m_mvvDriftPositiveLimitDirection = mvvPositiveLimitDirection();
    m_mvvDriftUnitsPerLiter = unitsPerLiter;

    qDebug().noquote()
        << QString("MVVDriftCompensationStart origin=%1 unitsPerLiter=%2 axisDirection=%3 intervalMs=%4 timeoutMs=%5 gain=%6 maxBias=%7 deadbandL=%8")
               .arg(m_mvvDriftOriginPosition)
               .arg(m_mvvDriftUnitsPerLiter, 0, 'f', 3)
               .arg(m_mvvDriftPositiveLimitDirection)
               .arg(mvvDriftSampleIntervalMs())
               .arg(mvvDriftReadTimeoutMs())
               .arg(mvvDriftGainPerSecond(), 0, 'f', 3)
               .arg(mvvDriftMaxBiasFlowLps(), 0, 'f', 3)
               .arg(mvvDriftDeadbandLiters(), 0, 'f', 3);
}

double AppController::updateMvvDriftCompensation(qint64 nowMs)
{
    if (!m_mvvDriftCompensationActive || !m_motorController) {
        return 0.0;
    }

    if (m_lastMvvDriftSampleMs > 0 && (nowMs - m_lastMvvDriftSampleMs) < mvvDriftSampleIntervalMs()) {
        return m_mvvDriftBiasFlow;
    }
    m_lastMvvDriftSampleMs = nowMs;

    bool readOk = false;
    const int32_t currentPosition = m_motorController->getCurrentAbsolutePositionFast(mvvDriftReadTimeoutMs(), &readOk);
    if (!readOk || currentPosition == -1) {
        ++m_mvvDriftReadFailures;
        return m_mvvDriftBiasFlow;
    }

    MVVDriftCompensationConfig config;
    config.unitsPerLiter = m_mvvDriftUnitsPerLiter;
    config.positiveLimitDirection = m_mvvDriftPositiveLimitDirection;
    config.gainPerSecond = mvvDriftGainPerSecond();
    config.maxBiasFlowLps = mvvDriftMaxBiasFlowLps();
    config.deadbandUnits = static_cast<int>(std::ceil(m_mvvDriftUnitsPerLiter * mvvDriftDeadbandLiters()));

    m_mvvDriftLastPosition = currentPosition;
    const MVVCurveParams params = activeMvvParams(m_currentWaveIndex + 1);
    const double expectedDisplacementLiters = MVVCurveGenerator::calculateVolume(m_currentTime, params)
                                              * m_pefCorrectionFactor;
    m_mvvDriftBiasFlow = calculateMVVDriftCompensationFlow(m_mvvDriftOriginPosition,
                                                           currentPosition,
                                                           expectedDisplacementLiters,
                                                           config);
    ++m_mvvDriftSamples;

    if (m_lastMvvDriftLogMs <= 0 || (nowMs - m_lastMvvDriftLogMs) >= 1000) {
        m_lastMvvDriftLogMs = nowMs;
        const double signedErrorLiters = static_cast<double>(currentPosition - m_mvvDriftOriginPosition)
                                         * static_cast<double>(m_mvvDriftPositiveLimitDirection)
                                         / m_mvvDriftUnitsPerLiter;
        const int64_t expectedOffsetUnits = static_cast<int64_t>(
            std::llround(expectedDisplacementLiters * m_mvvDriftUnitsPerLiter));
        const int64_t expectedPosition = static_cast<int64_t>(m_mvvDriftOriginPosition)
                                         - expectedOffsetUnits * static_cast<int64_t>(m_mvvDriftPositiveLimitDirection);
        const double phaseErrorLiters = static_cast<double>(currentPosition - expectedPosition)
                                        * static_cast<double>(m_mvvDriftPositiveLimitDirection)
                                        / m_mvvDriftUnitsPerLiter;
        qDebug().noquote()
            << QString("MVVDriftCompensation sample=%1 t=%2s origin=%3 expected=%4 current=%5 driftL=%6 phaseErrorL=%7 biasFlow=%8 failures=%9")
                   .arg(m_mvvDriftSamples)
                   .arg(m_currentTime, 0, 'f', 3)
                   .arg(m_mvvDriftOriginPosition)
                   .arg(expectedPosition)
                   .arg(currentPosition)
                   .arg(signedErrorLiters, 0, 'f', 4)
                   .arg(phaseErrorLiters, 0, 'f', 4)
                   .arg(m_mvvDriftBiasFlow, 0, 'f', 4)
                   .arg(m_mvvDriftReadFailures);
    }

    return m_mvvDriftBiasFlow;
}

void AppController::logMvvDriftCompensationSummary(const QString &reason)
{
    if (m_mvvDriftSamples <= 0 && m_mvvDriftReadFailures <= 0) {
        return;
    }

    const double signedErrorLiters = m_mvvDriftUnitsPerLiter > 0.0
        ? static_cast<double>(m_mvvDriftLastPosition - m_mvvDriftOriginPosition)
              * static_cast<double>(m_mvvDriftPositiveLimitDirection)
              / m_mvvDriftUnitsPerLiter
        : 0.0;
    qDebug().noquote()
        << QString("MVVDriftCompensationSummary reason=%1 active=%2 samples=%3 failures=%4 origin=%5 last=%6 finalDriftL=%7 finalBiasFlow=%8")
               .arg(reason)
               .arg(m_mvvDriftCompensationActive ? "true" : "false")
               .arg(m_mvvDriftSamples)
               .arg(m_mvvDriftReadFailures)
               .arg(m_mvvDriftOriginPosition)
               .arg(m_mvvDriftLastPosition)
               .arg(signedErrorLiters, 0, 'f', 4)
               .arg(m_mvvDriftBiasFlow, 0, 'f', 4);
}

MVVCurveParams AppController::sanitizedManualMvvParams(double tidalVolumeLiters, double averageFlowLps, int cycleCount) const
{
    const double boundedVolume = qBound(0.1, tidalVolumeLiters, 10.0);
    const double boundedSpeed = qBound(0.1, averageFlowLps, 10.0);
    const int boundedCycles = qBound(1, cycleCount, 60);
    return MVVCurveGenerator::createCustomParams(boundedVolume, boundedSpeed, boundedCycles);
}

MVVCurveParams AppController::activeMvvParams(int param) const
{
    if (param == MVV_MANUAL_PARAM && m_manualMvvConfigured) {
        return m_manualMvvParams;
    }
    if (m_standardMvvCycleCountOverride > 0) {
        return MVVCurveGenerator::getCurveParams(param, m_standardMvvCycleCountOverride);
    }
    return MVVCurveGenerator::getCurveParams(param);
}

void AppController::setManualMvvParams(double tidalVolumeLiters, double averageFlowLps, int cycleCount)
{
    m_manualMvvParams = sanitizedManualMvvParams(tidalVolumeLiters, averageFlowLps, cycleCount);
    m_manualMvvConfigured = true;
}

void AppController::setStandardMVVCycleCount(int cycleCount)
{
    m_standardMvvCycleCountOverride = qBound(1, cycleCount, 60);
}

void AppController::onMeasuredFlowSampleTimeout()
{
    if (!m_motorController || !m_motorController->isConnected() || !m_simTimer->isActive()) {
        return;
    }

    const bool pefWindowActive = m_curvePefPeakFlow > 0.0
            && m_currentTargetFlow >= m_curvePefPeakFlow * m_curvePefHoldThresholdRatio;
    const qint64 sampleMs = QDateTime::currentMSecsSinceEpoch();
    ++m_measuredFlowActualSamples;
    const double sampleTime = qBound(0.0,
                                     static_cast<double>(sampleMs - m_simStartTime) / 1000.0,
                                     m_totalSimTime);
    m_currentMeasuredFlow = m_currentTargetFlow;
    if (pefWindowActive) {
        ++m_measuredFlowPeakWindowSamples;
        m_measuredFlowPeakWindowFlowSum += m_currentMeasuredFlow;
        if (m_currentMeasuredFlow > m_measuredFlowPeakFlow) {
            m_measuredFlowPeakFlow = m_currentMeasuredFlow;
            m_measuredFlowPeakRpm = 0.0;
            m_measuredFlowPeakTime = sampleTime;
            m_measuredFlowTargetAtPeak = m_currentTargetFlow;
        }
    }
    emit measuredFlowSampled(sampleTime, m_currentMeasuredFlow);
    emit flowChanged(m_currentMeasuredFlow);
}

CurveMotionExtents AppController::calculateCurveMotionExtents(int type, int param) const
{
    CurveMotionExtents extents = {0.0, 0.0};
    if (param <= 0) {
        return extents;
    }

    auto flowAt = [this, type, param](double t) {
        if (type == 26) {
            if (ATS26HardcodedCurves::instance()->hasCurve(param)) {
                return ATS26HardcodedCurves::instance()->getFlow(param, t);
            }
            ATS26CurveGenerator gen;
            return gen.calculateFlow(param, t);
        }
        if (type == MVV_SIM_TYPE) {
            const MVVCurveParams params = activeMvvParams(param);
            return MVVCurveGenerator::calculateFlow(t, params);
        }
        if (type == 13) {
            const C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(param);
            return C1C13CurveGenerator::calculateFlow(t, params);
        }
        const ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(param);
        return ATS24CurveGenerator::calculateFlow(t, params);
    };

    double endTime = 0.0;
    if (type == 26) {
        endTime = ATS26HardcodedCurves::instance()->hasCurve(param)
            ? ATS26HardcodedCurves::instance()->getTotalTime(param)
            : 18.0;
    } else if (type == MVV_SIM_TYPE) {
        const MVVCurveParams params = activeMvvParams(param);
        endTime = params.totalTime;
    } else if (type == 13) {
        const C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(param);
        endTime = C1C13CurveGenerator::getExpirationStartTime(params) + params.totalTime;
    } else {
        const ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(param);
        endTime = params.totalTime;
    }

    double cumulativeLiters = 0.0;
    const double dt = 0.01;
    const double pefCorrectionFactor = readPefCorrectionFactor(type, param);
    const double resetSafetyPefFactor = qMax(1.0, pefCorrectionFactor);
    const double volumeTravelLinearSlope = readVolumeTravelLinearSlope();
    for (double t = 0.0; t < endTime; t += dt) {
        const double flow = (flowAt(t) + flowAt(t + dt)) * 0.5;
        const double pefCorrectedFlow = flow * resetSafetyPefFactor;
        cumulativeLiters += -applyVolumeFlowLinearCompensation(pefCorrectedFlow, volumeTravelLinearSlope) * dt;
        extents = updateCurveMotionExtents(extents, cumulativeLiters);
    }
    return extents;
}

bool AppController::readPersistedActuatorCoverExtended(bool fallback) const
{
    QString value = getConfigItem(ACTUATOR_STATE_FILE, "Actuator", "cover_extended").trimmed().toLower();
    if (value.isEmpty()) {
        value = getConfigItem("/config.ini", "Actuator", "cover_extended").trimmed().toLower();
    }
    if (value == "true" || value == "1" || value == "yes") {
        return true;
    }
    if (value == "false" || value == "0" || value == "no") {
        return false;
    }
    return fallback;
}

void AppController::setActuatorCoverExtended(bool extended, const QString &reason)
{
    const bool changed = (m_actuatorCoverExtended != extended);
    m_actuatorCoverExtended = extended;
    if (changed) {
        setConfigItem(ACTUATOR_STATE_FILE, "Actuator", "cover_extended", extended ? "true" : "false");
        setConfigItem("/config.ini", "Actuator", "cover_extended", extended ? "true" : "false");
        qDebug() << "Actuator cover state persisted:"
                 << "extended=" << extended
                 << "reason=" << reason;
        emit actuatorCoverExtendedChanged(extended);
    }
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
        if (shouldUseATS26HardcodedCurve(26, curveIndex, ATS26HardcodedCurves::instance()->hasCurve(curveIndex))) {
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

QVariantList AppController::getMVVPreviewData(int waveIndex, int mode)
{
    QVariantList list;
    const MVVCurveParams params = activeMvvParams(waveIndex + 1);
    std::vector<std::pair<double, double> > data;

    if (mode == 0) {
        data = MVVCurveGenerator::generateFlowTimeData(params, 0.02);
    } else if (mode == 1) {
        data = MVVCurveGenerator::generateFlowVolumeData(params, 0.02);
    } else {
        data = MVVCurveGenerator::generateVolumeTimeData(params, 0.02);
    }

    for (const auto &point : data) {
        list.append(QPointF(point.first, point.second));
    }
    return list;
}

QVariantMap AppController::getMVVCurveParams(int waveIndex)
{
    QVariantMap map;
    const MVVCurveParams params = activeMvvParams(waveIndex + 1);
    map["MVV"] = params.minuteVentilationLMin;
    map["PEF"] = params.peakFlow;
    map["BPM"] = params.breathsPerMinute;
    map["VT"] = params.tidalVolumeLiters;
    map["Speed"] = params.averageFlowLps;
    map["Cycles"] = params.cycleCount;
    map["totalTime"] = params.totalTime;
    return map;
}

QVariantList AppController::getManualMVVPreviewData(double tidalVolumeLiters, double averageFlowLps, int cycleCount, int mode)
{
    QVariantList list;
    const MVVCurveParams params = sanitizedManualMvvParams(tidalVolumeLiters, averageFlowLps, cycleCount);
    std::vector<std::pair<double, double> > data;

    if (mode == 0) {
        data = MVVCurveGenerator::generateFlowTimeData(params, 0.02);
    } else if (mode == 1) {
        data = MVVCurveGenerator::generateFlowVolumeData(params, 0.02);
    } else {
        data = MVVCurveGenerator::generateVolumeTimeData(params, 0.02);
    }

    for (const auto &point : data) {
        list.append(QPointF(point.first, point.second));
    }
    return list;
}

QVariantMap AppController::getManualMVVCurveParams(double tidalVolumeLiters, double averageFlowLps, int cycleCount)
{
    QVariantMap map;
    const MVVCurveParams params = sanitizedManualMvvParams(tidalVolumeLiters, averageFlowLps, cycleCount);
    map["MVV"] = params.minuteVentilationLMin;
    map["PEF"] = params.peakFlow;
    map["BPM"] = params.breathsPerMinute;
    map["VT"] = params.tidalVolumeLiters;
    map["Speed"] = params.averageFlowLps;
    map["Cycles"] = params.cycleCount;
    map["totalTime"] = params.totalTime;
    return map;
}

Q_INVOKABLE QVariantMap AppController::getCalibrationParams()
{
    QString configPath = "/config.ini";
    CalibrationParams params = CalibrationParams::getDefault();

    QString val;
    val = getConfigItem(configPath, "Calibration", "one_speed_value");
    if (!val.isEmpty()) params.oneSpeedValue = val.toUInt();
    bool refSpeedOk = false;
    double referenceOneSpeed = getConfigItem(configPath, "Calibration", "curve_reference_one_speed_value").toDouble(&refSpeedOk);
    bool refDiameterOk = false;
    const double referenceDiameterMm = getConfigItem(configPath, "Calibration", "curve_reference_cylinder_diameter_mm").toDouble(&refDiameterOk);
    bool currentDiameterOk = false;
    const double currentDiameterMm = getConfigItem(configPath, "Calibration", "cylinder_diameter_mm").toDouble(&currentDiameterOk);
    if (refSpeedOk && referenceOneSpeed > 0.0 && refDiameterOk && referenceDiameterMm > 0.0 && currentDiameterOk && currentDiameterMm > 0.0) {
        params.oneSpeedValue = roundedCurveOneSpeedValue(
            calculateCurveOneSpeedFromReferenceCylinder(referenceOneSpeed, referenceDiameterMm, currentDiameterMm));
    }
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
    bool volumeCorrectionOk = false;
    double volumeTravelCorrectionFactor = getConfigItem(configPath, "Calibration", "volume_travel_correction_factor").toDouble(&volumeCorrectionOk);
    if (!volumeCorrectionOk || volumeTravelCorrectionFactor <= 0.0) {
        volumeTravelCorrectionFactor = DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR;
    }
    volumeTravelCorrectionFactor = qBound(MIN_VOLUME_TRAVEL_CORRECTION_FACTOR, volumeTravelCorrectionFactor, MAX_VOLUME_TRAVEL_CORRECTION_FACTOR);
    bool linearSlopeOk = false;
    double volumeTravelLinearSlope = getConfigItem(configPath, "Calibration", "volume_travel_linear_slope").toDouble(&linearSlopeOk);
    if (!linearSlopeOk || volumeTravelLinearSlope <= 0.0) {
        volumeTravelLinearSlope = DEFAULT_VOLUME_TRAVEL_LINEAR_SLOPE;
    }
    volumeTravelLinearSlope = qBound(MIN_VOLUME_TRAVEL_LINEAR_SLOPE, volumeTravelLinearSlope, MAX_VOLUME_TRAVEL_LINEAR_SLOPE);
    bool linearOffsetOk = false;
    double volumeTravelLinearOffsetMm = getConfigItem(configPath, "Calibration", "volume_travel_linear_offset_mm").toDouble(&linearOffsetOk);
    if (!linearOffsetOk) {
        volumeTravelLinearOffsetMm = DEFAULT_VOLUME_TRAVEL_LINEAR_OFFSET_MM;
    }
    volumeTravelLinearOffsetMm = qBound(MIN_VOLUME_TRAVEL_LINEAR_OFFSET_MM, volumeTravelLinearOffsetMm, MAX_VOLUME_TRAVEL_LINEAR_OFFSET_MM);
    const double volumeStartForwardOffsetMm = readVolumeStartForwardOffsetMm(configPath);
    const double curveResetInhaleOffsetMm = readCurveResetInhaleOffsetMm(configPath);
    bool positiveLimitOk = false;
    const qint64 positiveLimitPosition = getConfigItem(configPath, "Calibration", "pos_limit").toLongLong(&positiveLimitOk);
    bool negativeLimitOk = false;
    const qint64 negativeLimitPosition = getConfigItem(configPath, "Calibration", "neg_limit").toLongLong(&negativeLimitOk);
    bool softwarePositiveLimitOk = false;
    const qint64 softwarePositiveLimitPosition = getConfigItem(configPath, "Calibration", "soft_pos_limit").toLongLong(&softwarePositiveLimitOk);
    bool softwareNegativeLimitOk = false;
    const qint64 softwareNegativeLimitPosition = getConfigItem(configPath, "Calibration", "soft_neg_limit").toLongLong(&softwareNegativeLimitOk);
    bool driveAccelOk = false;
    const int driveSpeedAccelMs = getConfigItem(configPath, "Calibration", "drive_speed_accel_ms").toInt(&driveAccelOk);
    bool driveDecelOk = false;
    const int driveSpeedDecelMs = getConfigItem(configPath, "Calibration", "drive_speed_decel_ms").toInt(&driveDecelOk);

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
    map["volumeTravelCorrectionFactor"] = volumeTravelCorrectionFactor;
    map["volumeTravelLinearSlope"] = volumeTravelLinearSlope;
    map["volumeTravelLinearOffsetMm"] = volumeTravelLinearOffsetMm;
    map["volumeStartForwardOffsetMm"] = volumeStartForwardOffsetMm;
    map["curveResetInhaleOffsetMm"] = curveResetInhaleOffsetMm;
    map["positiveLimitPosition"] = positiveLimitOk ? positiveLimitPosition : 0;
    map["negativeLimitPosition"] = negativeLimitOk ? negativeLimitPosition : 0;
    map["softwarePositiveLimitPosition"] = softwarePositiveLimitOk ? softwarePositiveLimitPosition : 0;
    map["softwareNegativeLimitPosition"] = softwareNegativeLimitOk ? softwareNegativeLimitPosition : 0;
    map["driveSpeedAccelMs"] = qBound(MIN_DRIVE_SPEED_DYNAMICS_MS,
                                      (driveAccelOk && driveSpeedAccelMs >= MIN_DRIVE_SPEED_DYNAMICS_MS)
                                          ? driveSpeedAccelMs
                                          : DEFAULT_DRIVE_SPEED_ACCEL_MS,
                                      MAX_DRIVE_SPEED_DYNAMICS_MS);
    map["driveSpeedDecelMs"] = qBound(MIN_DRIVE_SPEED_DYNAMICS_MS,
                                      (driveDecelOk && driveSpeedDecelMs >= MIN_DRIVE_SPEED_DYNAMICS_MS)
                                          ? driveSpeedDecelMs
                                          : DEFAULT_DRIVE_SPEED_DECEL_MS,
                                      MAX_DRIVE_SPEED_DYNAMICS_MS);
    return map;
}

Q_INVOKABLE void AppController::saveCalibrationParams(QVariantMap paramsMap)
{
    QString configPath = "/config.ini";

    auto readExistingDouble = [&configPath](const QString &key, double fallback) {
        bool ok = false;
        const double value = getConfigItem(configPath, "Calibration", key).toDouble(&ok);
        return ok ? value : fallback;
    };
    auto readParamDouble = [&paramsMap, &readExistingDouble](const QString &paramKey,
                                                             const QString &configKey,
                                                             double fallback) {
        bool ok = false;
        const double value = paramsMap.value(paramKey).toDouble(&ok);
        if (ok) {
            return value;
        }
        return readExistingDouble(configKey, fallback);
    };

    if (paramsMap.contains("oneSpeedValue")) {
        setConfigItem(configPath, "Calibration", "one_speed_value", paramsMap["oneSpeedValue"].toString());
    }
    if (paramsMap.contains("oneCricleValue")) {
        setConfigItem(configPath, "Calibration", "one_cricle_value", paramsMap["oneCricleValue"].toString());
    }
    if (paramsMap.contains("controlPeriod")) {
        setConfigItem(configPath, "Calibration", "control_period", paramsMap["controlPeriod"].toString());
    }
    if (paramsMap.contains("positionKp")) {
        setConfigItem(configPath, "Calibration", "position_kp", QString::number(paramsMap["positionKp"].toDouble(), 'f', 6));
    }
    if (paramsMap.contains("maxCorrection")) {
        setConfigItem(configPath, "Calibration", "max_correction", QString::number(paramsMap["maxCorrection"].toDouble(), 'f', 2));
    }
    if (paramsMap.contains("positionReadInterval")) {
        setConfigItem(configPath, "Calibration", "position_read_interval", paramsMap["positionReadInterval"].toString());
    }
    if (paramsMap.contains("lookAheadTime")) {
        setConfigItem(configPath, "Calibration", "look_ahead_time", QString::number(paramsMap["lookAheadTime"].toDouble(), 'f', 2));
    }
    if (paramsMap.contains("smoothingNormal")) {
        setConfigItem(configPath, "Calibration", "smoothing_normal", QString::number(paramsMap["smoothingNormal"].toDouble(), 'f', 2));
    }
    if (paramsMap.contains("smoothingCritical")) {
        setConfigItem(configPath, "Calibration", "smoothing_critical", QString::number(paramsMap["smoothingCritical"].toDouble(), 'f', 2));
    }
    if (paramsMap.contains("driveSpeedAccelMs")) {
        const int boundedAccelMs = qBound(MIN_DRIVE_SPEED_DYNAMICS_MS,
                                          paramsMap["driveSpeedAccelMs"].toInt(),
                                          MAX_DRIVE_SPEED_DYNAMICS_MS);
        setConfigItem(configPath, "Calibration", "drive_speed_accel_ms", QString::number(boundedAccelMs));
    }
    if (paramsMap.contains("driveSpeedDecelMs")) {
        const int boundedDecelMs = qBound(MIN_DRIVE_SPEED_DYNAMICS_MS,
                                          paramsMap["driveSpeedDecelMs"].toInt(),
                                          MAX_DRIVE_SPEED_DYNAMICS_MS);
        setConfigItem(configPath, "Calibration", "drive_speed_decel_ms", QString::number(boundedDecelMs));
    }
    const double existingVolumeTravelCorrectionFactor = readVolumeTravelCorrectionFactorFromConfig(configPath);
    const double existingVolumeStartForwardOffsetMm = readVolumeStartForwardOffsetMm(configPath);
    const double volumeTravelCorrectionFactor = qBound(MIN_VOLUME_TRAVEL_CORRECTION_FACTOR,
                                                       readParamDouble("volumeTravelCorrectionFactor",
                                                                       "volume_travel_correction_factor",
                                                                       existingVolumeTravelCorrectionFactor),
                                                       MAX_VOLUME_TRAVEL_CORRECTION_FACTOR);
    setConfigItem(configPath, "Calibration", "volume_travel_correction_factor", QString::number(volumeTravelCorrectionFactor, 'f', 4));
    const double volumeTravelLinearSlope = qBound(MIN_VOLUME_TRAVEL_LINEAR_SLOPE,
                                                  readParamDouble("volumeTravelLinearSlope",
                                                                  "volume_travel_linear_slope",
                                                                  DEFAULT_VOLUME_TRAVEL_LINEAR_SLOPE),
                                                  MAX_VOLUME_TRAVEL_LINEAR_SLOPE);
    setConfigItem(configPath, "Calibration", "volume_travel_linear_slope", QString::number(volumeTravelLinearSlope, 'f', 4));
    m_volumeTravelLinearSlope = volumeTravelLinearSlope;
    const double volumeTravelLinearOffsetMm = qBound(MIN_VOLUME_TRAVEL_LINEAR_OFFSET_MM,
                                                     readParamDouble("volumeTravelLinearOffsetMm",
                                                                     "volume_travel_linear_offset_mm",
                                                                     DEFAULT_VOLUME_TRAVEL_LINEAR_OFFSET_MM),
                                                     MAX_VOLUME_TRAVEL_LINEAR_OFFSET_MM);
    setConfigItem(configPath, "Calibration", "volume_travel_linear_offset_mm", QString::number(volumeTravelLinearOffsetMm, 'f', 2));
    const double volumeStartForwardOffsetMm = qBound(MIN_VOLUME_START_FORWARD_OFFSET_MM,
                                                     readParamDouble("volumeStartForwardOffsetMm",
                                                                     "volume_start_forward_offset_mm",
                                                                     DEFAULT_VOLUME_START_FORWARD_OFFSET_MM),
                                                     MAX_VOLUME_START_FORWARD_OFFSET_MM);
    setConfigItem(configPath, "Calibration", "volume_start_forward_offset_mm", QString::number(volumeStartForwardOffsetMm, 'f', 1));
    const double curveResetInhaleOffsetMm = qBound(MIN_CURVE_RESET_INHALE_OFFSET_MM,
                                                   readParamDouble("curveResetInhaleOffsetMm",
                                                                   "curve_reset_inhale_offset_mm",
                                                                   DEFAULT_CURVE_RESET_INHALE_OFFSET_MM),
                                                   curveResetInhaleOffsetMaxMm(configPath));
    setConfigItem(configPath, "Calibration", "curve_reset_inhale_offset_mm", QString::number(curveResetInhaleOffsetMm, 'f', 1));
    bool existingPositiveLimitOk = false;
    const qint64 existingPositiveLimit = getConfigItem(configPath, "Calibration", "pos_limit").toLongLong(&existingPositiveLimitOk);
    bool existingNegativeLimitOk = false;
    const qint64 existingNegativeLimit = getConfigItem(configPath, "Calibration", "neg_limit").toLongLong(&existingNegativeLimitOk);
    bool existingSoftwarePositiveLimitOk = false;
    const qint64 existingSoftwarePositiveLimit = getConfigItem(configPath, "Calibration", "soft_pos_limit").toLongLong(&existingSoftwarePositiveLimitOk);
    bool existingSoftwareNegativeLimitOk = false;
    const qint64 existingSoftwareNegativeLimit = getConfigItem(configPath, "Calibration", "soft_neg_limit").toLongLong(&existingSoftwareNegativeLimitOk);
    const bool hasNewHardwareLimits = paramsMap.contains("positiveLimitPosition") && paramsMap.contains("negativeLimitPosition");
    const qint64 newPositiveLimit = hasNewHardwareLimits
                                        ? paramsMap["positiveLimitPosition"].toLongLong()
                                        : existingPositiveLimit;
    const qint64 newNegativeLimit = hasNewHardwareLimits
                                        ? paramsMap["negativeLimitPosition"].toLongLong()
                                        : existingNegativeLimit;
    const bool hardwareLimitsChanged = hasNewHardwareLimits
                                       && (!existingPositiveLimitOk || !existingNegativeLimitOk
                                           || existingPositiveLimit != newPositiveLimit
                                           || existingNegativeLimit != newNegativeLimit);
    const bool hasNewSoftwareLimits = paramsMap.contains("softwarePositiveLimitPosition") && paramsMap.contains("softwareNegativeLimitPosition");
    const qint64 newSoftwarePositiveLimit = hasNewSoftwareLimits
                                                ? paramsMap["softwarePositiveLimitPosition"].toLongLong()
                                                : existingSoftwarePositiveLimit;
    const qint64 newSoftwareNegativeLimit = hasNewSoftwareLimits
                                                ? paramsMap["softwareNegativeLimitPosition"].toLongLong()
                                                : existingSoftwareNegativeLimit;
    const bool softwareLimitsChanged = hasNewSoftwareLimits
                                       && (!existingSoftwarePositiveLimitOk || !existingSoftwareNegativeLimitOk
                                           || existingSoftwarePositiveLimit != newSoftwarePositiveLimit
                                           || existingSoftwareNegativeLimit != newSoftwareNegativeLimit);
    const bool limitsChanged = hardwareLimitsChanged || softwareLimitsChanged;
    const bool derivedTargetInputsChanged = limitsChanged
                                            || std::abs(existingVolumeTravelCorrectionFactor - volumeTravelCorrectionFactor) > 0.0001
                                            || std::abs(existingVolumeStartForwardOffsetMm - volumeStartForwardOffsetMm) > 0.01;

    if (paramsMap.contains("positiveLimitPosition")) {
        setConfigItem(configPath, "Calibration", "pos_limit",
                      QString::number(newPositiveLimit));
    }
    if (paramsMap.contains("negativeLimitPosition")) {
        setConfigItem(configPath, "Calibration", "neg_limit",
                      QString::number(newNegativeLimit));
    }
    if (paramsMap.contains("softwarePositiveLimitPosition")) {
        setConfigItem(configPath, "Calibration", "soft_pos_limit",
                      QString::number(newSoftwarePositiveLimit));
    }
    if (paramsMap.contains("softwareNegativeLimitPosition")) {
        setConfigItem(configPath, "Calibration", "soft_neg_limit",
                      QString::number(newSoftwareNegativeLimit));
    }
    qint64 preferredPositiveLimit = 0;
    qint64 preferredNegativeLimit = 0;
    if (readPreferredPositionLimitPair(preferredPositiveLimit, preferredNegativeLimit)) {
        if (!derivedTargetInputsChanged) {
            qDebug() << "Refreshing derived limit targets from current calibration UI values";
        }
        updateDerivedLimitTargetsFromLimits(configPath,
                                            preferredPositiveLimit,
                                            preferredNegativeLimit,
                                            volumeTravelCorrectionFactor);
    }

    // For compatibility
    if (paramsMap.contains("oneSpeedValue")) {
        setConfigItem(configPath, "System", "one_speed", paramsMap["oneSpeedValue"].toString());
    }
    if (paramsMap.contains("oneCricleValue")) {
        setConfigItem(configPath, "System", "one_cricle", paramsMap["oneCricleValue"].toString());
    }
    
    emit calibrationLogAdded("配置已保存到文件");
}

Q_INVOKABLE bool AppController::applyDriveSoftwareLimits()
{
    auto logMessage = [this](const QString &message) {
        qDebug() << message;
        emit calibrationLogAdded(message);
    };

    autoConnectMotor();
    if (!m_motorController || !m_motorController->isConnected()) {
        logMessage("软件限位下发失败: 电机控制器未连接");
        return false;
    }

    bool positiveOk = false;
    const qint64 positiveLimit = getConfigItem("/config.ini", "Calibration", "soft_pos_limit").toLongLong(&positiveOk);
    bool negativeOk = false;
    const qint64 negativeLimit = getConfigItem("/config.ini", "Calibration", "soft_neg_limit").toLongLong(&negativeOk);
    if (!positiveOk || !negativeOk) {
        logMessage("软件限位下发失败: 未配置正向/反向软件限位");
        return false;
    }
    if (positiveLimit <= negativeLimit) {
        logMessage(QString("软件限位下发失败: 正向限位%1必须大于反向限位%2")
                       .arg(positiveLimit)
                       .arg(negativeLimit));
        return false;
    }
    if (positiveLimit > 2147483647LL || positiveLimit < -2147483648LL ||
        negativeLimit > 2147483647LL || negativeLimit < -2147483648LL) {
        logMessage("软件限位下发失败: 限位值超出驱动器32位指令单位范围");
        return false;
    }

    if (m_simTimer && m_simTimer->isActive()) {
        logMessage("下发软件限位前先停止当前曲线运行");
        stopMotor();
    }
    m_motorController->setMotorSpeed(0);
    m_motorController->disableMotor();
    QThread::msleep(100);

    const int32_t currentPosition = m_motorController->getCurrentAbsolutePosition();
    if (currentPosition == -1) {
        logMessage("软件限位下发失败: 当前绝对位置读取失败");
        return false;
    }
    if (currentPosition < negativeLimit || currentPosition > positiveLimit) {
        logMessage(QString("当前位置%1不在软件限位范围[%2, %3]内，仍将写入并立即启用，由驱动器处理软件限位状态")
                       .arg(currentPosition)
                       .arg(negativeLimit)
                       .arg(positiveLimit));
    }

    logMessage(QString("开始下发驱动器软件限位: 正向%1，反向%2，立即启用")
                   .arg(positiveLimit)
                   .arg(negativeLimit));
    m_motorController->stopMotorMonitoring();
    const bool result = m_motorController->configureDriveSoftwareLimits(static_cast<int32_t>(positiveLimit),
                                                                        static_cast<int32_t>(negativeLimit),
                                                                        true);
    m_motorController->startMotorMonitoring();

    if (result) {
        logMessage("驱动器软件限位已下发并立即生效，回读确认一致");
    } else {
        logMessage("驱动器软件限位下发失败: 485写参数或回读确认失败");
    }
    return result;
}

Q_INVOKABLE bool AppController::applyDriveSpeedDynamics()
{
    auto logMessage = [this](const QString &message) {
        qDebug() << message;
        emit calibrationLogAdded(message);
    };

    autoConnectMotor();
    if (!m_motorController || !m_motorController->isConnected()) {
        logMessage("驱动器速度参数下发失败: 电机控制器未连接");
        return false;
    }

    bool accelOk = false;
    const int configuredAccelMs = getConfigItem("/config.ini", "Calibration", "drive_speed_accel_ms").toInt(&accelOk);
    bool decelOk = false;
    const int configuredDecelMs = getConfigItem("/config.ini", "Calibration", "drive_speed_decel_ms").toInt(&decelOk);
    const int accelMs = qBound(MIN_DRIVE_SPEED_DYNAMICS_MS,
                               (accelOk && configuredAccelMs >= MIN_DRIVE_SPEED_DYNAMICS_MS)
                                   ? configuredAccelMs
                                   : DEFAULT_DRIVE_SPEED_ACCEL_MS,
                               MAX_DRIVE_SPEED_DYNAMICS_MS);
    const int decelMs = qBound(MIN_DRIVE_SPEED_DYNAMICS_MS,
                               (decelOk && configuredDecelMs >= MIN_DRIVE_SPEED_DYNAMICS_MS)
                                   ? configuredDecelMs
                                   : DEFAULT_DRIVE_SPEED_DECEL_MS,
                               MAX_DRIVE_SPEED_DYNAMICS_MS);

    if (m_simTimer && m_simTimer->isActive()) {
        logMessage("下发速度参数前先停止当前曲线运行");
        stopMotor();
    }
    m_motorController->setMotorSpeed(0);
    QThread::msleep(50);

    logMessage(QString("开始下发驱动器速度参数: H06.05加速%1ms，H06.06减速%2ms")
                   .arg(accelMs)
                   .arg(decelMs));
    m_motorController->stopMotorMonitoring();
    const bool result = m_motorController->configureDriveSpeedDynamics(accelMs, decelMs);
    m_motorController->startMotorMonitoring();

    if (result) {
        logMessage(QString("驱动器速度参数已下发并回读确认: 加速%1ms，减速%2ms")
                       .arg(accelMs)
                       .arg(decelMs));
    } else {
        logMessage("驱动器速度参数下发失败: 485写参数或回读确认失败");
    }
    return result;
}

int AppController::getVolumePositionSpeedRpm() const
{
    bool ok = false;
    const int speed = getConfigItem("/config.ini", "Calibration", "volume_position_speed_rpm").toInt(&ok);
    return qMin((ok && speed > 0) ? speed : DEFAULT_VOLUME_POSITION_SPEED_RPM, 6000);
}

void AppController::saveVolumePositionSpeedRpm(int speedRpm)
{
    const int boundedSpeed = qMin(speedRpm > 0 ? speedRpm : DEFAULT_VOLUME_POSITION_SPEED_RPM, 6000);
    setConfigItem("/config.ini", "Calibration", "volume_position_speed_rpm", QString::number(boundedSpeed));
    qDebug() << "Volume position speed persisted:" << boundedSpeed << "rpm";
}

double AppController::getVolumeTravelCorrectionFactor(double volumeLiters) const
{
    return readVolumeTravelCorrectionFactor(volumeLiters);
}

void AppController::saveVolumeTravelCorrectionFactor(double volumeLiters, double factor)
{
    const double volumeTravelCorrectionFactor = sanitizeVolumeTravelCorrectionFactor(factor);
    setConfigItem("/config.ini", "Calibration", volumeTravelCorrectionConfigKey(volumeLiters),
                  QString::number(volumeTravelCorrectionFactor, 'f', 4));
    emit calibrationLogAdded(QString("容积%1L行程修正系数已保存: %2")
                                 .arg(volumeLiters, 0, 'f', 0)
                                 .arg(volumeTravelCorrectionFactor, 0, 'f', 4));
}

Q_INVOKABLE double AppController::getPefCorrectionFactor() const
{
    return m_pefCorrectionFactor;
}

Q_INVOKABLE void AppController::savePefCorrectionFactor(double factor)
{
    m_pefCorrectionFactor = sanitizePefCorrectionFactor(factor);
    setConfigItem("/config.ini", "Calibration", "pef_correction_factor",
                  QString::number(m_pefCorrectionFactor, 'f', 3));
    emit calibrationLogAdded(QString("PEF修正系数已保存: %1").arg(m_pefCorrectionFactor, 0, 'f', 3));
}

Q_INVOKABLE double AppController::getCurvePefCorrectionFactor(int type, int param) const
{
    return readPefCorrectionFactor(type, param);
}

Q_INVOKABLE void AppController::saveCurvePefCorrectionFactor(int type, int param, double factor)
{
    m_pefCorrectionFactor = sanitizePefCorrectionFactor(factor);
    setConfigItem("/config.ini", "Calibration", pefCorrectionConfigKey(type, param),
                  QString::number(m_pefCorrectionFactor, 'f', 3));
    emit calibrationLogAdded(QString("PEF修正系数已保存: 曲线%1-%2 = %3")
                                 .arg(type)
                                 .arg(param)
                                 .arg(m_pefCorrectionFactor, 0, 'f', 3));
}

Q_INVOKABLE int AppController::getCurvePefHoldMs(int type, int param) const
{
    return readCurvePefTimingMs(QStringLiteral("curve_pef_hold_ms"),
                                type,
                                param,
                                DEFAULT_CURVE_PEF_HOLD_MS,
                                MIN_CURVE_PEF_HOLD_MS,
                                MAX_CURVE_PEF_HOLD_MS);
}

Q_INVOKABLE int AppController::getCurvePefRampMs(int type, int param) const
{
    return readCurvePefTimingMs(QStringLiteral("curve_pef_ramp_ms"),
                                type,
                                param,
                                DEFAULT_CURVE_PEF_RAMP_MS,
                                MIN_CURVE_PEF_RAMP_MS,
                                MAX_CURVE_PEF_RAMP_MS);
}

Q_INVOKABLE void AppController::saveCurvePefTiming(int type, int param, int rampMs, int holdMs)
{
    const int boundedRampMs = qBound(MIN_CURVE_PEF_RAMP_MS, rampMs, MAX_CURVE_PEF_RAMP_MS);
    const int boundedHoldMs = qBound(MIN_CURVE_PEF_HOLD_MS, holdMs, MAX_CURVE_PEF_HOLD_MS);
    setConfigItem("/config.ini", "Calibration", curvePefTimingConfigKey(QStringLiteral("curve_pef_ramp_ms"), type, param),
                  QString::number(boundedRampMs));
    setConfigItem("/config.ini", "Calibration", curvePefTimingConfigKey(QStringLiteral("curve_pef_hold_ms"), type, param),
                  QString::number(boundedHoldMs));
    emit calibrationLogAdded(QString("PEF峰值时间已保存: 曲线%1-%2 上升%3ms 保持%4ms")
                                 .arg(type)
                                 .arg(param)
                                 .arg(boundedRampMs)
                                 .arg(boundedHoldMs));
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
        const int32_t position = m_motorController->getCurrentAbsolutePosition();
        QString positionError;
        const bool positionReadable = (position != -1);
        const bool positionInConfiguredRange = positionReadable && isAbsolutePositionUsable(position, positionError, 0, true, false);
        if (!positionReadable) {
            positionError = "无法读取绝对位置";
        }
        map["position"] = positionReadable ? QVariant(position) : QVariant(QString("无效"));
        map["rawPosition"] = position;
        map["positionValid"] = positionReadable;
        map["positionInConfiguredRange"] = positionInConfiguredRange;
        map["positionError"] = positionError;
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
     map["volumeTravelCorrectionFactor"] = DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR;
     map["volumeTravelLinearSlope"] = DEFAULT_VOLUME_TRAVEL_LINEAR_SLOPE;
     map["volumeTravelLinearOffsetMm"] = DEFAULT_VOLUME_TRAVEL_LINEAR_OFFSET_MM;
     map["volumeStartForwardOffsetMm"] = DEFAULT_VOLUME_START_FORWARD_OFFSET_MM;
     map["curveResetInhaleOffsetMm"] = DEFAULT_CURVE_RESET_INHALE_OFFSET_MM;
     saveCalibrationParams(map);
     emit calibrationLogAdded("已恢复默认配置");
}

int AppController::getScreenBrightness() const
{
    const QString dir = backlightDirectory();
    if (dir.isEmpty()) {
        qWarning() << "Screen brightness read failed: no backlight device";
        return 100;
    }

    int brightness = 0;
    int maxBrightness = 0;
    if (!readIntFile(dir + "/brightness", brightness) || !readIntFile(dir + "/max_brightness", maxBrightness) || maxBrightness <= 0) {
        qWarning() << "Screen brightness read failed:" << dir;
        return 100;
    }

    return qBound(1, ((maxBrightness - brightness) * 100 + maxBrightness / 2) / maxBrightness, 100);
}

bool AppController::setScreenBrightness(int percent)
{
    const QString dir = backlightDirectory();
    if (dir.isEmpty()) {
        qWarning() << "Screen brightness write failed: no backlight device";
        return false;
    }

    int maxBrightness = 0;
    if (!readIntFile(dir + "/max_brightness", maxBrightness) || maxBrightness <= 0) {
        qWarning() << "Screen brightness write failed: invalid max_brightness:" << dir;
        return false;
    }

    const int boundedPercent = qBound(1, percent, 100);
    const int rawBrightness = qBound(0, (maxBrightness * (100 - boundedPercent) + 50) / 100, maxBrightness);
    QFile file(dir + "/brightness");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Screen brightness write failed:" << file.fileName() << file.errorString();
        return false;
    }

    QTextStream stream(&file);
    stream << rawBrightness << '\n';
    return stream.status() == QTextStream::Ok;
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
        requestResetToPosition(getConfiguredResetPosition(), "电机复位", DEFAULT_VOLUME_POSITION_SPEED_RPM);
    } else {
        qDebug() << "motorReset: 串口未连接";
        emit calibrationLogAdded("电机复位失败: 串口未连接");
    }
}

bool AppController::ensureActuatorExtendedBeforeMotorRun(const QString &runName, const std::function<void()> &action)
{
#ifdef Q_OS_WIN
    qDebug() << "Windows runtime: skip actuator extended limit precheck for" << runName;
    action();
    return true;
#else
    int extendedRaw = -1;
    if (readGpioValue(GPIO_PH11_EXTENDED_LIMIT, extendedRaw) && extendedRaw == GPIO_LIMIT_ACTIVE_LEVEL) {
        setActuatorCoverExtended(true, "运行前伸出限位确认");
        emit calibrationLogAdded(QString("%1: 推杆已在伸出限位，开始运行电机").arg(runName));
        action();
        return true;
    }

    int retractedRaw = -1;
    if (readGpioValue(GPIO_PH19_RETRACTED_LIMIT, retractedRaw) && retractedRaw == GPIO_LIMIT_ACTIVE_LEVEL) {
        setActuatorCoverExtended(false, "运行前收缩限位确认");
    } else if (m_actuatorCoverExtended) {
        emit calibrationLogAdded(QString("%1: 使用本地记录的推杆伸出状态，开始运行电机").arg(runName));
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
        setActuatorCoverExtended(true, "运行前自动伸出到位");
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
    setActuatorCoverExtended(false, "推杆准备取消");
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
        setActuatorCoverExtended(true, "伸出限位到位");
        m_actuatorSafetyTimer->stop();
        m_actuatorLimitPollTimer->stop();
        emit calibrationLogAdded("检测到保护罩伸出到位: 推杆已自动停止");
    } else if (m_actuatorDirection == -1 && retractedActive) {
        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        setActuatorCoverExtended(false, "收缩限位到位");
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
        setActuatorCoverExtended(true, "手动伸出已到位");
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
        setActuatorCoverExtended(false, "手动收缩已到位");
        m_actuatorSafetyTimer->stop();
        emit calibrationLogAdded("推杆收缩已到位: 禁止继续收缩");
        return;
    }

    if (!moveMotorToReverseLimitBeforeActuatorRetract()) {
        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        m_actuatorSafetyTimer->stop();
        m_actuatorLimitPollTimer->stop();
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
        setActuatorCoverExtended(true, "状态轮询伸出限位确认");
    } else if (status["retractedActive"].toBool()) {
        setActuatorCoverExtended(false, "状态轮询收缩限位确认");
    }
    status["coverExtended"] = m_actuatorCoverExtended;

    if (m_actuatorDirection == 1 && status["extendedActive"].toBool()) {
        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        setActuatorCoverExtended(true, "伸出限位自动停止");
        m_actuatorSafetyTimer->stop();
        m_actuatorLimitPollTimer->stop();
        emit calibrationLogAdded("检测到伸出限位: 推杆已自动停止");
    } else if (m_actuatorDirection == -1 && status["retractedActive"].toBool()) {
        setActuatorPins(0, 0);
        m_actuatorDirection = 0;
        setActuatorCoverExtended(false, "收缩限位自动停止");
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
