#ifndef ATS24CURVEGENERATOR_H
#define ATS24CURVEGENERATOR_H

#include <vector>
#include <utility>
#include <cmath>

/**
 * @brief ATS24标准曲线参数结构体
 *
 * 包含用于验证目的的标准生理学参数
 */
struct ATS24CurveParams
{
    int curveNumber; // 曲线编号 (1-24)

    // 基本肺功能参数 (ATS 标准验证值)
    double FVC;       // 用力肺活量 (L)
    double FEV1;      // 第一秒用力呼气量 (L)
    double FEFmax;    // 最大呼气流量/峰值流量 (L/s)
    double FEF2575;   // 25-75%段平均流量 (L/s) - 新增ATS标准参数 ✅
    double totalTime; // 总测试时间 (s)
};

/**
 * @brief ATS24曲线生成器类
 *
 * 基于ATS官方数据点生成标准曲线
 */
class ATS24CurveGenerator
{
  public:
    /**
     * @brief 构造函数
     */
    ATS24CurveGenerator ();

    /**
     * @brief 获取指定曲线的标准参数
     * @param curveNumber 曲线编号 (1-24)
     * @return ATS24CurveParams 曲线参数结构体
     */
    static ATS24CurveParams getCurveParams (int curveNumber);

    /**
     * @brief 生成流量-时间曲线数据点
     * @param params 曲线参数
     * @param dt 时间步长 (s)
     * @return vector<pair<double, double>> 时间-流量数据点对
     */
    static std::vector<std::pair<double, double> > generateFlowTimeData (const ATS24CurveParams &params, double dt = 0.005);

    /**
     * @brief 生成容积-时间曲线数据点
     * @param params 曲线参数
     * @param dt 时间步长 (s)
     * @return vector<pair<double, double>> 时间-容积数据点对
     */
    static std::vector<std::pair<double, double> > generateVolumeTimeData (const ATS24CurveParams &params, double dt = 0.005);

    /**
     * @brief 生成流量-容积曲线数据点
     * @param params 曲线参数
     * @param dt 时间步长 (s)
     * @return vector<pair<double, double>> 容积-流量数据点对
     */
    static std::vector<std::pair<double, double> > generateFlowVolumeData (const ATS24CurveParams &params, double dt = 0.005);

    /**
     * @brief 根据表格数据插值计算流量
     * @param t 时间 (s)
     * @param params 曲线参数
     * @return double 流量值 (L/s)
     */
    static double calculateFlow (double t, const ATS24CurveParams &params);
};

#endif // ATS24CURVEGENERATOR_H
