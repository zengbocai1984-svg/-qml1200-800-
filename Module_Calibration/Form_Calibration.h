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
