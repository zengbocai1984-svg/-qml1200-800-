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
    // 初始化曲线 5（示例）
    initializeCurve5();
    
    // 初始化曲线 1 (恒定PEF)
    initializeCurve1();
    
    // TODO: 可以添加其他曲线的初始化
    // initializeCurve1();
    // initializeCurve2();
    // ...
}

void ATS26HardcodedCurves::initializeCurve5()
{
    std::vector<ATS26CurvePoint> curve5;
    
    // 简化版：跳过呼吸阶段，直接从 PEF 峰值开始
    // 这样可以避免负向流量，方便调试
    
    // 曲线 5 的参数
    double PEF = 3.629;        // L/s - 峰值流量
    double total_time = 4.5;   // 秒 - 从峰值到结束的时间
    double tau = 1.5;          // 衰减时间常数
    
    // 生成数据点（每 0.01 秒）
    // 时间 0 对应 PEF 峰值
    for (double t = 0.0; t <= total_time; t += 0.01)
    {
        double flow;
        
        // 从峰值开始指数衰减
        flow = PEF * exp(-t / tau);
        
        curve5.push_back({t, flow});
    }
    
    m_curves[5] = curve5;
    qDebug() << "ATS26HardcodedCurves: 初始化简化曲线 5（从PEF峰值开始），数据点数:" << curve5.size()
             << "PEF:" << PEF << "L/s, 总时长:" << total_time << "s";
}

void ATS26HardcodedCurves::initializeCurve1()
{
    std::vector<ATS26CurvePoint> curve1;
    
    // ATS-1 恒定速度模式 (PEF值)
    // 曲线 1 的参数
    double PEF = 7.441;        // L/s - ATS-1 峰值流量
    double total_time = 0.4;   // 秒 - 7.441 * 0.4 = 2.97L，适配 3L 行程
    
    // 生成数据点（每 0.01 秒）
    for (double t = 0.0; t <= total_time; t += 0.01)
    {
        curve1.push_back({t, PEF});
    }
    
    m_curves[1] = curve1;
    qDebug() << "ATS26HardcodedCurves: 初始化曲线 1（恒定PEF速度），数据点数:" << curve1.size()
             << "PEF:" << PEF << "L/s, 总时长:" << total_time << "s";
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
