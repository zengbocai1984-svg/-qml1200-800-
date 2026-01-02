#pragma once

#include <QMainWindow>
#include <QKeyEvent>
#include <QButtonGroup>
#include "./Common/Common.h"
#include "./Common/ObjectPool.h"
#include "Form_Confirm.h"


namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT
    
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    
public slots:
    // 跳转到首页事件
    void slot_setHome();
    
signals:
    // 设置重启或关机
    void signal_operatorType(uint8_t operatorType);
    // 设置当前曲线类型
    void signal_setCurrentType(Type_Simulate type);
    
protected:
    // 重写keyPressEvent方法 按Esc关闭程序
    virtual void keyPressEvent(QKeyEvent *event) override;
    
private slots:
    // 切换到首页
    void on_pushButton_home_clicked(bool checked);
    // 切换到ATS24
    void on_pushButton_ATS24_clicked(bool checked);
    // 切换到ATS26
    void on_pushButton_ATS26_clicked(bool checked);
    // 切换到C1_C13
    void on_pushButton_C1_C13_clicked(bool checked);
    // 切换到校准模式
    void on_pushButton_calibration_clicked(bool checked);
    // 重启系统
    void on_pushButton_reboot_clicked();
    // 关机
    void on_pushButton_close_clicked();
    
private:
    Ui::MainWindow *ui;
    Form_Confirm *m_form_Confirm;
    
};

