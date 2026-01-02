#include "VolumeTimeIntegrator.h"
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <iostream>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// 构造函数
VolumeTimeIntegrator::VolumeTimeIntegrator (FlowFunction flowFunc, double exhalationStartTime, double timeStep)
    : m_flowFunc (flowFunc), m_exhalationStartTime (exhalationStartTime), m_timeStep (timeStep)
{
}

// 设置流量函数
void VolumeTimeIntegrator::setFlowFunction (FlowFunction flowFunc)
{
    m_flowFunc = flowFunc;
}

// 设置呼气开始时间
void VolumeTimeIntegrator::setExhalationStartTime (double exhalationStartTime)
{
    m_exhalationStartTime = exhalationStartTime;
}

// 设置时间步长
void VolumeTimeIntegrator::setTimeStep (double timeStep)
{
    m_timeStep = timeStep;
}

// 使用梯形积分法计算容积
double VolumeTimeIntegrator::trapezoidalIntegrate (double startTime, double endTime) const
{
    if (endTime <= startTime)
        return 0.0;

    double volume   = 0.0;
    double timeStep = m_timeStep;

    for (double t = startTime; t < endTime; t += timeStep)
    {
        double flow1 = m_flowFunc (t);
        double flow2 = m_flowFunc (t + timeStep);
        volume += (flow1 + flow2) * timeStep / 2.0;
    }

    return volume;
}

// 使用辛普森积分法计算容积
double VolumeTimeIntegrator::simpsonIntegrate (double startTime, double endTime, int segments) const
{
    if (endTime <= startTime)
        return 0.0;

    // 如果没有指定分段数，根据时间步长计算
    if (segments <= 0)
    {
        segments = static_cast<int> ((endTime - startTime) / m_timeStep);
        if (segments < 2)
            segments = 2;
    }

    // 确保segments是偶数
    if (segments % 2 != 0)
        segments++;

    double h   = (endTime - startTime) / segments;
    double sum = m_flowFunc (startTime) + m_flowFunc (endTime);

    // 偶数项
    for (int i = 2; i < segments; i += 2)
    {
        sum += 2 * m_flowFunc (startTime + i * h);
    }

    // 奇数项
    for (int i = 1; i < segments; i += 2)
    {
        sum += 4 * m_flowFunc (startTime + i * h);
    }

    return sum * h / 3.0;
}

// 自适应辛普森积分法的递归辅助函数
double VolumeTimeIntegrator::adaptiveSimpsonHelper (double a, double b, double fa, double fb, double tol, int depth) const
{
    double c  = (a + b) / 2.0;
    double fc = m_flowFunc (c);

    double h  = b - a;
    double S1 = (fa + fb) * h / 2.0;            // 梯形积分
    double S2 = (fa + 4.0 * fc + fb) * h / 6.0; // 辛普森积分

    // 如果精度足够或达到最大递归深度，返回结果
    if (depth >= 10 || std::abs (S2 - S1) <= 15.0 * tol)
    {
        return S2 + (S2 - S1) / 15.0; // 误差估计
    }

    // 否则，递归计算左右两半区间
    double mid = (a + b) / 2.0;
    return adaptiveSimpsonHelper (a, mid, fa, fc, tol / 2.0, depth + 1) + adaptiveSimpsonHelper (mid, b, fc, fb, tol / 2.0, depth + 1);
}

// 使用自适应辛普森积分法计算容积
double VolumeTimeIntegrator::adaptiveSimpsonIntegrate (double startTime, double endTime, double tolerance, int /*maxDepth*/) const
{
    if (endTime <= startTime)
        return 0.0;

    double fa = m_flowFunc (startTime);
    double fb = m_flowFunc (endTime);

    return adaptiveSimpsonHelper (startTime, endTime, fa, fb, tolerance, 0);
}

// 生成时间-容积曲线数据
std::vector<std::pair<double, double> > VolumeTimeIntegrator::generateVolumeTimeData (double startTime, double endTime, IntegrationMethod method) const
{
    std::vector<std::pair<double, double> > volumeTimeData;
    double                                  volume = 0.0;

    // 计算呼气开始点的容积
    double exhalationStartVolume = 0.0;
    switch (method)
    {
    case TRAPEZOIDAL:
        exhalationStartVolume = trapezoidalIntegrate (0.0, m_exhalationStartTime);
        break;
    case SIMPSON:
        exhalationStartVolume = simpsonIntegrate (0.0, m_exhalationStartTime);
        break;
    case ADAPTIVE_SIMPSON:
        exhalationStartVolume = adaptiveSimpsonIntegrate (0.0, m_exhalationStartTime);
        break;
    }

    // 从初始点开始积分，计算每个时间点的容积
    for (double t = startTime; t <= endTime; t += m_timeStep)
    {
        if (t < m_exhalationStartTime)
        {
            // 呼气前阶段
            switch (method)
            {
            case TRAPEZOIDAL:
                volume = trapezoidalIntegrate (0.0, t);
                break;
            case SIMPSON:
                volume = simpsonIntegrate (0.0, t);
                break;
            case ADAPTIVE_SIMPSON:
                volume = adaptiveSimpsonIntegrate (0.0, t);
                break;
            }
        }
        else
        {
            // 呼气阶段
            switch (method)
            {
            case TRAPEZOIDAL:
                volume = trapezoidalIntegrate (m_exhalationStartTime, t);
                break;
            case SIMPSON:
                volume = simpsonIntegrate (m_exhalationStartTime, t);
                break;
            case ADAPTIVE_SIMPSON:
                volume = adaptiveSimpsonIntegrate (m_exhalationStartTime, t);
                break;
            }

            // 调整容积，使呼气开始点的容积为0
            volume -= exhalationStartVolume;
        }

        // 存储时间-容积数据点
        volumeTimeData.push_back (std::make_pair (t, volume));
    }

    return volumeTimeData;
}

// 计算FEV1和FVC
std::pair<double, double> VolumeTimeIntegrator::calculateFEV1FVC (const std::vector<std::pair<double, double> > &volumeTimeData) const
{
    double fev1     = 0.0;
    double fvc      = 0.0;
    double fev1Time = m_exhalationStartTime + 1.0;

    for (const auto &point : volumeTimeData)
    {
        double t   = point.first;
        double vol = point.second;

        if (t >= m_exhalationStartTime)
        {
            if (vol > fvc)
            {
                fvc = vol;
            }

            if (std::abs (t - fev1Time) < m_timeStep)
            {
                fev1 = vol;
            }
        }
    }

    return std::make_pair (fev1, fvc);
}

// 计算平滑度指标（二阶导数的平方和）
double VolumeTimeIntegrator::calculateSmoothness (const std::vector<std::pair<double, double> > &volumeTimeData) const
{
    if (volumeTimeData.size () < 3)
        return 0.0;

    double smoothness = 0.0;
    for (size_t i = 1; i < volumeTimeData.size () - 1; ++i)
    {
        double t0 = volumeTimeData[i - 1].first;
        double t1 = volumeTimeData[i].first;
        double t2 = volumeTimeData[i + 1].first;

        double v0 = volumeTimeData[i - 1].second;
        double v1 = volumeTimeData[i].second;
        double v2 = volumeTimeData[i + 1].second;

        // 二阶中心差分
        double d2v = (v2 - 2.0 * v1 + v0) / ((t2 - t1) * (t1 - t0));
        smoothness += d2v * d2v;
    }

    return smoothness / volumeTimeData.size ();
}

// 保存时间-容积数据到CSV文件
bool VolumeTimeIntegrator::saveToCSV (const std::string &filename, const std::vector<std::pair<double, double> > &volumeTimeData, int decimationFactor) const
{
    if (decimationFactor < 1)
        decimationFactor = 1;

    std::ofstream outFile (filename);
    if (!outFile.is_open ())
    {
        std::cerr << "无法打开文件: " << filename << std::endl;
        return false;
    }

    outFile << "Time(s),Volume(L)" << std::endl;

    for (size_t i = 0; i < volumeTimeData.size (); i += decimationFactor)
    {
        double t = volumeTimeData[i].first;
        double v = volumeTimeData[i].second;

        outFile << std::fixed << std::setprecision (3) << t << "," << std::setprecision (6) << v << std::endl;
    }

    outFile.close ();
    return true;
}

// 比较多种积分方法的结果
VolumeTimeIntegrator::IntegrationMethod VolumeTimeIntegrator::compareIntegrationMethods (double startTime, double endTime, const std::string &outputFile) const
{
    // 使用三种积分方法生成时间-容积曲线
    auto volumeTimeData1 = generateVolumeTimeData (startTime, endTime, TRAPEZOIDAL);
    auto volumeTimeData2 = generateVolumeTimeData (startTime, endTime, SIMPSON);
    auto volumeTimeData3 = generateVolumeTimeData (startTime, endTime, ADAPTIVE_SIMPSON);

    // 计算平滑度指标
    double smoothness1 = calculateSmoothness (volumeTimeData1);
    double smoothness2 = calculateSmoothness (volumeTimeData2);
    double smoothness3 = calculateSmoothness (volumeTimeData3);

    // 计算FEV1和FVC
    std::pair<double, double> result1 = calculateFEV1FVC (volumeTimeData1);
    double                    fev1_1  = result1.first;
    double                    fvc1    = result1.second;

    std::pair<double, double> result2 = calculateFEV1FVC (volumeTimeData2);
    double                    fev1_2  = result2.first;
    double                    fvc2    = result2.second;

    std::pair<double, double> result3 = calculateFEV1FVC (volumeTimeData3);
    double                    fev1_3  = result3.first;
    double                    fvc3    = result3.second;

    // 输出结果比较
    std::cout << "梯形积分法: FEV1 = " << fev1_1 << " L, FVC = " << fvc1 << " L, 平滑度 = " << smoothness1 << std::endl;
    std::cout << "辛普森积分法: FEV1 = " << fev1_2 << " L, FVC = " << fvc2 << " L, 平滑度 = " << smoothness2 << std::endl;
    std::cout << "自适应辛普森积分法: FEV1 = " << fev1_3 << " L, FVC = " << fvc3 << " L, 平滑度 = " << smoothness3 << std::endl;

    // 如果指定了输出文件，保存比较结果
    if (!outputFile.empty ())
    {
        std::ofstream outFile (outputFile);
        if (outFile.is_open ())
        {
            outFile << "Time(s),Volume_Trapezoidal(L),Volume_Simpson(L),Volume_AdaptiveSimpson(L)" << std::endl;

            for (size_t i = 0; i < volumeTimeData1.size (); i += 10) // 每10个点输出一个，减少文件大小
            {
                double t  = volumeTimeData1[i].first;
                double v1 = volumeTimeData1[i].second;
                double v2 = volumeTimeData2[i].second;
                double v3 = volumeTimeData3[i].second;

                outFile << std::fixed << std::setprecision (3) << t << "," << std::setprecision (6) << v1 << "," << std::setprecision (6) << v2 << "," << std::setprecision (6)
                        << v3 << std::endl;
            }

            outFile.close ();
            std::cout << "比较结果已保存到: " << outputFile << std::endl;
        }
    }

    // 根据平滑度选择最佳方法
    IntegrationMethod bestMethod = SIMPSON; // 默认使用辛普森积分法

    if (smoothness3 < smoothness2 && smoothness3 < smoothness1)
    {
        bestMethod = ADAPTIVE_SIMPSON;
    }
    else if (smoothness2 < smoothness1)
    {
        bestMethod = SIMPSON;
    }
    else
    {
        bestMethod = TRAPEZOIDAL;
    }

    std::cout << "根据平滑度分析，最佳积分方法是: ";
    switch (bestMethod)
    {
    case TRAPEZOIDAL:
        std::cout << "梯形积分法" << std::endl;
        break;
    case SIMPSON:
        std::cout << "辛普森积分法" << std::endl;
        break;
    case ADAPTIVE_SIMPSON:
        std::cout << "自适应辛普森积分法" << std::endl;
        break;
    }

    return bestMethod;
}