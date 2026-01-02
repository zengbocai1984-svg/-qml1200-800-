#include "LungFunctionCalculator.h"
#include <cmath>
#include <stdexcept>
#include <limits>
#include <QDebug>

void ATSCurveData::setData (const LungFunctionCalculator &calculator)
{
    m_flowTimeCurve.clear ();
    m_volumeTimeCurve.clear ();
    m_flowVolumeCurve.clear ();

    const auto &timeData   = calculator.time ();
    const auto &volumeData = calculator.volume ();
    const auto &flowData   = calculator.flow ();

    if (timeData.isEmpty ())
    {
        return;
    }

    m_minTime = timeData.front ();
    m_maxTime = timeData.back ();

    auto minFlowIt = std::min_element (flowData.constBegin (), flowData.constEnd ());
    if (minFlowIt != flowData.constEnd ())
        m_minFlow = *minFlowIt;

    auto maxFlowIt = std::max_element (flowData.constBegin (), flowData.constEnd ());
    if (maxFlowIt != flowData.constEnd ())
        m_maxFlow = *maxFlowIt;

    auto minVolumeIt = std::min_element (volumeData.constBegin (), volumeData.constEnd ());
    if (minVolumeIt != volumeData.constEnd ())
        m_minVolume = *minVolumeIt;

    auto maxVolumeIt = std::max_element (volumeData.constBegin (), volumeData.constEnd ());
    if (maxVolumeIt != volumeData.constEnd ())
        m_maxVolume = *maxVolumeIt;

    for (int i = 0; i < timeData.size (); ++i)
    {
        m_flowTimeCurve.append (QPointF (timeData[i], flowData[i]));
        m_volumeTimeCurve.append (QPointF (timeData[i], volumeData[i]));
        m_flowVolumeCurve.append (QPointF (volumeData[i], flowData[i]));
    }
}

LungFunctionCalculator::LungFunctionCalculator (QObject *parent) : QObject (parent)
{
}

// 根据 ATSCurveData 生成曲线
void LungFunctionCalculator::calculateFromATSData (const ATSCurveData &data)
{
    m_time.clear ();
    m_volume.clear ();
    m_flow.clear ();
    // 使用ISO 26782-2009标准中的参数
    // 对于C1曲线，使用标准规定的2.658秒运行时间
    double duration = 2.658; // 默认为C1曲线的FET值

    // 根据曲线类型调整duration
    if (data.fvc >= 7.0 && data.fev1 >= 4.8 && data.pef >= 6.9)
    {
        // C1曲线特征
        duration = 2.658;
    }
    else if (data.fvc >= 5.0 && data.fvc <= 5.2 && data.fev1 >= 3.2 && data.fev1 <= 3.3)
    {
        // C2曲线特征
        duration = 8.586;
    }
    else if (data.fvc >= 5.0 && data.fvc <= 5.2 && data.fev1 >= 2.4 && data.fev1 <= 2.5)
    {
        // C3曲线特征
        duration = 12.236;
    }
    else if (data.fvc >= 6.6 && data.fev1 >= 4.0 && data.pef >= 4.9)
    {
        // C4曲线特征
        duration = 9.120;
    }
    else if (data.fvc >= 8.0 && data.fev1 >= 5.8 && data.pef >= 9.2)
    {
        // C5曲线特征
        duration = 7.056;
    }
    else if (data.fvc <= 0.61 && data.fev1 <= 0.53 && data.pef <= 1.0)
    {
        // C6曲线特征
        duration = 3.654;
    }
    else if (data.fvc >= 1.7 && data.fvc <= 1.8 && data.fev1 >= 1.2 && data.fev1 <= 1.3)
    {
        // C7曲线特征
        duration = 1.812;
    }
    else if (data.fvc <= 0.54 && data.fev1 <= 0.27 && data.pef <= 0.34)
    {
        // C8曲线特征
        duration = 8.916;
    }
    else if (data.fvc >= 4.0 && data.fvc <= 4.1 && data.fev1 >= 1.9 && data.fev1 <= 2.0)
    {
        // C9曲线特征
        duration = 12.402;
    }
    else if (data.fvc >= 6.4 && data.fev1 >= 4.6 && data.pef >= 7.9)
    {
        // C10曲线特征
        duration = 12.810;
    }
    else if (data.fvc >= 6.6 && data.fev1 >= 5.5 && data.pef >= 7.9)
    {
        // C11曲线特征
        duration = 5.094;
    }
    else if (data.fvc >= 3.4 && data.fvc <= 3.5 && data.fev1 >= 2.0 && data.fev1 <= 2.1)
    {
        // C12曲线特征
        duration = 14.210;
    }
    else if (data.fvc >= 2.4 && data.fvc <= 2.5 && data.fev1 >= 1.3 && data.fev1 <= 1.4)
    {
        // C13曲线特征
        duration = 2.320;
    }

    qDebug () << "LungFunctionCalculator: 使用曲线参数 - FVC:" << data.fvc << "FEV1:" << data.fev1 << "PEF:" << data.pef << "Duration:" << duration;
    const double samplingRate = 100.0; // Hz
    // 生成流量曲线
    generateFlowCurve (data, duration, samplingRate);
    // 从流量曲线积分得到容积曲线
    integrateVolumeFromFlow ();
}

// 生成流量曲线
void LungFunctionCalculator::generateFlowCurve (const ATSCurveData &data, double duration, double samplingRate)
{
    const double dt = 1.0 / samplingRate;

    // 清空之前的数据
    m_time.clear ();
    m_flow.clear ();

    // 检查是否是C1曲线 (特殊处理C1曲线)
    // 注释掉基于PEF/FVC的自动识别，现在由按键选择决定
    // bool isC1Curve = std::abs (data.pef - 6.96421) < 0.001 && std::abs (data.fvc - 7.120) < 0.001;
    bool isC1Curve = false; // 现在始终为false，因为曲线识别由按键选择决定

    if (isC1Curve)
    {
        // 硬编码C1曲线的关键点，参考ISO 26782-2009标准表C.1
        // 格式: {时间, 流量}
        const std::vector<std::pair<double, double> > c1KeyPoints = {
            { 0.00, 0.000 },    // 起始点
            { 0.015, 0.27902 }, // 按照提供的数据表
            { 0.04, 0.65501 },  { 0.055, 1.3955 },  { 0.07, 1.95127 },  { 0.075, 2.68118 }, { 0.08, 2.68118 },  { 0.085, 3.4966 },  { 0.09, 3.4966 },   { 0.095, 4.20498 },
            { 0.10, 4.20498 },  { 0.11, 4.80548 },  { 0.115, 5.2484 },  { 0.12, 5.2484 },   { 0.13, 5.66131 },  { 0.14, 5.98736 },  { 0.155, 6.35597 }, { 0.165, 6.48119 },
            { 0.18, 6.64379 },  { 0.19, 6.72144 },  { 0.20, 6.89762 },  { 0.21, 6.96421 }, // 峰值点 - 确保精确值
            { 0.22, 6.89581 },  { 0.30, 6.36563 },  { 0.35, 6.05518 },  { 0.40, 5.75987 },  { 0.45, 5.47896 },  { 0.50, 5.21174 },  { 0.55, 4.9576 },   { 0.60, 4.71578 },
            { 0.645, 4.8579 },  { 0.68, 4.35321 },  { 0.75, 4.05891 },  { 0.80, 3.8609 },   { 0.85, 3.67265 },  { 0.905, 3.45878 }, { 0.945, 3.32316 }, { 1.03, 3.06764 },
            { 1.155, 2.69369 }, { 1.37, 2.18347 },  { 1.495, 1.91728 }, { 1.58, 1.769889 }, { 1.76, 1.47834 },  { 1.925, 1.24721 }, { 2.03, 1.12853 },  { 2.185, 0.96167 },
            { 2.245, 0.90566 }, { 2.405, 0.77176 }, { 2.51, 0.66397 },  { 2.555, 0.47689 }, { 2.595, 0.19928 }, { 2.645, 0.03 }, // 结束点
            { 2.658, 0.0 }                                                                                                       // 确保总时长为2.658秒
        };

        // 直接使用标准数据点，不做插值，确保绘制完全匹配标准数据表
        m_time.clear ();
        m_flow.clear ();

        // 首先添加所有关键点
        for (const auto &keyPoint : c1KeyPoints)
        {
            m_time.append (keyPoint.first);
            m_flow.append (keyPoint.second);
        }

        qDebug () << "直接使用C1标准关键点，添加了" << m_time.size () << "个点";
        qDebug () << "峰值点: (" << m_time[21] << ", " << m_flow[21] << ")";

        // 从流量曲线积分得到容积曲线
        integrateVolumeFromFlow ();

        // 不再做任何采样或插值，直接返回
        return;
    }
    else
    {
        // 其他曲线使用原来的方法
        const double RV = data.vext > 0 ? data.vext : 0.1 * data.fvc; // 如果未提供RV，假设为FVC的10%
        const double V0 = data.fvc - RV;                              // 呼出气量 = FVC - RV

        if (V0 <= 0 || data.fev1 >= data.fvc)
        {
            throw std::invalid_argument ("ATSCurveData中的FEV1或RV无效");
        }

        // 计算基本时间常数 tau
        double tau = calculateTau (data.fvc, data.fev1, RV);
        // 应用时间常数调整因子
        tau *= data.timeConstant;

        // 计算峰值流量时间
        double peakTime = data.peakPosition * duration;
        if (peakTime < dt)
        {
            peakTime = dt; // 确保峰值时间不为零
        }

        // 生成流量曲线
        for (double t = 0.0; t <= duration; t += dt)
        {
            m_time.append (t);
            double flowValue;

            if (t < peakTime)
            {
                // 上升阶段
                double normalizedT = t / peakTime;
                flowValue          = data.pef * (2.0 * normalizedT - normalizedT * normalizedT);
            }
            else
            {
                // 下降阶段
                double decayFactor = exp (-(t - peakTime) / (tau * data.asymmetry));
                flowValue          = data.pef * decayFactor;
            }

            // 应用起始和结束特性
            flowValue = applyStartEffect (t, flowValue, data.startType, peakTime);
            flowValue = applyEndEffect (t, flowValue, data.endType, duration);
            m_flow.append (flowValue);
        }

        // 确保峰值点正好等于目标PEF
        int peakIndex = static_cast<int> (peakTime / dt);
        if (peakIndex < m_flow.size ())
        {
            m_flow[peakIndex] = data.pef;
        }
    }

    // 从流量曲线积分得到容积曲线
    integrateVolumeFromFlow ();

    // 获取积分后的总容积
    double totalVolume = m_volume.last ();

    // 如果总容积与目标FVC不匹配，进行比例调整
    if (std::abs (totalVolume - data.fvc) > 0.001)
    {
        double scaleFactor = data.fvc / totalVolume;

        // 调整所有流量值，但保持峰值不变
        int    peakIndex = -1;
        double maxFlow   = -1;

        // 找到峰值点
        for (int i = 0; i < m_flow.size (); i++)
        {
            if (m_flow[i] > maxFlow)
            {
                maxFlow   = m_flow[i];
                peakIndex = i;
            }
        }

        // 调整流量值
        for (int i = 0; i < m_flow.size (); i++)
        {
            if (isC1Curve && i == peakIndex)
            {
                // 对于C1曲线，保持峰值准确值不变，不进行缩放
                continue;
            }

            m_flow[i] *= scaleFactor;
        }

        // 重新积分
        integrateVolumeFromFlow ();
    }

    // 输出调试信息
    double maxFlow = 0.0;
    for (double flow : m_flow)
    {
        maxFlow = qMax (maxFlow, flow);
    }

    qDebug () << "LungFunctionCalculator: 曲线生成完成 - PEF目标:" << data.pef << "实际最大值:" << maxFlow << "FVC目标:" << data.fvc << "实际积分值:" << m_volume.last ();
}

// 从流量曲线积分得到容积曲线
void LungFunctionCalculator::integrateVolumeFromFlow ()
{
    if (m_time.isEmpty () || m_flow.isEmpty () || m_time.size () != m_flow.size ())
    {
        return;
    }

    double totalVolume = 0.0;
    m_volume.clear ();

    for (int i = 0; i < m_flow.size (); ++i)
    {
        if (i > 0)
        {
            // 梯形积分法
            double dt = m_time[i] - m_time[i - 1];
            double dv = (m_flow[i] + m_flow[i - 1]) * 0.5 * dt;
            totalVolume += dv;
        }

        m_volume.append (totalVolume);
    }
}

// 归一化流量曲线，使其积分等于FVC
void LungFunctionCalculator::normalizeFlowToMatchFVC (double /*targetFVC*/)
{
    // 此方法已经在generateFlowCurve中直接处理
    // 保留此方法以兼容现有代码
    qDebug () << "LungFunctionCalculator: normalizeFlowToMatchFVC方法已被弃用";
}

// 应用起始特性
double LungFunctionCalculator::applyStartEffect (double t, double value, CurveStartType startType, double peakTime)
{
    // 只在峰值时间之前应用效果
    if (t > peakTime)
    {
        return value;
    }

    // 归一化时间，范围为0-1
    double normalizedT = t / peakTime;

    switch (startType)
    {
    case START_RAPID:
        // 快速起始：使用更陡的曲线
        return value * (1.0 + 0.2 * (1.0 - normalizedT));

    case START_SLOW:
        // 缓慢起始：使用更平缓的曲线
        return value * normalizedT;

    case START_POOR:

        // 不良起始：添加轻微波动
        if (t < peakTime * 0.5)
        {
            // 只在前半段添加轻微波动
            return value * (1.0 - 0.1 * sin (5 * normalizedT * M_PI));
        }

        return value;

    default:
        return value;
    }
}

// 应用结束特性
double LungFunctionCalculator::applyEndEffect (double t, double value, CurveEndType endType, double duration)
{
    // 只在曲线后75%部分应用结束效果
    if (t < duration * 0.75)
    {
        return value;
    }

    // 归一化时间，范围为0-1，表示在结束区域的进度
    double normalizedT = (t - duration * 0.75) / (duration * 0.25);

    if (normalizedT > 1.0)
        normalizedT = 1.0;

    switch (endType)
    {
    case END_ABRUPT:

        // 突然结束：在最后10%时间内快速下降
        if (normalizedT > 0.9)
        {
            double endFactor = (normalizedT - 0.9) / 0.1; // 0-1范围
            return value * (1.0 - 0.8 * endFactor * endFactor);
        }

        return value;

    case END_SMOOTH:
        // 平滑结束：正常衰减，不做特殊处理
        return value;

    case END_PROLONGED:
        // 延长结束：略微减缓衰减速度
        return value * (1.0 + 0.1 * normalizedT);

    default:
        return value;
    }
}

// 指数模型参数计算
double LungFunctionCalculator::calculateTau (double fvc, double fev1, double rv)
{
    const double V0    = fvc - rv;
    const double ratio = fev1 / V0;

    if (ratio >= 1.0)
    {
        throw std::invalid_argument ("FEV1不能超过总呼出量（V0）");
    }

    return -1.0 / log (1.0 - ratio);
}
