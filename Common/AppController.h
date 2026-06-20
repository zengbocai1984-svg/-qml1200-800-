#ifndef APPCONTROLLER_H
#define APPCONTROLLER_H

#include <QObject>
#include <QString>
#include <QVector>
#include <functional>
#include <cstdint>
#include "MotorController.h"
#include "LungFunctionCalculator.h"
#include "CurveResetPlanner.h"
#include "MVVCurveGenerator.h"

// 将 AppController 封装为管理底层逻辑向 QML 暴露的唯一上下文
class AppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isConnected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(double currentVolume READ currentVolume NOTIFY volumeChanged)
    Q_PROPERTY(double volumeCalibrationProgress READ volumeCalibrationProgress NOTIFY volumeCalibrationProgressChanged)
    Q_PROPERTY(double currentFlow READ currentFlow NOTIFY flowChanged)
    Q_PROPERTY(double currentTime READ currentTime NOTIFY currentTimeChanged)
    Q_PROPERTY(bool actuatorCoverExtended READ isActuatorCoverExtended NOTIFY actuatorCoverExtendedChanged)
    Q_PROPERTY(bool curveStartResetInProgress READ isCurveStartResetInProgress NOTIFY curveStartResetInProgressChanged)

public:
    explicit AppController(QObject *parent = nullptr);
    ~AppController();

    // 暴露核心驱动的单例供 C++ 其他模块使用（如果需要）
    MotorController* motorController() const { return m_motorController; }
    LungFunctionCalculator* lungCalculator() const { return m_lungCalculator; }

    bool isConnected() const;
    double currentVolume() const;
    double volumeCalibrationProgress() const;
    double currentFlow() const;
    double currentTime() const { return m_currentTime; }
    bool isCurveStartResetInProgress() const { return m_curveStartResetInProgress; }

    Q_INVOKABLE bool startMotor(int type, int param);
    Q_INVOKABLE bool runCalibrationVolume(double volumeLiters, double cylinderDiameterMm, int speedRpm);
    Q_INVOKABLE void stopMotor();
    Q_INVOKABLE void requestCalibration(int speedRpm = -1);
    Q_INVOKABLE void requestCurveCalibration(int speedRpm = -1);
    Q_INVOKABLE void requestSelectedCurveCalibration(int type, int param, int speedRpm = -1);

    // ATS-24 Preview Data
    Q_INVOKABLE QVariantList getATS24PreviewData(int waveIndex, int mode);
    Q_INVOKABLE QVariantMap getATS24CurveParams(int waveIndex);

    // ATS-26 Preview Data
    Q_INVOKABLE QVariantList getATS26PreviewData(int waveIndex, int mode);
    Q_INVOKABLE QVariantMap getATS26CurveParams(int waveIndex);

    // C1-C13 Preview Data
    Q_INVOKABLE QVariantList getC1C13PreviewData(int waveIndex, int mode);
    Q_INVOKABLE QVariantMap getC1C13CurveParams(int waveIndex);

    // MVV Preview Data
    Q_INVOKABLE QVariantList getMVVPreviewData(int waveIndex, int mode);
    Q_INVOKABLE QVariantMap getMVVCurveParams(int waveIndex);
    Q_INVOKABLE void setStandardMVVCycleCount(int cycleCount);
    Q_INVOKABLE QVariantList getManualMVVPreviewData(double tidalVolumeLiters, double averageFlowLps, int cycleCount, int mode);
    Q_INVOKABLE QVariantMap getManualMVVCurveParams(double tidalVolumeLiters, double averageFlowLps, int cycleCount);
    Q_INVOKABLE bool startManualMVV(double tidalVolumeLiters, double averageFlowLps, int cycleCount);
    Q_INVOKABLE void requestManualMVVCalibration(double tidalVolumeLiters, double averageFlowLps, int cycleCount, int speedRpm = -1);

    // Calibration
    Q_INVOKABLE QVariantMap getCalibrationParams();
    Q_INVOKABLE void saveCalibrationParams(QVariantMap params);
    Q_INVOKABLE bool applyDriveSoftwareLimits();
    Q_INVOKABLE bool applyDriveSpeedDynamics();
    Q_INVOKABLE int getVolumePositionSpeedRpm() const;
    Q_INVOKABLE void saveVolumePositionSpeedRpm(int speedRpm);
    Q_INVOKABLE double getVolumeTravelCorrectionFactor(double volumeLiters) const;
    Q_INVOKABLE void saveVolumeTravelCorrectionFactor(double volumeLiters, double factor);
    Q_INVOKABLE double getPefCorrectionFactor() const;
    Q_INVOKABLE void savePefCorrectionFactor(double factor);
    Q_INVOKABLE double getCurvePefCorrectionFactor(int type, int param) const;
    Q_INVOKABLE void saveCurvePefCorrectionFactor(int type, int param, double factor);
    Q_INVOKABLE int getCurvePefHoldMs(int type, int param) const;
    Q_INVOKABLE int getCurvePefRampMs(int type, int param) const;
    Q_INVOKABLE void saveCurvePefTiming(int type, int param, int rampMs, int holdMs);
    Q_INVOKABLE void moveToMiddle();
    Q_INVOKABLE void testRun();
    Q_INVOKABLE QVariantMap getMotorStatus();
    Q_INVOKABLE void resetDefaultCalibration();
    Q_INVOKABLE void motorEnable();
    Q_INVOKABLE void motorDisable();
    Q_INVOKABLE void motorForward(int speed);
    Q_INVOKABLE void motorBackward(int speed);
    Q_INVOKABLE void motorReset();
    Q_INVOKABLE void actuatorExtend();
    Q_INVOKABLE void actuatorRetract();
    Q_INVOKABLE void actuatorStop();
    Q_INVOKABLE bool actuatorToggleCover();
    Q_INVOKABLE bool isActuatorCoverExtended() const;
    Q_INVOKABLE QVariantMap getActuatorLimitStatus();
    Q_INVOKABLE void startStartupAutoCalibration();
    Q_INVOKABLE int getScreenBrightness() const;
    Q_INVOKABLE bool setScreenBrightness(int percent);

signals:
    void connectionChanged(bool connected);
    void volumeChanged(double vol);
    void volumeCalibrationProgressChanged();
    void flowChanged(double flow);
    void measuredFlowSampled(double time, double flow);
    void currentTimeChanged(double time);
    void simulationStarted();
    void simulationFinished();
    void calibrationLogAdded(QString message);
    void volumeResetPromptRequested(QString message);
    void actuatorRunBlocked(QString message);
    void actuatorCoverExtendedChanged(bool extended);
    void curveStartResetInProgressChanged(bool inProgress);

private slots:
    // 连接到底层信号的槽函数以实时更新
    void onMotorStatusUpdated();
    void onSimulationTimeout();
    void onMeasuredFlowSampleTimeout();

private:
    MotorController* m_motorController;
    LungFunctionCalculator* m_lungCalculator;
    
    QTimer* m_simTimer;
    QTimer* m_actuatorSafetyTimer;
    QTimer* m_actuatorPrepareTimer;
    QTimer* m_actuatorLimitPollTimer;
    QTimer* m_measuredFlowTimer;
    double  m_currentTime;
    double  m_volumeCalibrationProgress;
    double  m_currentTargetFlow;
    double  m_currentMeasuredFlow;
    double  m_totalSimTime;
    int     m_currentWaveIndex;
    int     m_currentSimType;
    int     m_lastCommandedSpeed;
    qint64  m_lastCurveSpeedCommandMs;
    qint64  m_lastCurveSpeedDiagMs;
    int     m_curveSpeedDiagSamples;
    qint64  m_lastCurvePeakCommandDiagMs;
    int     m_curvePeakCommandDiagSamples;
    qint64  m_lastCurveUiUpdateMs;
    qint64  m_lastCurveFlowUpdateMs;
    qint64  m_simStartTime;
    bool    m_startupCalibrationInProgress;
    bool    m_startupCalibrationCompleted;
    int     m_actuatorDirection;
    bool    m_actuatorCoverExtended;
    bool    m_waitingActuatorForMotorStart;
    bool    m_volumeCalibrationRunning;
    bool    m_resetMotionInProgress;
    bool    m_curveStartResetInProgress;
    qint64  m_actuatorPrepareStartTime;
    double  m_pefCorrectionFactor;
    double  m_volumeTravelLinearSlope;
    double  m_curvePefPeakFlow;
    double  m_curvePefFixedWindowStartTime;
    double  m_conditionedTargetFlow;
    double  m_conditionedPeakFlow;
    double  m_curvePefPeakHoldUntilTime;
    double  m_lastPefConditioningTime;
    int     m_curvePefHoldMs;
    int     m_curvePefRampMs;
    int     m_curvePefFallMs;
    double  m_curvePefHoldThresholdRatio;
    double  m_rawPefMaxFlow;
    double  m_conditionedPefMaxFlow;
    int     m_pefHoldTriggeredSamples;
    int     m_pefRampLimitedSamples;
    int     m_curvePeakMinCommandWrites;
    int     m_curvePeakForceWritesRemaining;
    bool    m_curvePeakMinCommandWritesActivated;
    bool    m_curvePefBypassRampInFixedWindow;
    bool    m_curvePefHoldAfterRamp;
    struct CurvePefSpeedPoint
    {
        double timeSeconds;
        int32_t speedMilliRpm;
    };
    QVector<CurvePefSpeedPoint> m_curvePefSpeedTable;
    bool    m_curvePefSpeedTableEnabled;
    qint64  m_lastCurveTimerTickMs;
    int     m_curveTimerSamples;
    qint64  m_curveMaxTimerIntervalMs;
    int     m_curveSpeedCommandAttempts;
    int     m_curveSpeedCommandWrites;
    int     m_curveSpeedCommandFailures;
    qint64  m_lastCurveSpeedCommandWriteMs;
    qint64  m_curveMaxSpeedCommandIntervalMs;
    int     m_curvePeakWindowCommandWrites;
    qint64  m_lastCurvePeakActualSpeedDiagMs;
    int     m_curvePeakActualSpeedSamples;
    int     m_curvePeakActualSpeedFailures;
    double  m_curvePeakActualCommandRpmSum;
    double  m_curvePeakActualRpmSum;
    double  m_curvePeakActualMaxAbsErrorRpm;
    qint64  m_curvePeakActualMaxReadMs;
    int     m_measuredFlowActualSamples;
    int     m_measuredFlowActualFailures;
    int     m_measuredFlowPeakWindowSamples;
    int     m_measuredFlowPeakWindowFailures;
    double  m_measuredFlowPeakWindowFlowSum;
    double  m_measuredFlowPeakFlow;
    double  m_measuredFlowPeakRpm;
    double  m_measuredFlowPeakTime;
    double  m_measuredFlowTargetAtPeak;
    qint64  m_measuredFlowMaxReadMs;
    bool    m_mvvDriftCompensationActive;
    int     m_standardMvvCycleCountOverride;
    int32_t m_mvvDriftOriginPosition;
    int32_t m_mvvDriftLastPosition;
    int     m_mvvDriftPositiveLimitDirection;
    double  m_mvvDriftBiasFlow;
    double  m_mvvDriftUnitsPerLiter;
    qint64  m_lastMvvDriftSampleMs;
    qint64  m_lastMvvDriftLogMs;
    int     m_mvvDriftSamples;
    int     m_mvvDriftReadFailures;
    bool    m_manualMvvConfigured;
    MVVCurveParams m_manualMvvParams;
    std::function<void()> m_pendingMotorStartAction;

    void autoConnectMotor();
    void scheduleStartupAutoCalibration();
    void runStartupAutoCalibration();
    bool captureStartupLimitPosition(bool targetPositiveLimit, int32_t &limitPosition, QString &errorMessage);
    bool driveToStartupLimit(bool targetPositiveLimit, int16_t speed, int32_t &limitPosition, QString &errorMessage);
    void finishStartupAutoCalibration(bool success, const QString &message);
    int32_t getConfiguredResetPosition() const;
    bool readConfiguredCurveResetPosition(int32_t &resetPosition, QString &errorMessage) const;
    bool calculateSelectedCurveResetPosition(int type, int param, int32_t &resetPosition, QString &message) const;
    bool readConfiguredVolumeStartPosition(int32_t &startPosition, QString &errorMessage) const;
    bool readConfiguredPositionLimits(int32_t &minPosition, int32_t &maxPosition) const;
    void updateDerivedLimitTargetsFromLimits(const QString &configPath,
                                             qint64 positiveLimit,
                                             qint64 negativeLimit,
                                             double volumeTravelCorrectionFactor);
    void requestResetToPosition(int32_t targetPosition, const QString &resetName, int speedRpm);
    int absolutePositionGuardUnits(int fallbackToleranceUnits) const;
    bool isAbsolutePositionUsable(int32_t position, QString &errorMessage, int toleranceUnits, bool rejectSuspiciousZero, bool checkHardwareLimits);
    bool readStableAbsolutePosition(const QString &stageName, int32_t &position, QString &errorMessage, int toleranceUnits, bool checkHardwareLimits = true);
    bool recoverFromActiveLimitForReset(const QString &resetName, int speedRpm, int toleranceUnits);
    bool moveMotorToAbsolutePosition(int32_t targetPosition, const QString &stageName, int speedRpm, int timeoutMs, int toleranceUnits);
    bool ensureCurveResetPositionBeforeStart(int type, int param);
    void setCurveStartResetInProgress(bool inProgress);
    bool moveMotorToReverseLimitBeforeActuatorRetract();
    bool shouldUseATS26HardcodedControl() const;
    void executeATS26HardcodedFlowTimeControl(qint64 nowMs);
    int curveSpeedCommandIntervalMs() const;
    bool sendCurveMotorSpeedCommand(int32_t motorSpeedMilliRpm);
    void resetCurveSpeedCommandTracking();
    void logCurveSpeedDiagnostic(double displayTargetFlow, double correctedTargetFlow, uint16_t oneSpeedValue, int32_t motorSpeedMilliRpm);
    int curveUiUpdateIntervalMs() const;
    void emitCurveUiUpdateIfDue(qint64 nowMs, bool force);
    void emitCurveFlowUpdateIfDue(qint64 nowMs, bool force);
    bool isCurvePeakActualSpeedDiagEnabled() const;
    void resetCurvePeakActualSpeedDiagnostic();
    void logCurvePeakActualSpeedDiagnostic(double displayTargetFlow, uint16_t oneSpeedValue, int32_t motorSpeedMilliRpm);
    void logCurvePeakActualSpeedSummary(const QString &reason);
    double readPefCorrectionFactor() const;
    double readPefCorrectionFactor(int type, int param) const;
    int readCurvePefTimingMs(const QString &baseKey, int type, int param, int defaultValue, int minValue, int maxValue) const;
    int readCurvePeakMinCommandWrites(int type, int param) const;
    bool readCurvePefBypassRampInFixedWindow(int type, int param) const;
    bool readCurvePefHoldAfterRamp(int type, int param) const;
    bool readCurvePefSpeedTableEnabled(int type, int param) const;
    QVector<CurvePefSpeedPoint> readCurvePefSpeedTable(int type, int param) const;
    bool lookupCurvePefSpeedOverrideMilliRpm(int32_t &motorSpeedMilliRpm) const;
    double applyPefCorrection(double targetFlow) const;
    void resetPefPeakConditioning(int type, int param);
    double estimateCurvePefPeakFlow(int type, int param) const;
    double estimateCurvePefPeakTime(int type, int param) const;
    double readCurvePefFixedWindowStartTime(int type, int param, double estimatedPeakTime) const;
    bool isAts26FixedPefWindowActive() const;
    double applyPefPeakConditioning(double displayTargetFlow);
    void logPefPeakConditioningSummary(const QString &reason);
    void resetCurveTimingStats();
    void updateCurveTimingStats(bool speedCommandAttempted, bool speedCommandSent, bool speedCommandOk);
    void logCurveTimingSummary(const QString &reason);
    double readVolumeTravelCorrectionFactor(double volumeLiters) const;
    double readVolumeTravelLinearSlope() const;
    double applyCurveSpeedTravelCorrection(double targetFlow) const;
    double readCurveResetUnitsPerLiter() const;
    bool isMeasuredFlowActualSpeedSamplingEnabled() const;
    int measuredFlowSampleIntervalMs() const;
    double measuredFlowSpeedToCommandScale() const;
    void resetMeasuredFlowTracking();
    void logMeasuredFlowActualSpeedSummary(const QString &reason);
    void startMeasuredFlowSampling();
    void stopMeasuredFlowSampling();
    bool isMvvDriftCompensationEnabled() const;
    int mvvDriftSampleIntervalMs() const;
    int mvvDriftReadTimeoutMs() const;
    double mvvDriftGainPerSecond() const;
    double mvvDriftMaxBiasFlowLps() const;
    double mvvDriftDeadbandLiters() const;
    int mvvPositiveLimitDirection() const;
    void resetMvvDriftCompensation();
    void initializeMvvDriftCompensation();
    double updateMvvDriftCompensation(qint64 nowMs);
    void logMvvDriftCompensationSummary(const QString &reason);
    void setVolumeCalibrationProgress(double progress);
    MVVCurveParams sanitizedManualMvvParams(double tidalVolumeLiters, double averageFlowLps, int cycleCount) const;
    MVVCurveParams activeMvvParams(int param) const;
    void setManualMvvParams(double tidalVolumeLiters, double averageFlowLps, int cycleCount);
    CurveMotionExtents calculateCurveMotionExtents(int type, int param) const;
    bool readPersistedActuatorCoverExtended(bool fallback) const;
    void setActuatorCoverExtended(bool extended, const QString &reason = QString());
    bool ensureActuatorExtendedBeforeMotorRun(const QString &runName, const std::function<void()> &action);
    void pollActuatorExtendedForMotorRun();
    void abortPendingMotorStart(const QString &message);
    bool startMotorAfterActuatorReady(int type, int param);
    void runCalibrationVolumeAfterActuatorReady(double volumeLiters, double cylinderDiameterMm, int speedRpm);
    void pollActuatorLimitStatus();
    bool setActuatorPins(int pl11Value, int pl10Value);
    bool writeGpioValue(int gpioNumber, int value);
    bool readGpioValue(int gpioNumber, int &value);
};

#endif // APPCONTROLLER_H
