#include "Form_C1_C13.h"
#include "ui_Form_C1_C13.h"
#include <QVBoxLayout>
#include <QDebug>
#include <QFont>
#include <QColor>
#include <QPen>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

QT_CHARTS_USE_NAMESPACE

Form_C1_C13::Form_C1_C13 (QWidget *parent) : QWidget (parent), ui (new Ui::Form_C1_C13)
{
    ui->setupUi (this);

    ObjectPool *objectPool = ObjectPool::Instance ();
    objectPool->insertObject ("Form_C1_C13", this);

    // 初始化标准曲线数据
    InitC1C13Data ();

    // 初始化按钮事件
    InitButtons ();

    // 为每个按钮的图片控件预览初始化曲线
    setupPreviewCharts ();
}

Form_C1_C13::~Form_C1_C13 ()
{
    // 清理曲线数据
    for (auto data : *m_c1c13Data)
    {
        delete data;
    }
    delete m_c1c13Data;

    delete ui;
}

// 设置预览图表
void Form_C1_C13::setupPreviewCharts ()
{
    // 获取所有按钮
    QList<QPushButton *> buttons;
    buttons << ui->pushButton_m_c_1 << ui->pushButton_m_c_2 << ui->pushButton_m_c_3 << ui->pushButton_m_c_4 << ui->pushButton_m_c_5 << ui->pushButton_m_c_6 << ui->pushButton_m_c_7
            << ui->pushButton_m_c_8 << ui->pushButton_m_c_9 << ui->pushButton_m_c_10 << ui->pushButton_m_c_11 << ui->pushButton_m_c_12 << ui->pushButton_m_c_13;

    // 为每个按钮创建曲线图表
    for (int i = 0; i < m_c1c13Data->size () && i < buttons.size (); ++i)
    {
        QPushButton *button = buttons[i];

        // 创建布局和容器控件
        QWidget *container = new QWidget (button);
        container->setGeometry (0, 0, button->width (), button->height ());

        // 重要：设置容器为透明，确保按钮点击事件能够穿透
        container->setAttribute (Qt::WA_TransparentForMouseEvents);

        QVBoxLayout *layout = new QVBoxLayout (container);
        layout->setContentsMargins (5, 5, 5, 5);
        container->setLayout (layout);

        // 创建曲线和图表
        QChart *chart = new QChart ();
        chart->setTitle (QString ("C%1").arg (i + 1));
        chart->setTitleFont (QFont ("Arial", 8, QFont::Bold));
        chart->legend ()->hide ();

        // 设置图表样式
        chart->setBackgroundBrush (Qt::white);
        chart->setBackgroundPen (QPen (Qt::lightGray));

        // 创建容积-时间曲线
        QLineSeries *series = new QLineSeries ();
        series->setPen (QPen (QColor (0, 120, 215), 1.5));

        // 使用LungFunctionCalculator绘制曲线
        LungFunctionCalculator calculator;
        calculator.calculateFromATSData (*m_c1c13Data->at (i));

        const QVector<double> &time   = calculator.time ();
        const QVector<double> &volume = calculator.volume ();

        for (int j = 0; j < time.size (); ++j)
        {
            series->append (time[j], volume[j]);
        }

        // 添加到图表
        chart->addSeries (series);

        // 创建X轴和Y轴
        QValueAxis *axisX = new QValueAxis ();
        axisX->setTitleText ("时间 (s)");
        axisX->setTitleFont (QFont ("Arial", 7));
        axisX->setRange (0, 6);
        axisX->setLabelFormat ("%.1f");
        axisX->setLabelsFont (QFont ("Arial", 6));

        QValueAxis *axisY = new QValueAxis ();
        axisY->setTitleText ("容积 (L)");
        axisY->setTitleFont (QFont ("Arial", 7));
        double maxY = m_c1c13Data->at (i)->fvc * 1.1;
        axisY->setRange (0, maxY);
        axisY->setLabelFormat ("%.1f");
        axisY->setLabelsFont (QFont ("Arial", 6));

        chart->addAxis (axisX, Qt::AlignBottom);
        chart->addAxis (axisY, Qt::AlignLeft);
        series->attachAxis (axisX);
        series->attachAxis (axisY);

        // 创建图表视图
        QChartView *chartView = new QChartView (chart, container);
        chartView->setRenderHint (QPainter::Antialiasing);
        chartView->setMinimumSize (button->width () - 10, button->height () - 20);

        // 重要：设置图表视图为透明，确保按钮点击事件能够穿透
        chartView->setAttribute (Qt::WA_TransparentForMouseEvents);

        // 添加到布局
        layout->addWidget (chartView);

        // 显示容器
        container->show ();

        // 设置按钮文本
        QLabel *label = new QLabel (QString ("C%1").arg (i + 1), button);
        label->setAlignment (Qt::AlignBottom | Qt::AlignRight);
        label->setGeometry (button->width () - 30, button->height () - 25, 25, 20);
        label->setStyleSheet ("QLabel { color: blue; font-weight: bold; background-color: rgba(255, 255, 255, 180); }");
        label->show ();

        // 重要：设置标签为透明，确保按钮点击事件能够穿透
        label->setAttribute (Qt::WA_TransparentForMouseEvents);
    }

    // 添加调试信息，确认信号连接正常
    qDebug () << "Form_C1_C13: 按钮事件和图表初始化完成";
}

// 初始化C1-C13标准曲线数据，根据ISO 26782-2009标准表C.1
void Form_C1_C13::InitC1C13Data ()
{
    m_c1c13Data->clear ();

    // 使用ISO 26782-2009表C.1中的精确数据
    // 参数顺序：FVC, FEV1, FEV1/FVC比率(%), RV, RV/FVC比率(%), PEF, FEF25-75
    // 这些参数会用于生成标准曲线

    // C1: 呼气量7.5L, 时间常数1.00s, 缓慢起始，突然结束 (根据ISO 26782-2009标准表C.1)
    ATSCurveData *c1 = new ATSCurveData ();
    c1->fvc          = 7.120;                      // FVC (L) - 标准值
    c1->fev1         = 4.894;                      // FEV1 (L) - 标准值
    c1->fev1Percent  = 100.0 * c1->fev1 / c1->fvc; // FEV1/FVC = 68.7%
    c1->vext         = 0.112;                      // VE值，单位为L (标准表中的V_E=112 ml)
    c1->vextPercent  = 100.0 * c1->vext / c1->fvc;
    c1->pef          = 6.966;      // PEF (L/s) - 标准值
    c1->fef2575      = 3.0;        // 估计值
    c1->startType    = START_SLOW; // 缓慢起始 (标准表C.1中的Start=Slow)
    c1->endType      = END_ABRUPT; // 突然结束 (标准表C.1中的Ending=Abrupt)
    c1->timeConstant = 1.00;       // 时间常数=1.00s (ISO标准值)
    c1->peakPosition = 0.21;       // 峰值位置调整
    c1->asymmetry    = 0.5;        // 调整曲线对称性参数
    m_c1c13Data->append (c1);

    // C2: 呼气量5.0L, 时间常数1.00s, 快速起始，平滑结束
    ATSCurveData *c2 = new ATSCurveData ();
    c2->fvc          = 5.179;                      // FVC (L) - 标准值
    c2->fev1         = 3.272;                      // FEV1 (L) - 标准值
    c2->fev1Percent  = 100.0 * c2->fev1 / c2->fvc; // FEV1/FVC = 63.2%
    c2->vext         = 0.023;                      // VE值，单位为L (标准表中的V_E=23 ml)
    c2->vextPercent  = 100.0 * c2->vext / c2->fvc;
    c2->pef          = 4.990;       // PEF (L/s) - 标准值
    c2->fef2575      = 2.5;         // 估计值
    c2->startType    = START_RAPID; // 快速起始
    c2->endType      = END_SMOOTH;  // 平滑结束
    c2->timeConstant = 1.00;        // 时间常数=1.00s (标准值)
    c2->peakPosition = 0.1;
    c2->asymmetry    = 1.0;
    m_c1c13Data->append (c2);

    // C3: 呼气量5.5L, 时间常数1.50s, 快速起始，平滑结束
    ATSCurveData *c3 = new ATSCurveData ();
    c3->fvc          = 5.119;                      // FVC (L) - 标准值
    c3->fev1         = 2.489;                      // FEV1 (L) - 标准值
    c3->fev1Percent  = 100.0 * c3->fev1 / c3->fvc; // FEV1/FVC = 48.6%
    c3->vext         = 0.016;                      // VE值，单位为L (标准表中的V_E=16 ml)
    c3->vextPercent  = 100.0 * c3->vext / c3->fvc;
    c3->pef          = 3.329;       // PEF (L/s) - 标准值
    c3->fef2575      = 1.8;         // 估计值
    c3->startType    = START_RAPID; // 快速起始
    c3->endType      = END_SMOOTH;  // 平滑结束
    c3->timeConstant = 1.50;        // 时间常数=1.50s (标准值)
    c3->peakPosition = 0.15;
    c3->asymmetry    = 1.2;
    m_c1c13Data->append (c3);

    // C4: 呼气量6.0L, 时间常数1.00s, 缓慢起始，平滑结束
    ATSCurveData *c4 = new ATSCurveData ();
    c4->fvc          = 6.652;                      // FVC (L) - 标准值
    c4->fev1         = 4.090;                      // FEV1 (L) - 标准值
    c4->fev1Percent  = 100.0 * c4->fev1 / c4->fvc; // FEV1/FVC = 61.5%
    c4->vext         = 0.252;                      // VE值，单位为L (标准表中的V_E=252 ml)
    c4->vextPercent  = 100.0 * c4->vext / c4->fvc;
    c4->pef          = 4.990;      // PEF (L/s) - 标准值
    c4->fef2575      = 3.0;        // 估计值
    c4->startType    = START_SLOW; // 缓慢起始
    c4->endType      = END_SMOOTH; // 平滑结束
    c4->timeConstant = 1.00;       // 时间常数=1.00s (标准值)
    c4->peakPosition = 0.12;
    c4->asymmetry    = 1.1;
    m_c1c13Data->append (c4);

    // C5: 呼气量7.0L, 时间常数0.75s, 缓慢起始，平滑结束
    ATSCurveData *c5 = new ATSCurveData ();
    c5->fvc          = 8.027;                      // FVC (L) - 标准值
    c5->fev1         = 5.889;                      // FEV1 (L) - 标准值
    c5->fev1Percent  = 100.0 * c5->fev1 / c5->fvc; // FEV1/FVC = 73.3%
    c5->vext         = 0.150;                      // VE值，单位为L (标准表中的V_E=150 ml)
    c5->vextPercent  = 100.0 * c5->vext / c5->fvc;
    c5->pef          = 9.308;      // PEF (L/s) - 标准值
    c5->fef2575      = 4.2;        // 估计值
    c5->startType    = START_SLOW; // 缓慢起始
    c5->endType      = END_SMOOTH; // 平滑结束
    c5->timeConstant = 0.75;       // 时间常数=0.75s (标准值)
    c5->peakPosition = 0.07;
    c5->asymmetry    = 0.85;
    m_c1c13Data->append (c5);

    // C6: 呼气量0.5L, 时间常数1.50s, 缓慢起始，平滑结束
    ATSCurveData *c6 = new ATSCurveData ();
    c6->fvc          = 0.609;                      // FVC (L) - 标准值
    c6->fev1         = 0.526;                      // FEV1 (L) - 标准值
    c6->fev1Percent  = 100.0 * c6->fev1 / c6->fvc; // FEV1/FVC = 86.4%
    c6->vext         = 0.005;                      // VE值，单位为L (标准表中的V_E=5 ml)
    c6->vextPercent  = 100.0 * c6->vext / c6->fvc;
    c6->pef          = 0.996;      // PEF (L/s) - 标准值
    c6->fef2575      = 0.7;        // 估计值
    c6->startType    = START_SLOW; // 缓慢起始
    c6->endType      = END_SMOOTH; // 平滑结束
    c6->timeConstant = 1.50;       // 时间常数=1.50s (标准值)
    c6->peakPosition = 0.09;
    c6->asymmetry    = 0.8;
    m_c1c13Data->append (c6);

    // C7: 呼气量3.0L, 时间常数2.00s, 缓慢起始，突然结束
    ATSCurveData *c7 = new ATSCurveData ();
    c7->fvc          = 1.769;                      // FVC (L) - 标准值
    c7->fev1         = 1.242;                      // FEV1 (L) - 标准值
    c7->fev1Percent  = 100.0 * c7->fev1 / c7->fvc; // FEV1/FVC = 70.2%
    c7->vext         = 0.024;                      // VE值，单位为L (标准表中的V_E=24 ml)
    c7->vextPercent  = 100.0 * c7->vext / c7->fvc;
    c7->pef          = 1.499;      // PEF (L/s) - 标准值
    c7->fef2575      = 1.0;        // 估计值
    c7->startType    = START_SLOW; // 缓慢起始
    c7->endType      = END_ABRUPT; // 突然结束
    c7->timeConstant = 2.00;       // 时间常数=2.00s (标准值)
    c7->peakPosition = 0.1;
    c7->asymmetry    = 1.0;
    m_c1c13Data->append (c7);

    // C8: 呼气量0.5L, 时间常数1.50s, 缓慢起始，平滑结束
    ATSCurveData *c8 = new ATSCurveData ();
    c8->fvc          = 0.535;                      // FVC (L) - 标准值
    c8->fev1         = 0.260;                      // FEV1 (L) - 标准值
    c8->fev1Percent  = 100.0 * c8->fev1 / c8->fvc; // FEV1/FVC = 48.6%
    c8->vext         = 0.005;                      // VE值，单位为L (标准表中的V_E=5 ml)
    c8->vextPercent  = 100.0 * c8->vext / c8->fvc;
    c8->pef          = 0.333;      // PEF (L/s) - 标准值
    c8->fef2575      = 0.2;        // 估计值
    c8->startType    = START_SLOW; // 缓慢起始
    c8->endType      = END_SMOOTH; // 平滑结束
    c8->timeConstant = 1.50;       // 时间常数=1.50s (标准值)
    c8->peakPosition = 0.2;
    c8->asymmetry    = 1.4;
    m_c1c13Data->append (c8);

    // C9: 呼气量4.0L, 时间常数1.50s, 快速起始，平滑结束
    ATSCurveData *c9 = new ATSCurveData ();
    c9->fvc          = 4.095;                      // FVC (L) - 标准值
    c9->fev1         = 1.991;                      // FEV1 (L) - 标准值
    c9->fev1Percent  = 100.0 * c9->fev1 / c9->fvc; // FEV1/FVC = 48.6%
    c9->vext         = 0.012;                      // VE值，单位为L (标准表中的V_E=12 ml)
    c9->vextPercent  = 100.0 * c9->vext / c9->fvc;
    c9->pef          = 2.663;       // PEF (L/s) - 标准值
    c9->fef2575      = 1.5;         // 估计值
    c9->startType    = START_RAPID; // 快速起始
    c9->endType      = END_SMOOTH;  // 平滑结束
    c9->timeConstant = 1.50;        // 时间常数=1.50s (标准值)
    c9->peakPosition = 0.18;
    c9->asymmetry    = 1.3;
    m_c1c13Data->append (c9);

    // C10: 呼气量6.0L, 时间常数0.75s, 快速起始，延长结束
    ATSCurveData *c10 = new ATSCurveData ();
    c10->fvc          = 6.080;                        // FVC (L) - 标准值
    c10->fev1         = 4.770;                        // FEV1 (L) - 标准值
    c10->fev1Percent  = 100.0 * c10->fev1 / c10->fvc; // FEV1/FVC = 78.5%
    c10->vext         = 0.037;                        // VE值，单位为L (标准表中的V_E=37 ml)
    c10->vextPercent  = 100.0 * c10->vext / c10->fvc;
    c10->pef          = 7.968;         // PEF (L/s) - 标准值
    c10->fef2575      = 3.8;           // 估计值
    c10->startType    = START_RAPID;   // 快速起始
    c10->endType      = END_PROLONGED; // 延长结束
    c10->timeConstant = 0.75;          // 时间常数=0.75s (标准值)
    c10->peakPosition = 0.08;
    c10->asymmetry    = 0.85;
    m_c1c13Data->append (c10);

    // C11: 呼气量4.0L, 时间常数0.50s, 差起始，平滑结束
    ATSCurveData *c11 = new ATSCurveData ();
    c11->fvc          = 6.639;                        // FVC (L) - 标准值
    c11->fev1         = 5.588;                        // FEV1 (L) - 标准值
    c11->fev1Percent  = 100.0 * c11->fev1 / c11->fvc; // FEV1/FVC = 84.2%
    c11->vext         = 0.402;                        // VE值，单位为L (标准表中的V_E=402 ml)
    c11->vextPercent  = 100.0 * c11->vext / c11->fvc;
    c11->pef          = 7.968;      // PEF (L/s) - ISO标准值
    c11->fef2575      = 5.0;        // 估计值
    c11->startType    = START_POOR; // 差起始
    c11->endType      = END_SMOOTH; // 平滑结束
    c11->timeConstant = 0.50;       // 时间常数=0.50s (标准值)
    c11->peakPosition = 0.06;
    c11->asymmetry    = 0.75;
    m_c1c13Data->append (c11);

    // C12: 呼气量3.0L, 时间常数1.00s, 缓慢起始，延长结束
    ATSCurveData *c12 = new ATSCurveData ();
    c12->fvc          = 3.480;                        // FVC (L) - 标准值
    c12->fev1         = 2.097;                        // FEV1 (L) - 标准值
    c12->fev1Percent  = 100.0 * c12->fev1 / c12->fvc; // FEV1/FVC = 60.3%
    c12->vext         = 0.048;                        // VE值，单位为L (标准表中的V_E=48 ml)
    c12->vextPercent  = 100.0 * c12->vext / c12->fvc;
    c12->pef          = 2.994;         // PEF (L/s) - 标准值
    c12->fef2575      = 2.0;           // 估计值
    c12->startType    = START_SLOW;    // 缓慢起始
    c12->endType      = END_PROLONGED; // 延长结束
    c12->timeConstant = 1.00;          // 时间常数=1.00s (标准值)
    c12->peakPosition = 0.14;
    c12->asymmetry    = 1.15;
    m_c1c13Data->append (c12);

    // C13: 呼气量4.0L, 时间常数2.50s, 缓慢起始，突然结束
    ATSCurveData *c13 = new ATSCurveData ();
    c13->fvc          = 2.406;                        // FVC (L) - 标准值
    c13->fev1         = 1.374;                        // FEV1 (L) - 标准值
    c13->fev1Percent  = 100.0 * c13->fev1 / c13->fvc; // FEV1/FVC = 57.1%
    c13->vext         = 0.026;                        // VE值，单位为L (标准表中的V_E=26 ml)
    c13->vextPercent  = 100.0 * c13->vext / c13->fvc;
    c13->pef          = 1.596;      // PEF (L/s) - 标准值
    c13->fef2575      = 1.2;        // 估计值
    c13->startType    = START_SLOW; // 缓慢起始
    c13->endType      = END_ABRUPT; // 突然结束
    c13->timeConstant = 2.50;       // 时间常数=2.50s (标准值)
    c13->peakPosition = 0.15;
    c13->asymmetry    = 1.25;
    m_c1c13Data->append (c13);

    // 循环遍历所有已创建的曲线数据，生成并存储它们的详细数据点
    for (ATSCurveData *data : *m_c1c13Data)
    {
        LungFunctionCalculator calculator;
        calculator.calculateFromATSData (*data);
        data->setData (calculator);
    }
}

// 初始化所有按钮事件
void Form_C1_C13::InitButtons ()
{
    qDebug () << "Form_C1_C13: 开始初始化按钮事件";

    // C1 按钮
    connect (ui->pushButton_m_c_1, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C1按钮被点击";
                 // 发送曲线数据 - 这必须先发送，确保数据准备好
                 emit signal_sendCurve (ATS_C1_C13_NAME, "1", m_c1c13Data->at (0));
                 // 发送模拟类型信号
                 emit signal_simulateType (Type_C1_C13);
                 // 最后发送切换到首页信号
                 emit signal_setHome ();
             });

    // C2 按钮
    connect (ui->pushButton_m_c_2, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C2按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "2", m_c1c13Data->at (1));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    // C3 按钮
    connect (ui->pushButton_m_c_3, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C3按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "3", m_c1c13Data->at (2));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    // C4 按钮
    connect (ui->pushButton_m_c_4, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C4按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "4", m_c1c13Data->at (3));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    // C5 按钮
    connect (ui->pushButton_m_c_5, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C5按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "5", m_c1c13Data->at (4));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    // C6 按钮
    connect (ui->pushButton_m_c_6, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C6按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "6", m_c1c13Data->at (5));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    // C7 按钮
    connect (ui->pushButton_m_c_7, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C7按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "7", m_c1c13Data->at (6));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    // C8 按钮
    connect (ui->pushButton_m_c_8, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C8按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "8", m_c1c13Data->at (7));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    // C9 按钮
    connect (ui->pushButton_m_c_9, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C9按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "9", m_c1c13Data->at (8));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    // C10 按钮
    connect (ui->pushButton_m_c_10, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C10按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "10", m_c1c13Data->at (9));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    // C11 按钮
    connect (ui->pushButton_m_c_11, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C11按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "11", m_c1c13Data->at (10));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    // C12 按钮
    connect (ui->pushButton_m_c_12, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C12按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "12", m_c1c13Data->at (11));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    // C13 按钮
    connect (ui->pushButton_m_c_13, &QPushButton::clicked, this,
             [this] ()
             {
                 qDebug () << "Form_C1_C13: C13按钮被点击";
                 emit signal_sendCurve (ATS_C1_C13_NAME, "13", m_c1c13Data->at (12));
                 emit signal_simulateType (Type_C1_C13);
                 emit signal_setHome ();
             });

    qDebug () << "Form_C1_C13: 按钮事件初始化完成";
}
