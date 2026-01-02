#ifndef VOLUME_TIME_INTEGRATOR_H
#define VOLUME_TIME_INTEGRATOR_H

#include <vector>
#include <functional>
#include <cmath>
#include <string>

/**
 * @brief 时间-容积曲线积分优化器
 * 提供多种积分方法来计算时间-容积曲线
 */
class VolumeTimeIntegrator
{
  public:
    // 定义流量函数类型
    typedef std::function<double (double)> FlowFunction;

    // 积分方法枚举
    enum IntegrationMethod
    {
        TRAPEZOIDAL,     // 梯形积分法
        SIMPSON,         // 辛普森积分法
        ADAPTIVE_SIMPSON // 自适应辛普森积分法
    };

    /**
     * @brief 构造函数
     * @param flowFunc 流量函数
     * @param exhalationStartTime 呼气开始时间
     * @param timeStep 时间步长
     */
    VolumeTimeIntegrator (FlowFunction flowFunc, double exhalationStartTime, double timeStep = 0.01);

    /**
     * @brief 设置流量函数
     * @param flowFunc 流量函数
     */
    void setFlowFunction (FlowFunction flowFunc);

    /**
     * @brief 设置呼气开始时间
     * @param exhalationStartTime 呼气开始时间
     */
    void setExhalationStartTime (double exhalationStartTime);

    /**
     * @brief 设置时间步长
     * @param timeStep 时间步长
     */
    void setTimeStep (double timeStep);

    /**
     * @brief 使用梯形积分法计算容积
     * @param startTime 开始时间
     * @param endTime 结束时间
     * @return 积分结果
     */
    double trapezoidalIntegrate (double startTime, double endTime) const;

    /**
     * @brief 使用辛普森积分法计算容积
     * @param startTime 开始时间
     * @param endTime 结束时间
     * @param segments 分段数
     * @return 积分结果
     */
    double simpsonIntegrate (double startTime, double endTime, int segments = 0) const;

    /**
     * @brief 使用自适应辛普森积分法计算容积
     * @param startTime 开始时间
     * @param endTime 结束时间
     * @param tolerance 误差容限
     * @param maxDepth 最大递归深度
     * @return 积分结果
     */
    double adaptiveSimpsonIntegrate (double startTime, double endTime, double tolerance = 1e-6, int maxDepth = 10) const;

    /**
     * @brief 生成时间-容积曲线数据
     * @param startTime 开始时间
     * @param endTime 结束时间
     * @param method 积分方法
     * @return 时间-容积数据点
     */
    std::vector<std::pair<double, double> > generateVolumeTimeData (double startTime, double endTime, IntegrationMethod method = SIMPSON) const;

    /**
     * @brief 计算FEV1和FVC
     * @param volumeTimeData 时间-容积数据点
     * @return pair<FEV1, FVC>
     */
    std::pair<double, double> calculateFEV1FVC (const std::vector<std::pair<double, double> > &volumeTimeData) const;

    /**
     * @brief 计算平滑度指标（二阶导数的平方和）
     * @param volumeTimeData 时间-容积数据点
     * @return 平滑度指标
     */
    double calculateSmoothness (const std::vector<std::pair<double, double> > &volumeTimeData) const;

    /**
     * @brief 保存时间-容积数据到CSV文件
     * @param filename 文件名
     * @param volumeTimeData 时间-容积数据点
     * @param decimationFactor 抽取因子（每隔多少点保存一个）
     * @return 是否成功
     */
    bool saveToCSV (const std::string &filename, const std::vector<std::pair<double, double> > &volumeTimeData, int decimationFactor = 1) const;

    /**
     * @brief 比较多种积分方法的结果
     * @param startTime 开始时间
     * @param endTime 结束时间
     * @param outputFile 输出文件名
     * @return 最佳积分方法
     */
    IntegrationMethod compareIntegrationMethods (double startTime, double endTime, const std::string &outputFile = "") const;

  private:
    FlowFunction m_flowFunc;            // 流量函数
    double       m_exhalationStartTime; // 呼气开始时间
    double       m_timeStep;            // 时间步长

    // 自适应辛普森积分法的递归辅助函数
    double adaptiveSimpsonHelper (double a, double b, double fa, double fb, double tol, int depth) const;
};

#endif // VOLUME_TIME_INTEGRATOR_H