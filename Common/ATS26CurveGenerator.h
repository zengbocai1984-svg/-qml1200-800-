#ifndef ATS26CURVEGENERATOR_H
#define ATS26CURVEGENERATOR_H

#include <vector>
#include <utility>

// ATS-26曲线参数结构体
struct CurveParamsATS26
{
    double PEF;            // 峰值流速 (L/s)
    double FEV1;           // 第一秒用力呼气容积 (L)
    double FVC;            // 用力肺活量 (L)
    double FEV1_FVC_Ratio; // FEV1/FVC比率 (%)

    // 标准表格中的其他参数
    double Vol80PEF; // 80% PEF时的流量 (L/s)
    double Vol40PEF; // 40% PEF时的流量 (L/s)
    double RiseTime; // 上升时间 (ms)
    double VextTime; // 从0到PEF的时间 (ms)
    double FlowTime; // 从PEF到0的时间 (ms)
    double Vext;     // 呼气容积 (L)
    double VextPerc; // 呼气容积百分比 (%FVC)
};

class ATS26CurveGenerator
{
  public:
    ATS26CurveGenerator ();
    ~ATS26CurveGenerator ();

    // 获取曲线参数
    CurveParamsATS26 getCurveParams (int curveNumber);

    // 计算给定时间点的流速值
    double calculateFlow (int curveNumber, double time);

    // 计算给定时间点的容积值
    double calculateVolume (int curveNumber, double time);

    // 计算从起始时间到结束时间的容积（通过积分流量）
    double calculateVolumeFromFlow (int curveNumber, double startTime, double endTime, double timeStep = 0.01);

    // 获取呼气起始点（从负流量变为正流量的点）
    double getExpirationStartTime (int curveNumber, double timeStep = 0.01);

    // 获取FVC值（总肺活量）
    double calculateFVC (int curveNumber, double timeStep = 0.01);

    // 获取FEV1值（第一秒用力呼气容积）
    double calculateFEV1 (int curveNumber, double timeStep = 0.01);

    // 生成时间-流速曲线数据点
    std::vector<std::pair<double, double> > generateFlowTimeData (int curveNumber, double startTime = 0.0, double endTime = 10.5, double timeStep = 0.01);

    // 生成时间-容积曲线数据点
    std::vector<std::pair<double, double> > generateVolumeTimeData (int curveNumber, double startTime = 0.0, double endTime = 10.5, double timeStep = 0.01);

    // 生成流速-容积曲线数据点
    std::vector<std::pair<double, double> > generateFlowVolumeData (int curveNumber, double startTime = 0.0, double endTime = 10.5, double timeStep = 0.01);

    // 获取流速-时间曲线的适合显示范围
    // 返回值为: <minTime, maxTime, minFlow, maxFlow>
    std::pair<std::pair<double, double>, std::pair<double, double> > getFlowTimeDisplayRange (int curveNumber);

    // 获取曲线自动缩放范围
    // 根据曲线的特性自动计算合适的显示范围，确保完整显示曲线
    // 参数:
    //   curveNumber: 曲线编号
    //   marginPercent: 边距百分比，给图表留出一定的边距空间
    // 返回值: <minX, maxX, minY, maxY>
    std::pair<std::pair<double, double>, std::pair<double, double> > getAutoScaleRange (int curveNumber, double marginPercent = 10.0);

  private:
    // 私有辅助方法
    double calculateBaseVolume (int curveNumber, double expirationStart, double timeStep);
};

#endif // ATS26CURVEGENERATOR_H
