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

#include <QTimer>
#include <QDateTime>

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
        ATS26CurveGenerator gen;
        CurveParamsATS26 params = gen.getCurveParams(param);
        m_totalSimTime = 12.0; // ATS-26 is normalized to ~12s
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
        data = ATS24CurveGenerator::generateFlowTimeData(params, 0.05); // Use 0.05s for preview density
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
        data = gen.generateFlowTimeData(waveIndex + 1, 0.0, 12.0, 0.05);
    } else if (mode == 1) {
        data = gen.generateFlowVolumeData(waveIndex + 1, 0.0, 12.0, 0.05);
    } else {
        data = gen.generateVolumeTimeData(waveIndex + 1, 0.0, 12.0, 0.05);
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

#endif // APPCONTROLLER_CPP
