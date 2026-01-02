#pragma once

#include <QWidget>
#include "./Common/Common.h"
#include "./Common/ObjectPool.h"

namespace Ui
{
class Form_Customize;
}

class Form_Customize : public QWidget
{
    Q_OBJECT

  public:
    explicit Form_Customize (QWidget *parent = nullptr);
    ~Form_Customize ();

  signals:
    // 设置校准数据
    void signal_setCustomizeData (CalibrationData data);
    // 设置首页
    void signal_setHome ();
    // 设置图表标题
    void signal_setHomeTitle (QString title);
    // 发送曲线类型
    void signal_setSimulateType (Type_Simulate type);

    // 故障复位
    void signgl_fault_reset ();
    // 软件复位
    void signal_soft_reset ();
    // 使能电机
    void signal_enableMotor ();
    // 失能电机
    void signal_disabledMotor ();

  private slots:
    // 容积
    void on_horizontalSliderc_customize_volume_valueChanged (int value);
    // 次数
    void on_horizontalSliderc_customize_number_valueChanged (int value);
    // 速度
    void on_horizontalSliderc_customize_speed_valueChanged (int value);
    // 确认
    void on_pushButton_customize_yes_clicked ();
    // 系统调试
    void on_pushButton_customize_system_debug_clicked ();
    // 关闭软件
    void on_pushButton_customize_system_close_clicked ();
    // 系统校准
    void on_pushButton_customize_system_setup_clicked ();
    // 故障复位
    void on_pushButton_customize_fault_reset_clicked ();
    // 软件复位
    void on_pushButton_customize_soft_reset_clicked ();
    // 使能电机
    void on_pushButton_customize_enable_motor_clicked ();
    // 使能电机
    void on_pushButton_customize_disable_motor_clicked ();

  private:
    Ui::Form_Customize *ui;
};
