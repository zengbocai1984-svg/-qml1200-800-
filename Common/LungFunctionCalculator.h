#ifndef LUNGFUNCTIONCALCULATOR_H
#define LUNGFUNCTIONCALCULATOR_H

#include <QObject>
#include <QVector>
#include <QPointF>
#include <cmath>
#include <vector>
#include <limits>
#include <algorithm> // for std::min_element/max_element

// 前向声明，解决循环依赖问题
class LungFunctionCalculator;

// 曲线起始特性枚举
enum CurveStartType
{
    START_RAPID, // 快速起始
    START_SLOW,  // 缓慢起始
    START_POOR   // 不良起始
};

// 曲线结束特性枚举
enum CurveEndType
{
    END_ABRUPT,   // 突然结束
    END_SMOOTH,   // 平滑结束
    END_PROLONGED // 延长结束
};

struct ATSCurveData
{
    double fvc;         // 用力肺活量 (L)
    double fev1;        // 第一秒用力呼气量 (L)
    double fev1Percent; // FEV1/FVC比率 (%)
    double vext;        // 呼出气量 (L)（假设实际为残气量 RV）
    double vextPercent; // RV 占 FVC 百分比 (%)
    double pef;         // 呼气峰流量 (L/s)
    double fef2575;     // 用力呼气中段流量 (L/s)

    // 扩展参数，用于更精确地控制曲线形状
    CurveStartType startType    = START_RAPID; // 起始特性
    CurveEndType   endType      = END_ABRUPT;  // 结束特性
    double         timeConstant = 1.0;         // 时间常数调整因子
    double         peakPosition = 0.1;         // 峰值位置 (0-1范围内的相对位置)
    double         asymmetry    = 1.0;         // 曲线不对称性参数

    // 新增成员变量
    QVector<QPointF> m_flowVolumeCurve;
    QVector<QPointF> m_volumeTimeCurve;
    QVector<QPointF> m_flowTimeCurve;
    double           m_minFlow = 0, m_maxFlow = 0;
    double           m_minVolume = 0, m_maxVolume = 0;
    double           m_minTime = 0, m_maxTime = 0;

    // setData 函数
    void setData (const LungFunctionCalculator &calculator);

    // Getters
    const QVector<QPointF> &getFlowVolumeCurve () const
    {
        return m_flowVolumeCurve;
    }
    const QVector<QPointF> &getVolumeTimeCurve () const
    {
        return m_volumeTimeCurve;
    }
    const QVector<QPointF> &getFlowTimeCurve () const
    {
        return m_flowTimeCurve;
    }
    double getMinFlow () const
    {
        return m_minFlow;
    }
    double getMaxFlow () const
    {
        return m_maxFlow;
    }
    double getMinVolume () const
    {
        return m_minVolume;
    }
    double getMaxVolume () const
    {
        return m_maxVolume;
    }
    double getMinTime () const
    {
        return m_minTime;
    }
    double getMaxTime () const
    {
        return m_maxTime;
    }
};

class LungFunctionCalculator : public QObject
{
    Q_OBJECT
  public:
    explicit LungFunctionCalculator (QObject *parent = nullptr);

    // 根据 ATSCurveData 生成曲线
    void calculateFromATSData (const ATSCurveData &data);

    // 获取数据
    const QVector<double> &time () const
    {
        return m_time;
    }
    const QVector<double> &volume () const
    {
        return m_volume;
    }
    const QVector<double> &flow () const
    {
        return m_flow;
    }

  private:
    // 曲线关键数据
    QVector<double> m_time;
    QVector<double> m_volume;
    QVector<double> m_flow;

    // 指数模型参数计算
    double calculateTau (double fvc, double fev1, double rv);

    // 生成流量曲线
    void generateFlowCurve (const ATSCurveData &data, double duration, double samplingRate);

    // 从流量曲线积分得到容积曲线
    void integrateVolumeFromFlow ();

    // 应用起始特性
    double applyStartEffect (double t, double value, CurveStartType startType, double peakTime);

    // 应用结束特性
    double applyEndEffect (double t, double value, CurveEndType endType, double duration);

    // 归一化流量曲线，使其积分等于FVC
    void normalizeFlowToMatchFVC (double targetFVC);
};

#endif // LUNGFUNCTIONCALCULATOR_H
