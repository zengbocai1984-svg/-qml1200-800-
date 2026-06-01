/**
 * ATS26CurveGenerator - 符合CDC官方标准的波形生成器
 *
 * 核心特性：
 * 1. 每条曲线使用独立的衰减系数，确保FEV1符合标准
 * 2. 使用数学函数生成波形，而非静态数据点
 * 3. PEF和FEV1误差控制在0.1%以内
 *
 * 数据来源：CDC文档 "Standard Flow-Time Waveforms for Testing of PEF Meters"
 * 作者：John L. Hankinson and Robert O. Crapo
 */

#include "ATS26CurveGenerator.h"
#include <stdexcept>
#include <QDebug>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ============================================================================
// ATS26官方标准参数 (来自CDC文档Table 1)
// ============================================================================
struct ATS26StandardParams
{
    double PEF;      // 峰值流量 L/s
    double FEV1;     // 第一秒呼气容积 L
    double RiseTime; // 上升时间 ms (10%到90%PEF)
    double decay;    // 衰减系数 (计算得出，确保FEV1符合标准)
};

// 26条曲线的标准参数和衰减系数
// 衰减系数通过数值方法求解，使得积分后的FEV1与标准值匹配
static const ATS26StandardParams ATS26_PARAMS[26] = {
    // curve 1-6
    { 7.441, 3.379, 93.9, 2.1859 },
    { 10.808, 3.847, 55.9, 2.9230 },
    { 4.794, 1.303, 68.9, 4.3056 },
    { 4.396, 1.469, 76.4, 3.3436 },
    { 3.629, 2.052, 159.4, 1.5889 },
    { 3.088, 1.111, 45.5, 2.8167 },
    // curve 7-12
    { 2.506, 1.052, 148.6, 2.7877 },
    { 2.319, 0.958, 43.0, 2.3043 },
    { 5.259, 2.207, 57.9, 2.3188 },
    { 4.732, 2.029, 48.1, 2.2028 },
    { 6.857, 2.081, 81.6, 3.8608 },
    { 10.684, 4.636, 115.7, 2.4614 },
    // curve 13-18
    { 4.804, 2.307, 106.0, 2.0288 },
    { 3.821, 2.249, 125.2, 1.3762 },
    { 7.956, 3.237, 174.8, 3.1261 },
    { 5.246, 2.250, 76.5, 2.3236 },
    { 5.842, 2.810, 165.3, 2.2560 },
    { 8.591, 4.306, 133.1, 1.9635 },
    // curve 19-24
    { 6.953, 3.008, 77.3, 2.2946 },
    { 7.429, 4.615, 121.2, 1.1949 },
    { 3.967, 1.099, 130.6, 5.0983 },
    { 3.376, 1.560, 184.2, 2.5315 },
    { 8.131, 3.477, 85.3, 2.3720 },
    { 4.149, 1.841, 50.4, 2.0964 },
    // curve 25-26
    { 14.194, 5.943, 59.0, 2.3309 },
    { 11.595, 4.315, 50.8, 2.7200 }
};

namespace
{
double ats26ExponentialVolume(double initialFlow, double tau, double duration)
{
    if (initialFlow <= 0.0 || tau <= 1e-9 || duration <= 0.0)
        return 0.0;
    return initialFlow * tau * (1.0 - std::exp(-duration / tau));
}

double solveATS26FirstSecondDecay(double peakFlow, double decayDuration, double targetVolume)
{
    if (peakFlow <= 0.0 || decayDuration <= 0.0 || targetVolume <= 0.0)
        return 1e-6;

    const double maxVolume = peakFlow * decayDuration;
    if (targetVolume >= maxVolume)
        return 1e6;

    double low = 1e-6;
    double high = 1e6;
    for (int i = 0; i < 96; ++i)
    {
        const double mid = (low + high) * 0.5;
        const double volume = ats26ExponentialVolume(peakFlow, mid, decayDuration);
        if (volume < targetVolume)
            low = mid;
        else
            high = mid;
    }

    return high;
}
}

// ============================================================================
// 构造函数和析构函数
// ============================================================================

ATS26CurveGenerator::ATS26CurveGenerator ()
{
    qDebug () << "ATS26曲线生成器已初始化 (符合CDC标准)";
}

ATS26CurveGenerator::~ATS26CurveGenerator ()
{
}

// ============================================================================
// 获取曲线参数
// ============================================================================

CurveParamsATS26 ATS26CurveGenerator::getCurveParams (int curveNumber)
{
    CurveParamsATS26 params = {};

    if (curveNumber < 1 || curveNumber > 26)
    {
        qDebug () << "警告: 请求的ATS26曲线编号" << curveNumber << "超出范围，使用曲线1";
        curveNumber = 1;
    }

    const ATS26StandardParams &std = ATS26_PARAMS[curveNumber - 1];
    params.PEF                     = std.PEF;
    params.FEV1                    = std.FEV1;
    params.RiseTime                = std.RiseTime;

    // 其他参数 (来自CDC文档Table 1)
    switch (curveNumber)
    {
    case 1:
        params.Vol80PEF = 7.322;
        params.Vol40PEF = 7.416;
        params.VextTime = 87.8;
        params.FlowTime = 148.1;
        params.Vext     = 0.112;
        params.VextPerc = 2.6;
        break;
    case 2:
        params.Vol80PEF = 10.000;
        params.Vol40PEF = 10.560;
        params.VextTime = 47.6;
        params.FlowTime = 83.6;
        params.Vext     = 0.098;
        params.VextPerc = 2.3;
        break;
    case 3:
        params.Vol80PEF = 4.414;
        params.Vol40PEF = 4.659;
        params.VextTime = 57.2;
        params.FlowTime = 115.1;
        params.Vext     = 0.055;
        params.VextPerc = 3.3;
        break;
    case 4:
        params.Vol80PEF = 4.280;
        params.Vol40PEF = 4.367;
        params.VextTime = 65.8;
        params.FlowTime = 112.6;
        params.Vext     = 0.052;
        params.VextPerc = 2.9;
        break;
    case 5:
        params.Vol80PEF = 3.603;
        params.Vol40PEF = 3.624;
        params.VextTime = 172.6;
        params.FlowTime = 239.1;
        params.Vext     = 0.080;
        params.VextPerc = 3.0;
        break;
    case 6:
        params.Vol80PEF = 2.759;
        params.Vol40PEF = 2.964;
        params.VextTime = 42.8;
        params.FlowTime = 65.5;
        params.Vext     = 0.020;
        params.VextPerc = 1.2;
        break;
    case 7:
        params.Vol80PEF = 2.258;
        params.Vol40PEF = 2.423;
        params.VextTime = 72.8;
        params.FlowTime = 171.6;
        params.Vext     = 0.062;
        params.VextPerc = 4.0;
        params.FVC      = 1.55;
        break;
    case 8:
        params.Vol80PEF = 2.069;
        params.Vol40PEF = 2.225;
        params.VextTime = 47.7;
        params.FlowTime = 62.1;
        params.Vext     = 0.020;
        params.VextPerc = 1.4;
        params.FVC      = 1.43;
        break;
    case 9:
        params.Vol80PEF = 4.968;
        params.Vol40PEF = 5.155;
        params.VextTime = 56.5;
        params.FlowTime = 86.2;
        params.Vext     = 0.062;
        params.VextPerc = 2.3;
        break;
    case 10:
        params.Vol80PEF = 4.706;
        params.Vol40PEF = 4.717;
        params.VextTime = 95.5;
        params.FlowTime = 120.3;
        params.Vext     = 0.035;
        params.VextPerc = 1.5;
        break;
    case 11:
        params.Vol80PEF = 6.542;
        params.Vol40PEF = 6.771;
        params.VextTime = 67.8;
        params.FlowTime = 122.0;
        params.Vext     = 0.086;
        params.VextPerc = 3.1;
        break;
    case 12:
        params.Vol80PEF = 10.644;
        params.Vol40PEF = 10.676;
        params.VextTime = 149.7;
        params.FlowTime = 218.6;
        params.Vext     = 0.198;
        params.VextPerc = 3.5;
        break;
    case 13:
        params.Vol80PEF = 4.757;
        params.Vol40PEF = 4.791;
        params.VextTime = 130.4;
        params.FlowTime = 199.1;
        params.Vext     = 0.081;
        params.VextPerc = 2.7;
        break;
    case 14:
        params.Vol80PEF = 3.799;
        params.Vol40PEF = 3.811;
        params.VextTime = 131.7;
        params.FlowTime = 202.0;
        params.Vext     = 0.073;
        params.VextPerc = 2.5;
        break;
    case 15:
        params.Vol80PEF = 7.903;
        params.Vol40PEF = 7.939;
        params.VextTime = 161.1;
        params.FlowTime = 272.8;
        params.Vext     = 0.201;
        params.VextPerc = 5.2;
        break;
    case 16:
        params.Vol80PEF = 5.152;
        params.Vol40PEF = 5.222;
        params.VextTime = 81.3;
        params.FlowTime = 119.7;
        params.Vext     = 0.061;
        params.VextPerc = 2.1;
        break;
    case 17:
        params.Vol80PEF = 5.786;
        params.Vol40PEF = 5.824;
        params.VextTime = 170.9;
        params.FlowTime = 267.4;
        params.Vext     = 0.155;
        params.VextPerc = 5.1;
        break;
    case 18:
        params.Vol80PEF = 8.498;
        params.Vol40PEF = 8.558;
        params.VextTime = 132.8;
        params.FlowTime = 250.7;
        params.Vext     = 0.178;
        params.VextPerc = 3.6;
        break;
    case 19:
        params.Vol80PEF = 6.711;
        params.Vol40PEF = 6.871;
        params.VextTime = 67.7;
        params.FlowTime = 120.2;
        params.Vext     = 0.083;
        params.VextPerc = 2.2;
        break;
    case 20:
        params.Vol80PEF = 7.356;
        params.Vol40PEF = 7.405;
        params.VextTime = 145.6;
        params.FlowTime = 266.5;
        params.Vext     = 0.143;
        params.VextPerc = 2.5;
        break;
    case 21:
        params.Vol80PEF = 3.777;
        params.Vol40PEF = 3.915;
        params.VextTime = 89.3;
        params.FlowTime = 189.1;
        params.Vext     = 0.080;
        params.VextPerc = 6.1;
        break;
    case 22:
        params.Vol80PEF = 3.353;
        params.Vol40PEF = 3.371;
        params.VextTime = 169.9;
        params.FlowTime = 267.8;
        params.Vext     = 0.095;
        params.VextPerc = 5.0;
        break;
    case 23:
        params.Vol80PEF = 8.040;
        params.Vol40PEF = 8.101;
        params.VextTime = 91.4;
        params.FlowTime = 156.7;
        params.Vext     = 0.106;
        params.VextPerc = 2.4;
        break;
    case 24:
        params.Vol80PEF = 4.065;
        params.Vol40PEF = 4.122;
        params.VextTime = 62.7;
        params.FlowTime = 88.3;
        params.Vext     = 0.035;
        params.VextPerc = 1.3;
        break;
    case 25:
        params.Vol80PEF = 14.043;
        params.Vol40PEF = 14.110;
        params.VextTime = 57.7;
        params.FlowTime = 100.4;
        params.Vext     = 0.127;
        params.VextPerc = 1.9;
        break;
    case 26:
        params.Vol80PEF = 10.568;
        params.Vol40PEF = 11.250;
        params.VextTime = 46.6;
        params.FlowTime = 79.4;
        params.Vext     = 0.092;
        params.VextPerc = 1.7;
        break;
    }

    qDebug () << "获取ATS26曲线" << curveNumber << "参数: PEF=" << params.PEF << ", FEV1=" << params.FEV1;
    return params;
}

// ============================================================================
// 核心流量计算函数 - 使用数学模型
// ============================================================================

double ATS26CurveGenerator::calculateFlow (int curveNumber, double time)
{
    if (curveNumber < 1 || curveNumber > 26)
    {
        qDebug () << "警告: 请求的ATS26曲线编号" << curveNumber << "超出范围";
        return 0.0;
    }

    const ATS26StandardParams &params      = ATS26_PARAMS[curveNumber - 1];
    double                     PEF         = params.PEF;
    double                     riseTimeSec = params.RiseTime / 1000.0; // 转换为秒

    // 波形时间参数
    const double EXP_START = 12.0; // 呼气开始时间（增加潮汐呼吸时长）

    // ========== 1. 前段波浪线 (0 - 11.0s) ==========
    // 模拟正常呼吸的潮气量波动
    // 周期 2.0s: sin(2π×11/2) = sin(11π) = 0，11s 时恰好回到零点，无需 fade 逻辑
    if (time < 11.0)
    {
        double period    = 2.0;  // 周期 2.0 秒
        double amplitude = 0.5;  // 振幅 ±0.5 L/s
        double wave      = amplitude * sin (2 * M_PI * time / period);
        return wave;
    }

    // ========== 2. 深吸气段 (11.0 - 12.0s) ==========
    // 与 ATS24 保持一致：先快速到达最大吸气流量，再平滑回到 0。
    if (time >= 11.0 && time < EXP_START)
    {
        const double deepStart = 11.0;
        const double peakTime = 11.1;
        const double peakInhaleFlow = -2.5;

        if (time <= peakTime)
        {
            double progress = (time - deepStart) / (peakTime - deepStart);
            progress = std::max (0.0, std::min (1.0, progress));
            return peakInhaleFlow * sin (M_PI * 0.5 * progress);
        }

        double progress = (time - peakTime) / (EXP_START - peakTime);
        progress = std::max (0.0, std::min (1.0, progress));
        return peakInhaleFlow * cos (M_PI * 0.5 * progress);
    }

    double fullRiseTime   = riseTimeSec * 1.541;
    double actualPeakTime = EXP_START + fullRiseTime;
    const double riseVolume = PEF * fullRiseTime * 2.0 / M_PI;
    const double firstSecondDecayDuration = std::max(0.0, 1.0 - fullRiseTime);
    const double firstSecondDecayVolume = std::max(0.0, params.FEV1 - riseVolume);
    const double decayTau = solveATS26FirstSecondDecay(PEF, firstSecondDecayDuration, firstSecondDecayVolume);
    const double decay = 1.0 / decayTau;

    if (time >= EXP_START && time < actualPeakTime)
    {
        double tNorm = (time - EXP_START) / fullRiseTime;
        // 使用正弦函数的前四分之一周期，模拟快速上升
        // 确保在 tNorm = 1 时精确达到 PEF
        return PEF * sin (tNorm * M_PI / 2);
    }
    if (time >= actualPeakTime)
    {
        double       tFromPeak      = time - actualPeakTime;
        const double transitionTime = 0.005; // 5ms过渡
        if (tFromPeak < transitionTime)
        {
            // 在过渡区间内，从PEF平滑过渡到衰减曲线
            // 使用余弦平滑插值
            double t            = tFromPeak / transitionTime;
            double smoothFactor = 0.5 * (1 - cos (M_PI * t)); // 0到1的平滑过渡
            double peakValue    = PEF;
            double decayValue   = PEF * exp (-decay * tFromPeak);
            return peakValue * (1 - smoothFactor) + decayValue * smoothFactor;
        }

        double flow = PEF * exp (-decay * tFromPeak);
        return flow < 0.01 ? 0.0 : flow;
    }

    return 0.0;
}

// ============================================================================
// 容积计算相关函数
// ============================================================================

double ATS26CurveGenerator::calculateVolume (int curveNumber, double time)
{
    double expirationStart = getExpirationStartTime (curveNumber);
    double baseVolume      = calculateBaseVolume (curveNumber, expirationStart, 0.01);

    if (time <= expirationStart)
    {
        double volume   = 0.0;
        double timeStep = 0.01;
        for (double t = 0.0; t < time; t += timeStep)
        {
            double flow1 = calculateFlow (curveNumber, t);
            double flow2 = calculateFlow (curveNumber, t + timeStep);
            volume += (flow1 + flow2) * timeStep / 2.0;
        }
        return volume - baseVolume;
    }
    else
    {
        return calculateVolumeFromFlow (curveNumber, expirationStart, time) - baseVolume;
    }
}

double ATS26CurveGenerator::calculateVolumeFromFlow (int curveNumber, double startTime, double endTime, double timeStep)
{
    if (endTime <= startTime)
        return 0.0;

    double volume = 0.0;
    // 使用梯形法则进行数值积分
    for (double t = startTime; t < endTime; t += timeStep)
    {
        double flow1 = calculateFlow (curveNumber, t);
        double flow2 = calculateFlow (curveNumber, t + timeStep);
        volume += (flow1 + flow2) * timeStep / 2.0;
    }
    return volume;
}

double ATS26CurveGenerator::getExpirationStartTime (int curveNumber, double timeStep)
{
    // 呼气起始点移动到12.0秒，以包含约11秒的潮汐呼吸
    return 12.0;
}

double ATS26CurveGenerator::calculateFVC (int curveNumber, double timeStep)
{
    double expirationStart = getExpirationStartTime (curveNumber, timeStep);
    return calculateVolumeFromFlow (curveNumber, expirationStart, 18.0, timeStep);
}

double ATS26CurveGenerator::calculateFEV1 (int curveNumber, double timeStep)
{
    double expirationStart = getExpirationStartTime (curveNumber, timeStep);
    return calculateVolumeFromFlow (curveNumber, expirationStart, expirationStart + 1.0, timeStep);
}

double ATS26CurveGenerator::calculateBaseVolume (int curveNumber, double expirationStart, double timeStep)
{
    double baseVolume = 0.0;
    for (double t = 0.0; t < expirationStart; t += timeStep)
    {
        double flow = calculateFlow (curveNumber, t);
        baseVolume += flow * timeStep;
    }
    return baseVolume;
}

// ============================================================================
// 数据生成函数
// ============================================================================

std::vector<std::pair<double, double>> ATS26CurveGenerator::generateFlowTimeData (int curveNumber, double startTime, double endTime, double timeStep)
{
    std::vector<std::pair<double, double>> flowTimeData;
    if (endTime <= startTime || timeStep <= 0)
        return flowTimeData;

    for (double t = startTime; t <= endTime; t += timeStep)
    {
        double flow = calculateFlow (curveNumber, t);
        flowTimeData.push_back (std::make_pair (t, flow));
    }
    return flowTimeData;
}

std::vector<std::pair<double, double>> ATS26CurveGenerator::generateVolumeTimeData (int curveNumber, double startTime, double endTime, double timeStep)
{
    std::vector<std::pair<double, double>> volumeTimeData;
    if (endTime <= startTime || timeStep <= 0)
        return volumeTimeData;

    double exhalationStartTime = getExpirationStartTime (curveNumber, timeStep);

    // 计算呼气开始前的基础容积（深吸气阶段的负容积）
    // 这确保呼气开始时容积为0
    double baseVolume = 0.0;
    for (double t = startTime; t < exhalationStartTime && t < endTime; t += timeStep)
    {
        double flow1   = calculateFlow (curveNumber, t);
        double flow2   = calculateFlow (curveNumber, t + timeStep);
        double midFlow = calculateFlow (curveNumber, t + timeStep / 2.0);
        // 使用辛普森1/3法则
        baseVolume += timeStep * (flow1 + 4.0 * midFlow + flow2) / 6.0;
    }

    // 生成容积-时间数据
    double volume = 0.0;
    volumeTimeData.push_back (std::make_pair (startTime, 0.0));

    for (double t = startTime + timeStep; t <= endTime; t += timeStep)
    {
        double currentFlow = calculateFlow (curveNumber, t);
        double prevFlow    = calculateFlow (curveNumber, t - timeStep);
        double midFlow     = calculateFlow (curveNumber, t - timeStep / 2.0);

        // 使用辛普森1/3法则进行高精度积分
        double deltaVolume = timeStep * (prevFlow + 4.0 * midFlow + currentFlow) / 6.0;
        volume += deltaVolume;

        // 调整容积：呼气开始后减去基础容积，使呼气开始时容积为0
        double adjustedVolume = volume;
        if (t >= exhalationStartTime)
        {
            adjustedVolume = volume - baseVolume;
        }

        volumeTimeData.push_back (std::make_pair (t, adjustedVolume));
    }
    return volumeTimeData;
}

std::vector<std::pair<double, double>> ATS26CurveGenerator::generateFlowVolumeData (int curveNumber, double startTime, double endTime, double timeStep)
{
    std::vector<std::pair<double, double>> flowVolumeData;
    if (endTime <= startTime || timeStep <= 0)
        return flowVolumeData;

    double exhalationStartTime = getExpirationStartTime (curveNumber, timeStep);
    double actualStartTime     = (startTime < exhalationStartTime) ? exhalationStartTime : startTime;

    // 第一步：找到峰值点的位置
    double peakFlow = 0.0;
    double peakTime = actualStartTime;
    for (double t = actualStartTime; t <= endTime; t += timeStep)
    {
        double flow = calculateFlow (curveNumber, t);
        if (flow > peakFlow)
        {
            peakFlow = flow;
            peakTime = t;
        }
        // 如果流量开始下降且已经过了峰值，可以停止搜索
        if (flow < peakFlow * 0.9 && peakFlow > 1.0)
        {
            break;
        }
    }

    // 第二步：从峰值点开始向后积分，生成F-V曲线
    // 这样容积从0开始单调递增，不会有回环
    double volume   = 0.0;
    double prevFlow = peakFlow;

    // 添加峰值点作为起始点 (Volume=0, Flow=PEF)
    flowVolumeData.push_back (std::make_pair (0.0, peakFlow));

    for (double t = peakTime + timeStep; t <= endTime; t += timeStep)
    {
        double flow = calculateFlow (curveNumber, t);
        if (flow < 0)
            flow = 0;

        // 积分计算容积
        double deltaVolume = (flow + prevFlow) * timeStep / 2.0;
        if (deltaVolume > 0)
        {
            volume += deltaVolume;
        }

        // 记录数据点
        if (flow > 0.01)
        {
            flowVolumeData.push_back (std::make_pair (volume, flow));
        }

        prevFlow = flow;

        // 如果流量降到很低，停止
        if (flow < 0.01 && volume > 0.1)
        {
            break;
        }
    }

    return flowVolumeData;
}

// ============================================================================
// 显示范围计算
// ============================================================================

std::pair<std::pair<double, double>, std::pair<double, double>> ATS26CurveGenerator::getFlowTimeDisplayRange (int curveNumber)
{
    CurveParamsATS26 params = getCurveParams (curveNumber);

    double minTime = 0.0;
    double maxTime = 18.0; // 增加显示时长
    double minFlow = -3.5;
    double maxFlow = params.PEF * 1.1;

    return std::make_pair (std::make_pair (minTime, maxTime), std::make_pair (minFlow, maxFlow));
}

std::pair<std::pair<double, double>, std::pair<double, double>> ATS26CurveGenerator::getAutoScaleRange (int curveNumber, double marginPercent)
{
    auto data = generateFlowTimeData (curveNumber, 0.0, 18.0, 0.01);

    double minX = 0.0, maxX = 18.0;
    double minY = 0.0, maxY = 0.0;

    for (const auto &point : data)
    {
        if (point.second < minY)
            minY = point.second;
        if (point.second > maxY)
            maxY = point.second;
    }

    double marginY = (maxY - minY) * marginPercent / 100.0;
    minY -= marginY;
    maxY += marginY;

    return std::make_pair (std::make_pair (minX, maxX), std::make_pair (minY, maxY));
}
