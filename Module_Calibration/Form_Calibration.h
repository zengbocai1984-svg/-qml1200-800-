#pragma once

#include <QWidget>
#include <QTimer>
#include "../Common/Common.h"
#include "../Common/ObjectPool.h"
#include "../Common/MotorController.h"

namespace Ui
{
class Form_Calibration;
}

// 校准参数结构体
struct CalibrationParams
{
    // 速度控制参数
    uint16_t oneSpeedValue;  // 速度转换系数 (1L/s对应的电机速度单位)
    uint32_t oneCricleValue; // 容积转换系数 (1L对应的编码器单位)
    int      controlPeriod;  // 控制周期 (ms)

    // 位置控制参数
    double positionKp;           // 位置校正增益
    double maxCorrection;        // 最大补偿限幅 (L/s)
    int    positionReadInterval; // 位置读取间隔 (周期数)

    // 前馈补偿参数
    double lookAheadTime;     // 前馈补偿时间 (s)
    double smoothingNormal;   // 平滑系数 (常规区域)
    double smoothingCritical; // 平滑系数 (峰值区域)

    // 默认值
    static CalibrationParams getDefault ()
    {
        CalibrationParams params;
        params.oneSpeedValue        = 1229;
        params.oneCricleValue       = 40700;
        params.controlPeriod        = 10;
        params.positionKp           = 0.0005;
        params.maxCorrection        = 0.5;
        params.positionReadInterval = 5;
        params.lookAheadTime        = 0.30;
        params.smoothingNormal      = 0.60;
        params.smoothingCritical    = 0.30;
        return params;
    }
};

// 全局校准参数 (供其他模块访问)
extern CalibrationParams g_calibrationParams;

class Form_Calibration : public QWidget
{
    Q_OBJECT

  public:
    explicit Form_Calibration (QWidget *parent = nullptr);
    ~Form_Calibration ();

    // 获取当前校准参数
    CalibrationParams getCalibrationParams () const;

    // 设置校准参数
    void setCalibrationParams (const CalibrationParams &params);

  signals:
    // 参数更新信号
    void signal_paramsUpdated (const CalibrationParams &params);

  private slots:
    // 按钮事件
    void on_pushButton_readStatus_clicked ();
    void on_pushButton_moveToMiddle_clicked ();
    void on_pushButton_testRun_clicked ();
    void on_pushButton_stopMotor_clicked ();
    void on_pushButton_loadConfig_clicked ();
    void on_pushButton_saveConfig_clicked ();
    void on_pushButton_resetDefault_clicked ();

    // 定时器更新状态
    void updateMotorStatus ();

  private:
    // 初始化UI
    void initUI ();

    // 加载配置到UI
    void loadConfigToUI ();

    // 从UI读取配置
    CalibrationParams readConfigFromUI ();

    // 保存配置到文件
    void saveConfigToFile (const CalibrationParams &params);

    // 从文件加载配置
    CalibrationParams loadConfigFromFile ();

    // 添加日志
    void appendLog (const QString &message);

  private:
    Ui::Form_Calibration *ui;
    MotorController      *m_motorController;
    QTimer               *m_statusTimer;
    bool                  m_isTestRunning;
};
