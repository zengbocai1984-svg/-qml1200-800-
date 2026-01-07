#ifndef ATS26CURVECALIBRATION_H
#define ATS26CURVECALIBRATION_H

#include <QVector>
#include <QString>
#include <QMap>

// 单个时间点的标定数据
struct CalibrationPoint
{
    double time;              // 时间 (s)
    double targetFlow;        // 目标流量 (L/s)
    double calibratedSpeed;   // 标定后的电机速度 (RPM)
    double measuredFlow;      // 实测流量 (L/s) - 用于验证
};

// 单条曲线的标定数据
struct CurveCalibrationData
{
    int     curveNumber;                      // 曲线编号 (1-26)
    QString curveName;                        // 曲线名称
    QVector<CalibrationPoint> dataPoints;     // 标定数据点
    double  timeStep;                         // 时间步长 (s)

    // 全局补偿参数（可选）
    double speedScale;  // 速度缩放系数
    double speedOffset; // 速度偏移量
    double timeOffset;  // 时间偏移量

    // 标定信息
    QString calibrationDate; // 标定日期
    double  averageError;    // 平均误差
    double  maxError;        // 最大误差
};

class ATS26CurveCalibration
{
  public:
    ATS26CurveCalibration ();
    ~ATS26CurveCalibration ();

    // 加载标定数据
    bool loadCalibrationData (const QString &filePath);

    // 保存标定数据
    bool saveCalibrationData (const QString &filePath);

    // 获取指定曲线在指定时间的标定速度
    double getCalibratedSpeed (int curveNumber, double time);

    // 添加标定数据点
    void addCalibrationPoint (int curveNumber, const CalibrationPoint &point);

    // 设置曲线的全局补偿参数
    void setCurveCompensation (int curveNumber, double speedScale, double speedOffset, double timeOffset);

    // 获取曲线标定数据
    CurveCalibrationData *getCurveData (int curveNumber);

    // 检查曲线是否已标定
    bool isCurveCalibrated (int curveNumber);

  private:
    QMap<int, CurveCalibrationData *> m_calibrationData; // 曲线编号 -> 标定数据

    // 插值计算
    double interpolate (const QVector<CalibrationPoint> &points, double time);
};

#endif // ATS26CURVECALIBRATION_H
