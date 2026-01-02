#ifndef C1C13CURVEGENERATOR_H
#define C1C13CURVEGENERATOR_H

#include <vector>
#include <utility>
#include <cmath>

/**
 * @brief C1-C13标准曲线参数结构体
 *
 * 包含用于验证目的的标准生理学参数，基于ISO 26782-2009标准
 */
struct C1C13CurveParams
{
    int curveNumber; // 曲线编号 (1-13)

    // 基本肺功能参数 (ISO 26782-2009 标准验证值)
    double FVC;          // 用力肺活量 (L)
    double FEV1;         // 第一秒用力呼气量 (L)
    double FEV1Percent;  // FEV1/FVC比率 (%)
    double PEF;          // 峰值流量 (L/s)
    double FEF2575;      // FEF25-75% 平均流量 (L/s)
    double timeConstant; // 时间常数 (s)
    double totalTime;    // 总测试时间 (s)
    
    // 曲线特性参数
    int startType;    // 起始类型 (START_SLOW, START_RAPID, START_POOR)
    int endType;      // 结束类型 (END_SMOOTH, END_ABRUPT, END_PROLONGED)
    double peakPosition; // 峰值位置调整参数
    double asymmetry;    // 曲线对称性参数
};

/**
 * @brief C1-C13曲线生成器类
 *
 * 基于ISO 26782-2009标准C.1表格数据生成标准曲线
 */
class C1C13CurveGenerator
{
  public:
    /**
     * @brief 构造函数
     */
    C1C13CurveGenerator ();

    /**
     * @brief 获取指定曲线的标准参数
     * @param curveNumber 曲线编号 (1-13)
     * @return C1C13CurveParams 曲线参数结构体
     */
    static C1C13CurveParams getCurveParams (int curveNumber);

    /**
     * @brief 生成流量-时间曲线数据点
     * @param params 曲线参数
     * @param dt 时间步长 (s)
     * @return vector<pair<double, double>> 时间-流量数据点对
     */
    static std::vector<std::pair<double, double> > generateFlowTimeData (const C1C13CurveParams &params, double dt = 0.005);

    /**
     * @brief 生成容积-时间曲线数据点
     * @param params 曲线参数
     * @param dt 时间步长 (s)
     * @return vector<pair<double, double>> 时间-容积数据点对
     */
    static std::vector<std::pair<double, double> > generateVolumeTimeData (const C1C13CurveParams &params, double dt = 0.005);

    /**
     * @brief 生成流量-容积曲线数据点
     * @param params 曲线参数
     * @param dt 时间步长 (s)
     * @return vector<pair<double, double>> 容积-流量数据点对
     */
    static std::vector<std::pair<double, double> > generateFlowVolumeData (const C1C13CurveParams &params, double dt = 0.005);

    /**
     * @brief 根据曲线参数和时间计算流量
     * @param t 时间 (s)
     * @param params 曲线参数
     * @return double 流量值 (L/s)
     */
    static double calculateFlow (double t, const C1C13CurveParams &params);

    /**
     * @brief 根据曲线参数和时间计算容积
     * @param t 时间 (s)
     * @param params 曲线参数
     * @return double 容积值 (L)
     */
    static double calculateVolume (double t, const C1C13CurveParams &params);

    /**
     * @brief 获取呼气起始时间点
     * @param params 曲线参数
     * @return double 呼气起始时间 (s)
     */
    static double getExpirationStartTime (const C1C13CurveParams &params);

private:
    /**
     * @brief 计算指数衰减流量曲线（基于时间常数）
     * @param t 相对于呼气开始的时间 (s)
     * @param params 曲线参数
     * @return double 流量值 (L/s)
     */
    static double calculateExponentialFlow (double t, const C1C13CurveParams &params);

    /**
     * @brief 应用起始和结束修正
     * @param flow 原始流量值
     * @param t 时间
     * @param params 曲线参数
     * @return double 修正后的流量值
     */
    static double applyStartEndCorrection (double flow, double t, const C1C13CurveParams &params);
};

#endif // C1C13CURVEGENERATOR_H


