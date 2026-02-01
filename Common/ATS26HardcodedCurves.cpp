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
    initializeCurve7();
    initializeCurve8();
    initializeCurve9();
    initializeCurve10();
    initializeCurve11();
    initializeCurve12();
    initializeCurve13();
    initializeCurve14();
    initializeCurve15();
    initializeCurve16();
    initializeCurve17();
    initializeCurve18();
    initializeCurve19();
    initializeCurve20();
    initializeCurve21();
    initializeCurve22();
    initializeCurve23();
    initializeCurve24();
    initializeCurve25();
    initializeCurve26();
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
    double peak_inhale_flow = -1.55;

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
    double peak_inhale_flow = -2.59;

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
    double peak_inhale_flow = -0.854;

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

void ATS26HardcodedCurves::initializeCurve7()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-7 参数:
    // PEF = 2.506 L/s, FEV1 = 1.052 L, RiseTime = 148.6 ms, FVC = 1.55 L
    // 这是一个低峰值、中等衰减的曲线

    // 1. 潮气呼吸 (0 - 11s) - 先呼气（正流速）
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s) - 使用正弦波形成平滑曲线
    // FEV1=1.052L, FVC=1.55L，吸入约2L足够
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -1.8;  // 足够深的吸气以容纳 FVC=1.55L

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

    // 4. 爆发呼气 (PEF=2.506, decay=2.7877)
    // RiseTime = 148.6ms (10%-90% PEF), 转换为完整上升时间约 0.1486 * 1.25 ≈ 0.186s
    double pef = 2.506;
    double tau = 1.0 / 2.7877;  // decay = 2.7877, tau = 1/decay ≈ 0.359
    double rise_time = 0.1486;  // 较长的上升时间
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
    m_curves[7] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 7 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve8()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-8 参数:
    // PEF = 2.319 L/s, FEV1 = 0.958 L, RiseTime = 43.0 ms, FVC = 1.43 L
    // 特点：上升极快 (43ms)，峰值很低，流量很小

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // FVC=1.43L，预留少量余量，峰值 -1.6 L/s 足够
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -1.6; 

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

    // 4. 爆发呼气 
    // RiseTime = 43ms (10-90%), Full Rise ≈ 43 * 1.25 ≈ 54ms
    // Decay = 2.3043 => Tau = 1/2.3043 ≈ 0.434
    double pef = 2.319;
    double tau = 0.434;
    double rise_time = 0.054;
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
    m_curves[8] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 8 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve9()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-9 参数:
    // PEF = 5.259 L/s, FEV1 = 2.207 L, RiseTime = 57.9 ms
    // 中等流量曲线

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.2 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.2; 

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

    // 4. 爆发呼气 
    // RiseTime = 57.9ms (10-90%), Full Rise ≈ 57.9 * 1.25 ≈ 72.4ms = 0.0724s
    // Decay = 2.3188 => Tau = 1/2.3188 ≈ 0.4312
    double pef = 5.259;
    double tau = 0.4312;
    double rise_time = 0.0724;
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
    m_curves[9] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 9 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve10()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-10 参数:
    // PEF = 4.732 L/s, FEV1 = 2.029 L, RiseTime = 48.1 ms
    // 中等流量曲线

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.0 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.0; 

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

    // 4. 爆发呼气 
    // RiseTime = 48.1ms (10-90%), Full Rise ≈ 48.1 * 1.25 ≈ 60.1ms = 0.0601s
    // Decay = 2.2028 => Tau = 1/2.2028 ≈ 0.454
    double pef = 4.732;
    double tau = 0.454;
    double rise_time = 0.0601;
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
    m_curves[10] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 10 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve11()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-11 参数:
    // PEF = 6.857 L/s, FEV1 = 2.081 L, RiseTime = 81.6 ms
    // 特点：较高峰值，快速衰减

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.3 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.3; 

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

    // 4. 爆发呼气 
    // RiseTime = 81.6ms (10-90%), Full Rise ≈ 81.6 * 1.25 ≈ 102ms = 0.102s
    // Decay = 3.8608 => Tau = 1/3.8608 ≈ 0.259
    double pef = 6.857;
    double tau = 0.259;
    double rise_time = 0.102;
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
    m_curves[11] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 11 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve12()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-12 参数:
    // PEF = 8.877 L/s, FEV1 = 2.133 L, RiseTime = 56.6 ms
    // 特点：非常高的峰值，衰减极快

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.3 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.3; 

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

    // 4. 爆发呼气 
    // RiseTime = 56.6ms (10-90%), Full Rise ≈ 56.6 * 1.25 ≈ 70.8ms = 0.0708s
    // Decay = 6.2738 => Tau = 1/6.2738 ≈ 0.159
    double pef = 8.877;
    double tau = 0.159;
    double rise_time = 0.0708;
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
    m_curves[12] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 12 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve13()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-13 参数:
    // PEF = 7.957 L/s, FEV1 = 1.642 L, RiseTime = 60.6 ms
    // 特点：高峰值，低容积，衰减极快

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.0 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.0; 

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

    // 4. 爆发呼气 
    // RiseTime = 60.6ms (10-90%), Full Rise ≈ 60.6 * 1.25 ≈ 75.8ms = 0.0758s
    // Decay = 6.7865 => Tau = 1/6.7865 ≈ 0.147
    double pef = 4.8; // User corrected value (Standard: 4.8 L/s)
    double tau = 0.147;
    double rise_time = 0.0758;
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
    m_curves[13] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 13 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve14()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-14 参数:
    // PEF = 3.821 L/s, FEV1 = 2.249 L, RiseTime = 125.2 ms
    // 特点：中低峰值，慢衰减

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.0 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.0; 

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

    // 4. 爆发呼气 
    // RiseTime = 125.2ms (10-90%), Full Rise ≈ 125.2 * 1.25 ≈ 156.5ms = 0.1565s
    // Decay = 1.3762 => Tau = 1/1.3762 ≈ 0.7266
    double pef = 3.821;
    double tau = 0.7266;
    double rise_time = 0.1565;
    double hold_time = 0.20; 
    double blast_end_time = 18.0; // 稍长一点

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
    m_curves[14] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 14 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve15()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-15 参数:
    // PEF = 7.956 L/s, FEV1 = 3.237 L, RiseTime = 174.8 ms
    // 特点：高流量，慢上升

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.5 L/s (FEV1 较大)
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.5; 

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

    // 4. 爆发呼气 
    // RiseTime = 174.8 ms (10-90%), Full Rise ≈ 174.8 * 1.25 ≈ 218.5ms = 0.2185s
    // Decay = 3.1261 => Tau = 1/3.1261 ≈ 0.320
    double pef = 7.956;
    double tau = 0.320;
    double rise_time = 0.2185;
    double hold_time = 0.20; 
    double blast_end_time = 18.0;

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
    m_curves[15] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 15 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve16()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-16 参数:
    // PEF = 5.246 L/s, FEV1 = 2.250 L, RiseTime = 76.5 ms
    // 特点：中等流量，快速上升

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.0 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.0; 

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

    // 4. 爆发呼气 
    // RiseTime = 76.5 ms (10-90%), Full Rise ≈ 76.5 * 1.25 ≈ 95.6ms = 0.0956s
    // Decay = 2.3236 => Tau = 1/2.3236 ≈ 0.430
    double pef = 5.246;
    double tau = 0.430;
    double rise_time = 0.0956;
    double hold_time = 0.20; 
    double blast_end_time = 18.0;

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
    m_curves[16] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 16 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve17()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-17 参数:
    // PEF = 5.842 L/s, FEV1 = 2.810 L, RiseTime = 165.3 ms
    // 特点：中等流量，较长上升时间

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.3 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.3; 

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

    // 4. 爆发呼气 
    // RiseTime = 165.3 ms (10-90%), Full Rise ≈ 165.3 * 1.25 ≈ 206.6ms = 0.2066s
    // Decay = 2.2560 => Tau = 1/2.2560 ≈ 0.443
    double pef = 5.842;
    double tau = 0.443;
    double rise_time = 0.2066;
    double hold_time = 0.20; 
    double blast_end_time = 18.0;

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
    m_curves[17] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 17 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve18()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-18 参数:
    // PEF = 8.591 L/s, FEV1 = 4.306 L, RiseTime = 133.1 ms
    // 特点：高流量，大容积，中等衰减

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -4.0 L/s (FEV1 很大)
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -4.0; 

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

    // 4. 爆发呼气 
    // RiseTime = 133.1 ms (10-90%), Full Rise ≈ 133.1 * 1.25 ≈ 166.4ms = 0.1664s
    // Decay = 1.9635 => Tau = 1/1.9635 ≈ 0.509
    double pef = 8.591;
    double tau = 0.509;
    double rise_time = 0.1664;
    double hold_time = 0.20; 
    double blast_end_time = 18.0;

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
    m_curves[18] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 18 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve19()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-19 参数:
    // PEF = 6.953 L/s, FEV1 = 3.008 L, RiseTime = 77.3 ms
    // 特点：较高流量，快速上升

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.5 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.5; 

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

    // 4. 爆发呼气 
    // RiseTime = 77.3 ms (10-90%), Full Rise ≈ 77.3 * 1.25 ≈ 96.6ms = 0.0966s
    // Decay = 2.2946 => Tau = 1/2.2946 ≈ 0.436
    double pef = 6.953;
    double tau = 0.436;
    double rise_time = 0.0966;
    double hold_time = 0.20; 
    double blast_end_time = 18.0;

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
    m_curves[19] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 19 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve20()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-20 参数:
    // PEF = 7.429 L/s, FEV1 = 4.615 L, RiseTime = 121.2 ms
    // 特点：高流量，巨大容积，非常慢的衰减(Decay=1.1949)

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -4.2 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -4.2; 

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

    // 4. 爆发呼气 
    // RiseTime = 121.2 ms (10-90%), Full Rise ≈ 121.2 * 1.25 ≈ 151.5ms = 0.1515s
    // Decay = 1.1949 => Tau = 1/1.1949 ≈ 0.837
    double pef = 7.429;
    double tau = 0.837;
    double rise_time = 0.1515;
    double hold_time = 0.20; 
    double blast_end_time = 18.0;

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
    m_curves[20] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 20 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve21()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-21 参数:
    // PEF = 3.967 L/s, FEV1 = 1.099 L, RiseTime = 130.6 ms
    // 特点：低流量，小容积，慢上升，极快衰减

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -1.6 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -1.6; 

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

    // 4. 爆发呼气 
    // RiseTime = 130.6 ms (10-90%), Full Rise ≈ 130.6 * 1.25 ≈ 163.25ms = 0.1633s
    // Decay = 5.0983 => Tau = 1/5.0983 ≈ 0.196
    double pef = 3.967;
    double tau = 0.196;
    double rise_time = 0.1633;
    double hold_time = 0.20; 
    double blast_end_time = 16.0;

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
    m_curves[21] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 21 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve22()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-22 参数:
    // PEF = 3.376 L/s, FEV1 = 1.560 L, RiseTime = 184.2 ms
    // 特点：低流量，长上升时间，中等衰减

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -1.9 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -1.9; 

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

    // 4. 爆发呼气 
    // RiseTime = 184.2 ms (10-90%), Full Rise ≈ 184.2 * 1.25 ≈ 230.25ms = 0.2303s
    // Decay = 2.5315 => Tau = 1/2.5315 ≈ 0.395
    double pef = 3.376;
    double tau = 0.395;
    double rise_time = 0.2303;
    double hold_time = 0.20; 
    double blast_end_time = 18.0;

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
    m_curves[22] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 22 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve23()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-23 参数:
    // PEF = 8.131 L/s, FEV1 = 3.477 L, RiseTime = 85.3 ms
    // 特点：高流量，大容积，中等衰减

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.8 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.8; 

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

    // 4. 爆发呼气 
    // RiseTime = 85.3 ms (10-90%), Full Rise ≈ 85.3 * 1.25 ≈ 106.6ms = 0.1066s
    // Decay = 2.3720 => Tau = 1/2.3720 ≈ 0.422
    double pef = 8.131;
    double tau = 0.422;
    double rise_time = 0.1066;
    double hold_time = 0.20; 
    double blast_end_time = 18.0;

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
    m_curves[23] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 23 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve24()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-24 参数:
    // PEF = 4.149 L/s, FEV1 = 1.841 L, RiseTime = 50.4 ms
    // 特点：中等流量，快速上升

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -2.0 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -2.0; 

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

    // 4. 爆发呼气 
    // RiseTime = 50.4 ms (10-90%), Full Rise ≈ 50.4 * 1.25 ≈ 63.0ms = 0.0630s
    // Decay = 2.0964 => Tau = 1/2.0964 ≈ 0.477
    double pef = 4.149;
    double tau = 0.477;
    double rise_time = 0.0630;
    double hold_time = 0.20; 
    double blast_end_time = 18.0;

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
    m_curves[24] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 24 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve25()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-25 参数:
    // PEF = 14.194 L/s, FEV1 = 5.943 L, RiseTime = 59.0 ms
    // 特点：极高流量，巨大容积，快速上升

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -5.0 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -5.0; 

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

    // 4. 爆发呼气 
    // RiseTime = 59.0 ms (10-90%), Full Rise ≈ 59.0 * 1.25 ≈ 73.75ms = 0.0738s
    // Decay = 2.3309 => Tau = 1/2.3309 ≈ 0.429
    double pef = 14.194;
    double tau = 0.429;
    double rise_time = 0.0738;
    double hold_time = 0.20; 
    double blast_end_time = 18.0;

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
    m_curves[25] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 25 初始化完成, 点数:" << points.size();
}

void ATS26HardcodedCurves::initializeCurve26()
{
    std::vector<ATS26CurvePoint> points;
    double t = 0.0;
    double dt = 0.01;

    // ATS26-26 参数:
    // PEF = 11.595 L/s, FEV1 = 4.315 L, RiseTime = 50.8 ms
    // 特点：极高流量，快速上升

    // 1. 潮气呼吸 (0 - 11s)
    while (t <= 11.0) {
        double flow = 0.5 * std::sin(3.1415926535 * t);
        points.push_back({t, flow});
        t += dt;
    }

    // 2. 深吸气 (11.0s - 12.30s)
    // 吸气峰值 -4.0 L/s
    double deep_start = 11.0;
    double deep_end = 12.30;
    double peak_inhale_flow = -4.0; 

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

    // 4. 爆发呼气 
    // RiseTime = 50.8 ms (10-90%), Full Rise ≈ 50.8 * 1.25 ≈ 63.5ms = 0.0635s
    // Decay = 2.7200 => Tau = 1/2.7200 ≈ 0.368
    double pef = 11.595;
    double tau = 0.368;
    double rise_time = 0.0635;
    double hold_time = 0.20; 
    double blast_end_time = 18.0;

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
    m_curves[26] = points;
    qDebug() << "ATS26HardcodedCurves: Curve 26 初始化完成, 点数:" << points.size();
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
