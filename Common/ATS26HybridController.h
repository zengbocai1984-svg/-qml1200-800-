#ifndef ATS26HYBRIDCONTROLLER_H
#define ATS26HYBRIDCONTROLLER_H

#include "ATS26CurveCalibration.h"
#include "ATS26CurveGenerator.h"
#include <QObject>
#include <QSet>

enum ATS26ControlMode
{
    MODE_GENERIC_ALGORITHM = 0, // 通用算法
    MODE_CALIBRATION_DATA  = 1, // 标定数据
    MODE_AUTO              = 2  // 自动选择
};

class ATS26HybridController : public QObject
{
    Q_OBJECT

  public:
    explicit ATS26HybridController (QObject *parent = nullptr);
    ~ATS26HybridController ();

    // 初始化
    void initialize (ATS26CurveGenerator *generator);

    // 加载标定数据
    bool loadCalibrationData (const QString &filePath);

    // 保存标定数据
    bool saveCalibrationData (const QString &filePath);

    // 设置控制模式
    void             setControlMode (ATS26ControlMode mode);
    ATS26ControlMode getControlMode () const { return m_controlMode; }

    // 核心方法：获取控制速度
    double getControlSpeed (int curveNumber, double elapsedTime, double currentTime);

    // 检查曲线是否已标定
    bool isCurveCalibrated (int curveNumber);

    // 获取当前实际使用的模式（考虑自动降级）
    ATS26ControlMode getEffectiveMode (int curveNumber);

    // 通用算法参数设置
    void setGenericAlgorithmParams (double leadTime, double overshootGain);
    void getGenericAlgorithmParams (double &leadTime, double &overshootGain);

    // 获取标定管理器（用于标定工具）
    ATS26CurveCalibration *getCalibration () { return m_calibration; }

  signals:
    void modeChanged (ATS26ControlMode newMode);
    void modeSwitched (int curveNumber, ATS26ControlMode actualMode, QString reason);

  private:
    ATS26ControlMode       m_controlMode;
    ATS26CurveCalibration *m_calibration;
    ATS26CurveGenerator   *m_generator;

    // 通用算法参数
    double m_leadTime;
    double m_overshootGain;
    double m_lastTargetSpeed;
    double m_lastTime;

    // 已通知的曲线集合（避免重复通知）
    QSet<int> m_notifiedCurves;

    // 通用算法实现
    double calculateGenericSpeed (int curveNumber, double elapsedTime, double currentTime);

    // 流量转速度（需要根据您的机械参数调整）
    double flowToMotorSpeed (double flow);
};

#endif // ATS26HYBRIDCONTROLLER_H
