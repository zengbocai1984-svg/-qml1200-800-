#include "C1C13CurveGenerator.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>
#include <utility>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace
{
double c1c13PeakTime(int curveNumber)
{
    switch (curveNumber)
    {
    case 1: return 0.210;
    case 2: return 0.080;
    case 3: return 0.075;
    case 4: return 0.605;
    case 5: return 0.200;
    case 6: return 0.205;
    case 7: return 0.210;
    case 8: return 0.210;
    case 9: return 0.080;
    case 10: return 0.080;
    case 11: return 0.595;
    case 12: return 0.210;
    case 13: return 0.205;
    default: return 0.200;
    }
}

double smoothstep(double u)
{
    u = std::max(0.0, std::min(1.0, u));
    return 3.0 * u * u - 2.0 * u * u * u;
}

double smoothstepIntegral(double t, double tPeak, double peakFlow)
{
    const double tr = std::max(0.0, std::min(t, tPeak));
    if (tPeak <= 0.0)
        return 0.0;
    return peakFlow * (tr * tr * tr / (tPeak * tPeak)
                       - tr * tr * tr * tr / (2.0 * tPeak * tPeak * tPeak));
}

double exponentialVolume(double initialFlow, double tau, double duration)
{
    if (initialFlow <= 0.0 || duration <= 0.0)
        return 0.0;
    if (tau <= 1e-9)
        return 0.0;
    return initialFlow * tau * (1.0 - std::exp(-duration / tau));
}

double solveFiniteExponentialTau(double initialFlow, double duration, double targetVolume)
{
    if (initialFlow <= 0.0 || duration <= 0.0 || targetVolume <= 0.0)
        return 1e-6;

    const double maxVolume = initialFlow * duration;
    if (targetVolume >= maxVolume)
        return 1e6;

    double low = 1e-6;
    double high = 1e6;
    for (int i = 0; i < 96; ++i)
    {
        const double mid = (low + high) * 0.5;
        const double volume = exponentialVolume(initialFlow, mid, duration);
        if (volume < targetVolume)
            low = mid;
        else
            high = mid;
    }
    return high;
}

double calculateConstrainedC1C13Flow(double t, const C1C13CurveParams &params)
{
    if (t <= 0.0 || t >= params.totalTime)
        return 0.0;

    const double tPeak = c1c13PeakTime(params.curveNumber);
    if (t < tPeak)
        return params.PEF * smoothstep(t / tPeak);

    const double riseVolume = params.PEF * tPeak * 0.5;
    const double firstDecayDuration = std::max(0.0, 1.0 - tPeak);
    const double firstDecayVolume = std::max(0.0, params.FEV1 - riseVolume);
    const double firstTau = solveFiniteExponentialTau(params.PEF, firstDecayDuration, firstDecayVolume);

    if (t < 1.0)
        return params.PEF * std::exp(-(t - tPeak) / firstTau);

    const double flowAtOne = params.PEF * std::exp(-firstDecayDuration / firstTau);
    const double tailDuration = std::max(0.0, params.totalTime - 1.0);
    const double tailVolume = std::max(0.0, params.FVC - params.FEV1);
    const double minimumTailFlow = tailDuration > 0.0 ? (tailVolume / tailDuration) * 1.01 : 0.0;
    const double tailInitialFlow = std::min(params.PEF, std::max(flowAtOne, minimumTailFlow));
    const double tailTau = solveFiniteExponentialTau(tailInitialFlow, tailDuration, tailVolume);
    return tailInitialFlow * std::exp(-(t - 1.0) / tailTau);
}

double calculateConstrainedC1C13Volume(double t, const C1C13CurveParams &params)
{
    if (t <= 0.0)
        return 0.0;

    const double clampedTime = std::min(t, params.totalTime);
    const double tPeak = c1c13PeakTime(params.curveNumber);
    if (clampedTime < tPeak)
        return smoothstepIntegral(clampedTime, tPeak, params.PEF);

    const double riseVolume = params.PEF * tPeak * 0.5;
    const double firstDecayDuration = std::max(0.0, 1.0 - tPeak);
    const double firstDecayVolume = std::max(0.0, params.FEV1 - riseVolume);
    const double firstTau = solveFiniteExponentialTau(params.PEF, firstDecayDuration, firstDecayVolume);

    if (clampedTime < 1.0)
    {
        return riseVolume + exponentialVolume(params.PEF, firstTau, clampedTime - tPeak);
    }

    const double flowAtOne = params.PEF * std::exp(-firstDecayDuration / firstTau);
    const double tailDuration = std::max(0.0, params.totalTime - 1.0);
    const double tailVolume = std::max(0.0, params.FVC - params.FEV1);
    const double minimumTailFlow = tailDuration > 0.0 ? (tailVolume / tailDuration) * 1.01 : 0.0;
    const double tailInitialFlow = std::min(params.PEF, std::max(flowAtOne, minimumTailFlow));
    const double tailTau = solveFiniteExponentialTau(tailInitialFlow, tailDuration, tailVolume);
    return params.FEV1 + exponentialVolume(tailInitialFlow, tailTau, clampedTime - 1.0);
}
}

// 起始和结束类型常量定义
#define START_SLOW 0
#define START_RAPID 1
#define START_POOR 2
#define END_SMOOTH 0
#define END_ABRUPT 1
#define END_PROLONGED 2

C1C13CurveGenerator::C1C13CurveGenerator ()
{
}

C1C13CurveParams C1C13CurveGenerator::getCurveParams (int curveNumber)
{
    C1C13CurveParams params;
    params.curveNumber = curveNumber;

    // 基于ISO 26782-2009标准表C.1的数据
    switch (curveNumber)
    {
    case 1: // C1: 三段式：缓升+指数+阶跃 (PEF 6.964, 2.66s)
        params.FVC          = 7.120;
        params.FEV1         = 4.894;
        params.FEV1Percent  = 68.7;
        params.PEF          = 6.964;
        params.totalTime    = 2.660; 
        params.startType    = START_RAPID;
        params.endType      = END_ABRUPT;
        break;

    case 2: // C2: 快速起始+长指数 (PEF 4.990, 8.586s)
        params.FVC          = 5.179;
        params.FEV1         = 3.272;
        params.FEV1Percent  = 63.2;
        params.PEF          = 4.990;
        params.totalTime    = 8.586;
        params.startType    = START_RAPID;
        params.endType      = END_SMOOTH;
        break;

    case 3: // C3: 指数衰减 (PEF 3.313, 6.42s)
        params.FVC          = 3.313;
        params.FEV1         = 2.489;
        params.FEV1Percent  = 75.1;
        params.PEF          = 3.313;
        params.totalTime    = 6.420;
        params.startType    = START_RAPID;
        params.endType      = END_SMOOTH;
        break;

    case 4: // C4: 较慢起始 (PEF 4.974, 6.136s)
        params.FVC          = 3.036;
        params.FEV1         = 2.332;
        params.FEV1Percent  = 76.8;
        params.PEF          = 4.974;
        params.totalTime    = 6.136;
        params.startType    = START_POOR;
        params.endType      = END_SMOOTH;
        break;

    case 5: // C5: 高流速快速衰减 (PEF 9.191, 7.087s)
        params.FVC          = 3.896;
        params.FEV1         = 2.500;
        params.FEV1Percent  = 64.1;
        params.PEF          = 9.191;
        params.totalTime    = 7.087;
        params.startType    = START_RAPID;
        params.endType      = END_ABRUPT;
        break;

    case 6: // C6: 指数 (PEF 0.990, 3.635s)
        params.FVC          = 0.596;
        params.FEV1         = 0.400;
        params.FEV1Percent  = 67.1;
        params.PEF          = 0.990;
        params.totalTime    = 3.635;
        params.startType    = START_RAPID;
        params.endType      = END_ABRUPT;
        break;

    case 7: // C7: 指数 (PEF 1.496, 1.810s)
        params.FVC          = 1.560;
        params.FEV1         = 1.200;
        params.FEV1Percent  = 76.9;
        params.PEF          = 1.496;
        params.totalTime    = 1.810;
        params.startType    = START_POOR;
        params.endType      = END_ABRUPT;
        break;

    case 8: // C8: 低流速极慢衰减 (PEF 0.332, 15.0s)
        params.FVC          = 1.069;
        params.FEV1         = 0.303;
        params.FEV1Percent  = 28.3;
        params.PEF          = 0.332;
        params.totalTime    = 15.000;
        params.startType    = START_SLOW;
        params.endType      = END_SMOOTH;
        break;

    case 9: // C9: 快速达峰 + 标准衰减 (PEF 2.651, 7.0s)
        params.FVC          = 2.226;
        params.FEV1         = 1.555;
        params.FEV1Percent  = 69.8;
        params.PEF          = 2.651;
        params.totalTime    = 7.000;
        params.startType    = START_RAPID;
        params.endType      = END_SMOOTH;
        break;

    case 10: // C10: 极快达峰 + 中等衰减 (PEF 7.905, 4.321s)
        params.FVC          = 5.040;
        params.FEV1         = 3.880;
        params.FEV1Percent  = 77.0;
        params.PEF          = 7.905;
        params.totalTime    = 4.321;
        params.startType    = START_RAPID;
        params.endType      = END_SMOOTH;
        break;

    case 11: // C11: 缓慢起始 + 快速衰减 (PEF 7.939, 6.0s)
        params.FVC          = 5.536;
        params.FEV1         = 4.500;
        params.FEV1Percent  = 81.3;
        params.PEF          = 7.939;
        params.totalTime    = 6.000;
        params.startType    = START_SLOW;
        params.endType      = END_SMOOTH;
        break;

    case 12: // C12: 慢速起始 + 标准衰减 (PEF 2.985, 6.0s)
        params.FVC          = 2.502;
        params.FEV1         = 1.750;
        params.FEV1Percent  = 69.9;
        params.PEF          = 2.985;
        params.totalTime    = 6.000;
        params.startType    = START_RAPID;
        params.endType      = END_SMOOTH;
        break;

    case 13: // C13: 梯形截断波 (PEF 1.597, 2.310s)
        params.FVC          = 2.466;
        params.FEV1         = 1.100;
        params.FEV1Percent  = 44.6;
        params.PEF          = 1.597;
        params.totalTime    = 2.310;
        params.startType    = START_RAPID;
        params.endType      = END_ABRUPT;
        break;

    default:
        throw std::invalid_argument ("不支持的曲线编号: " + std::to_string (curveNumber) + " (支持范围: 1-13)");
    }

    return params;
}

double C1C13CurveGenerator::getExpirationStartTime (const C1C13CurveParams &params)
{
    // C1-C13: 从 t=0 直接开始用力呼气，无潮汐呼吸前段
    if (params.curveNumber >= 1 && params.curveNumber <= 13)
        return 0.0;
    // 呼气开始时间，根据起始类型调整
    switch (params.startType)
    {
    case START_SLOW:
        return 5.0; // 缓慢起始，5秒后开始呼气
    case START_RAPID:
        return 3.0; // 快速起始，3秒后开始呼气
    case START_POOR:
        return 6.0; // 差起始，6秒后开始呼气
    default:
        return 4.0; // 默认4秒
    }
}

double C1C13CurveGenerator::calculateExponentialFlow (double t, const C1C13CurveParams &params)
{
    if (t < 0)
        return 0.0;

    // 基本指数衰减流量模型，基于时间常数
    // Flow(t) = PEF * exp(-t/τ) * correction_factor

    double expDecay = exp (-t / params.timeConstant);
    double baseFlow = params.PEF * expDecay;

    // 应用峰值位置调整 - 使用更平滑的峰值处理
    double peakShift = params.peakPosition;
    if (t < peakShift)
    {
        // 峰值前的上升阶段 - 使用平滑过渡而不是线性缩放
        double riseRatio = 1.0 - exp (-3.0 * t / peakShift); // 指数上升到峰值
        baseFlow *= (0.3 + 0.7 * riseRatio);                 // 至少保持30%的流量
    }

    // 应用不对称性调整
    if (params.asymmetry != 1.0)
    {
        double asymmetryFactor = 1.0 + (params.asymmetry - 1.0) * exp (-t / (params.timeConstant * 0.5));
        baseFlow *= asymmetryFactor;
    }

    return baseFlow;
}

double C1C13CurveGenerator::applyStartEndCorrection (double flow, double t, const C1C13CurveParams &params)
{
    double correctedFlow = flow;

    // 起始修正
    double startTime = 0.5; // 起始过渡时间
    if (t < startTime)
    {
        switch (params.startType)
        {
        case START_SLOW:
            // 缓慢起始，流量逐渐增加
            correctedFlow *= (t / startTime) * 0.8; // 较慢的上升
            break;
        case START_RAPID:
            // 快速起始，流量快速增加
            correctedFlow *= pow (t / startTime, 0.3); // 快速上升
            break;
        case START_POOR:
            // 差起始，有延迟和波动
            correctedFlow *= (t / startTime) * 0.6; // 很慢的上升
            break;
        }
    }

    // 结束修正
    double endStartTime = params.totalTime * 0.8; // 结束过渡开始时间
    if (t > endStartTime)
    {
        double endProgress = (t - endStartTime) / (params.totalTime - endStartTime);
        endProgress        = std::min (endProgress, 1.0);

        switch (params.endType)
        {
        case END_SMOOTH:
            // 平滑结束，逐渐衰减到0
            correctedFlow *= (1.0 - endProgress);
            break;
        case END_ABRUPT:
            // 突然结束，在特定点快速降到0
            if (endProgress > 0.7)
            {
                correctedFlow *= (1.0 - (endProgress - 0.7) / 0.3) * 0.5;
            }
            break;
        case END_PROLONGED:
            // 延长结束，缓慢衰减
            correctedFlow *= exp (-endProgress * 0.5);
            break;
        }
    }

    return std::max (correctedFlow, 0.0);
}

double C1C13CurveGenerator::calculateFlow (double t, const C1C13CurveParams &params)
{
    if (params.curveNumber >= 1 && params.curveNumber <= 13)
        return calculateConstrainedC1C13Flow(t, params);

    // ── C1 专用精确曲线（指数衰减 + 平滑上升段）──────────────────────
    if (params.curveNumber == 1)
    {
        const double PEF      = 6.964;
        const double tPeak    = 0.21;   // 峰值时刻
        const double tEnd     = 2.66;   // 曲线结束时刻
        const double tStep    = 2.53;   // 阶跃开始时刻
        const double flowStep = 0.628;  // 阶跃开始时的流速
        // 衰减指数模型: flow = A * exp(-k*t)
        // A=8.592, k=1.0 -> 在 t=0.21~2.53 范围内所有关键点误差<1%
        const double A_decay  = 8.592;
        const double k_decay  = 1.0;

        if (t <= 0.0) return 0.0;

        // 上升阶段 (0 -> tPeak): 三次缓入上升到 PEF
        if (t < tPeak)
        {
            double u = t / tPeak;            // 0..1
            double rise = 3*u*u - 2*u*u*u;  // ease-in cubic, 峰顶时切线水平
            return PEF * rise;
        }

        // 指数衰减阶段 (tPeak -> tStep)
        if (t < tStep)
        {
            double flow = A_decay * std::exp(-k_decay * t);
            return std::max(flow, 0.0);
        }

        // 阶跃急降阶段 (tStep -> tEnd): 从 flowStep 到 0 平滑下降
        {
            double progress = (t - tStep) / (tEnd - tStep); // 0..1
            if (progress >= 1.0) return 0.0;
            double fall = 1.0 - progress * progress;  // ease-out
            return flowStep * fall;
        }
    }
    // ── C2 专用精确曲线（快速起始 + 长时指数衰减）────────────────────────
    if (params.curveNumber == 2)
    {
        const double PEF      = 4.990;   // 峰值流速 L/s
        const double tPeak    = 0.08;    // 快速起始，0.08s 达到 PEF
        const double tEnd     = 8.586;   // 总呼气时间 s
        // 指数衰减: A*exp(-k*t)，拟合 FVC=5.179L, FEV1=3.272L
        // A=5.406, k=1.0 -> FVC误差<0.2%, FEV1误差<2%
        const double A_decay  = 5.406;
        const double k_decay  = 1.0;

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 上升阶段 (0 -> tPeak): 三次 ease-in
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 平滑指数衰减 (tPeak -> tEnd)
        return std::max(A_decay * std::exp(-k_decay * t), 0.0);
    }
    // ── C3 专用精确曲线（快速起始 + 指数衰减）────────────────────────────
    if (params.curveNumber == 3)
    {
        const double PEF      = 3.313;   // 峰值流速 L/s
        const double tPeak    = 0.075;   // 快速起始，0.075s 达到 PEF
        const double tEnd     = 6.42;    // 总呼气时间 s
        const double A_decay  = 3.571;
        const double k_decay  = 1.0;

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 上升阶段 (0 -> tPeak): 三次 ease-in
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 指数衰减阶段 (tPeak -> tEnd)
        return std::max(A_decay * std::exp(-k_decay * t), 0.0);
    }
    // ── C4 专用精确曲线（较慢起始 + 指数衰减）────────────────────────────
    if (params.curveNumber == 4)
    {
        const double PEF      = 4.974;   // 峰值时刻量得为 4.974
        const double tPeak    = 0.605;   // 较慢起始，0.605s 达到峰值
        const double tEnd     = 6.136;   // ISO 26782 标准 C4 总时长
        // 指数拟合: A*exp(-0.833t) -> A=8.235 (在 t=0.605 处流速为 4.974)
        const double A_decay  = 8.235;
        const double k_decay  = 0.833;

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 上升阶段 (0 -> tPeak): 三次缓入
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 指数衰减阶段 (tPeak -> tEnd)
        return std::max(A_decay * std::exp(-k_decay * t), 0.0);
    }
    // ── C5 专用精确曲线（标准峰值 + 指数衰减）────────────────────────────
    if (params.curveNumber == 5)
    {
        const double PEF      = 9.191;   // 峰值时刻量得为 9.191
        const double tPeak    = 0.20;    // 峰值时刻在 0.20s
        const double tEnd     = 7.087;   // ISO 26782 标准 C5 总时长
        // A=17.050, k=3.087 (在 t=0.20s 处流速为 9.19)
        const double A_decay  = 17.050;
        const double k_decay  = 3.087;

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 上升阶段 (0 -> tPeak): 三次缓入
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 指数衰减阶段 (tPeak -> tEnd)
        return std::max(A_decay * std::exp(-k_decay * t), 0.0);
    }
    // ── C6 专用精确曲线（低流速缓慢衰减）────────────────────────────────────
    if (params.curveNumber == 6)
    {
        const double PEF      = 0.990;   // 峰值时刻量得为 0.990 (截图显示)
        const double tPeak    = 0.205;   // 峰值时刻在 0.205s
        const double tEnd     = 3.635;   // ISO 26782 标准 C6 总时长
        // TC=0.5 -> k=2.0. A=0.990/exp(-2*0.205)=1.491
        const double A_decay  = 1.491;
        const double k_decay  = 2.0;

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 上升阶段 (0 -> tPeak): 三次缓入
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 指数衰减阶段 (tPeak -> tEnd)
        return std::max(A_decay * std::exp(-k_decay * t), 0.0);
    }
    // ── C7 专用精确曲线（小容量 + 突发截断）──────────────────────────────────
    if (params.curveNumber == 7)
    {
        const double PEF      = 1.496;   // 峰值
        const double tPeak    = 0.210;   // 达峰时刻 0.21s
        const double tStep    = 1.670;   // 截断开始时刻 1.67s
        const double flowStep = 0.684;   // 截断时的流速
        const double tEnd     = 1.810;   // 归零时刻 1.81s

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 阶段一：上升 (0 -> 0.21s)
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 阶段二：线性/极慢指数衰减 (0.21 -> 1.67s)
        if (t < tStep)
        {
            // 线性线性插值：(PEF -> flowStep)
            double u = (t - tPeak) / (tStep - tPeak);
            return PEF - u * (PEF - flowStep);
        }

        // 阶段三：阶跃急降 (1.67 -> 1.81s)
        {
            double progress = (t - tStep) / (tEnd - tStep);
            return flowStep * (1.0 - progress * progress); // ease-out
        }
    }
    // ── C8 专用精确曲线（低流速 + 慢速衰减）──────────────────────────────────
    if (params.curveNumber == 8)
    {
        const double PEF      = 0.332;   // 峰值时刻量得为 0.332 (截图显示)
        const double tPeak    = 0.210;   // 峰值时刻在 0.21s
        const double tEnd     = 15.000;  // 延长总时长以体现慢衰减
        // A=0.356, k=0.333 (TC=3.0s)
        const double A_decay  = 0.356;
        const double k_decay  = 0.333;

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 上升阶段 (0 -> tPeak): 三次缓入
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 指数衰减阶段 (tPeak -> tEnd)
        return std::max(A_decay * std::exp(-k_decay * t), 0.0);
    }
    // ── C9 专用精确曲线（快速达峰 + 标准衰减）────────────────────────────
    if (params.curveNumber == 9)
    {
        const double PEF      = 2.651;   // 峰值时刻量得为 2.651 (截图显示)
        const double tPeak    = 0.08;    // 峰值时刻在 0.08s
        const double tEnd     = 7.000;   // 总呼气时间
        // A=2.930, k=1.25 (TC=0.8s)
        const double A_decay  = 2.930;
        const double k_decay  = 1.25;

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 上升阶段 (0 -> tPeak): 三次缓入
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 指数衰减阶段 (tPeak -> tEnd)
        return std::max(A_decay * std::exp(-k_decay * t), 0.0);
    }
    // ── C10 专用精确曲线（极快起始 + 中等衰减）────────────────────────────
    if (params.curveNumber == 10)
    {
        const double PEF      = 7.905;   // 峰值时刻量得为 7.905 (截图显示)
        const double tPeak    = 0.08;    // 峰值时刻在 0.08s
        const double tEnd     = 4.321;   // 总呼气时间
        // A=9.034, k=1.667 (TC=0.6s)
        const double A_decay  = 9.034;
        const double k_decay  = 1.667;

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 上升阶段 (0 -> tPeak): 三次缓入
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 指数衰减阶段 (tPeak -> tEnd)
        return std::max(A_decay * std::exp(-k_decay * t), 0.0);
    }
    // ── C11 专用精确曲线（慢速达峰 + 快速衰减）────────────────────────────
    if (params.curveNumber == 11)
    {
        const double PEF      = 7.939;   // 峰值时刻量得为 7.939 (截图显示)
        const double tPeak    = 0.595;   // 峰值时刻在 0.595s
        const double tEnd     = 6.000;   // 总呼气时间
        // A=35.138, k=2.5 (TC=0.4s)
        const double A_decay  = 35.138;
        const double k_decay  = 2.5;

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 上升阶段 (0 -> tPeak): 三次缓入
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 指数衰减阶段 (tPeak -> tEnd)
        return std::max(A_decay * std::exp(-k_decay * t), 0.0);
    }
    // ── C12 专用精确曲线（慢速起始 + 标准衰减）────────────────────────────
    if (params.curveNumber == 12)
    {
        const double PEF      = 2.985;   // 峰值时刻量得为 2.985 (截图显示)
        const double tPeak    = 0.21;    // 峰值时刻在 0.21s
        const double tEnd     = 6.000;   // 总呼气时间
        // A=3.881, k=1.25 (TC=0.8s)
        const double A_decay  = 3.881;
        const double k_decay  = 1.25;

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 上升阶段 (0 -> tPeak): 三次缓入
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 指数衰减阶段 (tPeak -> tEnd)
        return std::max(A_decay * std::exp(-k_decay * t), 0.0);
    }
    // ── C13 专用精确曲线（梯形截断波）────────────────────────────────────
    if (params.curveNumber == 13)
    {
        const double PEF      = 1.597;   // 峰值时刻在 0.205s
        const double tPeak    = 0.205;   // 峰值时刻
        const double tStep    = 2.190;   // 阶跃起始时刻
        const double tEnd     = 2.310;   // 彻底截断时间
        const double flowStep = 0.670;   // 截断点流量

        if (t <= 0.0) return 0.0;
        if (t >= tEnd) return 0.0;

        // 阶段一：快速升至 PEF (0 -> 0.205s)
        if (t < tPeak)
        {
            double u = t / tPeak;
            return PEF * (3*u*u - 2*u*u*u);
        }

        // 阶段二：线性缓缓衰减 (0.205 -> 2.19s)
        if (t < tStep)
        {
            double u = (t - tPeak) / (tStep - tPeak);
            return PEF - u * (PEF - flowStep);
        }

        // 阶段三：阶跃急降 (2.19 -> 2.31s)
        {
            double progress = (t - tStep) / (tEnd - tStep);
            return flowStep * (1.0 - progress * progress);
        }
    }
    // ─────────────────────────────────────────────────────────────────────

    double expirationStart = getExpirationStartTime (params);

    if (t < expirationStart)
    {
        // 呼气前阶段，模拟正常呼吸
        double breathingFlow = 0.3 * sin (2 * M_PI * t / 3.0); // 3秒周期的呼吸
        return breathingFlow;
    }

    // 呼气阶段
    double expirationTime = t - expirationStart;
    if (expirationTime >= params.totalTime)
    {
        return 0.0; // 超出总时间，流量为0
    }

    // 计算基础指数衰减流量
    double baseFlow = calculateExponentialFlow (expirationTime, params);

    // 应用起始和结束修正
    double correctedFlow = applyStartEndCorrection (baseFlow, expirationTime, params);

    return correctedFlow;
}

double C1C13CurveGenerator::calculateVolume (double t, const C1C13CurveParams &params)
{
    if (params.curveNumber >= 1 && params.curveNumber <= 13)
        return calculateConstrainedC1C13Volume(t, params);

    // 通过对流量积分计算容积
    double dt          = 0.01; // 积分步长
    double volume      = 0.0;
    double currentTime = 0.0;

    // ── C1 解析积分（精确，无累积误差）─────────────────────────────────────
    if (params.curveNumber == 1)
    {
        if (t <= 0.0) return 0.0;

        const double PEF      = 6.964;
        const double tPeak    = 0.21;
        const double tStep    = 2.53;
        const double tEnd     = 2.66;
        const double flowStep = 0.628;
        const double A        = 8.592;
        const double k        = 1.0;

        // 上升阶段容积: ∫₀ᵗ PEF*(3u²-2u³) dt, u=s/tPeak
        // = PEF*(t³/tPeak² - t⁴/(2*tPeak³))
        auto riseVol = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };

        // 衰减阶段容积: ∫_tPeak^t A*exp(-k*s) ds = A/k*(exp(-k*tPeak)-exp(-k*t))
        double vRise = riseVol(tPeak); // = PEF*tPeak/2

        auto decayVol = [&](double tv) -> double {
            double td = std::min(tv, tStep);
            return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
        };

        double vDecay = decayVol(tStep);

        // 阶跃段容积: ∫_tStep^t flowStep*(1-p²) dt, p=(s-tStep)/(tEnd-tStep)
        // = flowStep*(t-tStep)*(1 - p²/3), p=(t-tStep)/(tEnd-tStep)
        auto stepVol = [&](double tv) -> double {
            if (tv <= tStep) return 0.0;
            double ts = std::min(tv, tEnd);
            double h = tEnd - tStep;
            double p = (ts - tStep) / h;
            return flowStep * (ts - tStep) * (1.0 - p * p / 3.0);
        };

        if (t <= tPeak)
            return riseVol(t);
        if (t <= tStep)
            return vRise + decayVol(t);
        return vRise + vDecay + stepVol(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C2 解析积分（精确）────────────────────────────────────────────────
    if (params.curveNumber == 2)
    {
        if (t <= 0.0) return 0.0;
        const double PEF   = 4.990;
        const double tPeak = 0.08;
        const double tEnd  = 8.586;
        const double A     = 5.406;
        const double k     = 1.0;

        // 上升段容积
        auto riseVol2 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise2 = riseVol2(tPeak); // = PEF * tPeak / 2 = 0.1996 L

        // 衰减段容积
        auto decayVol2 = [&](double tv) -> double {
            double td = std::min(tv, tEnd);
            return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
        };

        if (t <= tPeak) return riseVol2(t);
        return vRise2 + decayVol2(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C3 解析积分（精确）────────────────────────────────────────────────
    if (params.curveNumber == 3)
    {
        if (t <= 0.0) return 0.0;
        const double PEF   = 3.313;
        const double tPeak = 0.075;
        const double tEnd  = 6.42;
        const double A     = 3.571;
        const double k     = 1.0;

        // 上升段解析积分
        auto riseVol3 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise3 = riseVol3(tPeak);

        // 衰减段解析积分
        auto decayVol3 = [&](double tv) -> double {
            double td = std::min(tv, tEnd);
            return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
        };

        if (t <= tPeak) return riseVol3(t);
        return vRise3 + decayVol3(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C4 解析积分（精确）────────────────────────────────────────────────
    if (params.curveNumber == 4)
    {
        if (t <= 0.0) return 0.0;
        const double PEF   = 4.974;
        const double tPeak = 0.605;
        const double tEnd  = 6.136;
        const double A     = 8.235;
        const double k     = 0.833;

        // 上升段容积
        auto riseVol4 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise4 = riseVol4(tPeak);

        // 衰减段容积
        auto decayVol4 = [&](double tv) -> double {
            double td = std::min(tv, tEnd);
            return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
        };

        if (t <= tPeak) return riseVol4(t);
        return vRise4 + decayVol4(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C5 解析积分（精确）────────────────────────────────────────────────
    if (params.curveNumber == 5)
    {
        if (t <= 0.0) return 0.0;
        const double PEF   = 9.191;
        const double tPeak = 0.20;
        const double tEnd  = 7.087;
        const double A     = 17.050;
        const double k     = 3.087;

        // 上升段解析积分
        auto riseVol5 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise5 = riseVol5(tPeak);

        // 衰减段解析积分
        auto decayVol5 = [&](double tv) -> double {
            double td = std::min(tv, tEnd);
            return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
        };

        if (t <= tPeak) return riseVol5(t);
        return vRise5 + decayVol5(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C6 解析积分（精确）────────────────────────────────────────────────
    if (params.curveNumber == 6)
    {
        if (t <= 0.0) return 0.0;
        const double PEF   = 0.990;
        const double tPeak = 0.205;
        const double tEnd  = 3.635;
        const double A     = 1.491;
        const double k     = 2.0;

        // 上升段解析积分
        auto riseVol6 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise6 = riseVol6(tPeak);

        // 衰减段解析积分
        auto decayVol6 = [&](double tv) -> double {
            double td = std::min(tv, tEnd);
            return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
        };

        if (t <= tPeak) return riseVol6(t);
        return vRise6 + decayVol6(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C7 解析积分（精确）────────────────────────────────────────────────
    if (params.curveNumber == 7)
    {
        if (t <= 0.0) return 0.0;
        const double PEF      = 1.496;
        const double tPeak    = 0.210;
        const double tStep    = 1.670;
        const double flowStep = 0.684;
        const double tEnd     = 1.810;

        // 1. 上升阶段积分
        auto riseVol7 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise7 = riseVol7(tPeak);

        // 2. 线性衰减积分: ∫(PEF - u*(PEF-flowStep))dt
        // = (PEF*t - 0.5*(PEF-flowStep)*(t-tPeak)^2 / (tStep-tPeak))
        auto linearVol7 = [&](double tv) -> double {
            double td = std::min(tv, tStep);
            double deltaT = td - tPeak;
            double h = tStep - tPeak;
            return PEF * deltaT - 0.5 * (PEF - flowStep) * deltaT * deltaT / h;
        };
        double vLinear7 = linearVol7(tStep);

        // 3. 阶跃阶段积分
        auto stepVol7 = [&](double tv) -> double {
            if (tv <= tStep) return 0.0;
            double ts = std::min(tv, tEnd);
            double h = tEnd - tStep;
            double p = (ts - tStep) / h;
            return flowStep * (ts - tStep) * (1.0 - p * p / 3.0);
        };

        if (t <= tPeak) return riseVol7(t);
        if (t <= tStep) return vRise7 + linearVol7(t);
        return vRise7 + vLinear7 + stepVol7(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C8 解析积分（精确）────────────────────────────────────────────────
    if (params.curveNumber == 8)
    {
        if (t <= 0.0) return 0.0;
        const double PEF   = 0.332;
        const double tPeak = 0.210;
        const double tEnd  = 15.000;
        const double A     = 0.356;
        const double k     = 0.333;

        // 上升段解析积分
        auto riseVol8 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise8 = riseVol8(tPeak);

        // 衰减段解析积分
        auto decayVol8 = [&](double tv) -> double {
            double td = std::min(tv, tEnd);
            return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
        };

        if (t <= tPeak) return riseVol8(t);
        return vRise8 + decayVol8(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C9 解析积分（精确）────────────────────────────────────────────────
    if (params.curveNumber == 9)
    {
        if (t <= 0.0) return 0.0;
        const double PEF   = 2.651;
        const double tPeak = 0.08;
        const double tEnd  = 7.000;
        const double A     = 2.930;
        const double k     = 1.25;

        // 上升段解析积分
        auto riseVol9 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise9 = riseVol9(tPeak);

        // 衰减段解析积分
        auto decayVol9 = [&](double tv) -> double {
            double td = std::min(tv, tEnd);
            return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
        };

        if (t <= tPeak) return riseVol9(t);
        return vRise9 + decayVol9(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C10 解析积分（精确）───────────────────────────────────────────────
    if (params.curveNumber == 10)
    {
        if (t <= 0.0) return 0.0;
        const double PEF   = 7.905;
        const double tPeak = 0.08;
        const double tEnd  = 4.321;
        const double A     = 9.034;
        const double k     = 1.667;

        // 上升段解析积分
        auto riseVol10 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise10 = riseVol10(tPeak);

        // 衰减段解析积分
        auto decayVol10 = [&](double tv) -> double {
            double td = std::min(tv, tEnd);
            return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
        };

        if (t <= tPeak) return riseVol10(t);
        return vRise10 + decayVol10(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C11 解析积分（精确）───────────────────────────────────────────────
    if (params.curveNumber == 11)
    {
        if (t <= 0.0) return 0.0;
        const double PEF   = 7.939;
        const double tPeak = 0.595;
        const double tEnd  = 6.000;
        const double A     = 35.138;
        const double k     = 2.5;

        // 上升段解析积分
        auto riseVol11 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise11 = riseVol11(tPeak);

        // 衰减段解析积分
        auto decayVol11 = [&](double tv) -> double {
            double td = std::min(tv, tEnd);
            return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
        };

        if (t <= tPeak) return riseVol11(t);
        return vRise11 + decayVol11(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C12 解析积分（精确）───────────────────────────────────────────────
    if (params.curveNumber == 12)
    {
        if (t <= 0.0) return 0.0;
        const double PEF   = 2.985;
        const double tPeak = 0.21;
        const double tEnd  = 6.000;
        const double A     = 3.881;
        const double k     = 1.25;

        // 上升段解析积分
        auto riseVol12 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise12 = riseVol12(tPeak);

        // 衰减段解析积分
        auto decayVol12 = [&](double tv) -> double {
            double td = std::min(tv, tEnd);
            return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
        };

        if (t <= tPeak) return riseVol12(t);
        return vRise12 + decayVol12(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    // ── C13 解析积分（精确）───────────────────────────────────────────────
    if (params.curveNumber == 13)
    {
        if (t <= 0.0) return 0.0;
        const double PEF      = 1.597;
        const double tPeak    = 0.205;
        const double tStep    = 2.190;
        const double tEnd     = 2.310;
        const double flowStep = 0.670;

        // 1. 上升段积分
        auto riseVol13 = [&](double tv) -> double {
            double tr = std::min(tv, tPeak);
            return PEF * (tr*tr*tr / (tPeak*tPeak) - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
        };
        double vRise13 = riseVol13(tPeak);

        // 2. 线性衰减积分
        auto linearVol13 = [&](double tv) -> double {
            double td = std::min(tv, tStep);
            double deltaT = td - tPeak;
            double h = tStep - tPeak;
            return PEF * deltaT - 0.5 * (PEF - flowStep) * deltaT * deltaT / h;
        };
        double vLinear13 = linearVol13(tStep);

        // 3. 阶跃阶段积分
        auto stepVol13 = [&](double tv) -> double {
            if (tv <= tStep) return 0.0;
            double ts = std::min(tv, tEnd);
            double h = tEnd - tStep;
            double p = (ts - tStep) / h;
            return flowStep * (ts - tStep) * (1.0 - p * p / 3.0);
        };

        if (t <= tPeak) return riseVol13(t);
        if (t <= tStep) return vRise13 + linearVol13(t);
        return vRise13 + vLinear13 + stepVol13(t);
    }
    // ─────────────────────────────────────────────────────────────────────

    while (currentTime < t)
    {
        double flow = calculateFlow (currentTime, params);
        if (flow > 0) // 只累积正流量（呼气）
        {
            volume += flow * dt;
        }
        currentTime += dt;
    }

    return volume;
}

std::vector<std::pair<double, double> > C1C13CurveGenerator::generateFlowTimeData (const C1C13CurveParams &params, double dt)
{
    std::vector<std::pair<double, double> > data;

    double expirationStart     = getExpirationStartTime (params);
    double totalSimulationTime = expirationStart + params.totalTime; 

    for (double t = 0.0; t <= totalSimulationTime; t += dt)
    {
        double flow = calculateFlow (t, params);
        data.push_back (std::make_pair (t, flow));
    }

    return data;
}

std::vector<std::pair<double, double> > C1C13CurveGenerator::generateVolumeTimeData (const C1C13CurveParams &params, double dt)
{
    std::vector<std::pair<double, double> > data;

    double expirationStart     = getExpirationStartTime (params);
    double totalSimulationTime = expirationStart + params.totalTime;

    for (double t = 0.0; t <= totalSimulationTime; t += dt)
    {
        double volume = calculateVolume (t, params);
        data.push_back (std::make_pair (t, volume));
    }

    return data;
}

std::vector<std::pair<double, double> > C1C13CurveGenerator::generateFlowVolumeData (const C1C13CurveParams &params, double dt)
{
    std::vector<std::pair<double, double> > data;

    double expirationStart     = getExpirationStartTime (params);
    double totalSimulationTime = expirationStart + params.totalTime;

    for (double t = 0.0; t <= totalSimulationTime; t += dt)
    {
        double flow   = calculateFlow (t, params);
        double volume = calculateVolume (t, params);

        // 只在呼气阶段（正流量）添加数据点
        if (flow > 0.01)
        {
            data.push_back (std::make_pair (volume, flow));
        }
    }

    return data;
}
