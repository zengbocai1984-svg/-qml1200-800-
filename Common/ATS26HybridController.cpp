#include "ATS26HybridController.h"
#include <QDebug>
#include <QtMath>

ATS26HybridController::ATS26HybridController (QObject *parent)
    : QObject (parent), m_controlMode (MODE_AUTO), m_calibration (nullptr), m_generator (nullptr), m_leadTime (0.1), m_overshootGain (0.3), m_lastTargetSpeed (0.0), m_lastTime (0.0)
{
    m_calibration = new ATS26CurveCalibration ();
}

ATS26HybridController::~ATS26HybridController ()
{
    delete m_calibration;
}

void ATS26HybridController::initialize (ATS26CurveGenerator *generator)
{
    m_generator = generator;
    qDebug () << "ATS26HybridController 已初始化";
}

bool ATS26HybridController::loadCalibrationData (const QString &filePath)
{
    if (!m_calibration)
    {
        return false;
    }
    return m_calibration->loadCalibrationData (filePath);
}

bool ATS26HybridController::saveCalibrationData (const QString &filePath)
{
    if (!m_calibration)
    {
        return false;
    }
    return m_calibration->saveCalibrationData (filePath);
}

void ATS26HybridController::setControlMode (ATS26ControlMode mode)
{
    if (m_controlMode != mode)
    {
        m_controlMode = mode;
        m_notifiedCurves.clear (); // 清空通知记录，新模式下重新通知
        emit modeChanged (mode);

        QString modeStr;
        switch (mode)
        {
            case MODE_GENERIC_ALGORITHM:
                modeStr = "通用算法";
                break;
            case MODE_CALIBRATION_DATA:
                modeStr = "标定数据";
                break;
            case MODE_AUTO:
                modeStr = "自动选择";
                break;
        }
        qDebug () << "控制模式已切换到:" << modeStr;
    }
}

bool ATS26HybridController::isCurveCalibrated (int curveNumber)
{
    return m_calibration && m_calibration->isCurveCalibrated (curveNumber);
}

ATS26ControlMode ATS26HybridController::getEffectiveMode (int curveNumber)
{
    if (m_controlMode == MODE_CALIBRATION_DATA)
    {
        return MODE_CALIBRATION_DATA;
    }
    else if (m_controlMode == MODE_GENERIC_ALGORITHM)
    {
        return MODE_GENERIC_ALGORITHM;
    }
    else
    { // MODE_AUTO
        return isCurveCalibrated (curveNumber) ? MODE_CALIBRATION_DATA : MODE_GENERIC_ALGORITHM;
    }
}

double ATS26HybridController::getControlSpeed (int curveNumber, double elapsedTime, double currentTime)
{
    ATS26ControlMode effectiveMode = getEffectiveMode (curveNumber);

    double speed = 0.0;

    if (effectiveMode == MODE_CALIBRATION_DATA)
    {
        // 使用标定数据
        speed = m_calibration->getCalibratedSpeed (curveNumber, elapsedTime);

        // 如果是自动模式且这是第一次使用标定数据，发出信号
        if (m_controlMode == MODE_AUTO && !m_notifiedCurves.contains (curveNumber))
        {
            emit modeSwitched (curveNumber, MODE_CALIBRATION_DATA, "使用标定数据");
            m_notifiedCurves.insert (curveNumber);
        }
    }
    else
    {
        // 使用通用算法
        speed = calculateGenericSpeed (curveNumber, elapsedTime, currentTime);

        // 如果是自动模式且降级到通用算法，发出警告
        if (m_controlMode == MODE_AUTO && !m_notifiedCurves.contains (curveNumber))
        {
            emit modeSwitched (curveNumber, MODE_GENERIC_ALGORITHM, "曲线未标定，使用通用算法");
            m_notifiedCurves.insert (curveNumber);
        }
    }

    return speed;
}

double ATS26HybridController::calculateGenericSpeed (int curveNumber, double elapsedTime, double currentTime)
{
    if (!m_generator)
    {
        qWarning () << "ATS26 生成器未初始化";
        return 0.0;
    }

    // 1. 时间前置：获取未来时刻的目标速度
    double futureTime  = elapsedTime + m_leadTime;
    double futureFlow  = m_generator->calculateFlow (curveNumber, futureTime);
    double targetSpeed = flowToMotorSpeed (futureFlow);

    // 2. 计算加速度
    double dt = currentTime - m_lastTime;

    if (dt > 0.001) // 避免除以零
    {
        double acceleration = (targetSpeed - m_lastTargetSpeed) / dt;

        // 3. 速度超调补偿
        double overshoot      = acceleration * m_overshootGain;
        double optimizedSpeed = targetSpeed + overshoot;

        // 4. 更新历史
        m_lastTargetSpeed = targetSpeed;
        m_lastTime        = currentTime;

        // 5. 限幅（根据您的实际情况调整）
        const double maxSpeed = 10000.0; // 示例值，需要根据实际电机调整
        return qBound (0.0, optimizedSpeed, maxSpeed);
    }

    // 首次调用或时间间隔太小
    m_lastTargetSpeed = targetSpeed;
    m_lastTime        = currentTime;
    return targetSpeed;
}

double ATS26HybridController::flowToMotorSpeed (double flow)
{
    // TODO: 根据您的机械参数调整这个转换公式
    // 这里需要根据实际的机械传动比、注射器直径等参数来计算
    // 示例：假设 1 L/s = 1000 RPM（这只是示例，需要实际测量）
    return flow * 1000.0;
}

void ATS26HybridController::setGenericAlgorithmParams (double leadTime, double overshootGain)
{
    m_leadTime      = leadTime;
    m_overshootGain = overshootGain;
    qDebug () << "通用算法参数已更新: leadTime =" << leadTime << ", overshootGain =" << overshootGain;
}

void ATS26HybridController::getGenericAlgorithmParams (double &leadTime, double &overshootGain)
{
    leadTime      = m_leadTime;
    overshootGain = m_overshootGain;
}
