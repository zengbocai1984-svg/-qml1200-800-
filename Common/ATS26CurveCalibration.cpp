#include "ATS26CurveCalibration.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <QDebug>

ATS26CurveCalibration::ATS26CurveCalibration ()
{
}

ATS26CurveCalibration::~ATS26CurveCalibration ()
{
    qDeleteAll (m_calibrationData);
    m_calibrationData.clear ();
}

bool ATS26CurveCalibration::loadCalibrationData (const QString &filePath)
{
    QFile file (filePath);
    if (!file.open (QIODevice::ReadOnly))
    {
        qWarning () << "无法打开标定文件:" << filePath;
        return false;
    }

    QByteArray     data = file.readAll ();
    file.close ();

    QJsonDocument doc = QJsonDocument::fromJson (data);
    if (!doc.isObject ())
    {
        qWarning () << "标定文件格式错误";
        return false;
    }

    QJsonObject root   = doc.object ();
    QJsonArray  curves = root["curves"].toArray ();

    for (const QJsonValue &curveValue : curves)
    {
        QJsonObject curveObj = curveValue.toObject ();

        CurveCalibrationData *curveData = new CurveCalibrationData ();
        curveData->curveNumber          = curveObj["curveNumber"].toInt ();
        curveData->curveName            = curveObj["curveName"].toString ();
        curveData->timeStep             = curveObj["timeStep"].toDouble ();
        curveData->speedScale           = curveObj["speedScale"].toDouble (1.0);
        curveData->speedOffset          = curveObj["speedOffset"].toDouble (0.0);
        curveData->timeOffset           = curveObj["timeOffset"].toDouble (0.0);
        curveData->calibrationDate      = curveObj["calibrationDate"].toString ();
        curveData->averageError         = curveObj["averageError"].toDouble ();
        curveData->maxError             = curveObj["maxError"].toDouble ();

        QJsonArray points = curveObj["dataPoints"].toArray ();
        for (const QJsonValue &pointValue : points)
        {
            QJsonObject pointObj = pointValue.toObject ();

            CalibrationPoint point;
            point.time            = pointObj["time"].toDouble ();
            point.targetFlow      = pointObj["targetFlow"].toDouble ();
            point.calibratedSpeed = pointObj["calibratedSpeed"].toDouble ();
            point.measuredFlow    = pointObj["measuredFlow"].toDouble ();

            curveData->dataPoints.append (point);
        }

        m_calibrationData[curveData->curveNumber] = curveData;
    }

    qDebug () << "成功加载" << m_calibrationData.size () << "条曲线的标定数据";
    return true;
}

bool ATS26CurveCalibration::saveCalibrationData (const QString &filePath)
{
    QJsonObject root;
    QJsonArray  curves;

    for (auto it = m_calibrationData.begin (); it != m_calibrationData.end (); ++it)
    {
        CurveCalibrationData *curveData = it.value ();

        QJsonObject curveObj;
        curveObj["curveNumber"]     = curveData->curveNumber;
        curveObj["curveName"]       = curveData->curveName;
        curveObj["timeStep"]        = curveData->timeStep;
        curveObj["speedScale"]      = curveData->speedScale;
        curveObj["speedOffset"]     = curveData->speedOffset;
        curveObj["timeOffset"]      = curveData->timeOffset;
        curveObj["calibrationDate"] = curveData->calibrationDate;
        curveObj["averageError"]    = curveData->averageError;
        curveObj["maxError"]        = curveData->maxError;

        QJsonArray points;
        for (const CalibrationPoint &point : curveData->dataPoints)
        {
            QJsonObject pointObj;
            pointObj["time"]            = point.time;
            pointObj["targetFlow"]      = point.targetFlow;
            pointObj["calibratedSpeed"] = point.calibratedSpeed;
            pointObj["measuredFlow"]    = point.measuredFlow;
            points.append (pointObj);
        }
        curveObj["dataPoints"] = points;

        curves.append (curveObj);
    }

    root["curves"]      = curves;
    root["version"]     = "1.0";
    root["lastModified"] = QDateTime::currentDateTime ().toString (Qt::ISODate);

    QJsonDocument doc (root);

    QFile file (filePath);
    if (!file.open (QIODevice::WriteOnly))
    {
        qWarning () << "无法保存标定文件:" << filePath;
        return false;
    }

    file.write (doc.toJson ());
    file.close ();

    qDebug () << "标定数据已保存到:" << filePath;
    return true;
}

double ATS26CurveCalibration::getCalibratedSpeed (int curveNumber, double time)
{
    if (!m_calibrationData.contains (curveNumber))
    {
        qWarning () << "曲线" << curveNumber << "未标定";
        return 0.0;
    }

    CurveCalibrationData *curveData = m_calibrationData[curveNumber];

    // 应用时间偏移
    double adjustedTime = time + curveData->timeOffset;

    // 插值获取速度
    double speed = interpolate (curveData->dataPoints, adjustedTime);

    // 应用速度缩放和偏移
    speed = speed * curveData->speedScale + curveData->speedOffset;

    return speed;
}

double ATS26CurveCalibration::interpolate (const QVector<CalibrationPoint> &points, double time)
{
    if (points.isEmpty ())
    {
        return 0.0;
    }

    // 如果时间在第一个点之前
    if (time <= points.first ().time)
    {
        return points.first ().calibratedSpeed;
    }

    // 如果时间在最后一个点之后
    if (time >= points.last ().time)
    {
        return points.last ().calibratedSpeed;
    }

    // 线性插值
    for (int i = 0; i < points.size () - 1; ++i)
    {
        if (time >= points[i].time && time <= points[i + 1].time)
        {
            double t0 = points[i].time;
            double t1 = points[i + 1].time;
            double v0 = points[i].calibratedSpeed;
            double v1 = points[i + 1].calibratedSpeed;

            // 线性插值公式
            double ratio = (time - t0) / (t1 - t0);
            return v0 + (v1 - v0) * ratio;
        }
    }

    return 0.0;
}

void ATS26CurveCalibration::addCalibrationPoint (int curveNumber, const CalibrationPoint &point)
{
    if (!m_calibrationData.contains (curveNumber))
    {
        CurveCalibrationData *newCurve = new CurveCalibrationData ();
        newCurve->curveNumber          = curveNumber;
        newCurve->curveName            = QString ("ATS26 Curve %1").arg (curveNumber);
        newCurve->timeStep             = 0.01;
        newCurve->speedScale           = 1.0;
        newCurve->speedOffset          = 0.0;
        newCurve->timeOffset           = 0.0;
        m_calibrationData[curveNumber] = newCurve;
    }

    m_calibrationData[curveNumber]->dataPoints.append (point);
}

void ATS26CurveCalibration::setCurveCompensation (int curveNumber, double speedScale, double speedOffset, double timeOffset)
{
    if (m_calibrationData.contains (curveNumber))
    {
        m_calibrationData[curveNumber]->speedScale  = speedScale;
        m_calibrationData[curveNumber]->speedOffset = speedOffset;
        m_calibrationData[curveNumber]->timeOffset  = timeOffset;
    }
}

CurveCalibrationData *ATS26CurveCalibration::getCurveData (int curveNumber)
{
    return m_calibrationData.value (curveNumber, nullptr);
}

bool ATS26CurveCalibration::isCurveCalibrated (int curveNumber)
{
    return m_calibrationData.contains (curveNumber) && !m_calibrationData[curveNumber]->dataPoints.isEmpty ();
}
