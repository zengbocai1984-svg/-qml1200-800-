#include "ATS26HardcodedCurves.h"
#include "ATS26CurveGenerator.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QPointF>
#include <QDebug>
#include <algorithm>
#include <cmath>

ATS26HardcodedCurves* ATS26HardcodedCurves::s_instance = nullptr;

ATS26HardcodedCurves::ATS26HardcodedCurves()
{
    initializeCurves();
}

ATS26HardcodedCurves* ATS26HardcodedCurves::instance()
{
    if (!s_instance)
    {
        s_instance = new ATS26HardcodedCurves();
    }
    return s_instance;
}

void ATS26HardcodedCurves::initializeCurves()
{
    // 初始化所有硬编码曲线
    initializeCurve1();
    initializeCurve2();
    initializeCurve3();
    initializeCurve4();
    initializeCurve5();
    initializeCurve6();
}

void ATS26HardcodedCurves::initializeCurve5()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // 1. 潮气呼吸 (0 - 11s)
    // 峰值 +/- 0.5 L/s, 周期 2s => w = pi
    while (t <= 11.0) {
        // sin(pi * t)
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.28s) - 使用正弦波形成平滑曲线
    double deep_start = 11.0;
    double deep_end = 12.28;
    double peak_inhale_flow = -2.65;

    while (t <= deep_end) {
        double progress = (t - deep_start) / (deep_end - deep_start);
        // 半正弦波：sin(π * progress) 从 0 -> 1 -> 0，形成平滑U形
        double flow = peak_inhale_flow * std::sin(3.1415926535 * progress);
        points.push_back({t, flow});
        t += dt;
    }

    // 3. 等待 (12.28s - 12.58s)
    // 从 12.58s 开始爆发 (为了让 PEF 在 12.70s 到达)
    double blast_start_time = 12.58;
    while (t < blast_start_time) {
        points.push_back({t, 0.0});
        t += dt;
    }

    // 4. 爆发呼气 ATS26-5 (12.58s - 16.30s)
    double pef = 3.629;
    double tau = 0.69;
    double rise_time = 0.12;
    double hold_time = 0.20; // 保持 0.2s
    double blast_end_time = 16.30;

    while (t <= blast_end_time) {
        double t_blast = t - blast_start_time;
        double flow = 0.0;

        if (t_blast <= rise_time) {
            // 上升期
            flow = pef * (t_blast / rise_time);
        } else if (t_blast <= (rise_time + hold_time)) {
            // 平台期 (Hold)
            flow = pef;
        } else {
            // 衰减期
            double decay_time = t_blast - (rise_time + hold_time);
            flow = pef * std::exp(-decay_time / tau);
        }
        points.push_back({t, flow});
        t += dt;
    }
    
    points.push_back({t, 0.0});
    m_curves[5] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 5 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve1()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // 1. 潮气呼吸 (0 - 11s)
    // 改为先呼气（正流速）
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.28s) - 使用正弦波形成平滑曲线
    double deep_start = 11.0;
    double deep_end = 12.28;
    double peak_inhale_flow = -2.644;

    while (t <= deep_end) {
        double progress = (t - deep_start) / (deep_end - deep_start);
        // 半正弦波：sin(π * progress) 从 0 -> 1 -> 0，形成平滑U形
        double flow = peak_inhale_flow * std::sin(3.1415926535 * progress);
        points.push_back({t, flow});
        t += dt;
    }

    // 3. 等待 (直到 12.53s)
    double blast_start_time = 12.53;
    while (t < blast_start_time) {
        points.push_back({t, 0.0});
        t += dt;
    }

    // 4. 爆发呼气 (PEF=7.441, Tau=0.48)
    double pef = 7.441;
    double tau = 0.48;
    double rise_time = 0.094;
    double hold_time = 0.20; 
    double blast_end_time = 16.30;

    while (t <= blast_end_time) {
        double t_blast = t - blast_start_time;
        double flow = 0.0;

        if (t_blast <= rise_time) {
            flow = pef * (t_blast / rise_time);
        } else if (t_blast <= (rise_time + hold_time)) {
            flow = pef;
        } else {
            double decay_time = t_blast - (rise_time + hold_time);
            flow = pef * std::exp(-decay_time / tau);
        }
        points.push_back({t, flow});
        t += dt;
    }
    
    points.push_back({t, 0.0});
    m_curves[1] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 1 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve2()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // 1. 潮气呼吸 (0 - 11s)
    // 改为先呼气（正流速）
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s) - 使用正弦波形成平滑曲线
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -3.0;

    while (t <= deep_end) {
        double progress = (t - deep_start) / (deep_end - deep_start);
        // 半正弦波：sin(π * progress) 从 0 -> 1 -> 0，形成平滑U形
        double flow = peak_inhale_flow * std::sin(3.1415926535 * progress);
        points.push_back({t, flow});
        t += dt;
    }
    
    // 3. 等待 (12.30s - 12.47s)
    double blast_start_time = 12.47;
    while (t < blast_start_time) {
        points.push_back({t, 0.0});
        t += dt;
    }

    // 4. 爆发呼气 (PEF=10.808, Tau=0.3421)
    double pef = 10.808;
    double tau = 0.3421;
    double rise_time = 0.056;
    double hold_time = 0.20; 
    double blast_end_time = 17.0;

    while (t <= blast_end_time) {
        double t_blast = t - blast_start_time;
        double flow = 0.0;

        if (t_blast <= rise_time) {
            flow = pef * (t_blast / rise_time);
        } else if (t_blast <= (rise_time + hold_time)) {
            flow = pef;
        } else {
            double decay_time = t_blast - (rise_time + hold_time);
            flow = pef * std::exp(-decay_time / tau);
        }
        points.push_back({t, flow});
        t += dt;
    }
    
    points.push_back({t, 0.0});
    m_curves[2] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 2 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve3()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // 1. 潮气呼吸 (0 - 11s) - 先呼气（正流速）
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s) - 使用正弦波形成平滑曲线
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -1.5;

    while (t <= deep_end) {
        double progress = (t - deep_start) / (deep_end - deep_start);
        // 半正弦波：sin(π * progress) 从 0 -> 1 -> 0，形成平滑U形
        double flow = peak_inhale_flow * std::sin(3.1415926535 * progress);
        points.push_back({t, flow});
        t += dt;
    }
    
    // 3. 等待 (12.30 -> 12.55)
    double blast_start_time = 12.55;
    while (t < blast_start_time) {
        points.push_back({t, 0.0});
        t += dt;
    }

    // 4. 爆发呼气 (PEF=4.794, Tau=0.23225)
    double pef = 4.794;
    double tau = 0.23225;
    double rise_time = 0.069;
    double hold_time = 0.20; 
    double blast_end_time = 17.0;

    while (t <= blast_end_time) {
        double t_blast = t - blast_start_time;
        double flow = 0.0;

        if (t_blast <= rise_time) {
            flow = pef * (t_blast / rise_time);
        } else if (t_blast <= (rise_time + hold_time)) {
            flow = pef;
        } else {
            double decay_time = t_blast - (rise_time + hold_time);
            flow = pef * std::exp(-decay_time / tau);
        }
        points.push_back({t, flow});
        t += dt;
    }
    
    points.push_back({t, 0.0});
    m_curves[3] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 3 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve4()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // 1. 潮气呼吸 (0 - 11s) - 先呼气（正流速）
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s) - 使用正弦波形成平滑曲线
    // FEV1=1.469L，吸入约2L足够
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -1.8;

    while (t <= deep_end) {
        double progress = (t - deep_start) / (deep_end - deep_start);
        double flow = peak_inhale_flow * std::sin(3.1415926535 * progress);
        points.push_back({t, flow});
        t += dt;
    }
    
    // 3. 等待 (12.30 -> 12.55)
    double blast_start_time = 12.55;
    while (t < blast_start_time) {
        points.push_back({t, 0.0});
        t += dt;
    }

    // 4. 爆发呼气 (PEF=4.396, Tau=0.299)
    double pef = 4.396;
    double tau = 0.299;
    double rise_time = 0.0764;
    double hold_time = 0.20; 
    double blast_end_time = 17.0;

    while (t <= blast_end_time) {
        double t_blast = t - blast_start_time;
        double flow = 0.0;

        if (t_blast <= rise_time) {
            flow = pef * (t_blast / rise_time);
        } else if (t_blast <= (rise_time + hold_time)) {
            flow = pef;
        } else {
            double decay_time = t_blast - (rise_time + hold_time);
            flow = pef * std::exp(-decay_time / tau);
        }
        points.push_back({t, flow});
        t += dt;
    }
    
    points.push_back({t, 0.0});
    m_curves[4] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 4 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve6()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // 1. 潮气呼吸 (0 - 11s) - 先呼气（正流速）
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s) - 使用正弦波形成平滑曲线
    // FEV1=1.111L，吸入约1.5L足够
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -1.4;

    while (t <= deep_end) {
        double progress = (t - deep_start) / (deep_end - deep_start);
        double flow = peak_inhale_flow * std::sin(3.1415926535 * progress);
        points.push_back({t, flow});
        t += dt;
    }
    
    // 3. 等待 (12.30 -> 12.55)
    double blast_start_time = 12.55;
    while (t < blast_start_time) {
        points.push_back({t, 0.0});
        t += dt;
    }

    // 4. 爆发呼气 (PEF=3.088, Tau=0.355)
    double pef = 3.088;
    double tau = 0.355;
    double rise_time = 0.0455;
    double hold_time = 0.20; 
    double blast_end_time = 17.0;

    while (t <= blast_end_time) {
        double t_blast = t - blast_start_time;
        double flow = 0.0;

        if (t_blast <= rise_time) {
            flow = pef * (t_blast / rise_time);
        } else if (t_blast <= (rise_time + hold_time)) {
            flow = pef;
        } else {
            double decay_time = t_blast - (rise_time + hold_time);
            flow = pef * std::exp(-decay_time / tau);
        }
        points.push_back({t, flow});
        t += dt;
    }
    
    points.push_back({t, 0.0});
    m_curves[6] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 6 初始化完成, 点数:" << points.size();
}

double ATS26HardcodedCurves::getFlow(int curveNumber, double time)
{
    // 检查曲线是否存在
    if (m_curves.find(curveNumber) == m_curves.end())
    {
        qWarning() << "ATS26HardcodedCurves: 曲线" << curveNumber << "不存在";
        return 0.0;
    }
    
    const auto& curve = m_curves[curveNumber];
    
    if (curve.empty())
    {
        return 0.0;
    }
    
    // 边界检查
    if (time <= curve.front().time)
    {
        return curve.front().flow;
    }
    
    if (time >= curve.back().time)
    {
        return curve.back().flow;
    }
    
    // 二分查找最接近的两个点
    auto it = std::lower_bound(curve.begin(), curve.end(), time,
                                [](const ATS26CurvePoint& p, double t) {
                                    return p.time < t;
                                });
    
    if (it == curve.begin())
    {
        return it->flow;
    }
    
    // 线性插值
    auto prev = it - 1;
    double t1 = prev->time;
    double f1 = prev->flow;
    double t2 = it->time;
    double f2 = it->flow;
    
    double ratio = (time - t1) / (t2 - t1);
    return f1 + ratio * (f2 - f1);
}

bool ATS26HardcodedCurves::hasCurve(int curveNumber)
{
    return m_curves.find(curveNumber) != m_curves.end();
}

double ATS26HardcodedCurves::getTotalTime(int curveNumber)
{
    if (m_curves.find(curveNumber) == m_curves.end())
    {
        return 0.0;
    }
    
    const auto& curve = m_curves[curveNumber];
    if (curve.empty())
    {
        return 0.0;
    }
    
    return curve.back().time;
}

bool ATS26HardcodedCurves::loadFromFile(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        qWarning() << "ATS26HardcodedCurves: 无法打开文件" << filePath;
        return false;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject())
    {
        qWarning() << "ATS26HardcodedCurves: 无效的 JSON 格式";
        return false;
    }
    
    QJsonObject root = doc.object();
    
    // 遍历所有曲线
    for (auto it = root.begin(); it != root.end(); ++it)
    {
        QString key = it.key();
        
        // 解析曲线编号（例如 "curve_5" -> 5）
        if (!key.startsWith("curve_"))
        {
            continue;
        }
        
        int curveNumber = key.mid(6).toInt();
        
        QJsonObject curveObj = it.value().toObject();
        QJsonArray dataPoints = curveObj["data_points"].toArray();
        
        std::vector<ATS26CurvePoint> curve;
        for (const QJsonValue& val : dataPoints)
        {
            QJsonObject point = val.toObject();
            curve.push_back({
                point["time"].toDouble(),
                point["flow"].toDouble()
            });
        }
        
        m_curves[curveNumber] = curve;
        qDebug() << "ATS26HardcodedCurves: 从文件加载曲线" << curveNumber 
                 << "，数据点数:" << curve.size();
    }
    
    return true;
}

bool ATS26HardcodedCurves::saveToFile(const QString& filePath)
{
    QJsonObject root;
    
    // 遍历所有曲线
    for (const auto& pair : m_curves)
    {
        int curveNumber = pair.first;
        const auto& curve = pair.second;
        
        QJsonArray dataPoints;
        for (const auto& point : curve)
        {
            QJsonObject p;
            p["time"] = point.time;
            p["flow"] = point.flow;
            dataPoints.append(p);
        }
        
        QJsonObject curveObj;
        curveObj["data_points"] = dataPoints;
        QString key = QString("curve_%1").arg(curveNumber);
        root[key] = curveObj;
    }
    
    QJsonDocument doc(root);
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly))
    {
        qWarning() << "ATS26HardcodedCurves: 无法写入文件" << filePath;
        return false;
    }
    
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    
    qDebug() << "ATS26HardcodedCurves: 已保存到文件" << filePath;
    return true;
}

void ATS26HardcodedCurves::setCurve(int curveNumber, const std::vector<ATS26CurvePoint>& points)
{
    m_curves[curveNumber] = points;
}
