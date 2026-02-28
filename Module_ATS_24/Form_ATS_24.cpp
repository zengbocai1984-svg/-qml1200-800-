#include "Form_ATS_24.h"
#include "ui_Form_ATS_24.h"
#include "../Module_Home/Form_Home.h"
#include "../MainWindow/MainWindow.h"

Form_ATS_24::Form_ATS_24 (QWidget *parent) : QWidget (parent), ui (new Ui::Form_ATS_24)
{
    ui->setupUi (this);
    ObjectPool *objectPool = ObjectPool::Instance ();
    objectPool->insertObject ("Form_ATS_24", this);

    // 点击曲线按钮发送数据 - 添加安全检查
    Form_Home *form_Home = (Form_Home *)objectPool->getObject ("Form_Home");
    if (form_Home)
    {
        connect (this, &Form_ATS_24::signal_sendCurve, form_Home, &Form_Home::slot_recvCurve, Qt::QueuedConnection);
        // 设置仿真类型为ATS24
        connect (this, &Form_ATS_24::signal_simulateType, form_Home, &Form_Home::slot_recvSimulateType, Qt::QueuedConnection);
        qDebug () << "Form_ATS_24: 已连接到Form_Home的信号";
    }
    else
    {
        qWarning () << "Form_ATS_24: 无法获取Form_Home对象，信号连接将延迟";
    }

    // 先初始化曲线主数据
    InitAts24Data ();
    // 再初始化所有按钮绑定事件
    InitButtons ();
}

Form_ATS_24::~Form_ATS_24 ()
{
    // 清理曲线数据
    if (m_ats24Data)
    {
        // 释放所有ATSCurveData对象
        for (int i = 0; i < m_ats24Data->size (); i++)
        {
            delete m_ats24Data->at (i);
        }

        // 清空并删除向量
        m_ats24Data->clear ();
        delete m_ats24Data;
        m_ats24Data = nullptr;
    }

    delete ui;
}

// 初始化曲线主数据
void Form_ATS_24::InitAts24Data ()
{
    // 使用显式成员初始化来避免编译警告
    ATSCurveData *data1 = new ATSCurveData ();
    data1->fvc          = 6.000;
    data1->fev1         = 4.262;
    data1->fev1Percent  = 71.0;
    data1->vext         = 0.052;
    data1->vextPercent  = 0.9;
    data1->pef          = 6.497;
    data1->fef2575      = 3.410;
    m_ats24Data->append (data1);

    ATSCurveData *data2 = new ATSCurveData ();
    data2->fvc          = 4.999;
    data2->fev1         = 4.574;
    data2->fev1Percent  = 91.5;
    data2->vext         = 0.068;
    data2->vextPercent  = 1.4;
    data2->pef          = 9.873;
    data2->fef2575      = 5.683;
    m_ats24Data->append (data2);

    ATSCurveData *data3 = new ATSCurveData ();
    data3->fvc          = 3.498;
    data3->fev1         = 1.188;
    data3->fev1Percent  = 33.9;
    data3->vext         = 0.014;
    data3->vextPercent  = 0.4;
    data3->pef          = 1.380;
    data3->fef2575      = 0.644;
    m_ats24Data->append (data3);

    ATSCurveData *data4 = new ATSCurveData ();
    data4->fvc          = 1.498;
    data4->fev1         = 1.371;
    data4->fev1Percent  = 91.5;
    data4->vext         = 0.025;
    data4->vextPercent  = 1.3;
    data4->pef          = 2.952;
    data4->fef2575      = 1.704;
    m_ats24Data->append (data4);

    ATSCurveData *data5 = new ATSCurveData ();
    data5->fvc          = 5.132;
    data5->fev1         = 3.868;
    data5->fev1Percent  = 75.4;
    data5->vext         = 0.087;
    data5->vextPercent  = 1.7;
    data5->pef          = 7.535;
    data5->fef2575      = 3.209;
    m_ats24Data->append (data5);

    ATSCurveData *data6 = new ATSCurveData ();
    data6->fvc          = 4.011;
    data6->fev1         = 3.027;
    data6->fev1Percent  = 75.5;
    data6->vext         = 0.317;
    data6->vextPercent  = 7.9;
    data6->pef          = 5.063;
    data6->fef2575      = 2.572;
    m_ats24Data->append (data6);

    ATSCurveData *data7 = new ATSCurveData ();
    data7->fvc          = 3.169;
    data7->fev1         = 2.519;
    data7->fev1Percent  = 79.5;
    data7->vext         = 0.354;
    data7->vextPercent  = 11.2;
    data7->pef          = 4.750;
    data7->fef2575      = 2.368;
    m_ats24Data->append (data7);

    ATSCurveData *data8 = new ATSCurveData ();
    data8->fvc          = 1.993;
    data8->fev1         = 1.615;
    data8->fev1Percent  = 81.0;
    data8->vext         = 0.151;
    data8->vextPercent  = 7.6;
    data8->pef          = 3.450;
    data8->fef2575      = 1.857;
    m_ats24Data->append (data8);

    ATSCurveData *data9 = new ATSCurveData ();
    data9->fvc          = 4.854;
    data9->fev1         = 3.772;
    data9->fev1Percent  = 77.7;
    data9->vext         = 0.203;
    data9->vextPercent  = 4.2;
    data9->pef          = 7.778;
    data9->fef2575      = 3.365;
    m_ats24Data->append (data9);

    ATSCurveData *data10 = new ATSCurveData ();
    data10->fvc          = 3.843;
    data10->fev1         = 3.031;
    data10->fev1Percent  = 78.9;
    data10->vext         = 0.244;
    data10->vextPercent  = 6.3;
    data10->pef          = 4.650;
    data10->fef2575      = 2.899;
    m_ats24Data->append (data10);

    ATSCurveData *data11 = new ATSCurveData ();
    data11->fvc          = 2.735;
    data11->fev1         = 1.811;
    data11->fev1Percent  = 66.2;
    data11->vext         = 0.022;
    data11->vextPercent  = 0.8;
    data11->pef          = 3.708;
    data11->fef2575      = 1.272;
    m_ats24Data->append (data11);

    ATSCurveData *data12 = new ATSCurveData ();
    data12->fvc          = 2.002;
    data12->fev1         = 1.621;
    data12->fev1Percent  = 81.0;
    data12->vext         = 0.094;
    data12->vextPercent  = 4.7;
    data12->pef          = 3.807;
    data12->fef2575      = 1.780;
    m_ats24Data->append (data12);

    ATSCurveData *data13 = new ATSCurveData ();
    data13->fvc          = 4.896;
    data13->fev1         = 3.834;
    data13->fev1Percent  = 78.3;
    data13->vext         = 0.460;
    data13->vextPercent  = 9.4;
    data13->pef          = 5.207;
    data13->fef2575      = 3.677;
    m_ats24Data->append (data13);

    ATSCurveData *data14 = new ATSCurveData ();
    data14->fvc          = 3.786;
    data14->fev1         = 3.053;
    data14->fev1Percent  = 80.6;
    data14->vext         = 0.338;
    data14->vextPercent  = 10.2;
    data14->pef          = 4.368;
    data14->fef2575      = 3.122;
    m_ats24Data->append (data14);

    ATSCurveData *data15 = new ATSCurveData ();
    data15->fvc          = 5.937;
    data15->fev1         = 5.304;
    data15->fev1Percent  = 89.3;
    data15->vext         = 0.080;
    data15->vextPercent  = 1.3;
    data15->pef          = 12.132;
    data15->fef2575      = 6.092;
    m_ats24Data->append (data15);

    ATSCurveData *data16 = new ATSCurveData ();
    data16->fvc          = 5.458;
    data16->fev1         = 3.896;
    data16->fev1Percent  = 71.4;
    data16->vext         = 0.215;
    data16->vextPercent  = 3.9;
    data16->pef          = 7.395;
    data16->fef2575      = 2.892;
    m_ats24Data->append (data16);

    ATSCurveData *data17 = new ATSCurveData ();
    data17->fvc          = 5.833;
    data17->fev1         = 2.597;
    data17->fev1Percent  = 44.5;
    data17->vext         = 0.035;
    data17->vextPercent  = 0.6;
    data17->pef          = 5.257;
    data17->fef2575      = 1.153;
    m_ats24Data->append (data17);

    ATSCurveData *data18 = new ATSCurveData ();
    data18->fvc          = 4.343;
    data18->fev1         = 3.155;
    data18->fev1Percent  = 72.6;
    data18->vext         = 0.042;
    data18->vextPercent  = 1.0;
    data18->pef          = 7.523;
    data18->fef2575      = 2.355;
    m_ats24Data->append (data18);

    ATSCurveData *data19 = new ATSCurveData ();
    data19->fvc          = 3.935;
    data19->fev1         = 2.512;
    data19->fev1Percent  = 63.8;
    data19->vext         = 0.044;
    data19->vextPercent  = 1.1;
    data19->pef          = 5.408;
    data19->fef2575      = 1.137;
    m_ats24Data->append (data19);

    ATSCurveData *data20 = new ATSCurveData ();
    data20->fvc          = 2.881;
    data20->fev1         = 2.563;
    data20->fev1Percent  = 89.0;
    data20->vext         = 0.041;
    data20->vextPercent  = 1.4;
    data20->pef          = 5.822;
    data20->fef2575      = 2.695;
    m_ats24Data->append (data20);

    ATSCurveData *data21 = new ATSCurveData ();
    data21->fvc          = 4.477;
    data21->fev1         = 3.549;
    data21->fev1Percent  = 79.3;
    data21->vext         = 0.102;
    data21->vextPercent  = 2.3;
    data21->pef          = 9.398;
    data21->fef2575      = 3.368;
    m_ats24Data->append (data21);

    ATSCurveData *data22 = new ATSCurveData ();
    data22->fvc          = 3.857;
    data22->fev1         = 2.813;
    data22->fev1Percent  = 73.0;
    data22->vext         = 0.077;
    data22->vextPercent  = 2.0;
    data22->pef          = 5.035;
    data22->fef2575      = 2.204;
    m_ats24Data->append (data22);

    ATSCurveData *data23 = new ATSCurveData ();
    data23->fvc          = 3.419;
    data23->fev1         = 1.360;
    data23->fev1Percent  = 39.8;
    data23->vext         = 0.013;
    data23->vextPercent  = 0.4;
    data23->pef          = 2.868;
    data23->fef2575      = 0.531;
    m_ats24Data->append (data23);

    ATSCurveData *data24 = new ATSCurveData ();
    data24->fvc          = 1.237;
    data24->fev1         = 0.922;
    data24->fev1Percent  = 74.5;
    data24->vext         = 0.037;
    data24->vextPercent  = 3.0;
    data24->pef          = 2.095;
    data24->fef2575      = 0.709;
    m_ats24Data->append (data24);
}

// 初始化所有按钮绑定事假
void Form_ATS_24::InitButtons ()
{
    // 使用栈变量而不是堆变量，避免内存泄漏
    QList<QPushButton *> buttons = ui->widget_m_ats_24_buttoms->findChildren<QPushButton *> ();

    // 绑定按钮事件
    for (int i = 0; i < buttons.count (); i++)
    {
        if (!m_ats24Data || i >= m_ats24Data->size ())
            break; // 防止越界

        connect (buttons.at (i), &QPushButton::clicked,
                 [=] ()
                 {
                     // 发送模拟类型信号
                     emit signal_simulateType (Type_ATS_24);
                     // 发送数据
                     emit signal_sendCurve (ATS_24_NAME, buttons.at (i)->text (), m_ats24Data->at (i));
                     // 跳转到首页
                     emit signal_setHome ();
                 });
    }
}
