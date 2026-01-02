#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "./Module_ATS_24/Form_ATS_24.h"
#include "./Module_ATS_26/Form_ATS_26.h"
#include "./Module_C1_C13/Form_C1_C13.h"
#include "./Module_Customize/Form_Customize.h"
#include "./Module_Home/Form_Home.h"
#include "./Common/MotorController.h"
#include <QDebug>

MainWindow::MainWindow (QWidget *parent) : QMainWindow (parent), ui (new Ui::MainWindow)
{
    ui->setupUi (this);

    // 设置窗口永远在最上层
    //    setWindowFlags(windowFlags() | Qt::WindowStaysOnTopHint);
    // 设置窗口标志为无边框
    //    setWindowFlags(Qt::FramelessWindowHint);

    ObjectPool *objectPool = ObjectPool::Instance ();
    objectPool->insertObject ("MainWindow", this);

    // 绑定获取当前曲线类型
    Form_Home *form_home = (Form_Home *)objectPool->getObject ("Form_Home");
    connect (this, &MainWindow::signal_setCurrentType, form_home, &Form_Home::slot_CurrentType);

    // 直接通过UI对象获取Form页面，避免ObjectPool时序问题
    Form_Home      *form_Home      = ui->stackedWidget_home->findChild<Form_Home *> ("page_home");
    Form_ATS_24    *form_ATS_24    = ui->stackedWidget_home->findChild<Form_ATS_24 *> ("page_ats_24");
    Form_ATS_26    *form_ATS_26    = ui->stackedWidget_home->findChild<Form_ATS_26 *> ("page_ats_26");
    Form_C1_C13    *form_C1_C13    = ui->stackedWidget_home->findChild<Form_C1_C13 *> ("page_c1_c13");
    Form_Customize *form_Customize = ui->stackedWidget_home->findChild<Form_Customize *> ("page_customize");

    // 添加安全检查并连接所有模块的setHome信号到MainWindow
    if (form_ATS_24)
    {
        connect (form_ATS_24, &Form_ATS_24::signal_setHome, this, &MainWindow::slot_setHome, Qt::QueuedConnection);
        qDebug () << "MainWindow: 已连接ATS_24模块的signal_setHome信号";
    }
    else
    {
        qWarning () << "MainWindow: 无法获取ATS_24模块对象";
    }

    if (form_ATS_26)
    {
        connect (form_ATS_26, &Form_ATS_26::signal_setHome, this, &MainWindow::slot_setHome, Qt::QueuedConnection);
        qDebug () << "MainWindow: 已连接ATS_26模块的signal_setHome信号";
    }
    else
    {
        qWarning () << "MainWindow: 无法获取ATS_26模块对象";
    }

    if (form_Customize)
    {
        connect (form_Customize, &Form_Customize::signal_setHome, this, &MainWindow::slot_setHome, Qt::QueuedConnection);
        qDebug () << "MainWindow: 已连接Customize模块的signal_setHome信号";
    }
    else
    {
        qWarning () << "MainWindow: 无法获取Customize模块对象";
    }

    // 重新连接C1_C13模块的信号
    if (form_C1_C13)
    {
        // 连接到MainWindow
        connect (form_C1_C13, &Form_C1_C13::signal_setHome, this, &MainWindow::slot_setHome, Qt::QueuedConnection);
        qDebug () << "MainWindow: 已连接C1_C13模块的signal_setHome信号";

        // 确保Form_C1_C13和Form_Home之间的信号连接正确
        if (form_Home)
        {
            // 使用QueuedConnection避免时序问题
            connect (form_C1_C13, &Form_C1_C13::signal_sendCurve, form_Home, &Form_Home::slot_recvCurve, Qt::QueuedConnection);
            connect (form_C1_C13, &Form_C1_C13::signal_simulateType, form_Home, &Form_Home::slot_recvSimulateType, Qt::QueuedConnection);

            qDebug () << "MainWindow: 已连接C1_C13模块到Home模块的信号";
        }
        else
        {
            qWarning () << "MainWindow: 无法获取Home模块对象";
        }
    }
    else
    {
        qWarning () << "MainWindow: 无法获取C1_C13模块对象";
    }

    // 将首页按钮加入到组，产生选中互斥
    QButtonGroup *buttonGroup = new QButtonGroup (this);
    buttonGroup->addButton (ui->pushButton_home);
    buttonGroup->addButton (ui->pushButton_ATS24);
    buttonGroup->addButton (ui->pushButton_ATS26);
    buttonGroup->addButton (ui->pushButton_C1_C13);
    buttonGroup->addButton (ui->pushButton_customize);
    buttonGroup->addButton (ui->pushButton_calibration);

    // 实例化确认窗口
    m_form_Confirm = new Form_Confirm;

    ui->pushButton_reboot->setVisible (false);
    ui->pushButton_customize->setVisible (false);
    ui->pushButton_close->setVisible (false);
}

MainWindow::~MainWindow ()
{
    delete ui;
}

// 跳转到首页事件
void MainWindow::slot_setHome ()
{
    // 设置栈空间为首页
    ui->stackedWidget_home->setCurrentIndex (0);
    // 设置选中按钮为首页
    ui->pushButton_home->setChecked (true);
}

// 重写keyPressEvent方法 按Esc关闭程序
void MainWindow::keyPressEvent (QKeyEvent *event)
{
    // 检查是否按下了 Esc 键
    if (event->key () == Qt::Key_Escape)
    {
        // 关闭程序
        close ();
    }
    else
    {
        // 调用基类的 keyPressEvent 方法处理其他按键
        QWidget::keyPressEvent (event);
    }
}

// 切换到首页
void MainWindow::on_pushButton_home_clicked (bool checked)
{
    if (checked)
    {
        ui->stackedWidget_home->setCurrentIndex (0);
    }
}

// 切换到ATS24
void MainWindow::on_pushButton_ATS24_clicked (bool checked)
{
    if (checked)
    {
        ui->stackedWidget_home->setCurrentIndex (1);
        emit signal_setCurrentType (Type_ATS_24);
    }
}

// 切换到ATS26
void MainWindow::on_pushButton_ATS26_clicked (bool checked)
{
    if (checked)
    {
        ui->stackedWidget_home->setCurrentIndex (2);
        emit signal_setCurrentType (Type_ATA_26);
    }
}

// 切换到C1_C13
void MainWindow::on_pushButton_C1_C13_clicked (bool checked)
{
    if (checked)
    {
        ui->stackedWidget_home->setCurrentIndex (3);
        emit signal_setCurrentType (Type_C1_C13);
    }
}

// 切换到校准模式
void MainWindow::on_pushButton_calibration_clicked (bool checked)
{
    if (checked)
    {
        ui->stackedWidget_home->setCurrentIndex (5);
        // 切换到位置模式 - 已停用，保留代码用于将来切换到速度模式
        //        ObjectPool *objectPool = ObjectPool::Instance ();
        //        Form_Home* form_home = (Form_Home*)objectPool->getObject("Form_Home");
        //        form_home->m_motorController->modeChange2Position();
        emit signal_setCurrentType (Type_Calibration);
    }
}

// 重启系统
void MainWindow::on_pushButton_reboot_clicked ()
{
    //    m_form_Confirm->show();
    //    emit signal_operatorType(1);
}

// 关闭程序
void MainWindow::on_pushButton_close_clicked ()
{
    m_form_Confirm->show ();
    emit signal_operatorType (2);
}
