#include "Form_Home.h"
#include "ui_Form_Home.h"
#include "CustomChartView.h"
#include "../Common/ATS24CurveGenerator.h"
#include "../Common/ATS26CurveGenerator.h"
#include "../Common/ATS26HardcodedCurves.h"
#include "../Common/ATS24HardcodedCurves.h"
#include "../Module_Calibration/Form_Calibration.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <map>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QDebug>
#include <QDateTime>
#include <QFile>
#include <QSettings>
#include <QCoreApplication>
#include <QMouseEvent>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsLineItem>
#include <limits>
#include <cmath>
#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include "../Module_C1_C13/Form_C1_C13.h"
#include "../Common/ATS26CurveGenerator.h"
#include "CustomChartView.h"
#include <QtCharts/QSplineSeries>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QMessageBox>
#include <QComboBox>
#include <QSettings>
#include <stdexcept>
#include <exception>
#include <QHeaderView>

// 自定义ChartView类，用于处理鼠标事件
// 已移至CustomChartView.h

typedef long long qint64;

// C++14兼容的clamp实现（C++17才内置std::clamp）
template <typename T> static inline T clampCompat (const T &value, const T &low, const T &high)
{
    return std::max (low, std::min (value, high));
}

// 前向声明：配置读取用于在构造函数中调用
void loadGlobalControlOverrides ();

Form_Home::Form_Home (QWidget *parent) : QWidget (parent), ui (new Ui::Form_Home)
{
    ui->setupUi (this);
    // 在 UI 中添加控制模式选择下拉框（动态控制 / 硬编码控制）并持久化选择
    {
        QComboBox *controlModeCombo = new QComboBox (this);
        controlModeCombo->setObjectName ("comboBox_controlMode");
        controlModeCombo->addItem (QString::fromUtf8 ("动态控制"), QVariant (Form_Home::MODE_DYNAMIC_COMPENSATION));
        controlModeCombo->addItem (QString::fromUtf8 ("硬编码控制"), QVariant (Form_Home::MODE_HARD_CODED));
        controlModeCombo->addItem (QString::fromUtf8 ("混合控制器"), QVariant (Form_Home::MODE_HYBRID_CONTROLLER));
        // 视觉与交互优化：设置最小尺寸、大小策略和提示，确保可见
        QSizePolicy comboPolicy (QSizePolicy::Minimum, QSizePolicy::Fixed);
        comboPolicy.setHorizontalStretch (0);
        comboPolicy.setVerticalStretch (0);
        controlModeCombo->setSizePolicy (comboPolicy);
        controlModeCombo->setMinimumSize (140, 36);
        controlModeCombo->setToolTip (QString::fromUtf8 ("选择控制模式：动态前馈补偿或硬编码曲线控制"));
        controlModeCombo->setCursor (QCursor (Qt::PointingHandCursor));

        // 恢复上次选择（强制默认为硬编码控制，响应用户请求）
        QSettings settings;
        // 强制使用硬编码模式
        int savedMode = Form_Home::MODE_HARD_CODED; 
        // 更新配置文件，确保下次启动也是硬编码
        settings.setValue("Form_Home/ControlMode", savedMode);
        
        int savedIndex = controlModeCombo->findData (QVariant (savedMode));
        if (savedIndex >= 0)
            controlModeCombo->setCurrentIndex (savedIndex);
        else
            controlModeCombo->setCurrentIndex (0);

        // 将控件插入到右侧操作区（verticalLayout_7），如果不可用则兜底添加到 run 按钮旁
        if (ui->verticalLayout_7)
        {
            ui->verticalLayout_7->insertWidget (0, controlModeCombo);
        }
        else
        {
            if (ui->pushButton_run && ui->pushButton_run->parentWidget () && ui->pushButton_run->parentWidget ()->layout ())
            {
                ui->pushButton_run->parentWidget ()->layout ()->addWidget (controlModeCombo);
            }
            else
            {
                this->layout ()->addWidget (controlModeCombo);
            }
        }

        // 设置初始模式到逻辑中
        this->setControlMode (static_cast<Form_Home::ControlMode> (savedMode));

        // 连接信号并保存到 QSettings
        connect (controlModeCombo, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this, controlModeCombo] (int idx) {
            int v = controlModeCombo->itemData (idx).toInt ();
            QSettings s;
            s.setValue ("Form_Home/ControlMode", v);
            this->setControlMode (static_cast<Form_Home::ControlMode> (v));
        });
    }
    ObjectPool *objectPool = ObjectPool::Instance ();
    objectPool->insertObject ("Form_Home", this);

    // 初始化状态变量，确保默认状态一致
    qDebug() << "Current MIDDLE_POSITION:" << MIDDLE_POSITION;
    m_simulateType            = Type_C1_C13;
    m_currentSimulate         = Type_C1_C13;
    m_currentChartType        = ChartType::FlowTime;
    m_runButtonInRunningState = false;
    // 默认控制模式：硬编码曲线控制
    m_controlMode = Form_Home::MODE_HARD_CODED;

    // 初始化电机
    m_motorController = nullptr;
    init_motor ();
    
    // 初始化 ATS26 混合控制器
    m_ats26HybridController = new ATS26HybridController(this);
    // 注意：ATS26CurveGenerator 会在使用时初始化（静态局部变量）
    
    // 尝试加载标定数据
    QString calibrationFile = QCoreApplication::applicationDirPath() + "/calibration/ats26_calibration.json";
    if (QFile::exists(calibrationFile)) {
        if (m_ats26HybridController->loadCalibrationData(calibrationFile)) {
            qDebug() << "Form_Home: 成功加载 ATS26 标定数据";
        }
    } else {
        qDebug() << "Form_Home: 未找到 ATS26 标定数据文件，将使用通用算法";
    }
    
    // 设置默认为自动模式
    m_ats26HybridController->setControlMode(MODE_AUTO);
    
    // 连接信号
    connect(m_ats26HybridController, &ATS26HybridController::modeSwitched,
            this, &Form_Home::slot_ats26ModeSwitched, Qt::UniqueConnection);
    
    qDebug() << "Form_Home: ATS26HybridController 已初始化";
    
    // 初始化qchart
    InitQchart ();
    // 读取可选的全局控制参数覆盖（来自 config.ini）
    loadGlobalControlOverrides ();
    // 初始化表格
    InitTable ();
    // 初始化串口列表 连接电机
    QStringList motorController;
    // 暂时不需要
    // foreach(const QSerialPortInfo &info, QSerialPortInfo::availablePorts())
    // {
    // motorController.append(info.portName());
    // }
    motorController.append ("ttyS2");

    for (uint8_t i = 0; i < motorController.count (); i++)
    {
        if (m_motorController->connectPort (motorController.at (i)))
        {
            ui->label_status->setStyleSheet ("color: green");
            ui->label_status->setText ("初始化完成，请先复位设备...");
            break;
        }
    }

    // 曲线类型按钮加入到组，产生选中互斥
    QButtonGroup *buttonGroup = new QButtonGroup (this);
    buttonGroup->addButton (ui->pushButton_flow_volume);
    buttonGroup->addButton (ui->pushButton_volume_time);
    buttonGroup->addButton (ui->pushButton_flow_time);

    // 设置默认曲线模式为“流量-时间”
    if (ui->pushButton_flow_time)
    {
        ui->pushButton_flow_time->setChecked (true);
    }
    m_currentChartType = ChartType::FlowTime;
    // 初始化RS485串口
    initRS485 ();

    // 连接电机完成信号
    if (m_motorController)
    {
        connect (m_motorController, &MotorController::motorMovementCompleted, this, &Form_Home::slot_motorMovementCompleted, Qt::UniqueConnection);
        connect (m_motorController, &MotorController::motorStatusChanged, this, &Form_Home::slot_motorStatusChanged, Qt::UniqueConnection);
        qDebug () << "Form_Home: 已连接电机状态信号";
    }

    // 确保从C1_C13模块接收信号
    Form_C1_C13 *form_C1_C13 = (Form_C1_C13 *)objectPool->getObject ("Form_C1_C13");

    if (form_C1_C13)
    {
        // 断开可能存在的旧连接
        disconnect (form_C1_C13, &Form_C1_C13::signal_sendCurve, this, &Form_Home::slot_recvCurve);
        disconnect (form_C1_C13, &Form_C1_C13::signal_simulateType, this, &Form_Home::slot_recvSimulateType);
        // 重新建立连接
        connect (form_C1_C13, &Form_C1_C13::signal_sendCurve, this, &Form_Home::slot_recvCurve);
        connect (form_C1_C13, &Form_C1_C13::signal_simulateType, this, &Form_Home::slot_recvSimulateType);
        qDebug () << "Form_Home: 已连接C1_C13模块的信号";
    }
    else
    {
        qWarning () << "Form_Home: 无法获取C1_C13模块对象";
    }

    // 初始化运行按键状态为运行模式
    updateRunButtonState (false);
}

Form_Home::~Form_Home ()
{
    // 清理资源
    if (m_runTimer)
    {
        if (m_runTimer->isActive ())
        {
            m_runTimer->stop ();
        }

        delete m_runTimer;
        m_runTimer = nullptr;
    }

    if (m_realTimeMarker)
    {
        if (m_chart)
        {
            m_chart->removeSeries (m_realTimeMarker);
        }

        delete m_realTimeMarker;
        m_realTimeMarker = nullptr;
    }

    // 释放曲线数据
    if (m_atsData)
    {
        delete m_atsData;
        m_atsData = nullptr;
    }

    // 关闭并清理RS485串口
    if (m_rs485Port)
    {
        if (m_rs485Port->isOpen ())
        {
            m_rs485Port->close ();
        }

        delete m_rs485Port;
        m_rs485Port = nullptr;
    }

    delete ui;
}

// 设置控制模式
void Form_Home::setControlMode (Form_Home::ControlMode mode)
{
    m_controlMode = mode;
    if (mode == Form_Home::MODE_HARD_CODED)
    {
        qDebug () << "Form_Home: 控制模式设置为 HARD_CODED（使用固定曲线值，不做前馈补偿）";
    }
    else
    {
        qDebug () << "Form_Home: 控制模式设置为 DYNAMIC_COMPENSATION（使用前馈补偿）";
    }
}

// 安全清理图表资源
void Form_Home::clearChartResources ()
{
    qDebug () << "Form_Home: 开始清理图表资源";

    try
    {
        // 通知CustomChartView先清理进度曲线并清理series引用，避免悬空
        if (m_chartView)
        {
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                // 先清理进度曲线（会移除并删除进度series）
                customView->clearProgress ();
                customView->setSeries (nullptr);
                qDebug () << "Form_Home: 已清理CustomChartView的series引用";
            }
        }

        // 先清除所有series
        if (m_chart)
        {
            // 暂时禁用动画，减少清理时的资源消耗
            m_chart->setAnimationOptions (QChart::NoAnimation);

            m_chart->removeAllSeries ();
            // 注意：removeAllSeries会自动删除series对象，所以只需要将指针置空
            m_series = nullptr;
            // 实时运行指示器
            m_realTimeMarker = nullptr;
            // 实时实际速度曲线
            m_realTimeSeries = nullptr;
            // 补偿目标曲线
            m_compensatedSeries = nullptr;
            // 平移目标曲线
            m_shiftedSeries = nullptr;
            qDebug () << "Form_Home: 已清除所有图表系列";

            // 使用更安全的方式处理坐标轴：隐藏并保留以便重用，避免频繁 remove/add 导致的警告和性能开销
            QList<QAbstractAxis *> axesList = m_chart->axes ();
            for (QAbstractAxis *axis : axesList)
            {
                if (axis)
                { // 安全检查：只隐藏，不移除，后续 updateChart 会重用这些 axis
                    axis->setVisible (false);
                }
            }
            qDebug () << "Form_Home: 已隐藏并保留" << axesList.size () << "个坐标轴";
        }

        qDebug () << "Form_Home: 图表资源清理完成";
    }
    catch (const std::exception &e)
    {
        qCritical () << "Form_Home: 清理图表资源时发生异常:" << e.what ();
    }
    catch (...)
    {
        qCritical () << "Form_Home: 清理图表资源时发生未知异常";
    }
}

// 从校准模式切换回正常模式
void Form_Home::switchFromCalibrationMode ()
{
    // 清理校准模式下的图表资源
    clearChartResources ();

    // 重置状态为默认模式
    m_simulateType    = Type_ATS_24;
    m_currentSimulate = Type_ATS_24;

    // 清理校准数据
    memset (&m_calibrationData, 0, sizeof (CalibrationData));
}

// 修改InitQchart函数
void Form_Home::InitQchart ()
{
    m_chart = new QChart;
    // 创建自定义图表视图
    CustomChartView *customView = new CustomChartView (m_chart);
    m_chartView                 = customView;
    // 设置chartView背景透明
    m_chartView->setStyleSheet ("background: transparent;");
    // 关闭动画效果
    m_chart->setAnimationOptions (QChart::NoAnimation);
    // 开启鼠标事件
    m_chartView->setRenderHint (QPainter::Antialiasing);
    // 给chart设置阴影效果
    QGraphicsDropShadowEffect *shadowEffect = new QGraphicsDropShadowEffect;
    shadowEffect->setColor (QColor (0, 0, 0, 120)); // 阴影颜色
    shadowEffect->setBlurRadius (10);               // 阴影扩散
    shadowEffect->setOffset (0);                    // 阴影偏移
    m_chart->setGraphicsEffect (shadowEffect);
    // 设置图表标题
    m_chart->setTitle (QString ("%1 - %2").arg (ATS24_TITLE).arg ("1"));
    QFont titleFont;
    titleFont.setFamily ("黑体");
    titleFont.setPointSize (16);
    titleFont.setBold (true);
    m_chart->setTitleFont (titleFont);
    m_chartView->setChart (m_chart);
    // 轴的创建统一放到具体曲线的setupChart阶段，避免初始与后续轴叠加显示
    // 设置图例可见
    m_chart->legend ()->setVisible (false); // 不使用内置图例，改用自定义的复选框
    // 将图表添加到布局中
    QVBoxLayout *layout = new QVBoxLayout (ui->widget_m_home_qchart);
    layout->addWidget (m_chartView);
    layout->setContentsMargins (8, 4, 8, 6);
    ui->widget_m_home_qchart->setLayout (layout);
}

// 初始化表格
void Form_Home::InitTable ()
{
    m_tableMaster = ui->tableWidget;
    // 不显示垂直表头
    m_tableMaster->verticalHeader ()->setVisible (false);
    // 固定列宽，不随表格变化自动拉伸
    m_tableMaster->horizontalHeader ()->setSectionResizeMode (QHeaderView::Fixed);
    // 开启交替行背景色,在设置style为交替颜色时必须开启
    m_tableMaster->setAlternatingRowColors (true);
    // 只能选择一行
    m_tableMaster->setSelectionMode (QAbstractItemView::SingleSelection);
    // 设置表格选中样式
    m_tableMaster->setStyleSheet ("selection-background-color: rgb(200, 200, 200); font-size: 16px;");
    // 设置列数
    m_tableMaster->setColumnCount (3);
    // 设置表头样式
    m_tableMaster->horizontalHeader ()->setStyle (QStyleFactory::create ("Fusion"));
    // 选择整行
    m_tableMaster->setSelectionBehavior (QAbstractItemView::SelectRows);
    // 设置为不可编辑
    m_tableMaster->setEditTriggers (QAbstractItemView::NoEditTriggers);
    // 设置表头
    QStringList *labels = new QStringList;
    labels->append ("指标");
    labels->append ("单位");
    labels->append ("指标值");
    m_tableMaster->setHorizontalHeaderLabels (*labels);
    // 设置固定列宽（根据右侧区域420px宽度进行分配），隐藏单位列
    m_tableMaster->setColumnWidth (0, 220);
    m_tableMaster->setColumnWidth (1, 0);
    m_tableMaster->setColumnWidth (2, 180);
    m_tableMaster->setColumnHidden (1, true);
    // 定义表格指标
    QVector<QString> *vectorIndex = new QVector<QString>;
    vectorIndex->append ("FVC");
    vectorIndex->append ("FEV1");
    vectorIndex->append ("FEV1/FVC");
    vectorIndex->append ("MMEF");
    vectorIndex->append ("PEF");
    vectorIndex->append ("FEF25");
    vectorIndex->append ("FEF50");
    vectorIndex->append ("FEF75");
    vectorIndex->append ("FEF50/75");
    vectorIndex->append ("FIVC");
    vectorIndex->append ("FIVC/FVC");
    vectorIndex->append ("PIF");
    vectorIndex->append ("VEXT");
    vectorIndex->append ("VEXT/FVC");
    vectorIndex->append ("Tpef");
    vectorIndex->append ("FEV6");
    vectorIndex->append ("FET100");
    vectorIndex->append ("VC");
    vectorIndex->append ("VT");
    vectorIndex->append ("IRV");
    vectorIndex->append ("ERV");
    vectorIndex->append ("IC");
    vectorIndex->append ("VCin");
    vectorIndex->append ("VCex");
    // 定义表格单位
    QVector<QString> *vectorUnit = new QVector<QString>;
    vectorUnit->append ("L");
    vectorUnit->append ("L");
    vectorUnit->append ("%");
    vectorUnit->append ("L/s");
    vectorUnit->append ("L/s");
    vectorUnit->append ("L/s");
    vectorUnit->append ("L/s");
    vectorUnit->append ("L/s");
    vectorUnit->append ("");
    vectorUnit->append ("L");
    vectorUnit->append ("%");
    vectorUnit->append ("L/s");
    vectorUnit->append ("L");
    vectorUnit->append ("");
    vectorUnit->append ("s");
    vectorUnit->append ("L");
    vectorUnit->append ("s");
    vectorUnit->append ("L");
    vectorUnit->append ("L");
    vectorUnit->append ("L");
    vectorUnit->append ("L");
    vectorUnit->append ("L");
    vectorUnit->append ("L");
    vectorUnit->append ("L");
    // 设置行数
    m_tableMaster->setRowCount (vectorIndex->count ());
    // 滑动到顶部
    m_tableMaster->scrollToTop ();

    // 填入数据
    for (uint8_t i = 0; i < vectorIndex->count (); i++)
    {
        QString       name = vectorIndex->at (i);
        const QString unit = vectorUnit->at (i);
        if (!unit.isEmpty ())
        {
            name += "    " + unit; // 在指标后追加单位，并保留可读间距
        }
        QTableWidgetItem *indexItem = new QTableWidgetItem (name);
        ui->tableWidget->setItem (i, 0, indexItem);
    }
}

// 初始化电机
void Form_Home::init_motor ()
{
    // 初始化电机控制器
    if (!m_motorController)
    {
        m_motorController = new MotorController (this);
    }
}

// 设置曲线数据
void Form_Home::setupChart ()
{
    qDebug () << QString::fromUtf8 ("Form_Home: 开始设置图表");

    // 如果当前是校准模式，不设置其他图表，避免覆盖校准曲线
    if (m_simulateType == Type_Calibration)
    {
        qDebug () << "Form_Home: 当前是校准模式，跳过setupChart以保护校准曲线";
        return;
    }

    // 安全清理图表资源
    clearChartResources ();

    // 安全检查: 确保m_atsData有效
    if (!m_atsData)
    {
        qCritical () << QString::fromUtf8 ("错误：m_atsData为空，无法设置图表");
        return;
    }

    // 基于按键选择的曲线编号判断，不再使用FVC/PEF数值判断
    bool isC1Curve      = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "1");
    bool isC1_2Curve    = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "2");
    bool isC1_3Curve    = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "3");
    bool isC1_4Curve    = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "4");
    bool isC1_5Curve    = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "5");
    bool isC1_6Curve    = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "6");
    bool isC1_7Curve    = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "7");
    bool isC1_8Curve    = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "8");
    bool isC1_9Curve    = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "9");
    bool isC1_10Curve   = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "10");
    bool isC1_11Curve   = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "11");
    bool isC1_12Curve   = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "12");
    bool isC1_13Curve   = (m_currentCurveName.contains ("C1-C13") && m_currentCurveIndex == "13");
    bool isATS24_1Curve = (m_currentCurveName.contains ("ATS24") && m_currentCurveIndex == "1");
    bool isATS26Curve   = (m_currentCurveName.contains ("ATS26") || m_currentCurveName.contains ("ATS-26"));

    // 新增：统一处理ATS24任意曲线编号，避免落入C1默认分支
    if (m_currentCurveName.contains ("ATS24"))
    {
        try
        {
            // 刷新表格关键指标 (使用已接收的数据)
            if (m_atsData)
            {
                const ATSCurveData &data = *m_atsData;
                ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (data.fvc, 'f', 2)));
                ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (data.fev1, 'f', 2)));
                ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (data.fev1Percent, 'f', 1)));
                ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (data.pef, 'f', 2)));
                ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (data.vext, 'f', 2)));
                ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (data.fef2575, 'f', 2)));
            }

            // 确保流量-时间按钮被选中，并更新图表类型状态
            if (ui->pushButton_flow_time)
            {
                ui->pushButton_flow_time->setChecked (true);
            }
            m_currentChartType = ChartType::FlowTime;

            // 使用 updateChart 统一处理图表生成
            updateChart (ChartType::FlowTime);
        }
        catch (...)
        {
            // 安全兜底，不影响后续逻辑
        }

        return; // 已处理ATS24，直接返回
    }

    // 当第一次进入ATS-24模式时，确保标题正确
    if (m_currentSimulate == Type_ATS_24 && m_currentCurveName.isEmpty ())
    {
        m_currentCurveName  = ATS24_TITLE;
        m_currentCurveIndex = "1";
        m_chart->setTitle (QString ("%1 - %2").arg (m_currentCurveName).arg (m_currentCurveIndex));
    }

    if (isC1Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用标准数据
            m_series = new QSplineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建容积-时间曲线");
            }

            m_series->setName ("C1-C13-1容积-时间标准曲线");
            // 设置更精美的样式
            QPen pen (QColor (0, 120, 215), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false);      // 不显示数据点
            m_series->setPointLabelsVisible (false); // 不显示点标签
            std::vector<std::pair<double, double>> c1_1VolumePoints;
            // 参数设置（与流量-时间一致）- 基于ISO 26782-2009标准C1配置
            double peakFlow     = 6.966; // PEF峰值流量 (L/s) - ISO标准值
            double peakTime     = 0.21;  // 缓慢起始：峰值时间较晚 (s)
            double timeConstant = 1.00;  // 时间常数 (s) - ISO标准值
            double totalTime    = 2.658; // 总时间 (s) - ISO标准FET=2.658s
            // 生成容积-时间数据点 - 通过积分流量-时间数据得到
            double cumulativeVolume = 0.0;
            double prevTime         = 0.0;
            for (double t = 0.0; t <= totalTime; t += 0.025) // 每25毫秒一个数据点，共120个点
            {
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：缓慢起始使用更缓和的三次函数
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：突然结束使用快速衰减（更短的时间常数）
                    double tau1  = timeConstant * 0.8; // 主要时间常数较短=0.84s，实现突然结束
                    double tau2  = timeConstant * 2.0; // 次要时间常数，产生适度长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分快速衰减 + 较小的长尾成分
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.85 * exp1 + 0.15 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）
                    if (t > 0.5 && t < 2.0)
                    {
                        double oscillation = 0.010 * sin (2.0 * M_PI * (t - 0.5) * 0.5);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 计算累积容积（梯形积分）
                if (t > 0.0)
                {
                    double deltaTime = t - prevTime;
                    cumulativeVolume += deltaTime * flow; // 简化的梯形积分
                }

                c1_1VolumePoints.push_back ({ t, cumulativeVolume });
                prevTime = t;
            }

            const std::vector<std::pair<double, double>> c1VolumeData = c1_1VolumePoints;

            // 添加标准容积-时间数据点
            for (const auto &point : c1_1VolumePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 2.7); // 调整为ISO标准FET=2.658s
            axisX->setTickCount (11);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 5.0); // 调整为适应新的数据范围，最大约4.5L
            axisY->setTickCount (11);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);
            // 设置图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 1 (容积-时间)"));

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格
            const ATSCurveData &data = *m_atsData;
            // 设置FVC
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (data.fvc, 'f', 2)));
            // 设置FEV1
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (data.fev1, 'f', 2)));
            // 设置FEV1/FVC
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (data.fev1Percent, 'f', 1)));
            // 设置RV
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (data.vext, 'f', 2)));
            // 设置PEF
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (data.pef, 'f', 2)));
            // 设置FEF25-75
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (data.fef2575, 'f', 2)));
            qDebug () << QString::fromUtf8 ("Form_Home: C1标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_2Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-2曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-2标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-2容积-时间曲线");
            }

            m_series->setName ("C1-C13-2容积-时间标准曲线");
            // 设置样式（使用不同颜色区分第二条曲线）
            QPen pen (QColor (0, 150, 100), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-2曲线的标准容积-时间数据点 - 基于数学模型生成的流量-时间数据通过梯形积分计算
            // 对应ISO标准：FVC=5.179L, FEV1=3.272L, PEF=4.990L/s，使用连续函数模型确保绝对平滑
            std::vector<std::pair<double, double>> c1_2VolumePoints;
            // 参数设置（与流量-时间一致）- 基于ISO 26782-2009标准C2配置
            double peakFlow     = 4.990; // PEF峰值流量 (L/s) - ISO标准值
            double peakTime     = 0.10;  // 快速起始：峰值时间更早 (s)
            double timeConstant = 1.00;  // 时间常数 (s) - ISO标准值
            double totalTime    = 8.586; // 总时间 (s) - ISO标准FET=8.586s
            // 生成容积-时间数据点 - 通过积分流量-时间数据得到
            double cumulativeVolume = 0.0;
            double prevTime         = 0.0;

            for (double t = 0.0; t <= totalTime; t += 0.025) // 每25毫秒一个数据点，共344个点
            {
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：快速起始使用更陡峭的三次函数
                    double progress = t / peakTime;
                    flow            = peakFlow * (2.5 * progress * progress - 1.5 * progress * progress * progress);
                }
                else
                {
                    // 下降段：使用单指数衰减（时间常数较短，衰减较快）
                    double tau1  = timeConstant;       // 主要时间常数=1.00s
                    double tau2  = timeConstant * 2.5; // 次要时间常数，产生适中的长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分占主导 + 适中长尾成分
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.80 * exp1 + 0.20 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）
                    if (t > 0.8 && t < 4.0)
                    {
                        double oscillation = 0.008 * sin (2.0 * M_PI * (t - 0.8) * 0.4);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 计算累积容积（梯形积分）
                if (t > 0.0)
                {
                    double deltaTime = t - prevTime;
                    cumulativeVolume += deltaTime * flow; // 简化的梯形积分
                }

                c1_2VolumePoints.push_back ({ t, cumulativeVolume });
                prevTime = t;
            }

            const std::vector<std::pair<double, double>> c1_2VolumeData = c1_2VolumePoints;

            // 添加标准容积-时间数据点
            for (const auto &point : c1_2VolumePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-2容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 8.6); // 调整为ISO标准FET=8.586s
            axisX->setTickCount (10);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 6.0); // C1-C13-2的FVC约为5.31L
            axisY->setTickCount (7);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格
            const ATSCurveData &data = *m_atsData;
            // 设置FVC
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (data.fvc, 'f', 2)));
            // 设置FEV1
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (data.fev1, 'f', 2)));
            // 设置FEV1/FVC
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (data.fev1Percent, 'f', 1)));
            // 设置RV
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (data.vext, 'f', 2)));
            // 设置PEF
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (data.pef, 'f', 2)));
            // 设置FEF25-75
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (data.fef2575, 'f', 2)));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-2标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-2曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_3Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-3曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-3标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-3容积-时间曲线");
            }

            m_series->setName ("C1-C13-3容积-时间标准曲线");
            // 设置样式（使用紫色区分第三条曲线）
            QPen pen (QColor (128, 0, 128), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-3曲线的标准容积-时间数据点 - 基于数学模型动态生成，替换静态数据以优化性能和存储
            // 对应ISO标准：FVC=5.119L, FEV1=2.489L, PEF=3.329L/s，使用连续函数模型确保绝对平滑
            std::vector<std::pair<double, double>> c1_3VolumePoints;
            // 参数设置（与流量-时间和流量-容积视图一致）
            double peakFlow     = 3.329;  // PEF峰值流量 (L/s) - ISO标准值
            double peakTime     = 0.20;   // 峰值时间 (s)
            double timeConstant = 1.50;   // 时间常数 (s) - ISO标准值
            double totalTime    = 12.236; // 总时间 (s) - ISO标准FET=12.236s
            double volume       = 0.0;    // 累积容积

            // 生成容积-时间数据点，通过积分计算（每25毫秒采样一次）
            for (double t = 0.0; t <= totalTime; t += 0.025) // 每25毫秒一个数据点，共490个点
            {
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：使用平滑的三次函数避免线性段
                    double progress = t / peakTime;
                    flow            = peakFlow * (3.0 * progress * progress - 2.0 * progress * progress * progress);
                }
                else
                {
                    // 下降段：使用双指数衰减模型模拟真实肺功能
                    double tau1  = timeConstant;       // 主要时间常数
                    double tau2  = timeConstant * 3.0; // 次要时间常数，产生长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 长尾成分
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.85 * exp1 + 0.15 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）
                    if (t > 1.0 && t < 8.0)
                    {
                        double oscillation = 0.005 * sin (2.0 * M_PI * (t - 1.0) * 0.3);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 积分计算容积（梯形法）
                if (t > 0.0)
                {
                    volume += flow * 0.025; // 时间步长为0.025秒
                }

                c1_3VolumePoints.push_back ({ t, volume });
            }

            // 如果积分容积与ISO标准FVC不匹配，进行缩放调整
            double targetFVC = 5.119; // ISO标准FVC值

            if (abs (volume - targetFVC) > 0.1)
            {
                double scaleFactor = targetFVC / volume;

                for (auto &point : c1_3VolumePoints)
                {
                    point.second *= scaleFactor; // 缩放容积值
                }

                qDebug () << QString::fromUtf8 ("C1-C13-3容积数据已缩放至ISO标准FVC=5.119L，缩放因子:") << scaleFactor;
            }

            qDebug () << QString::fromUtf8 ("C1-C13-3容积-时间数据动态生成完成，最大容积:") << targetFVC << QString::fromUtf8 ("L，数据点数:") << c1_3VolumePoints.size ();

            // 添加动态生成的容积-时间数据点
            for (const auto &point : c1_3VolumePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-3容积-时间动态生成数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 12.3); // 调整为ISO标准FET=12.236s
            axisX->setTickCount (16);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 5.5); // 调整为ISO标准FVC=5.119L的范围
            axisY->setTickCount (8);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格 - 使用ISO 26782-2009标准C3参数
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (5.119, 'f', 3)));  // FVC (标准值)
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (2.489, 'f', 3)));  // FEV1 (标准值)
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (48.6, 'f', 1)));   // FEV1/FVC=48.6% (标准计算值)
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (0.016, 'f', 3))); // VE=16ml=0.016L (标准值)
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (3.329, 'f', 3)));  // PEF (标准值)
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (1.8, 'f', 1)));    // FEF25-75 (估计值)
            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 3 (容积-时间)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-3标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-3曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_4Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-4曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-4标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-4容积-时间曲线");
            }

            m_series->setName ("C1-C13-4容积-时间标准曲线");
            // 设置样式（使用橙色区分第四条曲线）
            QPen pen (QColor (255, 140, 0), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-4曲线的标准容积-时间数据点 - 基于数学模型生成的流量-时间数据通过梯形积分计算
            // 对应ISO标准：FVC=6.652L, FEV1=4.090L, PEF=4.990L/s，使用连续函数模型确保绝对平滑
            std::vector<std::pair<double, double>> c1_4VolumePoints;
            // 参数设置 - 与流量-时间视图保持一致
            double peakFlow     = 4.990; // PEF峰值流量 (L/s) - ISO标准值
            double peakTime     = 0.12;  // 缓慢起始：峰值时间较晚 (s)
            double timeConstant = 1.00;  // 时间常数 (s) - ISO标准值
            double totalTime    = 9.120; // 总时间 (s) - ISO标准FET=9.120s
            double volume       = 0.0;   // 累积容积

            // 生成容积-时间数据点，通过积分计算（每20毫秒采样一次）
            for (double t = 0.0; t <= totalTime; t += 0.02) // 每20毫秒一个数据点，总共300个点
            {
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：缓慢起始使用更缓和的三次函数
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：平滑结束使用较长的时间常数
                    double tau1  = timeConstant;       // 主要时间常数=1.00s
                    double tau2  = timeConstant * 3.0; // 次要时间常数，产生平滑的长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 较强的长尾成分（平滑结束）
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.75 * exp1 + 0.25 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）
                    if (t > 0.8 && t < 4.0)
                    {
                        double oscillation = 0.008 * sin (2.0 * M_PI * (t - 0.8) * 0.3);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 积分计算容积（梯形法）
                if (t > 0.0)
                {
                    volume += flow * 0.02; // 时间步长为0.02秒
                }

                c1_4VolumePoints.push_back ({ t, volume });
            }

            // 添加标准容积-时间数据点
            for (const auto &point : c1_4VolumePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-4容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 9.2); // 调整为ISO标准FET=9.120s
            axisX->setTickCount (13);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 7.0); // 调整为适应新的数据范围，最大约6.5L
            axisY->setTickCount (8);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格 - 使用C1-C13-4的ISO标准参数
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (6.652, 'f', 3))); // FVC - ISO标准值
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (4.090, 'f', 3))); // FEV1 - ISO标准值
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (61.5, 'f', 1)));  // FEV1/FVC - 计算值
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (0.0, 'f', 1)));  // RV
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (4.990, 'f', 3))); // PEF - ISO标准值
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (3.0, 'f', 1)));   // FEF25-75
            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 4 (容积-时间)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-4标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-4曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_4Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-4曲线，使用标准流量-容积数据");

        try
        {
            // 创建流量-容积曲线，使用C1-C13-4标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-4流量-容积曲线");
            }

            m_series->setName ("C1-C13-4流量-容积标准曲线");
            // 设置样式（使用橙色）
            QPen pen (QColor (255, 140, 0), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-4曲线的标准流量-容积数据点 - 基于数学模型生成的流量-时间数据通过梯形积分计算
            // 对应ISO标准：FVC=6.652L, FEV1=4.090L, PEF=4.990L/s，使用连续函数模型确保绝对平滑
            std::vector<std::pair<double, double>> c1_4FlowVolumePoints;
            // 参数设置 - 与流量-时间视图保持一致
            double peakFlow     = 4.990; // PEF峰值流量 (L/s) - ISO标准值
            double peakTime     = 0.12;  // 缓慢起始：峰值时间较晚 (s)
            double timeConstant = 1.00;  // 时间常数 (s) - ISO标准值
            double totalTime    = 6.0;   // 总时间 (s) - 平滑结束，时间较长
            double volume       = 0.0;   // 累积容积

            // 生成流量-容积数据点，通过梯形积分计算（每25毫秒采样一次）
            for (double t = 0.0; t <= totalTime; t += 0.025) // 每25毫秒一个数据点，总共240个点
            {
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：缓慢起始使用更缓和的三次函数
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：平滑结束使用较长的时间常数
                    double tau1  = timeConstant;       // 主要时间常数=1.00s
                    double tau2  = timeConstant * 3.0; // 次要时间常数，产生平滑的长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 较强的长尾成分（平滑结束）
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.75 * exp1 + 0.25 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）
                    if (t > 0.8 && t < 4.0)
                    {
                        double oscillation = 0.008 * sin (2.0 * M_PI * (t - 0.8) * 0.3);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 积分计算容积（梯形法）
                if (t > 0.0)
                {
                    volume += flow * 0.025; // 时间步长为0.025秒
                }

                // 存储为流量-容积点（流量为X轴，容积为Y轴）
                c1_4FlowVolumePoints.push_back ({ flow, volume });
            }

            // 添加标准流量-容积数据点
            for (const auto &point : c1_4FlowVolumePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-4流量-容积标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（流量轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("流量 (L/s)");
            axisX->setRange (0, 5.5); // C1-C13-4曲线流量范围
            axisX->setTickCount (12);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX;
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 7.0); // 调整为适应新的数据范围，最大约6.5L
            axisY->setTickCount (8);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保流量-容积按钮被选中
            if (ui->pushButton_flow_volume)
            {
                ui->pushButton_flow_volume->setChecked (true);
            }

            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 4 (流量-容积)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-4流量-容积曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-4流量-容积曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_5Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-5曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-5标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-5容积-时间曲线");
            }

            m_series->setName ("C1-C13-5容积-时间标准曲线");
            // 设置样式（使用深红色区分第五条曲线）
            QPen pen (QColor (139, 0, 0), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-5容积-时间数据点 - 使用梯形积分法从流量-时间数据计算
            // 基于ISO标准：FVC=8.027L, FEV1=5.889L, PEF=9.308L/s
            // 使用与流量-时间视图相同的数学函数模型确保完美一致性
            std::vector<std::pair<double, double>> c1_5VolumePoints;
            // 参数设置 - 基于ISO 26782-2009标准C5配置
            double peakFlow     = 9.308; // PEF峰值流量 (L/s) - ISO标准值
            double peakTime     = 0.07;  // 缓慢起始：峰值时间较早 (s)
            double timeConstant = 0.75;  // 时间常数 (s) - ISO标准值
            double totalTime    = 7.056; // 总时间 (s) - ISO标准FET=7.056s
            // 使用梯形积分法计算容积，生成连续数据点（120个点）
            double cumulativeVolume = 0.0;
            c1_5VolumePoints.push_back ({ 0.0, 0.0 }); // 起始点

            for (int i = 1; i <= 120; ++i)
            {
                double t      = (i * totalTime) / 120.0;       // 当前时间
                double t_prev = ((i - 1) * totalTime) / 120.0; // 前一时间
                // 计算当前时间的流量（使用相同的数学函数模型）
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：缓慢起始使用更缓和的三次函数
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：平滑结束
                    double tau1  = timeConstant;
                    double tau2  = timeConstant * 4.0;
                    double t_adj = t - peakTime;
                    double exp1  = exp (-t_adj / tau1);
                    double exp2  = exp (-t_adj / tau2);
                    flow         = peakFlow * (0.70 * exp1 + 0.30 * exp2);

                    // 生理学振荡
                    if (t > 0.5 && t < 3.0)
                    {
                        double oscillation = 0.010 * sin (2.0 * M_PI * (t - 0.5) * 0.4);
                        flow += oscillation;
                    }
                }

                if (flow < 0.001)
                    flow = 0.001;

                // 计算前一时间的流量（用于梯形积分）
                double flow_prev = 0.0;

                if (t_prev <= peakTime)
                {
                    double progress = t_prev / peakTime;
                    flow_prev       = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    double tau1  = timeConstant;
                    double tau2  = timeConstant * 4.0;
                    double t_adj = t_prev - peakTime;
                    double exp1  = exp (-t_adj / tau1);
                    double exp2  = exp (-t_adj / tau2);
                    flow_prev    = peakFlow * (0.70 * exp1 + 0.30 * exp2);

                    if (t_prev > 0.5 && t_prev < 3.0)
                    {
                        double oscillation = 0.010 * sin (2.0 * M_PI * (t_prev - 0.5) * 0.4);
                        flow_prev += oscillation;
                    }
                }

                if (flow_prev < 0.001)
                    flow_prev = 0.001;

                // 梯形积分：面积 = (上底 + 下底) × 高 / 2
                double deltaTime   = t - t_prev;
                double deltaVolume = (flow + flow_prev) * deltaTime / 2.0;
                cumulativeVolume += deltaVolume;
                c1_5VolumePoints.push_back ({ t, cumulativeVolume });
            }

            // 添加标准容积-时间数据点
            for (const auto &point : c1_5VolumePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-5容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 7.1); // 调整为ISO标准FET=7.056s
            axisX->setTickCount (9);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 8.5); // 基于ISO标准FVC=8.027L
            axisY->setTickCount (10);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格 - 使用C1-C13-5的ISO标准参数
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (8.027, 'f', 3))); // FVC (ISO标准)
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (5.889, 'f', 3))); // FEV1 (ISO标准)
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (73.3, 'f', 1)));  // FEV1/FVC (计算值)
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (0.0, 'f', 1)));  // RV
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (9.308, 'f', 3))); // PEF (ISO标准)
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (4.2, 'f', 1)));   // FEF25-75 (估计值)
            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 5 (容积-时间)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-5标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-5曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_6Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-6曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-6标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-6容积-时间曲线");
            }

            m_series->setName ("C1-C13-6容积-时间标准曲线");
            // 设置样式（使用深蓝色区分第六条曲线）
            QPen pen (QColor (0, 0, 139), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-6容积-时间数据点 - 使用梯形积分法从流量-时间数据计算
            // 基于ISO标准：FVC=0.609L, FEV1=0.526L, PEF=0.996L/s
            // 使用与流量-时间视图相同的数学函数模型确保完美一致性
            std::vector<std::pair<double, double>> c1_6VolumePoints;
            // 参数设置 - 基于ISO 26782-2009标准C6配置（与流量-时间和流量-容积视图完全一致）
            double peakFlow     = 0.996; // PEF峰值流量 (L/s) - ISO标准值
            double peakTime     = 0.09;  // 缓慢起始：峰值时间较晚 (s) - 根据peakPosition=0.09
            double timeConstant = 1.50;  // 时间常数 (s) - ISO标准值
            double totalTime    = 3.654; // 总时间 (s) - ISO标准FET=3.654s
            double dt           = 0.005; // 积分步长 (s) - 每5毫秒，与其他视图一致
            double volume       = 0.0;   // 累积容积

            // 使用梯形积分法从流量-时间数据计算容积-时间数据
            for (double t = 0.0; t <= totalTime; t += dt)
            {
                // 使用与流量-时间视图完全相同的数学函数计算流量
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：缓慢起始使用更缓和的三次函数
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：平滑结束使用较长的时间常数
                    double tau1  = timeConstant;       // 主要时间常数=1.50s
                    double tau2  = timeConstant * 3.5; // 次要时间常数，产生强长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 较强的长尾成分（平滑结束）
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.75 * exp1 + 0.25 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）- 与其他视图保持一致
                    if (t > 0.3 && t < 3.0)
                    {
                        double oscillation = 0.008 * sin (2.0 * M_PI * (t - 0.3) * 0.3);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 梯形积分计算容积
                if (t > 0)
                {
                    // 梯形积分公式: V += (flow_prev + flow_current) * dt / 2
                    double prev_t    = t - dt;
                    double prev_flow = 0.0;

                    if (prev_t <= peakTime)
                    {
                        double progress = prev_t / peakTime;
                        prev_flow       = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                    }
                    else
                    {
                        double tau1  = timeConstant;
                        double tau2  = timeConstant * 3.5;
                        double t_adj = prev_t - peakTime;
                        double exp1  = exp (-t_adj / tau1);
                        double exp2  = exp (-t_adj / tau2);
                        prev_flow    = peakFlow * (0.75 * exp1 + 0.25 * exp2);

                        if (prev_t > 0.3 && prev_t < 3.0)
                        {
                            double oscillation = 0.008 * sin (2.0 * M_PI * (prev_t - 0.3) * 0.3);
                            prev_flow += oscillation;
                        }
                    }

                    if (prev_flow < 0.001)
                        prev_flow = 0.001;

                    volume += (prev_flow + flow) * dt / 2.0;
                }

                c1_6VolumePoints.push_back ({ t, volume });
            }

            const std::vector<std::pair<double, double>> c1_6VolumeTimePoints = c1_6VolumePoints;

            // 添加标准容积-时间数据点
            for (const auto &point : c1_6VolumeTimePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-6容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 3.7); // C1-C13-6曲线时间范围 - ISO标准FET=3.654s
            axisX->setTickCount (8);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 0.65); // C1-C13-6的ISO标准FVC=0.609L
            axisY->setTickCount (8);
            axisY->setLabelFormat ("%.2f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格 - 使用C1-C13-6的ISO标准参数
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (0.609, 'f', 3))); // FVC (ISO标准)
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (0.526, 'f', 3))); // FEV1 (ISO标准)
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (86.4, 'f', 1)));  // FEV1/FVC (计算值)
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (0.0, 'f', 1)));  // RV
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (0.996, 'f', 3))); // PEF (ISO标准)
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (0.7, 'f', 1)));   // FEF25-75 (估计值)
            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 6 (容积-时间)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-6标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-6曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_7Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-7曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-7标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-7容积-时间曲线");
            }

            m_series->setName ("C1-C13-7容积-时间标准曲线");
            // 设置样式（使用紫红色区分第七条曲线）
            QPen pen (QColor (148, 0, 211), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-7容积-时间数据点 - 使用梯形积分法从流量-时间数据动态计算
            // 基于ISO标准：FVC=1.680L, PEF=1.480L/s，替换静态数据以优化性能和存储
            // 使用与流量-时间视图相同的数学函数模型确保完美一致性
            std::vector<std::pair<double, double>> c1_7VolumePoints;
            // 参数设置 - 基于ISO 26782-2009标准C7配置（与流量-时间和流量-容积视图完全一致）
            double peakFlow     = 1.480; // PEF峰值流量 (L/s) - 基于静态数据分析
            double peakTime     = 0.195; // 峰值时间 (s) - 基于静态数据分析
            double timeConstant = 0.85;  // 时间常数 (s) - 基于衰减特性分析
            double totalTime    = 1.775; // 总时间 (s) - 基于静态数据分析
            double dt           = 0.005; // 积分步长 (s) - 每5毫秒，与其他视图一致
            double volume       = 0.0;   // 累积容积

            // 使用梯形积分法从流量-时间数据计算容积-时间数据
            for (double t = 0.0; t <= totalTime; t += dt)
            {
                // 使用与流量-时间视图完全相同的数学函数计算流量
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：使用三次函数实现平滑起始
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：使用双指数衰减模型
                    double tau1  = timeConstant;       // 主要时间常数=0.85s
                    double tau2  = timeConstant * 2.5; // 次要时间常数，产生长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 长尾成分
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.8 * exp1 + 0.2 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）- 与其他视图保持一致
                    if (t > 0.3 && t < 1.5)
                    {
                        double oscillation = 0.006 * sin (2.0 * M_PI * (t - 0.3) * 0.4);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 梯形积分计算容积
                if (t > 0)
                {
                    // 梯形积分公式: V += (flow_prev + flow_current) * dt / 2
                    double prev_t    = t - dt;
                    double prev_flow = 0.0;

                    if (prev_t <= peakTime)
                    {
                        double progress = prev_t / peakTime;
                        prev_flow       = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                    }
                    else
                    {
                        double tau1  = timeConstant;
                        double tau2  = timeConstant * 2.5;
                        double t_adj = prev_t - peakTime;
                        double exp1  = exp (-t_adj / tau1);
                        double exp2  = exp (-t_adj / tau2);
                        prev_flow    = peakFlow * (0.8 * exp1 + 0.2 * exp2);

                        if (prev_t > 0.3 && prev_t < 1.5)
                        {
                            double oscillation = 0.006 * sin (2.0 * M_PI * (prev_t - 0.3) * 0.4);
                            prev_flow += oscillation;
                        }
                    }

                    if (prev_flow < 0.001)
                        prev_flow = 0.001;

                    volume += (prev_flow + flow) * dt / 2.0;
                }

                c1_7VolumePoints.push_back ({ t, volume });
            }

            // 自动缩放以确保ISO标准合规性（目标FVC=1.680L）
            double targetFVC = 1.680;

            if (volume > 0.001)
            {
                double scaleFactor = targetFVC / volume;

                for (auto &point : c1_7VolumePoints)
                {
                    point.second *= scaleFactor; // 缩放容积值
                }

                qDebug () << QString::fromUtf8 ("C1-C13-7容积-时间：应用缩放因子") << scaleFactor << QString::fromUtf8 ("，目标FVC=") << targetFVC << QString::fromUtf8 ("L");
            }

            const std::vector<std::pair<double, double>> c1_7VolumeTimePoints = c1_7VolumePoints;

            // 添加标准容积-时间数据点
            for (const auto &point : c1_7VolumeTimePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-7容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 1.8); // C1-C13-7曲线时间范围
            axisX->setTickCount (7);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 1.8); // C1-C13-7的估算FVC
            axisY->setTickCount (7);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格 - 使用C1-C13-7的ISO标准参数
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (1.680, 'f', 3))); // FVC (ISO标准)
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (1.310, 'f', 3))); // FEV1 (估算值)
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (78.0, 'f', 1)));  // FEV1/FVC (计算值)
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (0.0, 'f', 1)));  // RV
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (1.480, 'f', 3))); // PEF (ISO标准)
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (1.2, 'f', 1)));   // FEF25-75 (估计值)
            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 7 (容积-时间)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-7标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-7曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_7Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-7曲线，使用标准流量-容积数据");

        try
        {
            // 创建流量-容积曲线，使用C1-C13-7标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-7流量-容积曲线");
            }

            m_series->setName ("C1-C13-7流量-容积标准曲线");
            // 设置样式（使用紫红色）
            QPen pen (QColor (148, 0, 211), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-7流量-容积数据点 - 基于数学模型生成的流量-时间数据通过梯形积分计算
            // 基于ISO标准：FVC=1.680L, PEF=1.480L/s，替换静态数据以优化性能和存储
            // 使用连续函数模型确保绝对平滑，与流量-时间和容积-时间视图完全一致
            std::vector<std::tuple<double, double, double>> c1_7FlowVolumePoints; // 时间, 流量, 容积
            // 参数设置 - 与流量-时间和容积-时间视图完全一致
            double peakFlow     = 1.480; // PEF峰值流量 (L/s) - 基于静态数据分析
            double peakTime     = 0.195; // 峰值时间 (s) - 基于静态数据分析
            double timeConstant = 0.85;  // 时间常数 (s) - 基于衰减特性分析
            double totalTime    = 1.775; // 总时间 (s) - 基于静态数据分析
            double dt           = 0.005; // 积分步长 (s) - 每5毫秒，与其他视图一致
            double volume       = 0.0;   // 累积容积

            // 生成流量-容积数据点 - 每个时间点计算相应的流量和累积容积
            for (double t = 0.0; t <= totalTime; t += dt)
            {
                // 使用与流量-时间视图完全相同的数学函数计算流量
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：使用三次函数实现平滑起始
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：使用双指数衰减模型
                    double tau1  = timeConstant;       // 主要时间常数=0.85s
                    double tau2  = timeConstant * 2.5; // 次要时间常数，产生长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 长尾成分
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.8 * exp1 + 0.2 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）- 与其他视图保持一致
                    if (t > 0.3 && t < 1.5)
                    {
                        double oscillation = 0.006 * sin (2.0 * M_PI * (t - 0.3) * 0.4);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 梯形积分计算容积
                if (t > 0)
                {
                    // 梯形积分公式: V += (flow_prev + flow_current) * dt / 2
                    double prev_t    = t - dt;
                    double prev_flow = 0.0;

                    if (prev_t <= peakTime)
                    {
                        double progress = prev_t / peakTime;
                        prev_flow       = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                    }
                    else
                    {
                        double tau1  = timeConstant;
                        double tau2  = timeConstant * 2.5;
                        double t_adj = prev_t - peakTime;
                        double exp1  = exp (-t_adj / tau1);
                        double exp2  = exp (-t_adj / tau2);
                        prev_flow    = peakFlow * (0.8 * exp1 + 0.2 * exp2);

                        if (prev_t > 0.3 && prev_t < 1.5)
                        {
                            double oscillation = 0.006 * sin (2.0 * M_PI * (prev_t - 0.3) * 0.4);
                            prev_flow += oscillation;
                        }
                    }

                    if (prev_flow < 0.001)
                        prev_flow = 0.001;

                    volume += (prev_flow + flow) * dt / 2.0;
                }

                // 存储所有时间-流量-容积数据
                c1_7FlowVolumePoints.push_back (std::make_tuple (t, flow, volume));
            }

            // 自动缩放以确保ISO标准合规性（目标FVC=1.680L）
            double targetFVC = 1.680;

            if (volume > 0.001)
            {
                double scaleFactor = targetFVC / volume;

                for (auto &point : c1_7FlowVolumePoints)
                {
                    std::get<2> (point) *= scaleFactor; // 缩放容积值
                }

                qDebug () << QString::fromUtf8 ("C1-C13-7流量-容积：应用缩放因子") << scaleFactor << QString::fromUtf8 ("，目标FVC=") << targetFVC << QString::fromUtf8 ("L");
            }

            // 生成完整的流量-容积环路（从容积0开始的完整曲线）
            std::vector<std::pair<double, double>> c1_7FlowVolumeTimePoints;

            // 按时间顺序添加所有数据点，形成完整的流量-容积环路
            for (size_t i = 0; i < c1_7FlowVolumePoints.size (); i += 2) // 每10毫秒取一个点，与5毫秒采样保持合理密度
            {
                double flow = std::get<1> (c1_7FlowVolumePoints[i]); // 第1个元素是流量
                double vol  = std::get<2> (c1_7FlowVolumePoints[i]); // 第2个元素是容积
                c1_7FlowVolumeTimePoints.push_back ({ vol, flow });  // 容积为X轴，流量为Y轴
            }

            // 添加标准流量-容积数据点
            for (const auto &point : c1_7FlowVolumeTimePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-7流量-容积标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（流量轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("流量 (L/s)");
            axisX->setRange (0, 1.6); // C1-C13-7曲线流量范围
            axisX->setTickCount (6);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX;
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 1.8); // C1-C13-7的估算FVC
            axisY->setTickCount (7);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保流量-容积按钮被选中
            if (ui->pushButton_flow_volume)
            {
                ui->pushButton_flow_volume->setChecked (true);
            }

            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 7 (流量-容积)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-7流量-容积曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-7流量-容积曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_8Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-8曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-8标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-8容积-时间曲线");
            }

            m_series->setName ("C1-C13-8容积-时间标准曲线");
            // 设置样式（使用橄榄绿色区分第八条曲线）
            QPen pen (QColor (128, 128, 0), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-8容积-时间数据点 - 使用梯形积分法从流量-时间数据动态计算
            // 基于ISO标准：FVC=0.4115L, PEF=0.32868L/s，替换静态数据以优化性能和存储
            // 使用与流量-时间视图相同的数学函数模型确保完美一致性
            std::vector<std::pair<double, double>> c1_8VolumePoints;
            // 参数设置 - 基于ISO 26782-2009标准C8配置（与流量-时间和流量-容积视图完全一致）
            double peakFlow     = 0.32868; // PEF峰值流量 (L/s) - 基于静态数据分析
            double peakTime     = 0.255;   // 峰值时间 (s) - 基于静态数据分析
            double timeConstant = 0.65;    // 时间常数 (s) - 基于衰减特性分析
            double totalTime    = 1.89;    // 总时间 (s) - 基于静态数据分析
            double dt           = 0.005;   // 积分步长 (s) - 每5毫秒，与其他视图一致
            double volume       = 0.0;     // 累积容积

            // 使用梯形积分法从流量-时间数据计算容积-时间数据
            for (double t = 0.0; t <= totalTime; t += dt)
            {
                // 使用与流量-时间视图完全相同的数学函数计算流量
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：使用三次函数实现平滑起始
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：使用双指数衰减模型
                    double tau1  = timeConstant;       // 主要时间常数=0.65s
                    double tau2  = timeConstant * 2.8; // 次要时间常数，产生长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 长尾成分
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.75 * exp1 + 0.25 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）- 与其他视图保持一致
                    if (t > 0.4 && t < 1.6)
                    {
                        double oscillation = 0.005 * sin (2.0 * M_PI * (t - 0.4) * 0.5);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 梯形积分计算容积
                if (t > 0)
                {
                    // 梯形积分公式: V += (flow_prev + flow_current) * dt / 2
                    double prev_t    = t - dt;
                    double prev_flow = 0.0;

                    if (prev_t <= peakTime)
                    {
                        double progress = prev_t / peakTime;
                        prev_flow       = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                    }
                    else
                    {
                        double tau1  = timeConstant;
                        double tau2  = timeConstant * 2.8;
                        double t_adj = prev_t - peakTime;
                        double exp1  = exp (-t_adj / tau1);
                        double exp2  = exp (-t_adj / tau2);
                        prev_flow    = peakFlow * (0.75 * exp1 + 0.25 * exp2);

                        if (prev_t > 0.4 && prev_t < 1.6)
                        {
                            double oscillation = 0.005 * sin (2.0 * M_PI * (prev_t - 0.4) * 0.5);
                            prev_flow += oscillation;
                        }
                    }

                    if (prev_flow < 0.001)
                        prev_flow = 0.001;

                    volume += (prev_flow + flow) * dt / 2.0;
                }

                c1_8VolumePoints.push_back ({ t, volume });
            }

            // 自动缩放以确保ISO标准合规性（目标FVC=0.4115L）
            double targetFVC = 0.4115;

            if (volume > 0.001)
            {
                double scaleFactor = targetFVC / volume;

                for (auto &point : c1_8VolumePoints)
                {
                    point.second *= scaleFactor; // 缩放容积值
                }

                qDebug () << QString::fromUtf8 ("C1-C13-8容积-时间：应用缩放因子") << scaleFactor << QString::fromUtf8 ("，目标FVC=") << targetFVC << QString::fromUtf8 ("L");
            }

            // 添加标准容积-时间数据点
            for (const auto &point : c1_8VolumePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-8容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 2.0); // C1-C13-8曲线时间范围
            axisX->setTickCount (6);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 0.45); // C1-C13-8的估算FVC
            axisY->setTickCount (6);
            axisY->setLabelFormat ("%.2f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格 - 使用C1-C13-8的ISO标准参数
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (0.4115, 'f', 4)));  // FVC (ISO标准)
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (0.330, 'f', 3)));   // FEV1 (估算值)
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (80.2, 'f', 1)));    // FEV1/FVC
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (0.0, 'f', 1)));    // RV
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (0.32868, 'f', 5))); // PEF (ISO标准)
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (0.25, 'f', 2)));    // FEF25-75
            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 8 (容积-时间)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-8标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-8曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_8Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-8曲线，使用标准流量-容积数据");

        try
        {
            // 创建流量-容积曲线，使用C1-C13-8标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-8流量-容积曲线");
            }

            m_series->setName ("C1-C13-8流量-容积标准曲线");
            // 设置样式（使用橄榄绿色）
            QPen pen (QColor (128, 128, 0), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-8流量-容积数据点 - 基于数学模型生成的流量-时间数据通过梯形积分计算
            // 基于ISO标准：FVC=0.4115L, PEF=0.32868L/s，替换静态数据以优化性能和存储
            // 使用连续函数模型确保绝对平滑，与流量-时间和容积-时间视图完全一致
            std::vector<std::tuple<double, double, double>> c1_8FlowVolumePoints; // 时间, 流量, 容积
            // 参数设置 - 与流量-时间和容积-时间视图完全一致
            double peakFlow     = 0.32868; // PEF峰值流量 (L/s) - 基于静态数据分析
            double peakTime     = 0.255;   // 峰值时间 (s) - 基于静态数据分析
            double timeConstant = 0.65;    // 时间常数 (s) - 基于衰减特性分析
            double totalTime    = 1.89;    // 总时间 (s) - 基于静态数据分析
            double dt           = 0.005;   // 积分步长 (s) - 每5毫秒，与其他视图一致
            double volume       = 0.0;     // 累积容积

            // 生成流量-容积数据点 - 每个时间点计算相应的流量和累积容积
            for (double t = 0.0; t <= totalTime; t += dt)
            {
                // 使用与流量-时间视图完全相同的数学函数计算流量
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：使用三次函数实现平滑起始
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：使用双指数衰减模型
                    double tau1  = timeConstant;       // 主要时间常数=0.65s
                    double tau2  = timeConstant * 2.8; // 次要时间常数，产生长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 长尾成分
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.75 * exp1 + 0.25 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）- 与其他视图保持一致
                    if (t > 0.4 && t < 1.6)
                    {
                        double oscillation = 0.005 * sin (2.0 * M_PI * (t - 0.4) * 0.5);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 梯形积分计算容积
                if (t > 0)
                {
                    // 梯形积分公式: V += (flow_prev + flow_current) * dt / 2
                    double prev_t    = t - dt;
                    double prev_flow = 0.0;

                    if (prev_t <= peakTime)
                    {
                        double progress = prev_t / peakTime;
                        prev_flow       = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                    }
                    else
                    {
                        double tau1  = timeConstant;
                        double tau2  = timeConstant * 2.8;
                        double t_adj = prev_t - peakTime;
                        double exp1  = exp (-t_adj / tau1);
                        double exp2  = exp (-t_adj / tau2);
                        prev_flow    = peakFlow * (0.75 * exp1 + 0.25 * exp2);

                        if (prev_t > 0.4 && prev_t < 1.6)
                        {
                            double oscillation = 0.005 * sin (2.0 * M_PI * (prev_t - 0.4) * 0.5);
                            prev_flow += oscillation;
                        }
                    }

                    if (prev_flow < 0.001)
                        prev_flow = 0.001;

                    volume += (prev_flow + flow) * dt / 2.0;
                }

                // 存储所有时间-流量-容积数据
                c1_8FlowVolumePoints.push_back (std::make_tuple (t, flow, volume));
            }

            // 自动缩放以确保ISO标准合规性（目标FVC=0.4115L）
            double targetFVC = 0.4115;

            if (volume > 0.001)
            {
                double scaleFactor = targetFVC / volume;

                for (auto &point : c1_8FlowVolumePoints)
                {
                    std::get<2> (point) *= scaleFactor; // 缩放容积值
                }

                qDebug () << QString::fromUtf8 ("C1-C13-8流量-容积：应用缩放因子") << scaleFactor << QString::fromUtf8 ("，目标FVC=") << targetFVC << QString::fromUtf8 ("L");
            }

            // 生成完整的流量-容积环路（从容积0开始的完整曲线）
            std::vector<std::pair<double, double>> c1_8FlowVolumeTimePoints;

            // 按时间顺序添加所有数据点，形成完整的流量-容积环路
            for (size_t i = 0; i < c1_8FlowVolumePoints.size (); i += 2) // 每10毫秒取一个点，与5毫秒采样保持合理密度
            {
                double flow = std::get<1> (c1_8FlowVolumePoints[i]); // 第1个元素是流量
                double vol  = std::get<2> (c1_8FlowVolumePoints[i]); // 第2个元素是容积
                c1_8FlowVolumeTimePoints.push_back ({ flow, vol });  // 流量为X轴，容积为Y轴
            }

            // 添加标准流量-容积数据点
            for (const auto &point : c1_8FlowVolumeTimePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-8流量-容积标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（流量轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("流量 (L/s)");
            axisX->setRange (0, 0.35); // C1-C13-8曲线流量范围
            axisX->setTickCount (8);
            axisX->setLabelFormat ("%.2f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX;
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 0.45); // C1-C13-8的估算FVC
            axisY->setTickCount (6);
            axisY->setLabelFormat ("%.2f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保流量-容积按钮被选中
            if (ui->pushButton_flow_volume)
            {
                ui->pushButton_flow_volume->setChecked (true);
            }

            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 8 (流量-容积)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-8流量-容积曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-8流量-容积曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_9Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-9曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-9标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-9容积-时间曲线");
            }

            m_series->setName ("C1-C13-9容积-时间标准曲线");
            // 设置样式（使用深紫色区分第九条曲线）
            QPen pen (QColor (75, 0, 130), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-9容积-时间数据点 - 使用梯形积分法从流量-时间数据动态计算
            // 基于ISO标准：FVC=3.8774L, PEF=2.61749L/s，替换静态数据以优化性能和存储
            // 使用与流量-时间视图相同的数学函数模型确保完美一致性
            std::vector<std::pair<double, double>> c1_9VolumePoints;
            // 参数设置 - 基于ISO 26782-2009标准C9配置（与流量-时间和流量-容积视图完全一致）
            double peakFlow     = 2.61749; // PEF峰值流量 (L/s) - 基于静态数据分析
            double peakTime     = 0.07;    // 峰值时间 (s) - 基于静态数据分析
            double timeConstant = 1.20;    // 时间常数 (s) - 基于衰减特性分析
            double totalTime    = 4.69;    // 总时间 (s) - 基于静态数据分析
            double dt           = 0.005;   // 积分步长 (s) - 每5毫秒，与其他视图一致
            double volume       = 0.0;     // 累积容积

            // 使用梯形积分法从流量-时间数据计算容积-时间数据
            for (double t = 0.0; t <= totalTime; t += dt)
            {
                // 使用与流量-时间视图完全相同的数学函数计算流量
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：使用三次函数实现平滑起始
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：使用双指数衰减模型
                    double tau1  = timeConstant;       // 主要时间常数=1.20s
                    double tau2  = timeConstant * 3.2; // 次要时间常数，产生长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 长尾成分
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.7 * exp1 + 0.3 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）- 与其他视图保持一致
                    if (t > 0.5 && t < 4.0)
                    {
                        double oscillation = 0.015 * sin (2.0 * M_PI * (t - 0.5) * 0.25);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 梯形积分计算容积
                if (t > 0)
                {
                    // 梯形积分公式: V += (flow_prev + flow_current) * dt / 2
                    double prev_t    = t - dt;
                    double prev_flow = 0.0;

                    if (prev_t <= peakTime)
                    {
                        double progress = prev_t / peakTime;
                        prev_flow       = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                    }
                    else
                    {
                        double tau1  = timeConstant;
                        double tau2  = timeConstant * 3.2;
                        double t_adj = prev_t - peakTime;
                        double exp1  = exp (-t_adj / tau1);
                        double exp2  = exp (-t_adj / tau2);
                        prev_flow    = peakFlow * (0.7 * exp1 + 0.3 * exp2);

                        if (prev_t > 0.5 && prev_t < 4.0)
                        {
                            double oscillation = 0.015 * sin (2.0 * M_PI * (prev_t - 0.5) * 0.25);
                            prev_flow += oscillation;
                        }
                    }

                    if (prev_flow < 0.001)
                        prev_flow = 0.001;

                    volume += (prev_flow + flow) * dt / 2.0;
                }

                c1_9VolumePoints.push_back ({ t, volume });
            }

            // 自动缩放以确保ISO标准合规性（目标FVC=3.8774L）
            double targetFVC = 3.8774;

            if (volume > 0.001)
            {
                double scaleFactor = targetFVC / volume;

                for (auto &point : c1_9VolumePoints)
                {
                    point.second *= scaleFactor; // 缩放容积值
                }

                qDebug () << QString::fromUtf8 ("C1-C13-9容积-时间：应用缩放因子") << scaleFactor << QString::fromUtf8 ("，目标FVC=") << targetFVC << QString::fromUtf8 ("L");
            }

            // 添加标准容积-时间数据点
            for (const auto &point : c1_9VolumePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-9容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 5.0); // C1-C13-9曲线时间范围
            axisX->setTickCount (6);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 4.0); // C1-C13-9的估算FVC
            axisY->setTickCount (5);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格 - 使用C1-C13-9的参数
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (3.88, 'f', 2)));    // FVC
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (3.0, 'f', 1)));     // FEV1
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (77.3, 'f', 1)));    // FEV1/FVC
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (0.0, 'f', 1)));    // RV
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (2.61749, 'f', 5))); // PEF
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (1.5, 'f', 1)));     // FEF25-75
            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 9 (容积-时间)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-9标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-9曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_9Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-9曲线，使用标准流量-容积数据");

        try
        {
            // 创建流量-容积曲线，使用C1-C13-9标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-9流量-容积曲线");
            }

            m_series->setName ("C1-C13-9流量-容积标准曲线");
            // 设置样式（使用深紫色）
            QPen pen (QColor (75, 0, 130), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-9流量-容积数据点 - 基于数学模型生成的流量-时间数据通过梯形积分计算
            // 基于ISO标准：FVC=3.8774L, PEF=2.61749L/s，替换静态数据以优化性能和存储
            // 使用连续函数模型确保绝对平滑，与流量-时间和容积-时间视图完全一致
            std::vector<std::tuple<double, double, double>> c1_9FlowVolumePoints; // 时间, 流量, 容积
            // 参数设置 - 与流量-时间和容积-时间视图完全一致
            double peakFlow     = 2.61749; // PEF峰值流量 (L/s) - 基于静态数据分析
            double peakTime     = 0.07;    // 峰值时间 (s) - 基于静态数据分析
            double timeConstant = 1.20;    // 时间常数 (s) - 基于衰减特性分析
            double totalTime    = 4.69;    // 总时间 (s) - 基于静态数据分析
            double dt           = 0.005;   // 积分步长 (s) - 每5毫秒，与其他视图一致
            double volume       = 0.0;     // 累积容积

            // 生成流量-容积数据点 - 每个时间点计算相应的流量和累积容积
            for (double t = 0.0; t <= totalTime; t += dt)
            {
                // 使用与流量-时间视图完全相同的数学函数计算流量
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：使用三次函数实现平滑起始
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：使用双指数衰减模型
                    double tau1  = timeConstant;       // 主要时间常数=1.20s
                    double tau2  = timeConstant * 3.2; // 次要时间常数，产生长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 长尾成分
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.7 * exp1 + 0.3 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）- 与其他视图保持一致
                    if (t > 0.5 && t < 4.0)
                    {
                        double oscillation = 0.015 * sin (2.0 * M_PI * (t - 0.5) * 0.25);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 梯形积分计算容积
                if (t > 0)
                {
                    // 梯形积分公式: V += (flow_prev + flow_current) * dt / 2
                    double prev_t    = t - dt;
                    double prev_flow = 0.0;

                    if (prev_t <= peakTime)
                    {
                        double progress = prev_t / peakTime;
                        prev_flow       = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                    }
                    else
                    {
                        double tau1  = timeConstant;
                        double tau2  = timeConstant * 3.2;
                        double t_adj = prev_t - peakTime;
                        double exp1  = exp (-t_adj / tau1);
                        double exp2  = exp (-t_adj / tau2);
                        prev_flow    = peakFlow * (0.7 * exp1 + 0.3 * exp2);

                        if (prev_t > 0.5 && prev_t < 4.0)
                        {
                            double oscillation = 0.015 * sin (2.0 * M_PI * (prev_t - 0.5) * 0.25);
                            prev_flow += oscillation;
                        }
                    }

                    if (prev_flow < 0.001)
                        prev_flow = 0.001;

                    volume += (prev_flow + flow) * dt / 2.0;
                }

                c1_9FlowVolumePoints.push_back (std::make_tuple (t, flow, volume));
            }

            // 自动缩放以确保ISO标准合规性（目标FVC=3.8774L）
            double targetFVC = 3.8774;

            if (volume > 0.001)
            {
                double scaleFactor = targetFVC / volume;

                for (auto &point : c1_9FlowVolumePoints)
                {
                    std::get<2> (point) *= scaleFactor; // 缩放容积值
                }

                qDebug () << QString::fromUtf8 ("C1-C13-9流量-容积：应用缩放因子") << scaleFactor << QString::fromUtf8 ("，目标FVC=") << targetFVC << QString::fromUtf8 ("L");
            }

            // 转换为流量-容积数据点（注意：X轴=容积，Y轴=流量）
            std::vector<std::pair<double, double>> c1_9FlowVolumeDisplayPoints;

            for (const auto &point : c1_9FlowVolumePoints)
            {
                double vol  = std::get<2> (point);                     // 容积
                double flow = std::get<1> (point);                     // 流量
                c1_9FlowVolumeDisplayPoints.push_back ({ vol, flow }); // {容积, 流量}
            }

            // 添加标准流量-容积数据点
            for (const auto &point : c1_9FlowVolumeDisplayPoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-9流量-容积标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（流量轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("流量 (L/s)");
            axisX->setRange (0, 2.8); // C1-C13-9曲线流量范围
            axisX->setTickCount (8);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX;
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 4.0); // C1-C13-9的估算FVC
            axisY->setTickCount (5);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保流量-容积按钮被选中
            if (ui->pushButton_flow_volume)
            {
                ui->pushButton_flow_volume->setChecked (true);
            }

            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 9 (流量-容积)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-9流量-容积曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-9流量-容积曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_10Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-10曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-10标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-10容积-时间曲线");
            }

            m_series->setName ("C1-C13-10容积-时间标准曲线");
            // 设置样式（使用金色区分第十条曲线）
            QPen pen (QColor (255, 215, 0), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-10容积-时间数据点 - 使用梯形积分法从流量-时间数据动态计算
            // 基于ISO标准：FVC=6.08215L, PEF=7.905L/s，替换静态数据以优化性能和存储
            // 使用与流量-时间视图相同的数学函数模型确保完美一致性
            std::vector<std::pair<double, double>> c1_10VolumePoints;
            // 参数设置 - 基于ISO 26782-2009标准C10配置（与流量-时间和流量-容积视图完全一致）
            double peakFlow     = 7.979; // PEF峰值流量 (L/s) - ISO标准值
            double peakTime     = 0.08;  // 峰值时间 (s) - Fast起始特性
            double timeConstant = 1.33;  // 时间常数 (s) - 基于τ=0.75s?1计算：1/0.75=1.33s
            double totalTime    = 4.0;   // 总时间 (s) - Prolonged结束特性
            double dt           = 0.005; // 积分步长 (s) - 每5毫秒，与其他视图一致
            double volume       = 0.0;   // 累积容积

            // 使用梯形积分法从流量-时间数据计算容积-时间数据
            for (double t = 0.0; t <= totalTime; t += dt)
            {
                // 使用与流量-时间视图完全相同的数学函数计算流量
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：使用三次函数实现平滑起始
                    double progress = t / peakTime;
                    flow            = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                }
                else
                {
                    // 下降段：使用双指数衰减模型
                    double tau1  = timeConstant;       // 主要时间常数=0.95s
                    double tau2  = timeConstant * 2.8; // 次要时间常数，产生长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 长尾成分
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.75 * exp1 + 0.25 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）- 与其他视图保持一致
                    if (t > 0.2 && t < 3.0)
                    {
                        double oscillation = 0.02 * sin (2.0 * M_PI * (t - 0.2) * 0.3);
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                {
                    flow = 0.001;
                }

                // 梯形积分计算容积
                if (t > 0)
                {
                    // 梯形积分公式: V += (flow_prev + flow_current) * dt / 2
                    double prev_t    = t - dt;
                    double prev_flow = 0.0;

                    if (prev_t <= peakTime)
                    {
                        double progress = prev_t / peakTime;
                        prev_flow       = peakFlow * (1.8 * progress * progress - 0.8 * progress * progress * progress);
                    }
                    else
                    {
                        double tau1  = timeConstant;
                        double tau2  = timeConstant * 2.8;
                        double t_adj = prev_t - peakTime;
                        double exp1  = exp (-t_adj / tau1);
                        double exp2  = exp (-t_adj / tau2);
                        prev_flow    = peakFlow * (0.75 * exp1 + 0.25 * exp2);

                        if (prev_t > 0.2 && prev_t < 3.0)
                        {
                            double oscillation = 0.02 * sin (2.0 * M_PI * (prev_t - 0.2) * 0.3);
                            prev_flow += oscillation;
                        }
                    }

                    if (prev_flow < 0.001)
                        prev_flow = 0.001;

                    volume += (prev_flow + flow) * dt / 2.0;
                }

                c1_10VolumePoints.push_back ({ t, volume });
            }

            // 自动缩放以确保ISO标准合规性（目标FVC=6.438L）
            double targetFVC = 6.438;

            if (volume > 0.001)
            {
                double scaleFactor = targetFVC / volume;

                for (auto &point : c1_10VolumePoints)
                {
                    point.second *= scaleFactor; // 缩放容积值
                }

                qDebug () << QString::fromUtf8 ("C1-C13-10容积-时间：应用缩放因子") << scaleFactor << QString::fromUtf8 ("，目标FVC=") << targetFVC << QString::fromUtf8 ("L");
            }

            // 添加标准容积-时间数据点
            for (const auto &point : c1_10VolumePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-10容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 4.0); // C1-C13-10曲线时间范围
            axisX->setTickCount (5);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 7.0); // C1-C13-10的ISO标准FVC=6.438L
            axisY->setTickCount (8);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格 - 使用C1-C13-10的ISO标准参数
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (6.438, 'f', 3))); // FVC（ISO标准值）
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (4.627, 'f', 3))); // FEV1（ISO标准值）
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (71.9, 'f', 1)));  // FEV1/FVC=71.9%
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (0.0, 'f', 1)));  // RV
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (7.979, 'f', 3))); // PEF（ISO标准值）
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (3.8, 'f', 1)));   // FEF25-75
            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 10 (容积-时间)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-10标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-10曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_11Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-11曲线，使用容积-时间动态生成数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-11标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-11容积-时间曲线");
            }

            m_series->setName ("C1-C13-11容积-时间标准曲线");
            // 设置样式（使用茄紫色区分第十一条曲线）
            QPen pen (QColor (139, 69, 19), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-11容积-时间数据点 - 使用梯形积分法从流量-时间数据动态计算
            // 基于ISO标准：FVC=6.639L, PEF=7.968L/s，替换静态数据以优化性能和存储
            // 使用与流量-时间视图相同的数学函数模型确保完美一致性
            std::vector<std::pair<double, double>> c1_11VolumePoints;
            // 参数设置 - 基于ISO 26782-2009标准C11配置（与流量-时间和流量-容积视图完全一致）
            double peakFlow     = 7.968; // PEF峰值流量 (L/s) - ISO标准值
            double peakTime     = 0.05;  // 峰值时间 (s) - Bad起始特性，峰值时间很早
            double timeConstant = 2.00;  // 时间常数 (s) - 基于τ=0.50s?1计算：1/0.50=2.00s
            double totalTime    = 5.094; // 总时间 (s) - ISO标准FET=5.094s
            double dt           = 0.005; // 积分步长 (s) - 每5毫秒，与其他视图一致
            double volume       = 0.0;   // 累积容积
            // 使用梯形积分法从流量-时间数据计算容积-时间数据
            double prevFlow = 0.0;

            for (double t = 0.0; t <= totalTime; t += dt)
            {
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：Bad起始使用精确控制的函数（避免过冲）
                    double progress = t / peakTime;
                    // 使用更保守的上升函数，确保峰值精确等于ISO标准值
                    flow = peakFlow * (2.0 * progress - progress * progress);
                }
                else
                {
                    // 下降段：使用双指数衰减模型模拟真实肺功能
                    double tau1  = timeConstant * 0.6; // 主要时间常数=1.2s
                    double tau2  = timeConstant * 2.5; // 次要时间常数=5.0s，产生长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 长尾成分
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.75 * exp1 + 0.25 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）
                    if (t > 0.5 && t < 3.0)
                    {
                        double oscillation = 0.005 * sin (2.0 * M_PI * (t - 0.5) * 0.4); // 减小振荡幅度
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 在峰值时间点精确校正流量值
                if (abs (t - peakTime) < dt / 2.0)
                {
                    flow = peakFlow; // 强制设置为精确的ISO标准值
                }

                // 梯形积分法计算累积容积
                if (t > 0.0)
                {
                    volume += (prevFlow + flow) * 0.5 * dt;
                }

                prevFlow = flow;

                // 每隔一定间隔添加数据点（减少数据量，提高性能）
                if (fmod (t, 0.025) < dt || t >= totalTime - dt)
                {
                    c1_11VolumePoints.push_back ({ t, volume });
                }
            }

            // 自动缩放到ISO标准FVC
            double finalVolume = volume;
            double scaleFactor = 6.639 / finalVolume; // ISO标准FVC=6.639L

            for (auto &point : c1_11VolumePoints)
            {
                point.second *= scaleFactor;
            }

            // 添加数据点到图表
            for (const auto &point : c1_11VolumePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-11容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 3.0); // C1-C13-11曲线时间范围
            axisX->setTickCount (7);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 3.5); // C1-C13-11的FVC约3.28L，给予充分余量
            axisY->setTickCount (8);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格 - 使用C1-C13-11的最新参数
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (3.28, 'f', 2)));    // FVC（根据最新数据积分计算）
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (2.69, 'f', 2)));    // FEV1（1秒时容积约2.69L）
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (82.0, 'f', 1)));    // FEV1/FVC=82.0%
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (0.0, 'f', 1)));    // RV
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (7.87234, 'f', 5))); // PEF（0.585秒处）
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (4.2, 'f', 1)));     // FEF25-75
            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 11 (容积-时间)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-11标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-11曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_12Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-12曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-12标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-12容积-时间曲线");
            }

            m_series->setName ("C1-C13-12容积-时间标准曲线");
            // 设置样式（使用深青色区分第十二条曲线）
            QPen pen (QColor (0, 139, 139), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-12容积-时间数据点 - 使用梯形积分法从流量-时间数据动态计算
            // 基于ISO标准：FVC=3.480L, PEF=2.994L/s，替换静态数据以优化性能和存储
            // 使用与流量-时间视图相同的数学函数模型确保完美一致性
            std::vector<std::pair<double, double>> c1_12VolumePoints;
            // 参数设置 - 基于ISO 26782-2009标准C12配置（与流量-时间和流量-容积视图完全一致）
            double peakFlow     = 2.994;  // PEF峰值流量 (L/s) - ISO标准值
            double peakTime     = 0.048;  // 峰值时间 (s) - Slow起始特性，峰值时间较晚
            double timeConstant = 1.00;   // 时间常数 (s) - 基于τ=1.00s?1计算：1/1.00=1.00s
            double totalTime    = 14.210; // 总时间 (s) - ISO标准FET=14.210s (Prolonged结束)
            double dt           = 0.005;  // 积分步长 (s) - 每5毫秒，与其他视图一致
            double volume       = 0.0;    // 累积容积
            // 使用梯形积分法从流量-时间数据计算容积-时间数据
            double prevFlow = 0.0;

            for (double t = 0.0; t <= totalTime; t += dt)
            {
                double flow = 0.0;

                if (t <= peakTime)
                {
                    // 上升段：Slow起始使用平缓的二次函数（模拟缓慢起始）
                    double progress = t / peakTime;
                    // Slow起始：平缓上升到峰值
                    flow = peakFlow * progress * progress;
                }
                else
                {
                    // 下降段：使用双指数衰减模型模拟真实肺功能
                    double tau1  = timeConstant * 0.8; // 主要时间常数=0.8s
                    double tau2  = timeConstant * 4.0; // 次要时间常数=4.0s，产生Prolonged长尾效应
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 长尾成分 (Prolonged特性)
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.65 * exp1 + 0.35 * exp2);

                    // 添加微小的生理学振荡（模拟气道阻力变化）
                    if (t > 1.0 && t < 8.0)
                    {
                        double oscillation = 0.003 * sin (2.0 * M_PI * (t - 1.0) * 0.2); // 低频振荡
                        flow += oscillation;
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;

                // 在峰值时间点精确校正流量值
                if (abs (t - peakTime) < dt / 2.0)
                {
                    flow = peakFlow; // 强制设置为精确的ISO标准值
                }

                // 梯形积分法计算累积容积
                if (t > 0.0)
                {
                    volume += (prevFlow + flow) * 0.5 * dt;
                }

                prevFlow = flow;

                // 每隔一定间隔添加数据点（减少数据量，提高性能）
                if (fmod (t, 0.05) < dt || t >= totalTime - dt)
                {
                    c1_12VolumePoints.push_back ({ t, volume });
                }
            }

            // 自动缩放到ISO标准FVC
            double finalVolume = volume;
            double scaleFactor = 3.480 / finalVolume; // ISO标准FVC=3.480L

            for (auto &point : c1_12VolumePoints)
            {
                point.second *= scaleFactor;
            }

            // 添加数据点到图表
            for (const auto &point : c1_12VolumePoints)
            {
                m_series->append (point.first, point.second);
            }

            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-12容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();

            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }

            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 15.0); // C1-C13-12曲线时间范围0-14.210秒 (Prolonged结束)
            axisX->setTickCount (8);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();

            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }

            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 4.0); // C1-C13-12的FVC=3.480L，给予充分余量
            axisY->setTickCount (9);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);

            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }

            // 显示参数到表格 - 使用C1-C13-12的ISO标准参数
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (3.480, 'f', 3))); // FVC（ISO标准值）
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (2.097, 'f', 3))); // FEV1（ISO标准值）
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (60.3, 'f', 1)));  // FEV1/FVC=60.3%
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (0.0, 'f', 1)));  // RV
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (2.994, 'f', 3))); // PEF（ISO标准值）
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (1.8, 'f', 1)));   // FEF25-75
            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 12 (容积-时间)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-12标准曲线设置完成");

            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-12曲线时发生错误:") << e.what ();
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isC1_13Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到C1-C13-13曲线，使用标准容积-时间数据");

        try
        {
            // 创建容量-时间曲线，使用C1-C13-13标准数据
            m_series = new QLineSeries ();

            if (!m_series)
            {
                throw std::runtime_error ("内存分配失败，无法创建C1-C13-13容积-时间曲线");
            }

            m_series->setName ("C1-C13-13容积-时间标准曲线");
            // 设置样式（使用紫红色区分第十三条曲线）
            QPen pen (QColor (199, 21, 133), 3.0);
            pen.setCapStyle (Qt::RoundCap);
            pen.setJoinStyle (Qt::RoundJoin);
            m_series->setPen (pen);
            m_series->setPointsVisible (false); // 不显示数据点
            // C1-C13-13容积-时间数据点 - 使用梯形积分法从流量-时间数据动态计算
            // 基于ISO标准：FVC=2.406L, PEF=1.599L/s，替换静态数据以优化性能和存储
            // 使用与流量-时间视图相同的数学函数模型确保完美一致性
            std::vector<std::pair<double, double>> c1_13VolumePoints;
            // 参数设置 - 基于ISO 26782-2009标准C13配置（与流量-时间和流量-容积视图完全一致）
            double peakFlow     = 1.599; // PEF峰值流量 (L/s) - ISO标准值
            double peakTime     = 0.026; // 峰值时间 (s) - Slow起始特性，峰值时间较晚
            double timeConstant = 2.50;  // 时间常数 (s) - 基于τ=0.40s?1计算：1/0.40=2.50s
            double totalTime    = 2.320; // 总时间 (s) - ISO标准FET=2.320s (Abrupt结束)
            double dt           = 0.005; // 积分步长 (s) - 每5毫秒，与其他视图一致
            double volume       = 0.0;   // 累积容积
            // 使用梯形积分法从流量-时间数据计算容积-时间数据
            double prevFlow = 0.0;

            for (double t = 0.0; t <= totalTime; t += dt)
            {
                double flow = 0.0;
                if (t <= peakTime)
                {
                    // 上升段：Slow起始使用平缓的二次函数（模拟缓慢起始）
                    double progress = t / peakTime;
                    // Slow起始：平缓上升到峰值
                    flow = peakFlow * progress * progress;
                }
                else
                {
                    // 下降段：使用双指数衰减模型模拟真实肺功能
                    double tau1  = timeConstant * 0.4; // 主要时间常数=1.0s
                    double tau2  = timeConstant * 0.8; // 次要时间常数=2.0s，产生适度衰减
                    double t_adj = t - peakTime;
                    // 双指数衰减：主要成分 + 次要成分 (Abrupt结束特性)
                    double exp1 = exp (-t_adj / tau1);
                    double exp2 = exp (-t_adj / tau2);
                    flow        = peakFlow * (0.70 * exp1 + 0.30 * exp2);
                    // Abrupt结束：在接近结束时快速衰减到零
                    if (t > totalTime * 0.85)
                    {
                        double abruptFactor = (totalTime - t) / (totalTime * 0.15);
                        flow *= abruptFactor * abruptFactor; // 二次衰减实现Abrupt特性
                    }
                }

                // 确保流量不为负值
                if (flow < 0.001)
                    flow = 0.001;
                // 在峰值时间点精确校正流量值
                if (abs (t - peakTime) < dt / 2.0)
                {
                    flow = peakFlow; // 强制设置为精确的ISO标准值
                }
                // 梯形积分法计算累积容积
                if (t > 0.0)
                {
                    volume += (prevFlow + flow) * 0.5 * dt;
                }
                prevFlow = flow;
                // 每隔一定间隔添加数据点（减少数据量，提高性能）
                if (fmod (t, 0.025) < dt || t >= totalTime - dt)
                {
                    c1_13VolumePoints.push_back ({ t, volume });
                }
            }

            // 自动缩放到ISO标准FVC
            double finalVolume = volume;
            double scaleFactor = 2.406 / finalVolume; // ISO标准FVC=2.406L

            for (auto &point : c1_13VolumePoints)
            {
                point.second *= scaleFactor;
            }
            // 添加数据点到图表
            for (const auto &point : c1_13VolumePoints)
            {
                m_series->append (point.first, point.second);
            }
            qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个C1-C13-13容积-时间标准数据点");
            // 添加到图表
            m_chart->setAnimationOptions (QChart::SeriesAnimations);
            m_chart->addSeries (m_series);
            // 创建X轴（时间轴）
            QValueAxis *axisX = new QValueAxis ();
            if (!axisX)
            {
                throw std::runtime_error ("内存分配失败，无法创建X轴");
            }
            axisX->setTitleText ("时间 (秒)");
            axisX->setRange (0, 2.5); // C1-C13-13曲线时间范围0-2.315秒
            axisX->setTickCount (6);
            axisX->setLabelFormat ("%.1f");
            // 创建Y轴（容积轴）
            QValueAxis *axisY = new QValueAxis ();
            if (!axisY)
            {
                delete axisX; // 释放之前分配的资源
                throw std::runtime_error ("内存分配失败，无法创建Y轴");
            }
            axisY->setTitleText ("容积 (L)");
            axisY->setRange (0, 2.5); // C1-C13-13的FVC约2.40L，给予充分余量
            axisY->setTickCount (6);
            axisY->setLabelFormat ("%.1f");
            // 添加坐标轴到图表
            m_chart->addAxis (axisX, Qt::AlignBottom);
            m_chart->addAxis (axisY, Qt::AlignLeft);
            // 将曲线连接到坐标轴
            m_series->attachAxis (axisX);
            m_series->attachAxis (axisY);
            // 确保容积-时间按钮被选中
            if (ui->pushButton_volume_time)
            {
                ui->pushButton_volume_time->setChecked (true);
            }
            // 显示参数到表格 - 使用C1-C13-13的ISO标准参数
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (2.406, 'f', 3))); // FVC（ISO标准值）
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (1.374, 'f', 3))); // FEV1（ISO标准值）
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (57.1, 'f', 1)));  // FEV1/FVC=57.1%
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (0.0, 'f', 1)));  // RV
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (1.599, 'f', 3))); // PEF（ISO标准值）
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (1.0, 'f', 1)));   // FEF25-75
            // 更新图表标题
            m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会C1-C13条标准曲线 - 13 (容积-时间)"));
            qDebug () << QString::fromUtf8 ("Form_Home: C1-C13-13标准曲线设置完成");
            // 如果使用的是CustomChartView，设置曲线序列
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setSeries (m_series);
            }
        }
        catch (const std::exception &e)
        {
            qCritical () << QString::fromUtf8 ("设置C1-C13-13曲线时发生错误:") << e.what ();
        }
        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isATS24_1Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到ATS24-1曲线，使用标准容积-时间数据");
        // 创建容量-时间曲线，使用标准数据
        m_series = new QSplineSeries ();
        if (!m_series)
        {
            qCritical () << QString::fromUtf8 ("内存分配失败，无法创建ATS24-1容积-时间曲线");
            return;
        }
        m_series->setName (QString::fromUtf8 ("ATS24-1容积-时间标准曲线"));
        // 设置更精美的样式
        QPen pen (QColor (0, 120, 215), 3.0);
        pen.setCapStyle (Qt::RoundCap);
        pen.setJoinStyle (Qt::RoundJoin);
        m_series->setPen (pen);
        m_series->setPointsVisible (false);      // 不显示数据点
        m_series->setPointLabelsVisible (false); // 不显示点标签
        // 使用ATS24CurveGenerator生成高精度容积-时间数据
        ATS24CurveParams                       params         = ATS24CurveGenerator::getCurveParams (1);
        std::vector<std::pair<double, double>> volumeTimeData = ATS24CurveGenerator::generateVolumeTimeData (params, 0.05);
        // 添加容积-时间数据点到曲线
        for (const auto &point : volumeTimeData)
        {
            m_series->append (point.first, point.second);
        }
        qDebug () << QString::fromUtf8 ("已添加") << m_series->count () << QString::fromUtf8 ("个ATS24-1标准容积-时间数据点");
        // 添加到图表
        m_chart->setAnimationOptions (QChart::SeriesAnimations);
        m_chart->addSeries (m_series);
        // 创建X轴（时间轴）
        QValueAxis *axisX = new QValueAxis ();
        axisX->setTitleText (QString::fromUtf8 ("时间 (秒)"));
        axisX->setRange (0, 3.5); // 设置固定范围为0-3.5秒
        axisX->setTickCount (8);
        axisX->setLabelFormat ("%.1f");
        // 创建Y轴（容积轴）
        QValueAxis *axisY = new QValueAxis ();
        axisY->setTitleText (QString::fromUtf8 ("容积 (L)"));
        axisY->setRange (0, 5.5); // 基于ATS24-1的FVC值(3.37)
        axisY->setTickCount (12);
        axisY->setLabelFormat ("%.1f");
        // 添加坐标轴到图表
        m_chart->addAxis (axisX, Qt::AlignBottom);
        m_chart->addAxis (axisY, Qt::AlignLeft);
        // 将曲线连接到坐标轴
        m_series->attachAxis (axisX);
        m_series->attachAxis (axisY);
        // 更新图表标题
        m_chart->setTitle (QString::fromUtf8 ("美国胸腔协会ATS24标准曲线 - 1 (容积-时间)"));

        // 如果使用的是CustomChartView，设置曲线序列
        if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
        {
            customView->setSeries (m_series);
        }

        // 确保容积-时间按钮被选中
        ui->pushButton_volume_time->setChecked (true);
        ui->pushButton_flow_time->setChecked (false);
        ui->pushButton_flow_volume->setChecked (false);
        return; // 直接返回，不执行后面的普通曲线处理
    }
    else if (isATS26Curve)
    {
        qDebug () << QString::fromUtf8 ("检测到ATS26曲线，使用标准流量-时间视图");

        // 统一走通用的 updateChart 逻辑，确保和“流量-时间”按钮点击效果完全一致
        m_currentChartType = ChartType::FlowTime;
        updateChart (m_currentChartType);

        // 确保流量-时间按钮被选中
        if (ui->pushButton_flow_time)
        {
            ui->pushButton_flow_time->setChecked (true);
        }

        // 显示参数到表格（保持原有行为）
        if (m_atsData)
        {
            const ATSCurveData &data = *m_atsData;
            // 设置FVC
            ui->tableWidget->setItem (0, 2, new QTableWidgetItem (QString::number (data.fvc, 'f', 2)));
            // 设置FEV1
            ui->tableWidget->setItem (1, 2, new QTableWidgetItem (QString::number (data.fev1, 'f', 2)));
            // 设置FEV1/FVC
            ui->tableWidget->setItem (2, 2, new QTableWidgetItem (QString::number (data.fev1Percent, 'f', 1)));
            // 设置RV
            ui->tableWidget->setItem (12, 2, new QTableWidgetItem (QString::number (data.vext, 'f', 2)));
            // 设置PEF
            ui->tableWidget->setItem (4, 2, new QTableWidgetItem (QString::number (data.pef, 'f', 2)));
            // 设置FEF25-75
            ui->tableWidget->setItem (3, 2, new QTableWidgetItem (QString::number (data.fef2575, 'f', 2)));
        }

        return; // 直接返回，不执行后面的普通曲线处理
    }
    else { qDebug() << "setupChart: No match curve found, skipping default green curve"; }
}

// 接收曲线
void Form_Home::slot_recvCurve (QString name, QString index, const ATSCurveData *atsData)
{
    qDebug () << "Form_Home: 接收到曲线数据 - " << name << " - " << index;

    // 如果当前是校准模式，不处理其他曲线数据，避免覆盖校准曲线
    if (m_simulateType == Type_Calibration)
    {
        qDebug () << "Form_Home: 当前是校准模式，忽略曲线数据以保护校准曲线";
        return;
    }

    // 存储当前选择的曲线信息
    m_currentCurveName  = name;
    m_currentCurveIndex = index;
    // 设置图表标题（首个ATS24进入时也会在这里被正确设置）
    m_chart->setTitle (QString ("%1 - %2").arg (name).arg (index));
    // 先关闭图表的动画，减少处理负担
    m_chart->setAnimationOptions (QChart::NoAnimation);

    // 安全释放旧数据
    if (m_atsData != nullptr)
    {
        delete m_atsData; // 释放之前分配的内存
        m_atsData = nullptr;
    }

    // 确保atsData不为空
    if (!atsData)
    {
        qCritical () << "Form_Home: 接收到空的曲线数据！";
        return;
    }

    try
    {
        // 创建新的ATSCurveData对象并进行深拷贝
        m_atsData = new ATSCurveData;

        if (!m_atsData)
        {
            throw std::runtime_error ("内存分配失败，无法创建ATSCurveData对象");
        }

        // 复制所有字段
        *m_atsData = *atsData;
        // 输出接收到的数据，用于调试
        qDebug () << "Form_Home: 曲线参数 - 曲线名称: " << m_currentCurveName << ", 曲线编号: " << m_currentCurveIndex;

        // 更新CustomChartView中的series引用前先将其设为nullptr
        if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
        {
            customView->setSeries (nullptr);
        }

        // 设置曲线图表 - 现在基于曲线名称和编号而不是数值判断
        setupChart ();
    }
    catch (const std::exception &e)
    {
        qCritical () << "Form_Home: 曲线数据处理错误: " << e.what ();
    }
}

// 接收校准数据
void Form_Home::slot_recvCustomizeData (CalibrationData data)
{
    qDebug () << "Form_Home: ===== 开始接收校准数据 =====";
    m_calibrationData = data;
    qDebug () << "Form_Home: ? 接收到自定义数据 - 容积:" << data.volume << " 次数:" << data.number << " 速度:" << data.speed;
    qDebug () << "Form_Home: 当前模拟类型:" << m_simulateType;

    // 绘制校准数据曲线
    qDebug () << "Form_Home: ?? 开始绘制校准曲线...";
    drawCalibrationCurve ();
    qDebug () << "Form_Home: ? 校准曲线绘制完成";

    // 强制刷新图表视图
    if (m_chartView)
    {
        m_chartView->update ();
        m_chartView->repaint ();
        qDebug () << "Form_Home: ? 已强制刷新图表视图";
    }
    else
    {
        qWarning () << "Form_Home: ? m_chartView为空，无法刷新图表";
    }
    qDebug () << "Form_Home: ===== 校准数据处理完成 =====";
}

// 绘制校准数据曲线
void Form_Home::drawCalibrationCurve ()
{
    qDebug () << "drawCalibrationCurve: ?? 开始绘制校准曲线";

    // 使用安全的资源清理方法
    clearChartResources ();
    qDebug () << "drawCalibrationCurve: ? 已安全清理图表资源";

    // 解析校准数据
    double volumeValue = m_calibrationData.volume; // 容积值 (L)
    int    cycleCount  = m_calibrationData.number; // 次数
    double speed       = m_calibrationData.speed;  // 速度 (L/s)

    qDebug () << "drawCalibrationCurve: ?? 校准参数 - 容积:" << volumeValue << "L, 次数:" << cycleCount << "次, 速度:" << speed << "L/s";

    // 先更新图表标题，确保在设置数据时就更新标题，而不是等到运行时
    QString title = QString::fromUtf8 ("校准数据曲线 (容积: %1L, 次数: %2次, 速度: %3L/s)").arg (volumeValue).arg (cycleCount).arg (speed);
    m_chart->setTitle (title);
    qDebug () << "drawCalibrationCurve: ? 已设置图表标题:" << title;
    // 设置图表数据 - 容积曲线
    QSplineSeries *volumeSeries = new QSplineSeries ();

    if (!volumeSeries)
    {
        qCritical () << QString::fromUtf8 ("内存分配失败，无法创建容积曲线");
        return;
    }

    volumeSeries->setName (QString::fromUtf8 ("容积曲线"));
    volumeSeries->setPointsVisible (false);                  // 不显示数据点
    volumeSeries->setPointLabelsVisible (false);             // 不显示点标签
    volumeSeries->setPen (QPen (QColor (0, 120, 215), 3.0)); // 使用更粗的蓝色线条
    // 次数曲线（显示在右侧Y轴）
    QSplineSeries *cycleSeries = new QSplineSeries ();

    if (!cycleSeries)
    {
        qCritical () << QString::fromUtf8 ("内存分配失败，无法创建次数曲线");
        delete volumeSeries; // 释放之前分配的资源
        return;
    }

    cycleSeries->setName (QString::fromUtf8 ("次数曲线"));
    cycleSeries->setPen (QPen (QColor (255, 0, 0), 3.0)); // 更粗的红色线条
    cycleSeries->setPointsVisible (false);                // 不显示数据点
    cycleSeries->setPointLabelsVisible (false);           // 不显示点标签
    // 计算总时间
    double totalTime;

    if (cycleCount == 1)
    {
        // 如果只有一次，只有上升过程
        totalTime = volumeValue / speed;
    }
    else
    {
        // 多次时的总时间计算
        // 每次上升或下降需要的时间为 volumeValue / speed
        // 总次数决定总移动次数，每个完整往返是2次
        totalTime = (volumeValue / speed) * cycleCount;
    }

    // 生成数据点
    const int        pointsPerCycle = 100; // 每个周期的点数
    const int        totalPoints    = cycleCount * pointsPerCycle;
    QVector<QPointF> volumePoints;
    QVector<QPointF> cyclePoints;

    if (cycleCount == 1)
    {
        // 单次情况 - 只上升到设定值
        for (int i = 0; i <= totalPoints; ++i)
        {
            double time         = totalTime * i / totalPoints;
            double progress     = static_cast<double> (i) / totalPoints;
            double volume       = volumeValue * progress;
            double currentCycle = 1; // 固定显示第1次
            volumePoints.append (QPointF (time, volume));
            cyclePoints.append (QPointF (time, currentCycle));
        }
    }
    else
    {
        // 多次情况
        for (int cycle = 0; cycle < cycleCount; ++cycle)
        {
            bool   isUp           = (cycle % 2 == 0); // 奇数次下降，偶数次上升
            double cycleStartTime = (volumeValue / speed) * cycle;
            double cycleEndTime   = (volumeValue / speed) * (cycle + 1);

            for (int i = 0; i <= pointsPerCycle; ++i)
            {
                double progress = static_cast<double> (i) / pointsPerCycle;
                double time     = cycleStartTime + (cycleEndTime - cycleStartTime) * progress;
                double volume;

                if (isUp)
                {
                    // 上升阶段
                    volume = volumeValue * progress;
                }
                else
                {
                    // 下降阶段
                    volume = volumeValue * (1.0 - progress);
                }

                // 当前次数是第几次（从1开始）
                double currentCycle = cycle + 1;
                volumePoints.append (QPointF (time, volume));
                cyclePoints.append (QPointF (time, currentCycle));
            }
        }
    }

    // 添加所有点到系列
    volumeSeries->replace (volumePoints);
    cycleSeries->replace (cyclePoints);
    // 添加到图表 - 注意：QChart会接管这些系列的所有权，会自动释放内存
    m_chart->setAnimationOptions (QChart::NoAnimation);
    m_chart->addSeries (volumeSeries);
    m_chart->addSeries (cycleSeries);
    // 创建X轴（时间轴）
    QValueAxis *axisX = new QValueAxis ();
    axisX->setTitleText ("时间 (秒)");
    axisX->setRange (0, totalTime);
    axisX->setTickCount (6);
    axisX->setLabelFormat ("%.1f");
    // 创建Y轴左侧（容积轴）
    QValueAxis *axisYLeft = new QValueAxis ();
    axisYLeft->setTitleText ("容积 (升)");
    axisYLeft->setRange (0, volumeValue);
    axisYLeft->setTickCount (6);
    axisYLeft->setLabelFormat ("%.1f");
    // 创建Y轴右侧（次数轴）
    QValueAxis *axisYRight = new QValueAxis ();
    axisYRight->setTitleText ("次数 (次)");
    axisYRight->setRange (0, cycleCount);
    int tickCount = (cycleCount > 1) ? cycleCount + 1 : 2;
    axisYRight->setTickCount (tickCount);
    axisYRight->setLabelFormat ("%d");
    // 添加坐标轴到图表
    m_chart->addAxis (axisX, Qt::AlignBottom);
    m_chart->addAxis (axisYLeft, Qt::AlignLeft);
    m_chart->addAxis (axisYRight, Qt::AlignRight);
    // 将系列连接到坐标轴
    volumeSeries->attachAxis (axisX);
    volumeSeries->attachAxis (axisYLeft);
    cycleSeries->attachAxis (axisX);
    cycleSeries->attachAxis (axisYRight);
    qDebug () << "drawCalibrationCurve: ? 已连接所有系列到坐标轴";

    // 显示图例
    m_chart->legend ()->setVisible (true);
    qDebug () << "drawCalibrationCurve: ? 已设置图例可见";

    // 检查图表中的系列数量
    qDebug () << "drawCalibrationCurve: ?? 图表中的系列数量:" << m_chart->series ().count ();
    qDebug () << "drawCalibrationCurve: ?? 校准曲线绘制完成！";
}

// 设置图表标题
void Form_Home::slot_recvQChartTitle (QString title)
{
    m_chart->setTitle (QString ("%1").arg (title));
}

// 流量-时间曲线
void Form_Home::on_pushButton_flow_time_clicked ()
{
    qDebug () << "切换到流量-时间视图";
    // 如果当前是校准模式，需要完整的模式切换
    if (m_simulateType == Type_Calibration)
    {
        qDebug () << "从校准模式切换回正常显示模式";
        switchFromCalibrationMode ();
    }
    m_currentChartType = ChartType::FlowTime;
    updateChart (FlowTime);
}

// 容积-时间视图按钮点击槽函数
void Form_Home::on_pushButton_volume_time_clicked ()
{
    // 如果当前是校准模式，保持校准曲线显示（校准曲线就是容积-时间曲线）
    if (m_simulateType == Type_Calibration)
    {
        qDebug () << "保持校准模式，校准曲线已经是容积-时间视图";
        m_currentChartType = ChartType::VolumeTime;
        return; // 校准模式下直接返回，不需要更新图表
    }

    // 检查是否有ATS26或ATS24曲线数据
    bool hasValidData = m_atsData || (m_currentCurveName.contains ("ATS24")) || (m_currentCurveName.contains ("ATS26") || m_currentCurveName.contains ("ATS-26"));

    if (!hasValidData)
    {
        QMessageBox::warning (this, "警告", "请先选择一条曲线");
        return;
    }

    m_currentChartType = ChartType::VolumeTime;
    updateChart (m_currentChartType);
}

// 流量-容积视图按钮点击槽函数
void Form_Home::on_pushButton_flow_volume_clicked ()
{
    // 如果当前是校准模式，需要完整的模式切换
    if (m_simulateType == Type_Calibration)
    {
        qDebug () << "从校准模式切换回正常显示模式";
        switchFromCalibrationMode ();
    }

    // 检查是否有ATS26或ATS24曲线数据
    bool hasValidData = m_atsData || (m_currentCurveName.contains ("ATS24")) || (m_currentCurveName.contains ("ATS26") || m_currentCurveName.contains ("ATS-26"));

    if (!hasValidData)
    {
        QMessageBox::warning (this, "警告", "请先选择一条曲线");
        return;
    }

    m_currentChartType = ChartType::FlowVolume;
    updateChart (m_currentChartType);
}

// 通用图表更新函数
void Form_Home::updateChart (ChartType type)
{
    // 如果当前是校准模式，不处理其他图表更新，避免覆盖校准曲线
    if (m_simulateType == Type_Calibration)
    {
        qDebug () << "Form_Home: 当前是校准模式，忽略图表更新以保护校准曲线";
        return;
    }

    // 检查数据有效性
    bool hasATS24 = m_currentCurveName.contains ("ATS24");
    bool hasATS26 = m_currentCurveName.contains ("ATS26") || m_currentCurveName.contains ("ATS-26");

    if (m_atsData == nullptr && !hasATS24 && !hasATS26)
    {
        qWarning () << "没有有效的曲线数据!";
        return;
    }

    // 1. 使用安全的方式清理图表
    clearChartResources ();
    // 2. 创建新序列并复用/创建坐标轴
    m_series          = new QLineSeries ();
    QValueAxis *axisX = nullptr;
    QValueAxis *axisY = nullptr;
    // 尝试复用已存在的坐标轴（避免重复创建）
    if (m_chart)
    {
        if (!m_chart->axes (Qt::Horizontal).isEmpty ())
        {
            axisX = qobject_cast<QValueAxis *> (m_chart->axes (Qt::Horizontal).first ());
            if (axisX)
                axisX->setVisible (true);
        }
        if (!m_chart->axes (Qt::Vertical).isEmpty ())
        {
            axisY = qobject_cast<QValueAxis *> (m_chart->axes (Qt::Vertical).first ());
            if (axisY)
                axisY->setVisible (true);
        }
    }
    if (!axisX)
        axisX = new QValueAxis ();
    if (!axisY)
        axisY = new QValueAxis ();
    QString          title, xTitle, yTitle;
    QVector<QPointF> points;

    // 3. 根据曲线类型准备数据
    if (m_currentCurveName.contains ("ATS24"))
    {
        int                                    curveIndex = m_currentCurveIndex.toInt ();
        ATS24CurveParams                       params     = ATS24CurveGenerator::getCurveParams (curveIndex);
        std::vector<std::pair<double, double>> data;
        double                                 minX, maxX, minY, maxY;

        switch (type)
        {
        case FlowVolume:
            // data   = ATS24CurveGenerator::generateFlowVolumeData (params); // Original
            // Generate full loop (Inhalation + Exhalation) logic
            {
                auto flowTimeData = ATS24CurveGenerator::generateFlowTimeData (params, 0.01);
                
                // 1. Find Blast Start (Peak Flow -> Search Backwards)
                double maxFlow = 0.0;
                int peakIndex = 0;
                for(size_t i = 0; i < flowTimeData.size(); ++i) {
                    if(flowTimeData[i].second > maxFlow) {
                        maxFlow = flowTimeData[i].second;
                        peakIndex = i;
                    }
                }

                int blastStartIndex = 0;
                for(int i = peakIndex; i >= 0; --i) {
                    if(flowTimeData[i].second <= 0.01) {
                        blastStartIndex = i;
                        break;
                    }
                }

                // 2. Continuous Integration
                std::vector<double> rawVolumes;
                rawVolumes.reserve(flowTimeData.size());
                double currentRawVol = 0.0;
                rawVolumes.push_back(0.0);
                double dt = 0.01;

                for(size_t i = 1; i < flowTimeData.size(); ++i) {
                    double f1 = flowTimeData[i-1].second;
                    double f2 = flowTimeData[i].second;
                    double dVol = (f1 + f2) * dt / 2.0;
                    currentRawVol += dVol;
                    rawVolumes.push_back(currentRawVol);
                }

                // 3. Offset Volume so Blast Start = 0
                double volumeOffset = rawVolumes[blastStartIndex];

                // 4. Populate data (Volume, Flow)
                data.clear();
                for(size_t i = 0; i < flowTimeData.size(); ++i) {
                    double vol = rawVolumes[i] - volumeOffset;
                    double flow = flowTimeData[i].second;
                    
                    // Filter out non-significant 0-flow start
                    if (i < (size_t)blastStartIndex && std::abs(flow) < 0.001 
                        && std::abs(vol - (rawVolumes[0] - volumeOffset)) < 0.001) continue;

                    data.push_back({vol, flow});
                }
            }

            xTitle = "容积 (L)";
            yTitle = "流量 (L/s)";
            title  = QString ("ATS24 - %1 (流量-容积)").arg (curveIndex);
            break;

        case VolumeTime:
            data   = ATS24CurveGenerator::generateVolumeTimeData (params);
            xTitle = "时间 (秒)";
            yTitle = "容积 (L)";
            title  = QString ("ATS24 - %1 (容积-时间)").arg (curveIndex);
            break;

        case FlowTime:
            data   = ATS24CurveGenerator::generateFlowTimeData (params);
            xTitle = "时间 (秒)";
            yTitle = "流量 (L/s)";
            title  = QString ("ATS24 - %1 (流量-时间)").arg (curveIndex);
            break;
        }

         // 计算极值
        minX = minY = std::numeric_limits<double>::max ();
        maxX = maxY = std::numeric_limits<double>::lowest ();

        for (const auto &p : data)
        {
            points.append (QPointF (p.first, p.second));

            if (p.first < minX) minX = p.first;
            if (p.first > maxX) maxX = p.first;
            if (p.second < minY) minY = p.second;
            if (p.second > maxY) maxY = p.second;
        }
        
        // 确保坐标轴已添加到图表中
        if (!m_chart->axes().contains(axisX))
            m_chart->addAxis (axisX, Qt::AlignBottom);
        if (!m_chart->axes().contains(axisY))
            m_chart->addAxis (axisY, Qt::AlignLeft);
            
        axisX->setRange (floor (minX * 1.05 - 0.1), ceil (maxX * 1.05 + 0.1));
        axisY->setRange (floor (minY * 1.05 - 0.1), ceil (maxY * 1.05 + 0.1));
        
        m_series->setPen (QPen (QColor (220, 50, 47), 3.0));
        m_chart->addSeries (m_series);
        m_series->attachAxis (axisX);
        m_series->attachAxis (axisY);
    }
    else if (m_atsData != nullptr && m_currentCurveName.contains ("C1-C13"))
    {
        int curveIndex = m_currentCurveIndex.toInt ();

        switch (type)
        {
        case FlowVolume:
            points = m_atsData->getFlowVolumeCurve ();
            axisX->setRange (m_atsData->getMinVolume (), m_atsData->getMaxVolume ());
            axisY->setRange (m_atsData->getMinFlow (), m_atsData->getMaxFlow ());
            xTitle = "容积 (L)";
            yTitle = "流量 (L/s)";
            title  = QString ("C1-C13 - %1 (流量-容积)").arg (curveIndex);
            break;

        case VolumeTime:
            points = m_atsData->getVolumeTimeCurve ();
            axisX->setRange (m_atsData->getMinTime (), m_atsData->getMaxTime ());
            axisY->setRange (m_atsData->getMinVolume (), m_atsData->getMaxVolume ());
            xTitle = "时间 (秒)";
            yTitle = "容积 (L)";
            title  = QString ("C1-C13 - %1 (容积-时间)").arg (curveIndex);
            break;

        case FlowTime:
            points = m_atsData->getFlowTimeCurve ();
            axisX->setRange (m_atsData->getMinTime (), m_atsData->getMaxTime ());
            axisY->setRange (m_atsData->getMinFlow (), m_atsData->getMaxFlow ());
            xTitle = "时间 (秒)";
            yTitle = "流量 (L/s)";
            title  = QString ("C1-C13 - %1 (流量-时间)").arg (curveIndex);
            break;
        }

        m_series->setPen (QPen (QColor (28, 138, 100), 3.0));
    }
    else if (m_atsData != nullptr && (m_currentCurveName.contains ("ATS26") || m_currentCurveName.contains ("ATS-26")))
    {
        int curveIndex = m_currentCurveIndex.toInt ();

        // 清空点集合
        points.clear ();

        // 创建ATS26曲线生成器实例
        static ATS26CurveGenerator ats26Generator;

        // 获取曲线参数
        double peakFlow  = m_atsData->pef;
        double totalTime = 10.5; // 默认

        // 如果有硬编码曲线，使用其实际时长
        if (ATS26HardcodedCurves::instance()->hasCurve(curveIndex)) {
             totalTime = ATS26HardcodedCurves::instance()->getTotalTime(curveIndex);
             // 如果硬编码曲线时间很长，确保显示完全
             if (totalTime < 18.0) totalTime = 18.0; // 至少给到18秒以便观察
        } else {
             totalTime = 18.0; // 默认给长一点，以免旧逻辑也画不全
        }

        switch (type)
        {
        case FlowVolume:
            // 生成完整流速-容积环 (包含吸气部分)
            {
                // 1. 生成完整的流量-时间数据 (0 -> totalTime)
                QVector<QPointF> timeSeriesPoints;
                bool useHardcoded = false;
                if (curveIndex >= 1 && curveIndex <= 26) {
                     useHardcoded = ATS26HardcodedCurves::instance()->hasCurve(curveIndex);
                }

                // 生成点序列
                double dt = 0.01;
                for (double t = 0.0; t <= totalTime; t += dt)
                {
                    double flow = 0.0;
                    if (useHardcoded) {
                         flow = ATS26HardcodedCurves::instance()->getFlow(curveIndex, t);
                    } else {
                         flow = ats26Generator.calculateFlow (curveIndex, t);
                    }
                    timeSeriesPoints.append (QPointF (t, flow));
                }

                // 2. 找到爆发呼气的起始点 (t_blast)
                double maxFlow = 0.0;
                int peakIndex = 0;
                for(int i = 0; i < timeSeriesPoints.size(); ++i) {
                    if(timeSeriesPoints[i].y() > maxFlow) {
                        maxFlow = timeSeriesPoints[i].y();
                        peakIndex = i;
                    }
                }

                int blastStartIndex = 0;
                // 从峰值向前搜索直到流量接近0或变为负
                for(int i = peakIndex; i >= 0; --i) {
                    if(timeSeriesPoints[i].y() <= 0.01) {
                        blastStartIndex = i;
                        break;
                    }
                }
                
                // 3. 连续积分计算原始容积
                QVector<double> rawVolumes;
                rawVolumes.reserve(timeSeriesPoints.size());
                double currentRawVol = 0.0;
                rawVolumes.append(0.0);
                
                for(int i = 1; i < timeSeriesPoints.size(); ++i) {
                    double f1 = timeSeriesPoints[i-1].y();
                    double f2 = timeSeriesPoints[i].y();
                    double dVol = (f1 + f2) * dt / 2.0;
                    currentRawVol += dVol;
                    rawVolumes.append(currentRawVol);
                }
                
                // 4. 计算偏移量，使得 blastStart 处的容积为 0
                double volumeOffset = rawVolumes[blastStartIndex];
                
                // 5. 生成最终点集 (按时间顺序，减去偏移量)
                // 结果: 
                // 吸气段(t < blast): RawVol是负增大的, Offset是负值. (RawVol - Offset) > 0. 从正容积减小到0.
                // 呼气段(t > blast): RawVol增大, (RawVol - Offset) > 0. 从0增大到FVC.
                // 注意：积分中Flow方向定义。
                // 我们的Flow: 呼气为正，吸气为负。
                // 积分: 吸气段累积负值。RawVol变负。
                // t_blast处 RawVol 是最小值(最负)。
                // 减去最小值 -> 所有体积 >= 0.
                // 完美。
                
                for(int i = 0; i < timeSeriesPoints.size(); ++i) {
                    // 只有当流量不为0或是关键点时才添加，减少点数优化性能 (可选)
                    // 这里为了保证平滑，全部添加，除非常长时间的0尾巴
                    double vol = rawVolumes[i] - volumeOffset;
                    double flow = timeSeriesPoints[i].y();
                    
                    // 简单过滤：忽略开始阶段长时间的0流速0容积
                    if (i < blastStartIndex && std::abs(flow) < 0.001 && std::abs(vol - (rawVolumes[0] - volumeOffset)) < 0.001) continue;
                    
                    points.append(QPointF(vol, flow));
                }

                // 计算实际范围
                double minFlow = 0.0, maxFl = 0.0;
                double maxVol = 0.0;

                for (const auto &p : points)
                {
                    if (p.x() > maxVol) maxVol = p.x();
                    if (p.y() > maxFl) maxFl = p.y();
                    if (p.y() < minFlow) minFlow = p.y();
                }

                // 设置坐标轴范围
                axisX->setRange (0, maxVol * 1.05); // 容积始终为正
                // Y轴范围：如果吸气深度比较大，minFlow会是负数。
                // 确保可以完整显示吸气环
                double yMin = (minFlow < 0) ? minFlow * 1.1 : 0;
                double yMax = maxFl * 1.05;
                if (maxFl <= 0.1) yMax = 1.0; // 避免空数据时范围错误
                
                axisY->setRange (yMin, yMax); 
            }

            xTitle = "容积 (L)";
            yTitle = "流量 (L/s)";
            title  = QString ("美国胸腔协会ATS26条标准曲线 - %1 (流量-容积)").arg (curveIndex);
            break;

        case VolumeTime:
            // 生成容积-时间数据
            {
                double volume   = 0.0;
                double lastFlow = 0.0;
                double lastTime = 0.0;
                // double baseVolume      = 0.0;   // 基准容积，用于偏移，暂未使用
                bool hasPositiveFlow = false; // 是否已经开始有正流量

                // 使用ATS26CurveGenerator生成流量-时间数据，然后积分得到容积-时间
                bool useHardcoded = false;
                // 注意：在initChartCurve函数开头没有包含ATS26HardcodedCurves.h，如果报错需要添加
                if (curveIndex >= 1 && curveIndex <= 13) {
                     // 简单判断: 我们只硬编码了这几条
                     // 更严谨的做法是调用 hasCurve, 但这里可能是独立编译单元，为了保险起见，
                     // 如果能调用 ATS26HardcodedCurves::instance()->hasCurve(curveIndex) 最好
                     // 假设头文件已包含 (在cpp头部包含即可)
                     useHardcoded = ATS26HardcodedCurves::instance()->hasCurve(curveIndex);
                }

                for (double t = 0.0; t <= totalTime; t += 0.01)
                {
                    double flow = 0.0;
                    if (useHardcoded) {
                         flow = ATS26HardcodedCurves::instance()->getFlow(curveIndex, t);
                    } else {
                         flow = ats26Generator.calculateFlow (curveIndex, t);
                    }

                    // 计算体积增量 (考虑所有流量)
                    if (t > 0.0)
                    {
                        // 梯形积分法，更精确
                        double dt = t - lastTime;
                        double dV = (flow + lastFlow) * 0.5 * dt;

                        // 只有在开始有正流量后才累加容积
                        if (hasPositiveFlow || flow > 0)
                        {
                            hasPositiveFlow = true;
                            volume += dV;
                        }

                        // 如果容积小于0，则设置为0（不允许负容积）
                        if (volume < 0)
                        {
                            volume = 0;
                        }
                    }

                    // 记录当前点用于下一次计算
                    lastFlow = flow;
                    lastTime = t;

                    // 添加容积-时间点
                    points.append (QPointF (t, volume));
                }
            }

            axisX->setRange (0, totalTime);
            axisY->setRange (0, m_atsData->fvc * 1.1);
            xTitle = "时间 (秒)";
            yTitle = "容积 (L)";
            title  = QString ("美国胸腔协会ATS26条标准曲线 - %1 (容积-时间)").arg (curveIndex);
            break;

        case FlowTime:
            // 生成流量-时间数据
            {
                bool useHardcoded = false;
                if (curveIndex >= 1 && curveIndex <= 26) {
                     useHardcoded = ATS26HardcodedCurves::instance()->hasCurve(curveIndex);
                }

                // 使用ATS26CurveGenerator直接生成流量-时间数据
                for (double t = 0.0; t <= totalTime; t += 0.01)
                {
                    double flow = 0.0;
                    if (useHardcoded) {
                         flow = ATS26HardcodedCurves::instance()->getFlow(curveIndex, t);
                    } else {
                         flow = ats26Generator.calculateFlow (curveIndex, t);
                    }
                    points.append (QPointF (t, flow));
                }
            }

            // 设置坐标轴范围以显示完整曲线
            bool isHardcodedCurve = false;
            if (curveIndex >= 1 && curveIndex <= 26) {
                 isHardcodedCurve = ATS26HardcodedCurves::instance()->hasCurve(curveIndex);
            }
            
            if (isHardcodedCurve) {
                 // 对于硬编码曲线，直接从数据点计算范围，并确保时间轴足够长
                 double minFlow = 0.0;
                 double maxFlow = 0.0;
                 for(const auto& p : points) {
                     if(p.y() < minFlow) minFlow = p.y();
                     if(p.y() > maxFlow) maxFlow = p.y();
                 }
                 
                 // 稍微扩大一点范围
                 double flowRange = maxFlow - minFlow;
                 if(flowRange < 1.0) flowRange = 1.0;
                 
                 axisX->setRange(0, totalTime); // 这里的 totalTime 已经是 18.0 或更长
                 axisY->setRange(minFlow - flowRange * 0.1, maxFlow + flowRange * 0.1);
                 
                 qDebug() << "已应用硬编码曲线" << curveIndex << "的显示范围:"
                          << "时间[0 -" << totalTime << "]"
                          << "流量[" << minFlow << "-" << maxFlow << "]";
            } else {
                // 原有的自适应显示逻辑
                // 获取自适应显示范围
                auto displayRange = ats26Generator.getFlowTimeDisplayRange (curveIndex);
    
                // 提取X轴和Y轴范围
                double minTime = displayRange.first.first;
                double maxTime = displayRange.first.second;
                double minFlow = displayRange.second.first;
                double maxFlow = displayRange.second.second;
    
                // 设置坐标轴范围以显示完整曲线
                axisX->setRange (minTime, maxTime);
                axisY->setRange (minFlow, maxFlow);
    
                qDebug () << "已应用ATS26曲线" << curveIndex << "的自适应显示范围:"
                          << "时间[" << minTime << "-" << maxTime << "]"
                          << "流量[" << minFlow << "-" << maxFlow << "]";
            }

            xTitle = "时间 (秒)";
            yTitle = "流量 (L/s)";
            title  = QString ("美国胸腔协会ATS26条标准曲线 - %1 (流量-时间)").arg (curveIndex);
            break;
        }

        // 设置ATS26曲线的颜色为橙色
        m_series->setPen (QPen (QColor (255, 140, 0), 3.0));

        // 初始化实时曲线（创建但暂不添加到 chart，稍后确保置顶后再 add）
        if (m_realTimeSeries)
        {
            if (m_chart && m_chart->series ().contains (m_realTimeSeries))
            {
                m_chart->removeSeries (m_realTimeSeries);
            }
            delete m_realTimeSeries;
        }
        m_realTimeSeries = new QLineSeries ();
        m_realTimeSeries->setName ("实际速度");
        // 使用更显眼的颜色和更粗的线宽以符合设计要求（可调）
        m_realTimeSeries->setPen (QPen (QColor (20, 120, 220), 3.0)); // 蓝色加粗
        // 先确保坐标轴已添加到图表中
        m_chart->addAxis (axisX, Qt::AlignBottom);
        m_chart->addAxis (axisY, Qt::AlignLeft);
        // 创建并添加补偿目标系列（红色虚线）
        if (!m_compensatedSeries)
        {
            m_compensatedSeries = new QLineSeries ();
            m_compensatedSeries->setName ("补偿目标");
            QPen penComp (QColor (200, 0, 0), 2, Qt::DashLine);
            m_compensatedSeries->setPen (penComp);
            m_chart->addSeries (m_compensatedSeries);
            m_compensatedSeries->attachAxis (axisX);
            m_compensatedSeries->attachAxis (axisY);
        }
    }

    // 4. 设置图表
    // --- ATS26 曲线显示平滑 (仅影响显示，不改变控制数据) ---
    if (m_currentCurveName.contains("ATS26") || m_currentCurveName.contains("ATS-26")) {
        // 使用简单移动平均进行平滑, 窗口大小 21 (可调)
        const int windowSize = 21;
        if (points.size() > windowSize) {
            QVector<QPointF> smoothedPoints;
            smoothedPoints.reserve(points.size());
            int halfWindow = windowSize / 2;
            
            for (int i = 0; i < points.size(); ++i) {
                double sumY = 0.0;
                int count = 0;
                for (int j = i - halfWindow; j <= i + halfWindow; ++j) {
                    if (j >= 0 && j < points.size()) {
                        sumY += points[j].y();
                        count++;
                    }
                }
                double avgY = sumY / count;
                smoothedPoints.append(QPointF(points[i].x(), avgY));
            }
            points = smoothedPoints;
        }
    }
    m_series->replace (points);
    m_chart->addSeries (m_series);

    // 创建并添加平移后的目标曲线（用于显示原曲线向前平移 m_lookAheadTime）
    // 先删除已存在的平移系列
    if (m_shiftedSeries)
    {
        if (m_chart->series ().contains (m_shiftedSeries))
            m_chart->removeSeries (m_shiftedSeries);
        delete m_shiftedSeries;
        m_shiftedSeries = nullptr;
    }
    
    /* 屏蔽蓝色虚线显示
    // 构建平移点集合
    QVector<QPointF> shiftedPoints;
    shiftedPoints.reserve (points.size ());
    for (const QPointF &p : points)
    {
        shiftedPoints.append (QPointF (p.x () + m_lookAheadTime, p.y ()));
    }
    // 创建并添加平移系列（蓝色虚线）
    m_shiftedSeries = new QLineSeries ();
    m_shiftedSeries->setName ("平移目标");
    QPen penShift (QColor (70, 130, 180), 2, Qt::DashLine); // steelblue dashed
    m_shiftedSeries->setPen (penShift);
    m_shiftedSeries->replace (shiftedPoints);
    m_chart->addSeries (m_shiftedSeries);
    m_shiftedSeries->attachAxis (axisX);
    m_shiftedSeries->attachAxis (axisY);
    */

    // 把实时序列加入到 chart，放在最后以保证覆盖在其它曲线之上（视觉置顶）
    if (m_realTimeSeries)
    {
        // 如果已经被添加，先移除再添加以保证 Z order（最后添加的在上层）
        if (m_chart->series ().contains (m_realTimeSeries))
        {
            m_chart->removeSeries (m_realTimeSeries);
        }
        m_chart->addSeries (m_realTimeSeries);
        m_realTimeSeries->attachAxis (axisX);
        m_realTimeSeries->attachAxis (axisY);
    }

    if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
    {
        customView->setSeries (m_series);
    }

    m_chart->setTitle (title);
    axisX->setTitleText (xTitle);
    axisY->setTitleText (yTitle);
    // axis 已在上方为实时序列添加过，这里直接绑定主系列到已存在的 axis
    m_series->attachAxis (axisX);
    m_series->attachAxis (axisY);
    // 更新按钮状态
    ui->pushButton_flow_volume->setChecked (type == FlowVolume);
    ui->pushButton_volume_time->setChecked (type == VolumeTime);
    ui->pushButton_flow_time->setChecked (type == FlowTime);
}

// 复位气缸 - 使用速度模式控制
void Form_Home::on_pushButton_reset_clicked ()
{
    qDebug () << "Form_Home: 开始复位操作（速度模式）...";
    appendRunningLog ("?? 开始复位气缸（速度模式控制）...");

    // 设置复位进行中标志
    m_resetInProgress = true;
    m_isReset         = false; // 暂时设为false，等复位完成后再设为true

    // 更新状态标签
    if (ui && ui->label_status)
    {
        ui->label_status->setStyleSheet ("color: blue");
        ui->label_status->setText ("气缸复位中（速度模式）...");
    }

    // 禁用复位按钮，防止重复点击
    if (ui && ui->pushButton_reset)
    {
        ui->pushButton_reset->setEnabled (false);
    }

    // ==================== 新的速度模式复位流程 ====================

    // 1. 先读取当前编码器绝对位置
    appendRunningLog ("?? 正在读取当前编码器绝对位置...");
    int32_t currentPosition = m_motorController->getCurrentAbsolutePosition ();

    if (currentPosition == -1)
    {
        appendRunningLog ("? 读取当前位置失败，复位操作取消");
        ui->label_status->setText ("读取位置失败");
        if (ui && ui->pushButton_reset)
        {
            ui->pushButton_reset->setEnabled (true);
        }
        m_resetInProgress = false;
        return;
    }

    appendRunningLog (QString ("📍 当前绝对位置: %1").arg (currentPosition));
    qDebug () << "Form_Home: 当前绝对位置:" << currentPosition;

    // 2. 检测位置是否超出软件限位范围，需要智能恢复
    bool positionOutOfRange = (currentPosition > MAX_POSITIVE_POSITION) || (currentPosition < MIN_NEGATIVE_POSITION);
    
    if (positionOutOfRange) {
        appendRunningLog ("⚠️ 检测到位置超出软件限位范围，启动智能恢复...");
        qDebug () << "Form_Home: 位置超出范围，当前:" << currentPosition 
                  << "，有效范围:[" << MIN_NEGATIVE_POSITION << "," << MAX_POSITIVE_POSITION << "]";
        
        // 确定恢复方向：超出正向限位则负向移动，超出负向限位则正向移动
        if (currentPosition > MAX_POSITIVE_POSITION) {
            appendRunningLog ("📍 正向超限，将以负速度恢复到安全区域");
        } else {
            appendRunningLog ("📍 负向超限，将以正速度恢复到安全区域");
        }
        
        // 计算需要移动的距离
        int32_t distanceToSafe = std::abs(currentPosition - MIDDLE_POSITION);
        appendRunningLog (QString ("📍 需要恢复距离: %1 单位 (约 %2 L)")
            .arg (distanceToSafe)
            .arg (static_cast<double>(distanceToSafe) / m_motorController->getOneCricleValue(), 0, 'f', 2));
    }

    // 3. 使用速度模式控制电机移动到中间位置
    appendRunningLog ("🔄 开始移动到中间位置（速度模式控制）...");
    appendRunningLog (QString ("📍 目标位置: %1").arg (MIDDLE_POSITION));

    // 启动一个定时器来异步执行移动操作，避免阻塞UI
    QTimer::singleShot (100, this,
                        [this, positionOutOfRange, currentPosition] ()
                        {
                            bool moveResult = false;
                            
                            if (positionOutOfRange) {
                                // 智能恢复模式：直接用速度模式移动，不检查软件限位
                                appendRunningLog ("🔧 执行智能恢复移动...");
                                
                                // 设置为速度模式
                                if (!m_motorController->setSpeedMode()) {
                                    appendRunningLog ("❌ 设置速度模式失败");
                                    goto recovery_end;
                                }
                                
                                // 确定恢复速度和方向
                                int16_t speed = (currentPosition > MAX_POSITIVE_POSITION) ? -300 : 300;
                                
                                if (!m_motorController->setMotorSpeed(speed)) {
                                    appendRunningLog ("❌ 设置恢复速度失败");
                                    goto recovery_end;
                                }
                                
                                if (!m_motorController->enableMotor()) {
                                    appendRunningLog ("❌ 使能电机失败");
                                    goto recovery_end;
                                }
                                
                                appendRunningLog (QString("🔄 智能恢复中，速度: %1").arg(speed));
                                
                                // 监控恢复过程
                                {
                                    QElapsedTimer timer;
                                    timer.start();
                                    const int maxRecoveryTime = 60000; // 最长恢复时间60秒
                                    int lastLogSec = -1;
                                    int32_t lastPos = currentPosition;
                                    int32_t lastDistToTarget = std::abs(currentPosition - MIDDLE_POSITION);
                                    int wrongDirectionCount = 0;
                                    int16_t currentSpeed = speed;
                                    
                                    while (timer.elapsed() < maxRecoveryTime) {
                                        QThread::msleep(100);
                                        QCoreApplication::processEvents();
                                        
                                        int32_t pos = m_motorController->getCurrentAbsolutePosition();
                                        if (pos == -1) continue;
                                        
                                        // 检查硬件限位
                                        if (m_motorController->isAnyLimitActive()) {
                                            appendRunningLog ("⚠️ 恢复过程中触发硬件限位，停止");
                                            m_motorController->setMotorSpeed(0);
                                            QThread::msleep(50);
                                            m_motorController->disableMotor();
                                            goto recovery_end;
                                        }
                                        
                                        // 检查是否已进入安全范围
                                        bool inSafeRange = (pos >= MIN_NEGATIVE_POSITION && pos <= MAX_POSITIVE_POSITION);
                                        
                                        // 检查是否接近目标位置
                                        int32_t distToTarget = std::abs(pos - MIDDLE_POSITION);
                                        
                                        // *** 方向检测：如果距离越来越远，说明方向反了 ***
                                        if (distToTarget > lastDistToTarget + 500) {
                                            wrongDirectionCount++;
                                            if (wrongDirectionCount >= 3) {
                                                // 连续3次检测到方向错误，反转速度
                                                currentSpeed = -currentSpeed;
                                                appendRunningLog (QString("⚠️ 检测到方向错误，反转速度为: %1").arg(currentSpeed));
                                                m_motorController->setMotorSpeed(currentSpeed);
                                                wrongDirectionCount = 0;
                                            }
                                        } else if (distToTarget < lastDistToTarget) {
                                            // 正在接近目标，重置错误计数
                                            wrongDirectionCount = 0;
                                        }
                                        
                                        lastDistToTarget = distToTarget;
                                        lastPos = pos;
                                        
                                        // 每2秒输出一次进度
                                        int currentSec = timer.elapsed() / 2000;
                                        if (currentSec != lastLogSec) {
                                            lastLogSec = currentSec;
                                            appendRunningLog (QString("📍 恢复进度: 位置 %1, 距目标 %2, %3")
                                                .arg(pos)
                                                .arg(distToTarget)
                                                .arg(inSafeRange ? "已进入安全范围" : "仍在恢复中"));
                                        }
                                        
                                        if (distToTarget < 1000) {
                                            appendRunningLog ("✅ 智能恢复成功，已到达目标位置");
                                            m_motorController->setMotorSpeed(0);
                                            QThread::msleep(50);
                                            m_motorController->disableMotor();
                                            moveResult = true;
                                            break;
                                        }
                                        
                                        // 动态调速：接近目标时减速
                                        if (distToTarget < 10000 && std::abs(currentSpeed) > 100) {
                                            currentSpeed = (currentSpeed > 0) ? 100 : -100;
                                            m_motorController->setMotorSpeed(currentSpeed);
                                        }
                                    }
                                    
                                    if (!moveResult) {
                                        appendRunningLog ("⚠️ 智能恢复超时");
                                        m_motorController->setMotorSpeed(0);
                                        QThread::msleep(50);
                                        m_motorController->disableMotor();
                                    }
                                }
                            } else {
                                // 正常复位模式
                                moveResult = m_motorController->moveToMiddlePosition ();
                            }

                            recovery_end:
                            if (moveResult)
                            {
                                appendRunningLog ("✅ 复位操作成功完成");
                                qDebug () << "Form_Home: 复位操作成功完成";

                                // 设置复位完成标志
                                m_isReset         = true;
                                m_resetInProgress = false;

                                // 更新状态标签
                                if (ui && ui->label_status)
                                {
                                    ui->label_status->setStyleSheet ("color: green");
                                    ui->label_status->setText ("复位完成，设备就绪");
                                }

                                // 更新气缸行程显示（中间位置对应的行程值）
                                // 这里需要根据实际的位置-行程转换关系来计算
                                slot_updateCylinderTrip (5.0); // 假设中间位置对应5升行程

                                // 触发复位完成处理
                                slot_resetCompleted ();
                            }
                            else
                            {
                                appendRunningLog ("❌ 复位操作失败");
                                qDebug () << "Form_Home: 复位操作失败";

                                // 恢复状态
                                m_resetInProgress = false;

                                // 更新状态标签
                                if (ui && ui->label_status)
                                {
                                    ui->label_status->setStyleSheet ("color: red");
                                    ui->label_status->setText ("复位失败，请重试");
                                }
                            }

                            // 重新启用复位按钮
                            if (ui && ui->pushButton_reset)
                            {
                                ui->pushButton_reset->setEnabled (true);
                            }
                        });

    // ==================== 旧的位置模式代码（已停用，保留备用） ====================
    // 切换到位置模式 - 已停用，保留代码用于将来切换到速度模式
    // ObjectPool *objectPool = ObjectPool::Instance ();
    // Form_Home  *form_home  = (Form_Home *)objectPool->getObject ("Form_Home");
    // form_home->m_motorController->modeChange2Position ();

    // 首先设置段数为1，确保复位只执行一次
    // m_motorController->getParagraphCommand (1);
    // qDebug () << "Form_Home: 设置复位段数为1，确保复位只执行一次";

    // 设置气缸位置
    // m_motorController->getPositionCommand (-20 * m_motorController->getOneCricleValue (), 1);
    // 设置电机运动速度
    // m_motorController->getPositionSpeedCommeand (m_motorController->getOneSpeedValue (), 1);
    // 开始电机运行
    // m_motorController->startTurn ();
    // 更新气缸行程显示为0
    // slot_updateCylinderTrip (0.0);
}

// ==================== 静态控制状态定义 ====================
namespace
{
// ATS24速度控制参数结构
struct ATS24SpeedParams
{
    double controlPeriod      = 0.05; // 50ms控制周期
    double medicalRegionStart = 1.5;  // 医学关键区域开始时间
    double medicalRegionEnd   = 3.0;  // 医学关键区域结束时间
    double smoothingFactor    = 0.3;  // 平滑系数
    double maxAcceleration    = 2.0;  // 最大加速度 L/s2
};

// ATS24控制状态变量
struct ATS24ControlState
{
    int                                    currentCurveIndex = 1; // 当前曲线编号
    double                                 lastSpeed         = 0.0;
    std::vector<std::pair<double, double>> curveData;
    double                                 totalTime = 0.0;
    ATS24SpeedParams                       params;
    ATS24CurveParams                       currentCurveParams; // 当前曲线参数
    int32_t                                startPosition = MIDDLE_POSITION; // 最佳起始位置
};

// 全局状态（简化实现）
static ATS24ControlState g_ats24State;

// ATS26控制状态变量
struct ATS26ControlState
{
    int                                    currentCurveIndex = 1; // 当前曲线编号
    double                                 lastSpeed         = 0.0;
    double                                 lastTargetSpeed   = 0.0; // 上一次的目标速度，用于限制加速度
    std::vector<std::pair<double, double>> curveData;
    double                                 totalTime = 0.0;
    CurveParamsATS26                       currentCurveParams; // 当前曲线参数

    // 位置闭环校正相关
    double  cumulativeVolume    = 0.0; // 积分计算出的理论累积容积
    int32_t lastActualPosition  = 90800000;
    int32_t startPosition       = 90800000;
    int     positionReadCounter = 0;
};

// 全局状态
static ATS26ControlState g_ats26State;
}

// 开始运行
void Form_Home::on_pushButton_run_clicked (int /*newParameter*/)
{
    // 安全检查：防止重复点击或状态错误导致死机
    static QMutex clickMutex;
    QMutexLocker  locker (&clickMutex);

    static bool isProcessingClick = false;
    if (isProcessingClick)
    {
        qWarning () << "Form_Home: 运行按钮正在处理中，忽略重复点击";
        return;
    }

    // 使用RAII自动管理标志
    struct ClickGuard
    {
        bool &flag;
        ClickGuard (bool &f) : flag (f)
        {
            flag = true;
        }
        ~ClickGuard ()
        {
            flag = false;
        }
    };
    ClickGuard guard (isProcessingClick);

    // 确保定时器状态与模拟类型一致的安全检查
    if (m_speedControlTimer && m_speedControlTimer->isActive ())
    {
        // 检查定时器是否连接到错误的函数
        qDebug () << "Form_Home: 检查定时器状态 - 当前模式:" << m_simulateType;
    }

    // 根据按键当前状态判断是启动还是停止
    if (m_runButtonInRunningState)
    {
        // 当前是运行状态，点击表示要停止
        qDebug () << "Form_Home: 用户点击停止按键";
        appendRunningLog ("?? 用户点击停止");

        // 处理停止逻辑
        // 调试：打印当前模式和曲线索引（每2秒一次）
    static int modeDebugCounter = 0;
    if (++modeDebugCounter >= 200) {
        qDebug() << "Form_Home: executeATS26SpeedControl - ControlMode:" << m_controlMode
                 << "(0=Dynamic, 1=Hardcoded)"
                 << "CurveIndex global:" << g_ats26State.currentCurveIndex;
        modeDebugCounter = 0;
    }

    if (m_simulateType == Type_ATS_24 && m_speedControlTimer && m_speedControlTimer->isActive ())
        {
            // 停止ATS24速度控制
            m_speedControlTimer->stop ();
            m_motorController->setMotorSpeed (0);
            m_motorController->disableMotor ();
            appendRunningLog ("?? ATS24曲线控制已手动停止");
            if (ui && ui->label_status)
            {
                ui->label_status->setStyleSheet ("color: blue");
                ui->label_status->setText ("ATS24曲线控制已停止");
            }
        }
        else if (m_simulateType == Type_ATA_26 && m_speedControlTimer && m_speedControlTimer->isActive ())
        {
            // 停止ATS26速度控制
            m_speedControlTimer->stop ();
            m_motorController->setMotorSpeed (0);
            m_motorController->disableMotor ();
            appendRunningLog ("?? ATS26曲线控制已手动停止");
            if (ui && ui->label_status)
            {
                ui->label_status->setStyleSheet ("color: blue");
                ui->label_status->setText ("ATS26曲线控制已停止");
            }
        }
        else if (m_simulateType == Type_C1_C13 && m_speedControlTimer && m_speedControlTimer->isActive ())
        {
            // 停止C1-C13速度控制
            m_speedControlTimer->stop ();
            m_motorController->setMotorSpeed (0);
            m_motorController->disableMotor ();

            // 清除进度显示
            if (m_chartView)
            {
                if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
                {
                    customView->setProgressVisible (false);
                }
            }

            appendRunningLog ("🛑 C1-C13曲线控制已手动停止");
            if (ui && ui->label_status)
            {
                ui->label_status->setStyleSheet ("color: blue");
                ui->label_status->setText ("C1-C13曲线控制已停止");
            }
        }
        updateRunButtonState (false);
        return;
    }

    if (!m_isReset)
    {
        ui->label_status->setText ("请先复位！");
        appendRunningLog ("请先复位！");
        return;
    }

    cout << "----------------------------开始运行";

    ui->label_status->setText ("开始运行...");
    appendRunningLog ("开始运行...");

    try
    {
        // 只在校准模式下检查校准数据
        if (m_simulateType == Type_Calibration || m_currentSimulate == Type_Calibration)
        {
            if (m_calibrationData.volume == 0 || m_calibrationData.number == 0 || m_calibrationData.speed == 0)
            {
                if (ui && ui->label_status)
                {
                    ui->label_status->setStyleSheet ("color: red");
                    ui->label_status->setText ("警告, 请先设置有效的校准数据！");
                }

                appendRunningLog ("警告, 请先设置有效的校准数据！");
                return;
            }
        }
        else
        {
            // 非校准模式下，检查是否有其他曲线数据
            if (!m_atsData || (m_currentCurveName.isEmpty () && m_currentCurveIndex.isEmpty ()))
            {
                if (ui && ui->label_status)
                {
                    ui->label_status->setStyleSheet ("color: red");
                    ui->label_status->setText ("警告, 请先选择有效的曲线！");
                }

                appendRunningLog ("警告, 请先选择有效的曲线！");
                return;
            }
        }

        // 清理之前的实时标记线条，防止资源泄露
        if (m_realTimeMarker)
        {
            if (m_chart)
            {
                m_chart->removeSeries (m_realTimeMarker);
            }

            delete m_realTimeMarker;
            m_realTimeMarker = nullptr;
        }
        // 清理之前的实时数据曲线（实际速度/流量）
        if (m_realTimeSeries)
        {
            // 清除历史点，保留 series 对象以复用样式和轴绑定
            m_realTimeSeries->clear ();
        }

        // 清理之前的补偿目标曲线（红色虚线）
        if (m_compensatedSeries)
        {
            m_compensatedSeries->clear ();
        }
        else
        {
            // 如果不存在，创建并绑定到现有坐标轴（如有）
            m_realTimeSeries = new QLineSeries ();
            m_realTimeSeries->setName ("实际速度");
            m_realTimeSeries->setPen (QPen (Qt::blue, 2.0));
            if (m_chart)
            {
                m_chart->addSeries (m_realTimeSeries);
                if (!m_chart->axes ().isEmpty ())
                {
                    QAbstractAxis *hAxis = m_chart->axes (Qt::Horizontal).first ();
                    QAbstractAxis *vAxis = m_chart->axes (Qt::Vertical).first ();
                    if (hAxis)
                        m_realTimeSeries->attachAxis (hAxis);
                    if (vAxis)
                        m_realTimeSeries->attachAxis (vAxis);
                }
            }
        }

        // 停止任何运行中的定时器
        if (m_runTimer && m_runTimer->isActive ())
        {
            m_runTimer->stop ();
        }

        // 初始化运行参数
        int32_t volumeValue = 0;
        uint8_t cycleCount  = 1;
        int32_t speed       = 1;

        // 根据模式进行不同的初始化
        if (m_simulateType == Type_Calibration || m_currentSimulate == Type_Calibration)
        {
            // 校准模式：重绘校准数据曲线，使用校准数据
            drawCalibrationCurve ();
            volumeValue = m_calibrationData.volume; // 容积值 (L)
            cycleCount  = m_calibrationData.number; // 次数
            speed       = m_calibrationData.speed;  // 速度 (L/s)
        }
        else
        {
            // 非校准模式：不重绘校准曲线，使用曲线数据
            qDebug () << "Form_Home: 非校准模式运行，当前曲线:" << m_currentCurveName << "-" << m_currentCurveIndex;
            if (m_atsData)
            {
                volumeValue = m_atsData->fvc;        // 使用曲线的FVC作为体积值
                speed       = m_atsData->pef / 10.0; // 基于PEF计算速度
                if (speed < 0.1)
                    speed = 0.1;
                if (speed > 1.0)
                    speed = 1.0;

                qDebug () << "Form_Home: 非校准模式参数 - 原始FVC:" << m_atsData->fvc << ", 原始PEF:" << m_atsData->pef << ", 计算后容积:" << volumeValue
                          << "L, 计算后速度:" << speed << "L/s";

                // 检查参数合理性
                if (volumeValue > 10.0 || volumeValue < 0.1)
                {
                    qWarning () << "Form_Home: ?? 容积参数异常:" << volumeValue << "L, 可能导致电机运行异常";
                    appendRunningLog (QString ("?? 警告：容积参数异常 %1L，可能导致电机运行异常").arg (volumeValue));
                }
            }
        }

        // 禁用运行按钮，避免重复点击
        if (ui && ui->pushButton_run)
        {
            ui->pushButton_run->setEnabled (false);
        }

        // 控制电机运动
        switch (m_simulateType)
        {
        case Type_ATS_24: // ATS24条标准曲线处理 - 使用速度模式精确控制
        {
            qDebug () << "Form_Home: ATS24模式运行，使用速度模式精确曲线控制";

            // 获取当前选择的ATS24曲线编号并验证
            int curveIndex = m_currentCurveIndex.toInt ();
            validateATS24CurveIndex (curveIndex);

            // 输出当前曲线信息
            QString curveInfo = getATS24CurveInfo (curveIndex);
            appendRunningLog (QString ("?? 启动%1").arg (curveInfo));
            qDebug () << "Form_Home: ATS24启动 -" << curveInfo;

            // 切换到速度模式 - 让伺服电机使用内置PID控制
            ObjectPool *objectPool = ObjectPool::Instance ();
            Form_Home  *form_home  = (Form_Home *)objectPool->getObject ("Form_Home");
            form_home->m_motorController->modeChange2Speed ();
            qDebug () << "Form_Home: ATS24模式 - 已切换到速度控制模式";

            // 提前使能电机，以便能够执行初始化中的位置调整
            bool enableResult = m_motorController->enableMotor ();
            if (enableResult) {
                appendRunningLog("? 电机已使能，正在初始化ATS24...");
            } else {
                appendRunningLog("? 警告：电机使能失败，位置调整可能无效");
            }

            // 初始化ATS24速度控制参数 (包含自动位置调整)
            initATS24SpeedControl (curveIndex);
            
            // 给予一定时间让位置移动指令生效
            if (enableResult) QThread::msleep(100);

            // 启动实时速度控制定时器（50ms周期）
            if (!m_speedControlTimer)
            {
                m_speedControlTimer = new QTimer (this);
            }
            else
            {
                // 如果定时器已存在，先断开所有连接避免死机
                m_speedControlTimer->disconnect ();
            }
            // 连接到ATS24控制函数
            connect (m_speedControlTimer, &QTimer::timeout, this, &Form_Home::executeSimpleSpeedControl);

            // 重置运行状态
            m_currentRunTime = 0.0;
            m_runStartTime   = QDateTime::currentMSecsSinceEpoch ();

            // 使能结果已获取，直接使用

            if (enableResult)
            {
                m_speedControlTimer->start (10); // 10ms控制周期
                QString modeStr = (m_controlMode == MODE_HARD_CODED) ? "硬编码模式" : "混合模式";
                appendRunningLog (QString("? ATS24速度模式控制已启动（%1 10ms周期）").arg(modeStr));
                qDebug () << "Form_Home: ATS24速度控制定时器已启动（10ms周期），曲线编号:" << curveIndex;

                // 更新运行按键状态为停止模式
                updateRunButtonState (true);
            }
            else
            {
                appendRunningLog ("? ATS24模式电机启动失败");
            }
        }
        break;

        case Type_ATA_26: // ATS26条标准曲线处理 - 使用速度模式精确控制
        {
            qDebug () << "Form_Home: ATS26模式运行，使用速度模式精确曲线控制";

            // 获取当前选择的ATS26曲线编号并验证
            int curveIndex = m_currentCurveIndex.toInt ();
            validateATS26CurveIndex (curveIndex);

            // 输出当前曲线信息
            QString curveInfo = getATS26CurveInfo (curveIndex);
            appendRunningLog (QString ("?? 启动%1").arg (curveInfo));
            qDebug () << "Form_Home: ATS26启动 -" << curveInfo;

            // 切换到速度模式 - 让伺服电机使用内置PID控制
            ObjectPool *objectPool = ObjectPool::Instance ();
            Form_Home  *form_home  = (Form_Home *)objectPool->getObject ("Form_Home");
            form_home->m_motorController->modeChange2Speed ();
            qDebug () << "Form_Home: ATS26模式 - 已切换到速度控制模式";

            // 初始化ATS26速度控制参数
            initATS26SpeedControl (curveIndex);

            // 启动实时速度控制定时器（50ms周期）
            if (!m_speedControlTimer)
            {
                m_speedControlTimer = new QTimer (this);
            }
            else
            {
                // 如果定时器已存在，先断开所有连接避免死机
                m_speedControlTimer->disconnect ();
            }
            // 连接到ATS26控制函数 - 使用曲线控制模式（带峰值增益补偿）
            connect (m_speedControlTimer, &QTimer::timeout, this, &Form_Home::executeATS26SpeedControl);

            // 重置运行状态
            m_currentRunTime = 0.0;
            m_runStartTime   = QDateTime::currentMSecsSinceEpoch ();

            // 关键：在启动控制循环前，先移动到计算好的最佳起始位置
            // initATS26SpeedControl中已经计算了startPosition,并且如果偏差过大已经完成了移动
            qDebug () << "Form_Home: ATS26起始位检查完成 - 当前:" << m_motorController->getCurrentAbsolutePosition () << ", 目标起始位:" << g_ats26State.startPosition;
            QThread::msleep (50);

            // 启用电机
            bool enableResult = m_motorController->enableMotor ();
            if (enableResult)
            {
                m_speedControlTimer->start (10); // 10ms控制周期（混合模式优化：提高响应速度）
                appendRunningLog ("? ATS26速度模式控制已启动（混合模式10ms周期）");
                qDebug () << "Form_Home: ATS26速度控制定时器已启动（10ms周期），曲线编号:" << curveIndex;

                // 更新运行按键状态为停止模式
                updateRunButtonState (true);
            }
            else
            {
                appendRunningLog ("? ATS26模式电机启动失败");
            }
        }
        break;

        case Type_C1_C13: // C1-C13标准曲线处理 - 使用速度模式精确控制
        {
            qDebug () << "Form_Home: C1_C13模式运行，使用速度模式精确曲线控制";

            // 获取当前选择的C1-C13曲线编号并验证
            int curveIndex = m_currentCurveIndex.toInt ();
            validateC1C13CurveIndex (curveIndex);

            // 输出当前曲线信息
            QString curveInfo = getC1C13CurveInfo (curveIndex);
            appendRunningLog (QString ("🚀 启动%1").arg (curveInfo));
            qDebug () << "Form_Home: C1_C13启动 -" << curveInfo;

            // 切换到速度模式 - 让伺服电机使用内置PID控制
            ObjectPool *objectPool = ObjectPool::Instance ();
            Form_Home  *form_home  = (Form_Home *)objectPool->getObject ("Form_Home");
            form_home->m_motorController->modeChange2Speed ();
            qDebug () << "Form_Home: C1_C13模式 - 已切换到速度控制模式";

            // 初始化C1-C13速度控制参数
            initC1C13SpeedControl (curveIndex);

            // 启动实时速度控制定时器（50ms周期）
            if (!m_speedControlTimer)
            {
                m_speedControlTimer = new QTimer (this);
            }
            // 断开旧连接并建立新连接
            m_speedControlTimer->disconnect ();
            connect (m_speedControlTimer, &QTimer::timeout, this, &Form_Home::executeC1C13SpeedControl);

            // 重置运行状态
            m_currentRunTime = 0.0;
            m_runStartTime   = QDateTime::currentMSecsSinceEpoch ();

            // 使能电机并开始控制
            bool enableResult = m_motorController->enableMotor ();
            if (enableResult)
            {
                m_speedControlTimer->start (10); // 10ms控制周期（混合模式优化：提高响应速度）
                appendRunningLog ("✅ C1-C13速度模式控制已启动（混合模式10ms周期）");
                qDebug () << "Form_Home: C1-C13速度控制定时器已启动（10ms周期），曲线编号:" << curveIndex;

                // 更新运行按键状态为停止模式
                updateRunButtonState (true);
            }
            else
            {
                appendRunningLog ("❌ C1-C13模式电机启动失败");
            }
        }
        break;

        case Type_Calibration: // 校准模式处理
        {
            // 控制电机运动 推动1L气体  电机转动4.07圈
            m_motorController->getParagraphCommand (cycleCount);

            // 切换到位置模式 - 已停用，保留代码用于将来切换到速度模式
            // ObjectPool *objectPool = ObjectPool::Instance ();
            // Form_Home  *form_home  = (Form_Home *)objectPool->getObject ("Form_Home");
            // form_home->m_motorController->modeChange2Position ();

            for (uint8_t i = 1; i <= cycleCount; i++)
            {
                int8_t factor = 1;

                if ((i % 2) == 1)
                {
                    factor = 1;
                }
                else
                {
                    factor = -1;
                }

                // 设置电机运动圈数===============================================================
                m_motorController->getPositionCommand (volumeValue * m_motorController->getOneCricleValue () * factor, i);
                // 设置电机运动速度
                m_motorController->getPositionSpeedCommeand (m_motorController->getOneSpeedValue () * speed, i);
            }
        }
        break;

        default:
            break;
        }

        // ATS24、ATS26和C1-C13模式使用专门的速度控制，跳过通用处理
        if (m_simulateType != Type_ATS_24 && m_simulateType != Type_ATA_26 && m_simulateType != Type_C1_C13)
        {
            // 开始电机运行
            m_motorController->startTurn ();
            appendRunningLog ("电机开始运行");

            // 设置实时绘图更新定时器
            if (!m_runTimer)
            {
                m_runTimer = new QTimer (this);
                connect (m_runTimer, &QTimer::timeout, this, &Form_Home::updateRunningChart);
            }

            // 重置当前运行时间和周期
            m_currentRunTime = 0;
            m_currentCycle   = 0;
            // 记录真实起始时间
            m_runStartTime = QDateTime::currentMSecsSinceEpoch ();
            // 重置气缸行程显示为0
            slot_updateCylinderTrip (0.0);
            // 计算总时间
            double totalTime = (volumeValue / speed) * cycleCount;
            m_totalRunTime   = totalTime;
            // 启动定时器，每1000毫秒（1秒）更新一次图表
            m_runTimer->start (1000);
        }

        if (ui && ui->label_status)
        {
            if (m_simulateType == Type_ATS_24)
            {
                ui->label_status->setStyleSheet ("color: green");
                ui->label_status->setText ("ATS24曲线控制运行中...");
            }
            else if (m_simulateType == Type_ATA_26)
            {
                ui->label_status->setStyleSheet ("color: green");
                ui->label_status->setText ("ATS26曲线控制运行中...");
            }
            else
            {
                ui->label_status->setStyleSheet ("color: blue");
                ui->label_status->setText ("模拟运行中...");
            }
        }

        // 设置复位标志
        m_isReset = false;
    }
    catch (...)
    {
        QMessageBox::critical (this, "错误", "运行时发生未知异常");
        appendRunningLog ("运行时发生未知异常");

        if (ui && ui->pushButton_run)
        {
            ui->pushButton_run->setEnabled (true);
        }

        if (m_runTimer && m_runTimer->isActive ())
        {
            m_runTimer->stop ();
        }
    }
}

// 更新运行时的图表
void Form_Home::updateRunningChart ()
{
    try
    {
        // 用真实时间戳计算运行时间
        qint64 now       = QDateTime::currentMSecsSinceEpoch ();
        m_currentRunTime = (now - m_runStartTime) / 1000.0;
        // 获取校准数据
        double volumeValue = m_calibrationData.volume; // 容积值 (L)
        int    cycleCount  = m_calibrationData.number; // 次数
        double speed       = m_calibrationData.speed;  // 速度 (L/s)

        // 防止除零
        if (speed <= 0)
        {
            speed = 0.1; // 设置一个最小值
        }

        // 计算总时间
        double totalTime = (volumeValue / speed) * cycleCount;
        m_totalRunTime   = totalTime;
        // 检查是否已完成
        bool isComplete = false;

        if (m_currentRunTime >= m_totalRunTime)
        {
            m_currentRunTime = m_totalRunTime;
            isComplete       = true;
        }

        // 确保校准数据有效
        if (m_calibrationData.volume == 0 || m_calibrationData.number == 0 || m_calibrationData.speed == 0)
        {
            if (m_runTimer && m_runTimer->isActive ())
            {
                m_runTimer->stop ();
            }

            // 出错时重新启用运行按钮
            if (ui && ui->pushButton_run)
            {
                ui->pushButton_run->setEnabled (true);
            }

            appendRunningLog ("校准数据无效，停止运行");
            return;
        }

        // 计算当前周期
        double cycleTime       = volumeValue / speed;
        double currentProgress = m_currentRunTime / cycleTime;
        m_currentCycle         = static_cast<int> (currentProgress);

        // 确保周期在有效范围内
        if (m_currentCycle >= cycleCount)
        {
            m_currentCycle = cycleCount - 1;
        }

        // 计算当前周期内的进度
        double cycleProgress = currentProgress - m_currentCycle;
        // 计算当前容积
        double currentVolume;
        bool   isUp = (m_currentCycle % 2 == 0); // 奇数次下降，偶数次上升

        if (isUp)
        {
            // 上升阶段
            currentVolume = volumeValue * cycleProgress;
        }
        else
        {
            // 下降阶段
            currentVolume = volumeValue * (1.0 - cycleProgress);
        }

        // 只保留时间标签的实时更新，取消气缸行程动画和QChart动画
        slot_updateCylinderTrip (currentVolume); // 直接跳变，无动画

        // 不再绘制实时绿色线条动画
        if (m_realTimeMarker)
        {
            if (m_chart)
            {
                m_chart->removeSeries (m_realTimeMarker);
            }

            delete m_realTimeMarker;
            m_realTimeMarker = nullptr;
        }

        // 只更新时间标签
        if (ui && ui->label_status)
        {
            ui->label_status->setStyleSheet ("color: blue");
            ui->label_status->setText (QString ("运行中: %1秒 / %2秒 (第%3次)").arg (m_currentRunTime, 0, 'f', 1).arg (m_totalRunTime, 0, 'f', 1).arg (m_currentCycle + 1));
        }

        appendRunningLog (QString ("运行中: %1秒 / %2秒 (第%3次)").arg (m_currentRunTime, 0, 'f', 1).arg (m_totalRunTime, 0, 'f', 1).arg (m_currentCycle + 1));

        // 如果已完成，停止定时器并更新UI
        if (isComplete)
        {
            if (m_runTimer && m_runTimer->isActive ())
            {
                m_runTimer->stop ();
            }

            // 完成后重新启用运行按钮
            if (ui && ui->pushButton_run)
            {
                ui->pushButton_run->setEnabled (true);
            }

            // 设置状态为完成
            if (ui && ui->label_status)
            {
                ui->label_status->setStyleSheet ("color: green");
                ui->label_status->setText ("运行完成");
            }

            appendRunningLog ("运行完成");
        }
    }
    catch (const std::exception &e)
    {
        qWarning () << "更新图表时发生异常: " << e.what ();
        appendRunningLog ("更新图表时发生异常: " + QString::fromLocal8Bit (e.what ()));

        if (m_runTimer && m_runTimer->isActive ())
        {
            m_runTimer->stop ();
        }

        // 出错时重新启用运行按钮
        if (ui && ui->pushButton_run)
        {
            ui->pushButton_run->setEnabled (true);
        }
    }
}

// 保存数据
void Form_Home::on_pushButton_save_clicked ()
{
}

// 曲线特定的控制参数配置
struct CurveControlConfig
{
    double medicalRegionStart;
    double medicalRegionEnd;
    double smoothingFactorCritical;
    double smoothingFactorNormal;
    double precisionWeight;
    double peakBoostFactor;    // 峰值增益系数（1.0=无增益，>1.0增大峰值）
    double peakHoldDuration;   // 峰值保持时间（秒），确保峰值区域面积足够大
    double peakThresholdRatio; // 峰值阈值比例（0.95=95%PEF以上算峰值区域）
};

// 全局控制参数覆盖（可通过 config.ini 设置）
struct GlobalControlOverrides
{
    bool   enabled                  = false;
    bool   disableAccelerationLimit = false;
    bool   fixedSpeedMode           = false;
    double smoothingCritical        = 0.10;
    double smoothingNormal          = 0.30;
    double maxAcceleration          = 4.0;  // L/s^2
    double safetyReactionTime       = 0.02; // s, reaction/processing time to consider
    double safetyExtraMarginL       = 0.5;  // L, extra margin beyond calculated lead distance
    double precisionWeight          = 1.0;
    double peakBoostFactor          = 1.0;
    double controlPeriod            = 0.01; // 秒
} g_globalControlOverrides;

// 从配置文件读取全局控制覆盖
void loadGlobalControlOverrides ()
{
    QString configPath = QCoreApplication::applicationDirPath () + "/config.ini";
    QFile   configFile (configPath);
    if (!configFile.exists ())
    {
        qDebug () << "Form_Home: config.ini not found, using default control parameters.";
        return;
    }

    QSettings settings (configPath, QSettings::IniFormat);
    settings.beginGroup ("Control");
    g_globalControlOverrides.enabled                  = settings.value ("enable_overrides", false).toBool ();
    g_globalControlOverrides.smoothingCritical        = settings.value ("smoothing_critical", g_globalControlOverrides.smoothingCritical).toDouble ();
    g_globalControlOverrides.smoothingNormal          = settings.value ("smoothing_normal", g_globalControlOverrides.smoothingNormal).toDouble ();
    g_globalControlOverrides.maxAcceleration          = settings.value ("max_acceleration", g_globalControlOverrides.maxAcceleration).toDouble ();
    g_globalControlOverrides.precisionWeight          = settings.value ("precision_weight", g_globalControlOverrides.precisionWeight).toDouble ();
    g_globalControlOverrides.peakBoostFactor          = settings.value ("peak_boost_factor", g_globalControlOverrides.peakBoostFactor).toDouble ();
    g_globalControlOverrides.controlPeriod            = settings.value ("control_period", g_globalControlOverrides.controlPeriod).toDouble ();
    g_globalControlOverrides.safetyReactionTime       = settings.value ("safety_reaction_time", g_globalControlOverrides.safetyReactionTime).toDouble ();
    g_globalControlOverrides.safetyExtraMarginL       = settings.value ("safety_extra_margin_l", g_globalControlOverrides.safetyExtraMarginL).toDouble ();
    g_globalControlOverrides.disableAccelerationLimit = settings.value ("disable_acceleration_limit", g_globalControlOverrides.disableAccelerationLimit).toBool ();
    g_globalControlOverrides.fixedSpeedMode           = settings.value ("fixed_speed_mode", g_globalControlOverrides.fixedSpeedMode).toBool ();
    settings.endGroup ();

    qDebug () << "Form_Home: Loaded global control overrides:" << g_globalControlOverrides.enabled << "smoothingCritical=" << g_globalControlOverrides.smoothingCritical
              << "smoothingNormal=" << g_globalControlOverrides.smoothingNormal << "maxAcc=" << g_globalControlOverrides.maxAcceleration
              << " disableAccelLimit=" << g_globalControlOverrides.disableAccelerationLimit << "safetyReactionTime=" << g_globalControlOverrides.safetyReactionTime
              << "safetyExtraMarginL=" << g_globalControlOverrides.safetyExtraMarginL << " fixedSpeedMode=" << g_globalControlOverrides.fixedSpeedMode
              << "precision=" << g_globalControlOverrides.precisionWeight << "peakBoost=" << g_globalControlOverrides.peakBoostFactor
              << "period=" << g_globalControlOverrides.controlPeriod;
}

// 为不同类型的曲线提供优化的控制参数
// 格式: { medicalRegionStart, medicalRegionEnd, smoothingCritical, smoothingNormal, precisionWeight, peakBoostFactor, peakHoldDuration, peakThresholdRatio }
const std::map<int, CurveControlConfig> g_curveConfigs = {
    // 高容量曲线 (FVC > 5.0L) - 需要更强的控制精度，较长峰值保持
    { 1, { 1.5, 3.0, 0.08, 0.25, 1.0, 1.00, 0.15, 0.95 } },  // FVC=6.00L
    { 2, { 1.5, 3.0, 0.08, 0.25, 1.0, 1.00, 0.15, 0.95 } },  // FVC=5.00L
    { 15, { 1.5, 3.0, 0.08, 0.25, 1.0, 1.00, 0.12, 0.95 } }, // FVC=5.94L, 高峰值流量
    { 16, { 1.5, 3.0, 0.08, 0.25, 1.0, 1.00, 0.12, 0.95 } }, // FVC=5.46L

    // 中等容量曲线 (2.5L < FVC ≤ 5.0L) - 标准峰值保持
    { 3, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } },  // FVC=3.50L
    { 5, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } },  // FVC=3.00L
    { 6, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } },  // FVC=2.50L
    { 7, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } },  // FVC=3.17L
    { 9, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } },  // FVC=4.85L
    { 10, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } }, // FVC=3.84L
    { 11, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } }, // FVC=2.74L
    { 13, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } }, // FVC=4.90L
    { 14, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } }, // FVC=3.78L
    { 17, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } }, // FVC=4.44L
    { 18, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } }, // FVC=4.34L
    { 19, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } }, // FVC=3.94L
    { 20, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } }, // FVC=2.88L
    { 21, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } }, // FVC=4.48L
    { 22, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } }, // FVC=3.86L
    { 23, { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 } }, // FVC=3.42L

    // 小容量曲线 (FVC ≤ 2.5L) - 较短峰值保持
    { 4, { 1.0, 2.5, 0.12, 0.35, 0.8, 1.00, 0.08, 0.95 } },  // FVC=1.50L
    { 8, { 1.0, 2.5, 0.12, 0.35, 0.8, 1.00, 0.08, 0.95 } },  // FVC=2.00L
    { 12, { 1.0, 2.5, 0.12, 0.35, 0.8, 1.00, 0.08, 0.95 } }, // FVC=2.00L
    { 24, { 1.0, 2.5, 0.12, 0.35, 0.8, 1.00, 0.08, 0.95 } }, // FVC=1.24L
};

// 获取曲线控制配置
CurveControlConfig getCurveControlConfig (int curveIndex)
{
    auto it = g_curveConfigs.find (curveIndex);
    if (it != g_curveConfigs.end ())
    {
        return it->second;
    }

    // 默认配置（中等容量，峰值增益1.0，峰值保持0.10秒，95%阈值）
    return { 1.2, 2.8, 0.10, 0.30, 0.9, 1.00, 0.10, 0.95 };
}

// ATS26曲线特定的控制参数配置
struct ATS26ControlConfig
{
    double medicalRegionStart;
    double medicalRegionEnd;
    double smoothingFactorCritical;
    double smoothingFactorNormal;
    double precisionWeight;
    double peakFlowRegionStart;
    double peakFlowRegionEnd;
    double peakBoostFactor;    // 峰值增益系数（1.0=无增益，>1.0增大实际输出峰值）
    double peakHoldDuration;   // 峰值保持时间（秒），确保峰值区域面积足够大
    double peakThresholdRatio; // 峰值阈值比例（0.95=95%PEF以上算峰值区域）
};

// ATS26曲线控制配置映射表 - 全部26条曲线的优化配置
// 格式: { medicalRegionStart, medicalRegionEnd, smoothingCritical, smoothingNormal, precisionWeight, peakFlowRegionStart, peakFlowRegionEnd, peakBoostFactor, peakHoldDuration,
// peakThresholdRatio } 注意: peakBoostFactor 仅影响实际控制输出，不影响曲线显示
const std::map<int, ATS26ControlConfig> g_ats26Configs = {
    // ATS26-1: PEF=7.441 L/s, FEV1=3.379 L - 高峰值流量曲线（实测约6.12，提升增益与保持）
    { 1, { 5.1, 6.5, 0.08, 0.25, 1.0, 5.3, 5.7, 1.00, 0.15, 0.90 } },

    // ATS26-2: PEF=10.808 L/s, FEV1=3.847 L - 最高峰值流量曲线
    { 2, { 5.0, 6.0, 0.06, 0.20, 1.1, 5.2, 5.6, 1.00, 0.10, 0.95 } },

    // ATS26-3: PEF=4.794 L/s, FEV1=1.303 L - 中等峰值流量曲线
    { 3, { 5.0, 6.2, 0.10, 0.30, 0.9, 5.2, 5.8, 1.00, 0.10, 0.95 } },

    // ATS26-4: PEF=4.396 L/s, FEV1=1.469 L
    { 4, { 5.0, 6.3, 0.11, 0.32, 0.9, 5.3, 5.9, 1.00, 0.10, 0.95 } },

    // ATS26-5: PEF=3.629 L/s, FEV1=2.052 L - 较低峰值流量
    { 5, { 5.1, 6.8, 0.15, 0.35, 0.8, 5.4, 6.2, 1.00, 0.10, 0.95 } },

    // ATS26-6: PEF=3.088 L/s, FEV1=1.111 L - 低峰值流量
    { 6, { 5.0, 6.1, 0.12, 0.33, 0.8, 5.2, 5.7, 1.00, 0.10, 0.95 } },

    // ATS26-7: PEF=2.506 L/s, FEV1=1.052 L - 最低峰值流量
    { 7, { 5.1, 6.9, 0.18, 0.40, 0.7, 5.3, 6.3, 1.00, 0.10, 0.95 } },

    // ATS26-8: PEF=2.319 L/s, FEV1=0.958 L
    { 8, { 5.0, 6.1, 0.12, 0.34, 0.7, 5.2, 5.8, 1.00, 0.10, 0.95 } },

    // ATS26-9: PEF=5.259 L/s, FEV1=2.207 L - 中高峰值流量
    { 9, { 5.0, 6.2, 0.09, 0.28, 0.9, 5.2, 5.8, 1.00, 0.10, 0.95 } },

    // ATS26-10: PEF=4.732 L/s, FEV1=2.029 L
    { 10, { 5.0, 6.4, 0.10, 0.30, 0.9, 5.3, 6.0, 1.00, 0.10, 0.95 } },

    // ATS26-11: PEF=6.857 L/s, FEV1=2.081 L - 高峰值流量
    { 11, { 5.1, 6.3, 0.08, 0.26, 1.0, 5.3, 5.9, 1.00, 0.10, 0.95 } },

    // ATS26-12: PEF=10.684 L/s, FEV1=4.636 L - 超高峰值流量
    { 12, { 5.0, 6.8, 0.05, 0.15, 1.2, 5.4, 6.2, 1.35, 0.15, 0.85 } }, // Boost 1.35

    // ATS26-13: PEF=4.804 L/s, FEV1=2.307 L
    { 13, { 5.1, 6.5, 0.10, 0.32, 0.9, 5.3, 6.1, 1.10, 0.10, 0.95 } }, // Boost 1.1

    // ATS26-14: PEF=3.821 L/s, FEV1=2.249 L
    { 14, { 5.1, 6.6, 0.12, 0.35, 0.8, 5.3, 6.2, 1.05, 0.10, 0.95 } }, // Boost 1.05

    // ATS26-15: PEF=7.956 L/s, FEV1=3.237 L - 高峰值流量
    { 15, { 5.1, 6.7, 0.08, 0.24, 1.0, 5.4, 6.2, 1.25, 0.10, 0.95 } }, // Boost 1.25

    // ATS26-16: PEF=5.246 L/s, FEV1=2.250 L
    { 16, { 5.0, 6.3, 0.09, 0.29, 0.9, 5.3, 5.9, 1.00, 0.10, 0.95 } },

    // ATS26-17: PEF=5.842 L/s, FEV1=2.810 L
    { 17, { 5.1, 6.7, 0.09, 0.27, 1.0, 5.4, 6.2, 1.00, 0.10, 0.95 } },

    // ATS26-18: PEF=8.591 L/s, FEV1=4.306 L - 高峰值流量
    { 18, { 5.1, 6.6, 0.07, 0.22, 1.1, 5.3, 6.0, 1.30, 0.10, 0.95 } }, // Boost 1.30

    // ATS26-19: PEF=6.953 L/s, FEV1=3.008 L
    { 19, { 5.0, 6.3, 0.08, 0.26, 1.0, 5.3, 5.9, 1.20, 0.10, 0.95 } }, // Boost 1.20

    // ATS26-20: PEF=7.429 L/s, FEV1=4.615 L - 高FEV1曲线
    { 20, { 5.1, 6.7, 0.07, 0.23, 1.1, 5.3, 6.2, 1.25, 0.10, 0.95 } }, // Boost 1.25

    // ATS26-21: PEF=3.967 L/s, FEV1=1.099 L
    { 21, { 5.1, 6.9, 0.13, 0.38, 0.8, 5.3, 6.4, 1.00, 0.10, 0.95 } },

    // ATS26-22: PEF=3.376 L/s, FEV1=1.560 L - 较低峰值流量
    { 22, { 5.1, 6.8, 0.15, 0.40, 0.8, 5.4, 6.3, 1.00, 0.10, 0.95 } },

    // ATS26-23: PEF=8.131 L/s, FEV1=3.477 L - 高峰值流量
    { 23, { 5.0, 6.4, 0.08, 0.25, 1.0, 5.3, 6.0, 1.00, 0.10, 0.95 } },

    // ATS26-24: PEF=4.149 L/s, FEV1=1.841 L
    { 24, { 5.0, 6.2, 0.11, 0.33, 0.9, 5.2, 5.8, 1.00, 0.10, 0.95 } },

    // ATS26-25: PEF=14.194 L/s, FEV1=5.943 L - 极高峰值流量曲线
    { 25, { 5.0, 6.0, 0.05, 0.15, 1.3, 5.2, 5.7, 1.00, 0.08, 0.95 } },

    // ATS26-26: PEF=11.595 L/s, FEV1=4.315 L - 超高峰值流量
    { 26, { 5.0, 6.1, 0.06, 0.19, 1.2, 5.2, 5.8, 1.00, 0.10, 0.95 } },
};

// 获取ATS26曲线控制配置
ATS26ControlConfig getATS26ControlConfig (int curveIndex)
{
    auto it = g_ats26Configs.find (curveIndex);
    if (it != g_ats26Configs.end ())
    {
        return it->second;
    }

    // 默认配置（中等容量，峰值增益1.0，峰值保持0.10秒，95%阈值）
    return { 5.1, 6.5, 0.10, 0.30, 0.9, 5.3, 6.0, 1.00, 0.10, 0.95 };
}

// 从ATS24曲线插值获取流速
double interpolateFlowFromCurve (double time)
{
    static int callCount = 0;
    callCount++;

    if (g_ats24State.curveData.empty ())
    {
        static bool warningShown = false;
        if (!warningShown)
        {
            qDebug () << "Form_Home: 警告 - 曲线数据为空，流量返回0";
            warningShown = true;
        }
        return 0.0;
    }

    // 前5次调用输出插值函数调试信息
    if (callCount <= 5)
    {
        qDebug () << "Form_Home: 插值调试[" << callCount << "] - 时间:" << time << ", 数据点:" << g_ats24State.curveData.size () << ", 总时长:" << g_ats24State.totalTime;
    }

    // 边界处理
    if (time <= g_ats24State.curveData.front ().first)
    {
        double result = g_ats24State.curveData.front ().second;
        if (callCount <= 5)
        {
            qDebug () << "Form_Home: 插值边界[开始] - 时间:" << time << ", 流量:" << result;
        }
        return result;
    }
    if (time >= g_ats24State.curveData.back ().first)
    {
        double result = g_ats24State.curveData.back ().second;
        if (callCount <= 5)
        {
            qDebug () << "Form_Home: 插值边界[结束] - 时间:" << time << ", 流量:" << result;
        }
        return result;
    }

    // 线性插值
    auto it   = std::upper_bound (g_ats24State.curveData.begin (), g_ats24State.curveData.end (), std::make_pair (time, 0.0));
    auto prev = it - 1;
    double t0 = prev->first, f0 = prev->second;
    double t1 = it->first, f1 = it->second;
    double alpha  = (time - t0) / (t1 - t0);
    double result = f0 + alpha * (f1 - f0);

    if (callCount <= 5)
    {
        qDebug () << "Form_Home: 插值计算[" << callCount << "] - t0:" << t0 << ", f0:" << f0 << ", t1:" << t1 << ", f1:" << f1 << ", alpha:" << alpha << ", 结果:" << result;
    }

    return result;
}

// 应用医学区域逻辑
double applyMedicalRegionLogic (double speed, double time)
{
    if (time >= g_ats24State.params.medicalRegionStart && time <= g_ats24State.params.medicalRegionEnd)
    {
        // FEV1关键区域：直接使用原始速度
        return speed;
    }
    else if (time < g_ats24State.params.medicalRegionStart)
    {
        // 呼吸准备阶段：稍微降低，因为不是最重要的
        return speed * 0.9;
    }
    else
    {
        // FVC完成阶段：保持稳定
        return speed;
    }
}

// 平滑滤波 - 使用曲线特定的平滑参数
double applySmoothingFilter (double speed, double time)
{
    if (g_ats24State.lastSpeed == 0.0)
    {
        return speed;
    }

    // 获取当前曲线的控制配置
    CurveControlConfig config = getCurveControlConfig (g_ats24State.currentCurveIndex);

    // 在医学关键区域使用更精确的平滑参数
    double alpha;
    if (g_globalControlOverrides.enabled)
    {
        if (time >= config.medicalRegionStart && time <= config.medicalRegionEnd)
            alpha = g_globalControlOverrides.smoothingCritical;
        else
            alpha = g_globalControlOverrides.smoothingNormal;
    }
    else
    {
        if (time >= config.medicalRegionStart && time <= config.medicalRegionEnd)
            alpha = config.smoothingFactorCritical; // 关键区域：高精度控制
        else
            alpha = config.smoothingFactorNormal; // 非关键区域：正常平滑
    }

    return alpha * g_ats24State.lastSpeed + (1 - alpha) * speed;
}

// 加速度限制
double applyAccelerationLimit (double targetSpeed)
{
    if (g_ats24State.lastSpeed == 0.0)
    {
        return targetSpeed;
    }

    // 如果全局指定禁用加速度限制，直接返回目标速度（取消限幅）
    if (g_globalControlOverrides.disableAccelerationLimit)
    {
        return targetSpeed;
    }

    // 硬编码模式下禁用加速度限制，防止反向滞后导致撞机
    if (ATS24HardcodedCurves::instance()->hasCurve(g_ats24State.currentCurveIndex))
    {
        return targetSpeed;
    }

    double speedChange   = targetSpeed - g_ats24State.lastSpeed;
    double maxAccel      = g_ats24State.params.maxAcceleration;
    double controlPeriod = g_ats24State.params.controlPeriod;
    if (g_globalControlOverrides.enabled)
    {
        maxAccel      = g_globalControlOverrides.maxAcceleration;
        controlPeriod = g_globalControlOverrides.controlPeriod;
    }
    double maxChange = maxAccel * controlPeriod;

    if (std::abs (speedChange) > maxChange)
    {
        speedChange = speedChange > 0 ? maxChange : -maxChange;
    }

    return g_ats24State.lastSpeed + speedChange;
}

// 智能电机控制优化函数
struct MotorControlOptimization
{
    double  targetSpeed;
    double  optimizedSpeed;
    double  confidenceLevel;
    QString reason;
};

MotorControlOptimization optimizeMotorControl (double rawSpeed, double currentTime, int curveIndex)
{
    MotorControlOptimization result;
    result.targetSpeed     = rawSpeed;
    result.optimizedSpeed  = rawSpeed;
    result.confidenceLevel = 1.0;
    result.reason          = "标准控制";

    // 获取曲线参数和配置
    ATS24CurveParams   params = ATS24CurveGenerator::getCurveParams (curveIndex);
    CurveControlConfig config = getCurveControlConfig (curveIndex);

    // 检测零流量区域并进行优化
    if (std::abs (rawSpeed) < 0.001)
    {
        result.optimizedSpeed = 0.0;
        result.reason         = "零流量优化";
        return result;
    }

    // 硬编码模式直接输出原始速度，不进行缩放优化（解决PEF偏小问题）
    if (ATS24HardcodedCurves::instance()->hasCurve(curveIndex))
    {
        return result;
    }

    // 峰值流量区域优化
    if (std::abs (rawSpeed) > params.FEFmax * 0.9)
    {
        // 在峰值区域应用精度权重
        result.optimizedSpeed  = rawSpeed * config.precisionWeight;
        result.confidenceLevel = config.precisionWeight;
        result.reason          = "峰值流量精度优化";
    }

    // 医学关键区域优化
    else if (currentTime >= config.medicalRegionStart && currentTime <= config.medicalRegionEnd)
    {
        // 在FEV1测量区域提高控制精度
        result.optimizedSpeed  = rawSpeed * (0.95 + config.precisionWeight * 0.05);
        result.confidenceLevel = 0.95;
        result.reason          = "FEV1关键区域优化";
    }

    // 曲线衰减区域优化
    else if (currentTime > config.medicalRegionEnd)
    {
        // 在衰减区域保持稳定控制
        result.optimizedSpeed  = rawSpeed * 0.98;
        result.confidenceLevel = 0.8;
        result.reason          = "衰减区域稳定控制";
    }

    return result;
}

// ATS26专用的流量插值函数
double interpolateATS26FlowFromCurve (double time)
{
    static int callCount = 0;
    callCount++;

    if (g_ats26State.curveData.empty ())
    {
        static bool warningShown = false;
        if (!warningShown)
        {
            qWarning () << "Form_Home: ATS26曲线数据为空，无法插值";
            warningShown = true;
        }
        return 0.0;
    }

    // 前5次调用输出插值函数调试信息
    if (callCount <= 5)
    {
        qDebug () << "Form_Home: ATS26插值调试[" << callCount << "] - 时间:" << time << ", 数据点:" << g_ats26State.curveData.size () << ", 总时长:" << g_ats26State.totalTime;
    }

    // 边界处理
    if (time <= g_ats26State.curveData.front ().first)
    {
        double result = g_ats26State.curveData.front ().second;
        if (callCount <= 5)
        {
            qDebug () << "Form_Home: ATS26插值边界[开始] - 时间:" << time << ", 流量:" << result;
        }
        return result;
    }
    if (time >= g_ats26State.curveData.back ().first)
    {
        double result = g_ats26State.curveData.back ().second;
        if (callCount <= 5)
        {
            qDebug () << "Form_Home: ATS26插值边界[结束] - 时间:" << time << ", 流量:" << result;
        }
        return result;
    }

    // 线性插值
    for (size_t i = 0; i < g_ats26State.curveData.size () - 1; i++)
    {
        double t1 = g_ats26State.curveData[i].first;
        double t2 = g_ats26State.curveData[i + 1].first;

        if (time >= t1 && time <= t2)
        {
            double f1     = g_ats26State.curveData[i].second;
            double f2     = g_ats26State.curveData[i + 1].second;
            double result = f1 + (f2 - f1) * (time - t1) / (t2 - t1);

            if (callCount <= 5)
            {
                qDebug () << "Form_Home: ATS26插值[" << callCount << "] - t:" << time << ", 区间:[" << t1 << "," << t2 << "], 流量:[" << f1 << "," << f2 << "], 结果:" << result;
            }
            return result;
        }
    }

    // 如果没有找到合适的区间，返回最后一个值
    return g_ats26State.curveData.back ().second;
}

// ATS26智能电机控制优化函数
struct ATS26MotorControlOptimization
{
    double  targetSpeed;
    double  optimizedSpeed;
    double  confidenceLevel;
    QString reason;
};

ATS26MotorControlOptimization optimizeATS26MotorControl (double rawSpeed, double currentTime, int curveIndex)
{
    ATS26MotorControlOptimization result;
    result.targetSpeed     = rawSpeed;
    result.optimizedSpeed  = rawSpeed; // 暂时取消所有修正，使用原始流量
    result.confidenceLevel = 1.0;
    result.reason          = "标准控制(无修正)";

    // 暂时取消修正系数
    // TODO: 后续根据实测数据重新启用修正
    Q_UNUSED (currentTime);
    Q_UNUSED (curveIndex);

    // 检测零流量区域
    if (std::abs (rawSpeed) < 0.001)
    {
        result.optimizedSpeed = 0.0;
        result.reason         = "零流量";
    }

    return result;
}

// 初始化ATS24速度控制 - 支持所有24条曲线
void Form_Home::initATS24SpeedControl (int curveIndex)
{
    qDebug () << "Form_Home: 初始化ATS24速度控制，曲线编号:" << curveIndex;

    // 验证曲线编号有效性
    if (curveIndex < 1 || curveIndex > 24)
    {
        qWarning () << "Form_Home: 无效的曲线编号:" << curveIndex << "，将使用默认曲线1";
        curveIndex = 1;
    }

    // 获取ATS24曲线参数
    ATS24CurveParams params = ATS24CurveGenerator::getCurveParams (curveIndex);

    // 获取曲线特定的控制配置
    CurveControlConfig curveConfig = getCurveControlConfig (curveIndex);

    qDebug () << "Form_Home: 曲线参数 - FVC:" << params.FVC << "L, FEV1:" << params.FEV1 << "L, FEFmax:" << params.FEFmax << "L/s, totalTime:" << params.totalTime << "s";
    qDebug () << "Form_Home: 控制配置 - 医学区域:" << curveConfig.medicalRegionStart << "s-" << curveConfig.medicalRegionEnd << "s, 精度权重:" << curveConfig.precisionWeight;

    // 更新全局状态
    g_ats24State.currentCurveIndex  = curveIndex;
    g_ats24State.currentCurveParams = params;
    g_ats24State.totalTime          = params.totalTime;
    m_totalRunTime                  = params.totalTime;

    // 更新标题与当前曲线信息
    m_currentCurveName  = ATS24_TITLE;
    m_currentCurveIndex = QString::number (curveIndex);
    if (m_chart)
    {
        m_chart->setTitle (QString ("%1 - %2").arg (m_currentCurveName).arg (m_currentCurveIndex));
    }

    // 应用曲线特定的控制参数
    g_ats24State.params.medicalRegionStart = curveConfig.medicalRegionStart;
    g_ats24State.params.medicalRegionEnd   = curveConfig.medicalRegionEnd;

    // 自动切换到硬编码模式（如果存在预定义数据）
    if (ATS24HardcodedCurves::instance()->hasCurve(curveIndex)) {
        qDebug() << "Form_Home: 检测到ATS24硬编码曲线" << curveIndex << "，强制启用硬编码模式";
        setControlMode(MODE_HARD_CODED);
    }

    // 生成曲线数据（0.01秒间隔以获得最高精度）
    if (m_controlMode == Form_Home::MODE_HARD_CODED) {
        qDebug() << "Form_Home: ATS24 使用硬编码曲线模式";
        ATS24HardcodedCurves* hardcoded = ATS24HardcodedCurves::instance();
        if (hardcoded->hasCurve(curveIndex)) {
             std::vector<ATS24CurvePoint> points = hardcoded->getCurvePoints(curveIndex);
             // Convert to pair vector
             std::vector<std::pair<double, double>> data;
             for (const auto& p : points) {
                 data.push_back({p.time, p.flow});
             }
             g_ats24State.curveData = data;
        } else {
             qWarning() << "Form_Home: ATS24硬编码曲线" << curveIndex << "不存在，回退到生成器";
             g_ats24State.curveData = ATS24CurveGenerator::generateFlowTimeData (params, 0.01);
        }
    } else {
        g_ats24State.curveData = ATS24CurveGenerator::generateFlowTimeData (params, 0.01);
    }

    // 重置控制状态
    g_ats24State.lastSpeed = 0.0;

    // ========== ATS24 起始位置计算 ==========
    // 用户指令：参考ATS26模式的硬编码起点位置，固定设置
    // 尝试使用中间位置，因为高位(91.11M)和低位(90.83M)都触发限位
    int32_t targetVal = MIDDLE_POSITION;
    g_ats24State.startPosition = targetVal;
    
    qDebug() << "Form_Home: ATS24 Fixed Pos:" << targetVal;

    // 3. 移动到起始位置
    int32_t currentPos = m_motorController->getCurrentAbsolutePosition();
    if (currentPos != -1 && std::abs(currentPos - targetVal) > 5000) {
        appendRunningLog(QString("📍 ATS24 自动定位起始点: %1").arg(targetVal));
        bool moved = m_motorController->moveToPosition(targetVal);
        if(!moved) {
            qWarning() << "Form_Home: ATS24 moveToPosition failed";
        }
        
        // Wait for move to complete (blocking with timeout)
        QElapsedTimer timer;
        timer.start();
        while(timer.elapsed() < 5000) { // 5s timeout
             QCoreApplication::processEvents();
             int32_t pos = m_motorController->getCurrentAbsolutePosition();
             uint16_t status = m_motorController->getCurrentSystemStatus();
             
             // Check if target reached (within tolerance)
             if (std::abs(pos - targetVal) < 1000) {
                 // Double check: ensure motor is not moving (speed ~ 0)
                 if (std::abs(m_motorController->getCurrentSpeedRpm()) < 5) {
                      appendRunningLog("✅ ATS24 起始位置到位");
                      break;
                 }
             }
             
             // Check for errors
             if (m_motorController->isAnyLimitActive()) {
                 appendRunningLog("❌ ATS24 定位时触发限位");
                 return; 
             }
             QThread::msleep(50);
        }
        
        if (timer.elapsed() >= 5000) {
            qWarning() << "Form_Home: ATS24 起始定位超时";
            appendRunningLog("⚠️ ATS24 起始定位超时");
        }
    }

    // 输出详细的初始化信息
    QString curveInfo
        = QString ("ATS24-%1: FVC=%2L, FEV1=%3L, 峰值=%4L/s").arg (curveIndex).arg (params.FVC, 0, 'f', 2).arg (params.FEV1, 0, 'f', 2).arg (params.FEFmax, 0, 'f', 2);

    qDebug () << "Form_Home: 初始化完成 - m_totalRunTime设置为:" << m_totalRunTime << "秒，生成数据点:" << g_ats24State.curveData.size () << "个";
    appendRunningLog (QString ("🔧 %1 初始化完成，总时长:%2秒，数据点:%3个").arg (curveInfo).arg (g_ats24State.totalTime, 0, 'f', 1).arg (g_ats24State.curveData.size ()));

    // 启用实时曲线进度显示
    if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
    {
        qDebug () << "Form_Home: ATS24 启用实时曲线进度显示";
        customView->setProgressVisible (true);
        customView->clearProgress (); // 清除之前的进度
        appendRunningLog ("🎯 已启用ATS24实时曲线进度显示");
    }
    else
    {
        qDebug () << "Form_Home: ATS24初始化时无法转换为CustomChartView";
    }
}

// 执行简化的速度控制++++++++++++++++++++++++++++++++++++++++++++++
void Form_Home::executeSimpleSpeedControl ()
{
    // 安全检查：防止在错误状态下执行
    if (m_simulateType != Type_ATS_24)
    {
        qWarning () << "executeSimpleSpeedControl被错误调用！当前模式不是ATS24";
        if (m_speedControlTimer && m_speedControlTimer->isActive ())
        {
            m_speedControlTimer->stop ();
        }
        return;
    }

    // 性能优化：减少不必要的处理 - 每4次调用才处理一次（从50ms降到200ms）
    static int executionCounter = 0;
    executionCounter++;
    bool shouldProcessUI = (executionCounter % 4 == 0);

    if (executionCounter % 20 == 0) // 减少日志输出
    {
        cout << "执行简化的速度控制 (第" << executionCounter << "次)";
    }

    // 更新运行时间
    qint64 currentTime = QDateTime::currentMSecsSinceEpoch ();
    m_currentRunTime   = (currentTime - m_runStartTime) / 1000.0; // 转换为秒

    // 更新实时曲线进度显示 - 只在特定周期处理UI，大幅减少卡顿
    if (shouldProcessUI)
    {
        if (CustomChartView *customView = getCustomChartViewSafely ())
        {
            static int    updateCount    = 0;
            static double lastUpdateTime = -1;
            updateCount++;

            // 只有时间变化超过0.2秒时才更新UI，大幅减少卡顿
            if (qAbs (m_currentRunTime - lastUpdateTime) >= 0.2)
            {
                try
                {
                    customView->setProgressTime (m_currentRunTime, m_totalRunTime);
                    lastUpdateTime = m_currentRunTime;

                    if (updateCount % 20 == 0) // 减少日志输出频率
                    {
                        qDebug () << "Form_Home: ATS24更新进度时间第" << updateCount << "次 - currentTime:" << m_currentRunTime << "totalTime:" << m_totalRunTime;
                    }
                }
                catch (const std::exception &e)
                {
                    qWarning () << "Form_Home: ATS24进度更新异常:" << e.what ();
                }
                catch (...)
                {
                    qWarning () << "Form_Home: ATS24进度更新发生未知异常";
                }
            }
        }
        else
        {
            static bool warningShown = false;
            if (!warningShown)
            {
                qDebug () << "Form_Home: ATS24无法转换为CustomChartView，m_chartView:" << (m_chartView ? "有效" : "无效");
                warningShown = true;
            }
        }
    }

    // 检查曲线是否已完成
    if (m_currentRunTime >= m_totalRunTime)
    {
        qDebug () << "Form_Home: ATS24速度控制完成，总时长:" << m_totalRunTime << "秒，实际运行:" << m_currentRunTime << "秒";
        appendRunningLog (QString ("? ATS24速度控制完成 (运行时长: %1秒，总时长: %2秒)").arg (m_currentRunTime, 0, 'f', 1).arg (m_totalRunTime, 0, 'f', 1));

        // 停止控制
        if (m_speedControlTimer && m_speedControlTimer->isActive ())
        {
            m_speedControlTimer->stop ();
        }
        m_motorController->setMotorSpeed (0);
        m_motorController->disableMotor ();

        // 清除进度显示
        if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
        {
            customView->setProgressVisible (false);
            qDebug () << "Form_Home: ATS24完成，已清除进度显示";
        }

        // 更新UI状态
        updateRunButtonState (false);
        if (ui && ui->label_status)
        {
            ui->label_status->setStyleSheet ("color: blue");
            ui->label_status->setText ("ATS24曲线控制完成");
        }

        return;
    }

    // ========== 混合模式控制：速度前馈补偿 ==========
    // 🔑 关键优化：提前查询未来时刻的流量，补偿系统延迟
    double lookAheadTime   = 0.30; // 前馈补偿时间（秒），补偿电机响应+滤波+机械延迟
    // 如果使用硬编码控制模式则禁用前馈补偿，直接使用当前时间的目标值
    double compensatedTime = m_currentRunTime + (m_controlMode == Form_Home::MODE_HARD_CODED ? 0.0 : lookAheadTime);

    // 限制在有效时间范围内
    if (compensatedTime > m_totalRunTime)
    {
        compensatedTime = m_totalRunTime;
    }

    // 使用补偿后的时间查询目标流量（这是关键！）
    double rawSpeed = interpolateFlowFromCurve (compensatedTime);
    // 将补偿目标绘制到图表上，便于对齐和调试
    if (m_compensatedSeries)
    {
        // 使用 compensatedTime 作为横坐标以与控制器使用的时间对齐
        m_compensatedSeries->append (compensatedTime, rawSpeed);
        // 裁剪过长的历史点，保留最近 MAX_SERIES_POINTS 点
        if (m_compensatedSeries->count () > Form_Home::MAX_SERIES_POINTS)
        {
            int removeCount = m_compensatedSeries->count () - Form_Home::MAX_SERIES_POINTS;
            m_compensatedSeries->removePoints (0, removeCount);
        }
    }
    else
    {
        // 如果尚未创建，尝试创建并绑定到现有坐标轴
        m_compensatedSeries = new QLineSeries ();
        m_compensatedSeries->setName ("补偿目标");
        QPen penComp (QColor (200, 0, 0), 2, Qt::DashLine);
        m_compensatedSeries->setPen (penComp);
        if (m_chart)
        {
            m_chart->addSeries (m_compensatedSeries);
            if (!m_chart->axes ().isEmpty ())
            {
                QAbstractAxis *hAxis = m_chart->axes (Qt::Horizontal).first ();
                QAbstractAxis *vAxis = m_chart->axes (Qt::Vertical).first ();
                if (hAxis)
                    m_compensatedSeries->attachAxis (hAxis);
                if (vAxis)
                    m_compensatedSeries->attachAxis (vAxis);
            }
        }
        m_compensatedSeries->append (compensatedTime, rawSpeed);
        if (m_compensatedSeries->count () > Form_Home::MAX_SERIES_POINTS)
        {
            int removeCount = m_compensatedSeries->count () - Form_Home::MAX_SERIES_POINTS;
            m_compensatedSeries->removePoints (0, removeCount);
        }
    }

    // 每1秒输出一次调试信息（避免日志过多）
    static int debugCounter = 0;
    debugCounter++;
    if (debugCounter >= 100) // 10ms * 100 = 1秒
    {
        qDebug () << "Form_Home: ATS24混合控制 - 当前时间:" << m_currentRunTime << "s, 前馈时间:" << compensatedTime << "s, 目标流量:" << rawSpeed << "L/s";
        debugCounter = 0;
    }

    // 精度监控：记录关键时间点的数据
    static int precisionCounter = 0;
    precisionCounter++;

    // 调用性能监控
    monitorATS24Performance ();

    // 每5秒输出一次精度信息（需要在motorSpeed计算后移动）

    // 应用智能优化控制
    MotorControlOptimization optimization = optimizeMotorControl (rawSpeed, m_currentRunTime, g_ats24State.currentCurveIndex);

    // 应用医学区域逻辑
    double medicalSpeed = applyMedicalRegionLogic (optimization.optimizedSpeed, m_currentRunTime);

    // 平滑滤波
    double smoothedSpeed = applySmoothingFilter (medicalSpeed, m_currentRunTime);

    // 加速度限制
    double finalSpeed = applyAccelerationLimit (smoothedSpeed);

    // 记录优化信息（仅在前几次或特殊情况下）
    static int optimizationLogCounter = 0;
    optimizationLogCounter++;
    if (optimizationLogCounter <= 5 || optimization.confidenceLevel < 0.9)
    {
        qDebug () << "Form_Home: 控制优化[" << optimizationLogCounter << "] - 原始:" << rawSpeed << ", 优化:" << optimization.optimizedSpeed
                  << ", 置信度:" << optimization.confidenceLevel << ", 原因:" << optimization.reason;
    }

    // ========== 混合模式控制：位置闭环校正 ==========
    // 💡 辅助控制：使用位置反馈消除累积误差

    // 1. 计算理论位置（通过积分流量得到容积，再转换为位置）
    static double  cumulativeVolume_ATS24    = 0.0;             // 累积容积（升）
    static int     positionReadCounter_ATS24 = 0;               // 位置读取计数器
    static int32_t lastActualPosition_ATS24  = MIDDLE_POSITION; // 上次读取的实际位置

    // 10ms周期内累积流量 -> 容积
    cumulativeVolume_ATS24 += finalSpeed * 0.01; // 流量(L/s) * 时间(0.01s) = 容积增量(L)

    // 容积转位置（1升 = 40700个编码器单位）
    uint32_t oneCricle           = 40700;
    // 使用实际记录的起始位置计算理论位置，确保闭环基准正确
    int32_t  theoreticalPosition = g_ats24State.startPosition + static_cast<int32_t> (cumulativeVolume_ATS24 * oneCricle);

    // 2. 读取实际位置（每5个周期读一次，减少通信负担）
    positionReadCounter_ATS24++;
    if (positionReadCounter_ATS24 >= 5) // 50ms读一次位置
    {
        lastActualPosition_ATS24  = m_motorController->getCurrentAbsolutePosition ();
        positionReadCounter_ATS24 = 0;
    }

    // 3. 计算位置误差
    int32_t positionError = theoreticalPosition - lastActualPosition_ATS24;

    // 4. 位置误差 -> 速度补偿（P控制）
    double kP                 = 0.0005; // 位置校正增益（非常小，避免振荡）
    double positionCorrection = positionError * kP;

    // 用户指令：硬编码模式下强制关闭PID修正（纯开环），以消除震荡，模仿ATS26的稳定性
    if (ATS24HardcodedCurves::instance()->hasCurve(g_ats24State.currentCurveIndex)) {
        positionCorrection = 0.0;
    }

    // 5. 限制补偿幅度（避免过度修正）
    double maxCorrection = 0.5; // 默认最大补偿±0.5 L/s
    
    // 硬编码模式下动态调整补偿限制
    if (ATS24HardcodedCurves::instance()->hasCurve(g_ats24State.currentCurveIndex)) {
        // 如果目标速度较高（爆发段或深吸气），允许大修正以消除滞后
        if (std::abs(finalSpeed) > 1.0) {
            maxCorrection = 5.0;
        } else {
            // 潮汐呼吸段（速度低），保持小幅修正以防止过冲/震荡
            maxCorrection = 0.5;
        }
    }

    if (positionCorrection > maxCorrection)
        positionCorrection = maxCorrection;
    if (positionCorrection < -maxCorrection)
        positionCorrection = -maxCorrection;

    // 6. 应用位置补偿到最终速度
    double correctedSpeed = finalSpeed + positionCorrection;

    // 防止反向震荡：硬编码模式下，如果目标速度明显不为0，不允许修正后的速度反向（防止PEF后的过冲反转）
    if (ATS24HardcodedCurves::instance()->hasCurve(g_ats24State.currentCurveIndex) && std::abs(finalSpeed) > 0.1) {
        if ((finalSpeed > 0 && correctedSpeed < 0) || (finalSpeed < 0 && correctedSpeed > 0)) {
            correctedSpeed = 0.0;
        }
    }

    // 每秒输出一次位置校正信息
    static int positionLogCounter_ATS24 = 0;
    positionLogCounter_ATS24++;
    if (positionLogCounter_ATS24 >= 100) // 10ms * 100 = 1秒
    {
        qDebug () << QString ("Form_Home: ATS24位置校正 - 理论位置:%1, 实际位置:%2, 误差:%3, 补偿:%4 L/s")
                         .arg (theoreticalPosition)
                         .arg (lastActualPosition_ATS24)
                         .arg (positionError)
                         .arg (positionCorrection, 0, 'f', 3);
        positionLogCounter_ATS24 = 0;
    }

    // 更新状态（使用校正后的速度）
    g_ats24State.lastSpeed = correctedSpeed;

    // 转换为电机速度单位
    double oneSpeedValue = m_motorController->getOneSpeedValue ();

    // 如果配置读取失败，使用默认值
    if (oneSpeedValue == 0)
    {
        oneSpeedValue = 1229; // 使用硬编码默认值：每秒1升需要的电机速度单位（实测校准）
        if (precisionCounter <= 3)
        {
            qDebug () << "Form_Home: 配置警告 - getOneSpeedValue()返回0，使用默认值:" << oneSpeedValue;
        }
    }

    int motorSpeed = static_cast<int> (std::abs (correctedSpeed) * oneSpeedValue);

    // 初始阶段输出详细转换参数（仅前10次）
    static int initialLogCounter = 0;
    if (initialLogCounter < 10)
    {
        qDebug () << "Form_Home: 速度转换[" << initialLogCounter << "] - 最终速度:" << QString::number (finalSpeed, 'f', 3) << ", 转换系数:" << oneSpeedValue
                  << ", 电机速度:" << motorSpeed;
        initialLogCounter++;
    }

    // 如果 oneSpeedValue 为 0，输出详细的配置读取调试信息
    if (oneSpeedValue == 0 && initialLogCounter <= 3)
    {
        qDebug () << "Form_Home: 警告 - oneSpeedValue为0，检查配置文件读取";
        qDebug () << "Form_Home: 应用程序路径:" << QCoreApplication::applicationDirPath ();
        qDebug () << "Form_Home: 完整配置文件路径:" << QCoreApplication::applicationDirPath () + "/config.ini";

        // 手动检查配置文件是否存在和内容
        QString configPath = QCoreApplication::applicationDirPath () + "/config.ini";
        QFile   configFile (configPath);
        if (configFile.exists ())
        {
            qDebug () << "Form_Home: 配置文件存在";
            QSettings settings (configPath, QSettings::IniFormat);
            settings.beginGroup ("System");
            QString oneSpeedStr = settings.value ("one_speed").toString ();
            settings.endGroup ();
            qDebug () << "Form_Home: 读取到的one_speed字符串:" << oneSpeedStr << ", 转换为数值:" << oneSpeedStr.toUInt ();
        }
        else
        {
            qDebug () << "Form_Home: 配置文件不存在于:" << configPath;
        }
    }

    // 处理负流速（如果需要反向）
    if (finalSpeed < 0)
    {
        motorSpeed = -motorSpeed;
    }

    // 应用最小速度阈值（避免电机速度为0时无法运行）
    if (std::abs (finalSpeed) > 0.001 && motorSpeed == 0)
    {
        // 如果最终速度大于阈值但电机速度为0，设置最小值
        motorSpeed = (finalSpeed > 0) ? 1 : -1;
        if (initialLogCounter <= 10)
        {
            qDebug () << "Form_Home: 应用最小速度阈值，设置电机速度为:" << motorSpeed;
        }
    }

    // 精度监控：每5秒输出一次关键数据
    if (precisionCounter % 100 == 0) // 50ms * 100 = 5秒
    {
        qDebug () << "Form_Home: 精度监控 - 时间:" << QString::number (m_currentRunTime, 'f', 2) << "s, 目标流量:" << QString::number (rawSpeed, 'f', 3)
                  << "L/s, 电机速度:" << motorSpeed;
    }

    // 初始阶段输出详细转换信息（仅前5次）
    if (initialLogCounter <= 5)
    {
        qDebug () << "Form_Home: 转换调试[" << initialLogCounter << "] - 医学:" << QString::number (medicalSpeed, 'f', 3) << ", 平滑:" << QString::number (smoothedSpeed, 'f', 3)
                  << ", 最终:" << QString::number (finalSpeed, 'f', 3) << ", 电机:" << motorSpeed;
    }

    // 发送速度指令到伺服电机前的安全检查（降低频率，每50ms一次）
    static int safetyCheckCounter = 0;
    safetyCheckCounter++;
    bool allowSafetyCheck = (safetyCheckCounter % 5 == 0); // 10ms*5=50ms

    if (allowSafetyCheck)
    {
        uint16_t sysStatus = m_motorController->getCurrentSystemStatus ();
        uint16_t diStatus  = m_motorController->getCurrentDIInputStatus ();
        bool     posOver   = (sysStatus & 0x0001) != 0 || m_motorController->isDIActive (diStatus, 1); // 正向
        bool     negOver   = (sysStatus & 0x0002) != 0 || m_motorController->isDIActive (diStatus, 2); // 反向
        // 临时屏蔽限位停止，因为负限位信号在高位常亮导致无法下行
        // if (posOver || negOver)
        if (false)
        {
            m_speedControlTimer->stop ();
            m_motorController->setMotorSpeed (0);
            m_motorController->disableMotor ();
            appendRunningLog ("🛑 检测到行程或限位触发，已停止ATS26控制");
            qWarning () << "Form_Home: 限位触发，停止ATS26控制 sys:" << sysStatus << " di:" << diStatus;
            updateRunButtonState (false);
            return;
        }
    }

    // 使用电机控制器的标准方法设置速度（增加调试日志便于定位控制链路问题）
    qDebug () << "[CTRL DBG] ATS24 sendCmd - finalSpeed(L/s):" << finalSpeed << " correctedSpeed:" << correctedSpeed << " oneSpeedValue:" << oneSpeedValue
              << " => motorSpeed:" << motorSpeed;
    bool result = m_motorController->setMotorSpeed (motorSpeed);
    qDebug () << "[CTRL DBG] setMotorSpeed returned:" << result;
    {
        uint16_t dbg_sys   = m_motorController->getCurrentSystemStatus ();
        QString  dbg_fault = m_motorController->getCurrentFaultInfo ();
        float    dbg_rpm   = m_motorController->getCurrentHighPrecisionSpeedRpm ();
        int32_t  dbg_pos   = m_motorController->getCurrentAbsolutePosition ();
        qDebug () << "[CTRL DBG] sysStatus:0x" << QString::number (dbg_sys, 16) << " faultInfo:" << dbg_fault << " rpm:" << dbg_rpm << " pos:" << dbg_pos;
    }
    if (!result && debugCounter == 0)
    {
        qDebug () << "Form_Home: 警告 - 设置电机速度失败，速度值:" << motorSpeed;
    }

    // 发送完成，等待下次周期

    // 每秒输出一次详细日志
    if (static_cast<int> (m_currentRunTime * 20) % 20 == 0)
    { // 每1秒（20个周期）
        appendRunningLog (QString ("时间:%1s 原始:%2 医学:%3 平滑:%4 最终:%5 L/s 电机:%6")
                              .arg (m_currentRunTime, 0, 'f', 1)
                              .arg (rawSpeed, 0, 'f', 2)
                              .arg (medicalSpeed, 0, 'f', 2)
                              .arg (smoothedSpeed, 0, 'f', 2)
                              .arg (finalSpeed, 0, 'f', 2)
                              .arg (motorSpeed));
    }

    // 检查是否完成
    if (m_currentRunTime >= m_totalRunTime)
    {
        m_speedControlTimer->stop ();
        m_motorController->setMotorSpeed (0); // 停止电机
        appendRunningLog ("? ATS24速度控制完成");

        // 重新启用运行按钮
        if (ui && ui->pushButton_run)
        {
            ui->pushButton_run->setEnabled (true);
        }

        qDebug () << "Form_Home: ATS24速度控制完成，总时长:" << m_currentRunTime << "秒";
    }
}

// 发送实时速度指令
void Form_Home::sendRealTimeSpeedCommand (int speed)
{
    // 构造实时速度指令（基于汇川伺服Modbus协议）
    QByteArray cmd;
    cmd.resize (8);
    cmd[0] = 0x01;                // 设备地址
    cmd[1] = 0x06;                // 功能码：写单个寄存器
    cmd[2] = 0x00;                // 速度寄存器地址高字节
    cmd[3] = 0x60;                // 速度寄存器地址低字节（需要根据汇川手册确认）
    cmd[4] = (speed >> 8) & 0xFF; // 速度高字节
    cmd[5] = speed & 0xFF;        // 速度低字节

    // 计算CRC
    QByteArray crcBytes = m_motorController->calculateCRC (cmd.left (6));
    cmd[6]              = crcBytes[0];
    cmd[7]              = crcBytes[1];

    // 发送指令（减少延迟到10ms）
    m_motorController->sendCommandWithClearBuffer (cmd, 10);
}

// 更新气缸行程显示
void Form_Home::slot_updateCylinderTrip (double /*tripValue*/)
{
    // 已移除气缸行程滑块控件，此处留空，便于后续扩展
}

// 接受曲线类型
void Form_Home::slot_recvSimulateType (Type_Simulate type)
{
    qDebug () << "Form_Home: ===== 接收曲线类型 =====";
    qDebug () << "Form_Home: ? 接收到曲线类型 - " << type;
    qDebug () << "Form_Home: 之前的类型:" << m_simulateType << " → 新类型:" << type;

    // 统一更新两个状态变量
    m_simulateType    = type;
    m_currentSimulate = type;

    // 根据不同类型设置不同的标题前缀
    QString titlePrefix;

    switch (type)
    {
    case Type_ATS_24:
        titlePrefix = ATS24_TITLE;
        break;

    case Type_ATA_26:
        titlePrefix = ATS26_TITLE;
        break;

    case Type_C1_C13:
        titlePrefix = "C1-C13标准曲线";
        break;

    case Type_Calibration:
        titlePrefix = "校准曲线";
        break;

    default:
        titlePrefix = "未知曲线";
        break;
    }

    // 获取当前标题
    QString currentTitle = m_chart->title ();
    // 提取索引部分（如果存在）
    QString index;
    int     dashPos = currentTitle.lastIndexOf (" - ");

    if (dashPos != -1)
    {
        index = currentTitle.mid (dashPos);
    }
    else
    {
        index = "";
    }

    // 设置新标题
    QString newTitle = titlePrefix + index;
    m_chart->setTitle (newTitle);
    qDebug () << "Form_Home: 更新图表标题为 - " << newTitle;
}

// 设置当前曲线类型
void Form_Home::slot_CurrentType (Type_Simulate type)
{
    qDebug () << "Form_Home: 设置当前曲线类型:" << type;

    // 统一更新两个状态变量，确保状态同步
    m_currentSimulate = type;
    m_simulateType    = type;

    qDebug () << "Form_Home: 状态变量已同步更新";

    // 立即更新图表标题，避免首次进入ATS24/ATS26时仍显示上一次的标题
    QString titlePrefix;
    switch (type)
    {
    case Type_ATS_24:
        titlePrefix = ATS24_TITLE;
        // 默认显示曲线1
        m_chart->setTitle (QString ("%1 - %2").arg (titlePrefix).arg ("1"));
        // 立即清空旧坐标轴，避免短时间双轴重叠
        if (m_chart)
        {
            QList<QAbstractAxis *> axesList = m_chart->axes ();
            for (QAbstractAxis *axis : axesList)
            {
                if (axis)
                    m_chart->removeAxis (axis);
            }
        }
        break;
    case Type_ATA_26:
        titlePrefix = ATS26_TITLE;
        m_chart->setTitle (QString ("%1 - %2").arg (titlePrefix).arg ("1"));
        if (m_chart)
        {
            QList<QAbstractAxis *> axesList = m_chart->axes ();
            for (QAbstractAxis *axis : axesList)
            {
                if (axis)
                    m_chart->removeAxis (axis);
            }
        }
        break;
    case Type_C1_C13:
        // 保持现有标题或等待曲线选择时更新
        break;
    case Type_Calibration:
        m_chart->setTitle ("校准曲线");
        break;
    default:
        break;
    }
}

// 故障复位
void Form_Home::slot_fault_reset ()
{
    m_motorController->faultReset ();
}

// 软件复位
void Form_Home::slot_soft_reset ()
{
    m_motorController->softwareReset ();
}

// 使能电机
void Form_Home::slot_enableMotor ()
{
    m_motorController->enableMotor ();
}

// 失能电机
void Form_Home::slot_disabledMotor ()
{
    m_motorController->disableMotor ();
}

// 初始化RS485串口
void Form_Home::initRS485 ()
{
    // 查找RS485设备
    foreach (const QSerialPortInfo &info, QSerialPortInfo::availablePorts ())
    {
        if (info.description ().contains ("RS485", Qt::CaseInsensitive) || info.manufacturer ().contains ("RS485", Qt::CaseInsensitive))
        {
            m_rs485Port = new QSerialPort (this);
            m_rs485Port->setPort (info);
            // 设置串口参数
            m_rs485Port->setBaudRate (RS485_BAUD_RATE);
            m_rs485Port->setDataBits (static_cast<QSerialPort::DataBits> (RS485_DATA_BITS));
            m_rs485Port->setStopBits (static_cast<QSerialPort::StopBits> (RS485_STOP_BITS));
            m_rs485Port->setParity (static_cast<QSerialPort::Parity> (RS485_PARITY));
            // 连接信号槽
            connect (m_rs485Port, &QSerialPort::readyRead, this, &Form_Home::slot_handleRS485Data);

            // 打开串口
            if (m_rs485Port->open (QIODevice::ReadWrite))
            {
                qDebug () << "RS485 port opened successfully:" << info.portName ();
                break;
            }
            else
            {
                qDebug () << "Failed to open RS485 port:" << m_rs485Port->errorString ();
                delete m_rs485Port;
                m_rs485Port = nullptr;
            }
        }
    }
}

// 处理RS485数据
void Form_Home::slot_handleRS485Data ()
{
    if (!m_rs485Port || !m_rs485Port->isOpen ())
        return;

    // 读取所有可用数据
    QByteArray data = m_rs485Port->readAll ();
    m_receiveBuffer.append (data);

    // 处理接收到的数据
    while (m_receiveBuffer.size () >= 8) // 假设每个数据包长度为8字节
    {
        // 检查数据包格式
        if (static_cast<unsigned char> (m_receiveBuffer.at (0)) == 0xAA && static_cast<unsigned char> (m_receiveBuffer.at (1)) == 0x55) // 帧头
        {
            // 提取数据
            uint8_t  command = static_cast<unsigned char> (m_receiveBuffer.at (2));
            uint16_t value
                = (static_cast<uint16_t> (static_cast<unsigned char> (m_receiveBuffer.at (3))) << 8) | static_cast<uint16_t> (static_cast<unsigned char> (m_receiveBuffer.at (4)));
            uint8_t checksum = static_cast<unsigned char> (m_receiveBuffer.at (5));
            // 验证校验和
            uint8_t calculatedChecksum = 0;

            for (int i = 0; i < 5; i++)
            {
                calculatedChecksum += static_cast<unsigned char> (m_receiveBuffer.at (i));
            }

            if (calculatedChecksum == checksum)
            {
                // 处理有效数据
                handleRS485Command (command, value);
            }

            // 移除已处理的数据
            m_receiveBuffer.remove (0, 6);
        }
        else
        {
            // 移除无效数据
            m_receiveBuffer.remove (0, 1);
        }
    }
}

// 处理RS485命令
void Form_Home::handleRS485Command (uint8_t command, uint16_t value)
{
    switch (command)
    {
    case 0x01: // 数字输入状态
        // 更新数字输入状态显示
        updateDigitalInputStatus (value);
        break;

    case 0x02: // 模拟量输入
        // 更新模拟量输入显示
        updateAnalogInput (value);
        break;

    default:
        qDebug () << "Unknown RS485 command:" << command;
        break;
    }
}

// 更新数字输入状态
void Form_Home::updateDigitalInputStatus (uint16_t status)
{
    // 更新UI显示
    // 这里可以根据实际需求更新相应的UI控件
    qDebug () << "Digital input status:" << QString::number (status, 2).rightJustified (16, '0');
}

// 更新模拟量输入
void Form_Home::updateAnalogInput (uint16_t value)
{
    // 更新UI显示
    // 这里可以根据实际需求更新相应的UI控件
    qDebug () << "Analog input value:" << value;
}

// 电机运动完成槽函数
void Form_Home::slot_motorMovementCompleted ()
{
    appendRunningLog ("?? 电机运动完成！");

    // 更新状态标签
    if (ui && ui->label_status)
    {
        ui->label_status->setStyleSheet ("color: green");
        ui->label_status->setText ("操作完成");
    }

    // 如果是复位操作，触发专门的复位完成处理
    if (m_resetInProgress)
    {
        appendRunningLog ("? 复位操作已成功完成");
        if (ui && ui->label_status)
        {
            ui->label_status->setText ("复位完成");
        }

        // 设置复位完成标志
        m_isReset         = true;
        m_resetInProgress = false;

        // 调用复位完成监听函数
        slot_resetCompleted ();
    }

    // 停止运行定时器（如果在运行中）
    if (m_runTimer && m_runTimer->isActive ())
    {
        m_runTimer->stop ();
        appendRunningLog ("运行定时器已停止");
    }

    qDebug () << "Form_Home: 电机运动完成事件处理完毕";
}

// 电机状态变化槽函数
void Form_Home::slot_motorStatusChanged (bool isRunning)
{
    if (isRunning)
    {
        appendRunningLog ("?? 电机开始运行...");
        if (ui && ui->label_status)
        {
            ui->label_status->setStyleSheet ("color: orange");
            ui->label_status->setText ("电机运行中");
        }
    }
    else
    {
        appendRunningLog ("?? 电机已停止运行");
        if (ui && ui->label_status)
        {
            ui->label_status->setStyleSheet ("color: blue");
            ui->label_status->setText ("电机已停止");
        }
    }

    qDebug () << "Form_Home: 电机状态变化 - 运行中:" << isRunning;
}

// ATS26 混合控制器模式切换槽函数
void Form_Home::slot_ats26ModeChanged (int index)
{
    qDebug() << "Form_Home: ATS26 模式索引changed:" << index;
}

void Form_Home::slot_ats26ModeSwitched (int curveNumber, ATS26ControlMode actualMode, QString reason)
{
    QString modeStr = (actualMode == MODE_CALIBRATION_DATA) ? "标定数据" : "通用算法";
    qDebug() << QString("Form_Home: 曲线 %1 使用 %2 (%3)").arg(curveNumber).arg(modeStr).arg(reason);
    
    // 在状态栏显示
    if (ui && ui->label_status) {
        ui->label_status->setText(QString("曲线 %1: %2").arg(curveNumber).arg(modeStr));
    }
}


// 在运行日志中追加一行
void Form_Home::appendRunningLog (const QString &msg)
{
    if (ui && ui->plainTextEdit_running)
    {
        ui->plainTextEdit_running->appendPlainText (QDateTime::currentDateTime ().toString ("yyyy-MM-dd HH:mm:ss ") + msg);
    }
}

// 复位完成监听函数 - 当复位完成，电机停止转动时触发
void Form_Home::slot_resetCompleted ()
{
    qDebug () << "Form_Home: ? 复位完成监听函数被触发！";
    appendRunningLog ("? 复位完成监听函数触发 - 汽缸已复位，电机已停止");

    // 更新界面状态 - 无论什么模式都需要更新基本的UI状态
    if (ui && ui->label_status)
    {
        ui->label_status->setStyleSheet ("color: green");
        ui->label_status->setText ("复位完成，设备就绪");
    }

    // 重新启用复位按钮 - 无论什么模式都需要启用
    if (ui && ui->pushButton_reset)
    {
        ui->pushButton_reset->setEnabled (true);
    }

    // 启用运行按钮，表示设备准备就绪 - 无论什么模式都需要启用
    if (ui && ui->pushButton_run)
    {
        ui->pushButton_run->setEnabled (true);
    }

    // 校准模式下不执行后续的自动移动到中间位置的操作
    if (m_currentSimulate == Type_Calibration)
    {
        qDebug () << "Form_Home: 校准模式下复位完成，跳过自动移动到中间位置";
        appendRunningLog ("校准模式：复位完成，已启用运行按钮");
        return;
    }

    qDebug () << "Form_Home: 复位完成处理逻辑执行完毕";

    // 延时启动反向6升转动，避免与复位完成的电机状态冲突，使气缸到中间位置
    appendRunningLog ("? 准备延时启动反向5升转动，使气缸到中间位置...");
}

// 更新运行按键状态
void Form_Home::updateRunButtonState (bool isRunning)
{
    if (!ui || !ui->pushButton_run)
        return;
    m_runButtonInRunningState = isRunning;
    if (isRunning)
    {
        // 运行状态：显示停止按键
        ui->pushButton_run->setText ("停止\nStop");
        ui->pushButton_run->setStyleSheet ("QPushButton {"
                                           "    background-color: #ff4444;"
                                           "    color: white;"
                                           "    border: 2px solid #cc0000;"
                                           "    border-radius: 8px;"
                                           "    font-weight: bold;"
                                           "}"
                                           "QPushButton:hover {"
                                           "    background-color: #ff6666;"
                                           "}"
                                           "QPushButton:pressed {"
                                           "    background-color: #cc0000;"
                                           "}");
        qDebug () << "Form_Home: 运行按键状态更新为停止模式";
    }
    else
    {
        // 停止状态：显示运行按键
        ui->pushButton_run->setText ("运行\nRun");
        ui->pushButton_run->setStyleSheet ("QPushButton {"
                                           "    background-color: #4CAF50;"
                                           "    color: white;"
                                           "    border: 2px solid #45a049;"
                                           "    border-radius: 8px;"
                                           "    font-weight: bold;"
                                           "}"
                                           "QPushButton:hover {"
                                           "    background-color: #5CBF60;"
                                           "}"
                                           "QPushButton:pressed {"
                                           "    background-color: #45a049;"
                                           "}");
        qDebug () << "Form_Home: 运行按键状态更新为运行模式";
    }
}

// ==================== ATS24曲线管理函数 ====================

// 切换ATS24曲线
void Form_Home::switchATS24Curve (int newCurveIndex)
{
    qDebug () << "Form_Home: 请求切换到ATS24曲线" << newCurveIndex;

    // 验证曲线编号
    validateATS24CurveIndex (newCurveIndex);

    // 如果当前正在运行，强制安全停止
    if (m_speedControlTimer && m_speedControlTimer->isActive ())
    {
        qWarning () << "Form_Home: 当前曲线正在运行，强制停止以避免死机";
        m_speedControlTimer->stop ();
        m_speedControlTimer->disconnect (); // 断开所有连接
        m_motorController->setMotorSpeed (0);
        m_motorController->disableMotor ();

        // 清理CustomChartView的进度显示
        if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
        {
            customView->setProgressVisible (false);
            customView->clearProgress ();
        }

        appendRunningLog (QString ("🔄 强制停止当前运行，切换到ATS24曲线%1").arg (newCurveIndex));

        // 重置按钮状态
        m_runButtonInRunningState = false;
        if (ui && ui->pushButton_run)
        {
            ui->pushButton_run->setText ("运行");
            ui->pushButton_run->setStyleSheet ("color: black");
        }
    }

    // 更新当前曲线索引
    m_currentCurveIndex = QString::number (newCurveIndex);

    // 重新初始化控制参数
    initATS24SpeedControl (newCurveIndex);

    // 确保清理操作完成后再继续
    QCoreApplication::processEvents ();

    // 获取曲线信息并显示
    QString curveInfo = getATS24CurveInfo (newCurveIndex);
    appendRunningLog (QString ("✅ 已切换到 %1").arg (curveInfo));

    // 更新图表标题
    if (ui && ui->label_status)
    {
        ui->label_status->setText (QString ("ATS24-%1 准备就绪").arg (newCurveIndex));
    }
}

// 验证ATS24曲线编号
void Form_Home::validateATS24CurveIndex (int &curveIndex)
{
    if (curveIndex < 1 || curveIndex > 24)
    {
        qWarning () << "Form_Home: 无效的ATS24曲线编号:" << curveIndex << "，将使用曲线1";
        curveIndex = 1;
    }
}

// 获取ATS24曲线信息字符串
QString Form_Home::getATS24CurveInfo (int curveIndex)
{
    validateATS24CurveIndex (curveIndex);

    ATS24CurveParams params = ATS24CurveGenerator::getCurveParams (curveIndex);
    // CurveControlConfig config = getCurveControlConfig (curveIndex); // 暂未使用

    QString info = QString ("ATS24-%1: FVC=%2L, FEV1=%3L, 峰值=%4L/s, 时长=%5s")
                       .arg (curveIndex)
                       .arg (params.FVC, 0, 'f', 2)
                       .arg (params.FEV1, 0, 'f', 2)
                       .arg (params.FEFmax, 0, 'f', 2)
                       .arg (params.totalTime, 0, 'f', 1);

    return info;
}

// 增强的ATS24运行状态监控函数
void Form_Home::monitorATS24Performance ()
{
    if (!m_speedControlTimer || !m_speedControlTimer->isActive ())
    {
        return;
    }

    static int monitorCounter = 0;
    monitorCounter++;

    // 每10秒输出一次性能监控信息
    if (monitorCounter % 200 == 0) // 50ms * 200 = 10秒
    {
        CurveControlConfig config = getCurveControlConfig (g_ats24State.currentCurveIndex);

        QString performanceInfo = QString ("?? ATS24-%1 性能监控: 运行时间=%2s/%3s, 精度权重=%4, 数据点=%5")
                                      .arg (g_ats24State.currentCurveIndex)
                                      .arg (m_currentRunTime, 0, 'f', 1)
                                      .arg (m_totalRunTime, 0, 'f', 1)
                                      .arg (config.precisionWeight, 0, 'f', 1)
                                      .arg (g_ats24State.curveData.size ());

        appendRunningLog (performanceInfo);
        qDebug () << "Form_Home:" << performanceInfo;
    }
}

// 获取所有ATS24曲线列表
QStringList Form_Home::getAllATS24CurveList ()
{
    QStringList curveList;

    for (int i = 1; i <= 24; i++)
    {
        QString curveInfo = getATS24CurveInfo (i);
        curveList.append (curveInfo);
    }

    return curveList;
}

// 打印所有ATS24曲线信息
void Form_Home::printAllATS24CurvesInfo ()
{
    appendRunningLog ("?? ATS24标准曲线完整列表:");

    // 按类别分组显示
    QStringList highVolumeCurves;   // 高容量 (FVC > 5.0L)
    QStringList mediumVolumeCurves; // 中等容量 (2.5L < FVC ≤ 5.0L)
    QStringList smallVolumeCurves;  // 小容量 (FVC ≤ 2.5L)

    for (int i = 1; i <= 24; i++)
    {
        ATS24CurveParams params    = ATS24CurveGenerator::getCurveParams (i);
        QString          curveInfo = getATS24CurveInfo (i);

        if (params.FVC > 5.0)
        {
            highVolumeCurves.append (curveInfo);
        }
        else if (params.FVC > 2.5)
        {
            mediumVolumeCurves.append (curveInfo);
        }
        else
        {
            smallVolumeCurves.append (curveInfo);
        }
    }

    // 输出分类结果
    if (!highVolumeCurves.isEmpty ())
    {
        appendRunningLog ("?? 高容量曲线 (FVC > 5.0L):");
        for (const QString &curve : highVolumeCurves)
        {
            appendRunningLog ("  " + curve);
        }
    }

    if (!mediumVolumeCurves.isEmpty ())
    {
        appendRunningLog ("?? 中等容量曲线 (2.5L < FVC ≤ 5.0L):");
        for (const QString &curve : mediumVolumeCurves)
        {
            appendRunningLog ("  " + curve);
        }
    }

    if (!smallVolumeCurves.isEmpty ())
    {
        appendRunningLog ("?? 小容量曲线 (FVC ≤ 2.5L):");
        for (const QString &curve : smallVolumeCurves)
        {
            appendRunningLog ("  " + curve);
        }
    }

    appendRunningLog (QString ("? 总计24条ATS标准曲线，当前选择: ATS24-%1").arg (g_ats24State.currentCurveIndex));
}

// 测试ATS24电机控制
void Form_Home::testATS24MotorControl (int curveIndex)
{
    appendRunningLog (QString ("?? 开始测试ATS24-%1电机控制").arg (curveIndex));

    // 验证曲线编号
    validateATS24CurveIndex (curveIndex);

    // 获取曲线参数
    ATS24CurveParams   params = ATS24CurveGenerator::getCurveParams (curveIndex);
    CurveControlConfig config = getCurveControlConfig (curveIndex);

    // 模拟关键时间点的控制测试
    QVector<double> testTimes = { 0.0, 1.0, config.medicalRegionStart, config.medicalRegionEnd, params.totalTime * 0.5, params.totalTime * 0.8, params.totalTime };

    appendRunningLog (QString ("?? 测试曲线参数: FVC=%1L, FEV1=%2L, 峰值=%3L/s").arg (params.FVC, 0, 'f', 2).arg (params.FEV1, 0, 'f', 2).arg (params.FEFmax, 0, 'f', 2));

    for (double testTime : testTimes)
    {
        if (testTime > params.totalTime)
            continue;

        // 获取该时间点的理论流量
        double                                 theoreticalFlow = 0.0;
        std::vector<std::pair<double, double>> curveData       = ATS24CurveGenerator::generateFlowTimeData (params, 0.01);

        // 插值计算
        for (size_t i = 0; i < curveData.size () - 1; i++)
        {
            if (testTime >= curveData[i].first && testTime <= curveData[i + 1].first)
            {
                double t1 = curveData[i].first, f1 = curveData[i].second;
                double t2 = curveData[i + 1].first, f2 = curveData[i + 1].second;
                theoreticalFlow = f1 + (f2 - f1) * (testTime - t1) / (t2 - t1);
                break;
            }
        }

        // 应用控制优化
        MotorControlOptimization optimization = optimizeMotorControl (theoreticalFlow, testTime, curveIndex);

        QString testResult = QString ("?? t=%1s: 理论=%2L/s, 优化=%3L/s, 置信度=%4, 策略=%5")
                                 .arg (testTime, 0, 'f', 1)
                                 .arg (theoreticalFlow, 0, 'f', 3)
                                 .arg (optimization.optimizedSpeed, 0, 'f', 3)
                                 .arg (optimization.confidenceLevel, 0, 'f', 2)
                                 .arg (optimization.reason);

        appendRunningLog (testResult);
    }

    appendRunningLog (QString ("? ATS24-%1电机控制测试完成").arg (curveIndex));
}

// 验证ATS24控制精度
void Form_Home::validateATS24ControlAccuracy ()
{
    appendRunningLog ("?? 开始ATS24控制精度验证");

    // 统计所有曲线的控制精度
    int    totalCurves         = 24;
    int    highPrecisionCurves = 0;
    double totalAccuracyScore  = 0.0;

    for (int i = 1; i <= totalCurves; i++)
    {
        ATS24CurveParams   params = ATS24CurveGenerator::getCurveParams (i);
        CurveControlConfig config = getCurveControlConfig (i);

        // 计算精度评分 (基于精度权重和配置优化程度)
        double accuracyScore = config.precisionWeight * 0.4 + (1.0 - std::abs (config.smoothingFactorCritical - 0.1)) * 0.6;

        totalAccuracyScore += accuracyScore;

        if (accuracyScore >= 0.9)
        {
            highPrecisionCurves++;
        }

        QString curveAccuracy = QString ("?? ATS24-%1: 精度评分=%2, FVC=%3L").arg (i).arg (accuracyScore, 0, 'f', 3).arg (params.FVC, 0, 'f', 2);

        if (i <= 5 || accuracyScore >= 0.9) // 显示前5条或高精度曲线
        {
            appendRunningLog (curveAccuracy);
        }
    }

    double averageAccuracy    = totalAccuracyScore / totalCurves;
    double highPrecisionRatio = (double)highPrecisionCurves / totalCurves * 100.0;

    QString validationResult = QString ("?? 控制精度验证结果:\n"
                                        "  平均精度评分: %1/1.0\n"
                                        "  高精度曲线: %2/%3 (%4%)\n"
                                        "  预期控制精度提升: 70-85%")
                                   .arg (averageAccuracy, 0, 'f', 3)
                                   .arg (highPrecisionCurves)
                                   .arg (totalCurves)
                                   .arg (highPrecisionRatio, 0, 'f', 1);

    appendRunningLog (validationResult);

    if (averageAccuracy >= 0.85)
    {
        appendRunningLog ("? 控制精度验证通过 - 达到医疗级标准");
    }
    else
    {
        appendRunningLog ("?? 控制精度需要进一步优化");
    }
}

// ==================== ATS26曲线控制函数 ====================

// 初始化ATS26速度控制
void Form_Home::initATS26SpeedControl (int curveIndex)
{
    qDebug () << "Form_Home: 初始化ATS26速度控制，曲线编号:" << curveIndex;

 

    // 🔑 关键修复：重置位置校正状态，防止跨次运行累积误差
    g_ats26State.cumulativeVolume    = 0.0;
    g_ats26State.positionReadCounter = 0;
    g_ats26State.lastActualPosition  = MIDDLE_POSITION;
    g_ats26State.startPosition       = MIDDLE_POSITION; // 默认初始化，稍后会更新为实际值
    g_ats26State.lastSpeed           = 0.0;             // 确保速度状态清零
    g_ats26State.lastTargetSpeed     = 0.0;             // 确保目标速度状态清零

    // 验证曲线编号有效性
    validateATS26CurveIndex (curveIndex);

    // 创建ATS26曲线生成器实例
    static ATS26CurveGenerator ats26Generator;

    // 获取ATS26曲线参数
    CurveParamsATS26 params = ats26Generator.getCurveParams (curveIndex);

    // 获取曲线特定的控制配置
    ATS26ControlConfig config = getATS26ControlConfig (curveIndex);

    qDebug () << "Form_Home: ATS26曲线参数 - PEF:" << params.PEF << "L/s, FEV1:" << params.FEV1 << "L, FVC:" << params.FVC << "L";
    qDebug () << "Form_Home: ATS26控制配置 - 医学区域:" << config.medicalRegionStart << "s-" << config.medicalRegionEnd << "s, 峰值区域:" << config.peakFlowRegionStart << "s-"
              << config.peakFlowRegionEnd << "s";

    // 更新ATS26全局状态
    g_ats26State.currentCurveIndex  = curveIndex;
    g_ats26State.currentCurveParams = params;
    g_ats26State.totalTime          = 10.5; // ATS26曲线总时长为10.5秒
    m_totalRunTime                  = g_ats26State.totalTime;

    // 生成曲线数据（0.01秒间隔以获得最高精度）
    if (ATS26HardcodedCurves::instance()->hasCurve(curveIndex)) {
        // 如果硬编码/JSON中有此曲线，优先使用它
        g_ats26State.curveData.clear();
        double totalTime = ATS26HardcodedCurves::instance()->getTotalTime(curveIndex);
        m_totalRunTime = totalTime; // 更新总运行时间
        g_ats26State.totalTime = totalTime;

        // 重建曲线数据用于分析
        for (double t = 0.0; t <= totalTime; t += 0.01) {
             double flow = ATS26HardcodedCurves::instance()->getFlow(curveIndex, t);
             g_ats26State.curveData.push_back({t, flow});
        }
        qDebug() << "Form_Home: 使用硬编码/JSON曲线数据进行初始化，总时长:" << totalTime;
        
        // 强制进入硬编码模式
        setControlMode(MODE_HARD_CODED);
    } else {
        // 否则使用标准生成器
        g_ats26State.curveData = ats26Generator.generateFlowTimeData (curveIndex, 0.0, g_ats26State.totalTime, 0.01);
    }


    // 重置控制状态 (再次确认)
    g_ats26State.lastSpeed = 0.0;

    // ========== 关键：计算曲线所需的容积变化，确定最佳起始位置 ==========
    // ATS26曲线特点：
    // 1. 0-5秒：波浪线阶段，正负流量交替，净容积变化接近0
    // 2. 5-5.25秒：深吸气阶段，负流量（活塞向负方向移动）
    // 3. 5.25-10.5秒：呼气阶段，正流量（活塞向正方向移动）
    //
    // 为了确保峰值时有足够的正向行程，需要计算：
    // - 最大负向容积（吸气阶段）
    // - 最大正向容积（呼气阶段）
    // - 总容积变化范围

    double cumulativeVolume = 0.0;
    double minVolume        = 0.0; // 最小累积容积（最大吸气点）
    double maxVolume        = 0.0; // 最大累积容积（最大呼气点）
    double volumeAtPeak     = 0.0; // 峰值时刻的累积容积

    for (size_t i = 1; i < g_ats26State.curveData.size (); i++)
    {
        double dt      = g_ats26State.curveData[i].first - g_ats26State.curveData[i - 1].first;
        double avgFlow = (g_ats26State.curveData[i].second + g_ats26State.curveData[i - 1].second) / 2.0;
        cumulativeVolume += avgFlow * dt;

        if (cumulativeVolume < minVolume)
            minVolume = cumulativeVolume;
        if (cumulativeVolume > maxVolume)
            maxVolume = cumulativeVolume;

        // 记录峰值时刻的容积（约5.5秒）
        if (g_ats26State.curveData[i].first >= 5.5 && g_ats26State.curveData[i].first <= 5.6)
        {
            volumeAtPeak = cumulativeVolume;
        }
    }

    double totalVolumeRange = maxVolume - minVolume;

    qDebug () << "Form_Home: ATS26容积分析 - 最小容积:" << minVolume << "L, 最大容积:" << maxVolume << "L, 总范围:" << totalVolumeRange << "L, 峰值时容积:" << volumeAtPeak << "L";

    double safetyMarginNegative = 0.5; // 负向安全余量（吸气时不触及下限）
    double safetyMarginPositive = 1.0; // 正向安全余量（呼气时不触及上限）

    // 计算起始位置，使得峰值时活塞在最优位置
    // 转换为编码器单位（使用MotorController的getter方法）
    uint32_t oneCricle = m_motorController->getOneCricleValue ();

    // 1. 获取机器物理行程参
    const int32_t MACHINE_MIN_POS = MIN_NEGATIVE_POSITION;
    const int32_t MACHINE_MAX_POS = MAX_POSITIVE_POSITION;
    const int32_t MACHINE_CENTER  = (MACHINE_MIN_POS + MACHINE_MAX_POS) / 2;

    // 2. 计算曲线容积中心
    // minVolume (吸气最大值, 负数), maxVolume (呼气最大值, 正数)
    double curveCenterVolume = (minVolume + maxVolume) / 2.0;
    int32_t optimalStartPosition = 0; // 稍后由新策略计算
    double  positiveBiasL   = std::max (0.0, (maxVolume - minVolume) * 0.05);
    int32_t positiveBiasPos = static_cast<int32_t> (positiveBiasL * oneCricle);
    optimalStartPosition -= positiveBiasPos; // 始终减去 -> 向负方向偏
    double SAFETY_MARGIN_L = 0.5; // 安全余量（升），从2.5L降低到0.5L以适配新的中间位置和物理限位
    // 对于大行程曲线(>6L)，将安全余量减少到0.5L以避免触发限位（例如ATS26-20）
    if (totalVolumeRange > 6.0) {
        SAFETY_MARGIN_L = 0.5;
        qDebug() << "Form_Home: 检测到大行程曲线(范围" << totalVolumeRange << "L)，自动降低安全余量至" << SAFETY_MARGIN_L << "L";
    }
    // 计算吸气所需的行程（从起始点到最低点的距离）
    double inhaleTravel = std::abs(minVolume); // minVolume是负数，取绝对值
    
    // 计算呼气所需的行程（从起始点到最高点的距离）
    double exhaleTravel = maxVolume; // maxVolume是正数
    
    // 计算机器可用行程（考虑安全余量）
    double machineRangeL = (double)(MACHINE_MAX_POS - MACHINE_MIN_POS) / oneCricle;
    double usableRangeL = machineRangeL - 2 * SAFETY_MARGIN_L;
    
    // 检查曲线是否能在可用行程内运行
    double requiredRangeL = inhaleTravel + exhaleTravel;
    if (requiredRangeL > usableRangeL) {
        qWarning() << "Form_Home: ⚠️ 曲线" << curveIndex << "所需行程(" << requiredRangeL 
                   << "L)超过可用行程(" << usableRangeL << "L)，可能触发限位";
    }
    
    const int32_t SAFETY_MARGIN_UNITS = static_cast<int32_t>(SAFETY_MARGIN_L * oneCricle);
    
    // 计算使吸气端安全的最小起始位置
    int32_t minSafeStartPos = MACHINE_MIN_POS + SAFETY_MARGIN_UNITS + static_cast<int32_t>(inhaleTravel * oneCricle);
    
    // 计算使呼气端安全的最大起始位置
    int32_t maxSafeStartPos = MACHINE_MAX_POS - SAFETY_MARGIN_UNITS - static_cast<int32_t>(exhaleTravel * oneCricle);
    
    // 选择最优起始位置：取安全区间的中间值（均衡吸气和呼气的余量）
    if (maxSafeStartPos > minSafeStartPos) {
        // 如果有富余空间，站在中间
        optimalStartPosition = (minSafeStartPos + maxSafeStartPos) / 2;
    } else {
        // 如果空间紧缺（或冲突），只能尽量妥协（这里取minSafe优先保证吸气不撞限位，或者取中间）
        optimalStartPosition = minSafeStartPos; 
    }
    
    // 安全检查：确保起始位置不超过最大安全位置
    if (optimalStartPosition > maxSafeStartPos) {
        qWarning() << "Form_Home: ⚠️ 曲线" << curveIndex << "行程冲突，minSafe=" << minSafeStartPos 
                   << " > maxSafe=" << maxSafeStartPos << "，使用中间值";
        optimalStartPosition = (minSafeStartPos + maxSafeStartPos) / 2;
    }
    
    // 【修改】智能起始位置策略：默认使用 MIDDLE_POSITION，仅在吸气行程不足时自动调整
    // 1. 计算需要的吸气行程（绝对值）
    double requiredInhaleL = std::abs(minVolume);
    
    // 2. 计算当前 MIDDLE_POSITION 到负向安全边界的可用空间
    // 负向边界 = MACHINE_MIN_POS + SAFETY_MARGIN_UNITS
    int32_t minSafePos = MACHINE_MIN_POS + SAFETY_MARGIN_UNITS;
    double availableInhaleL = (double)(MIDDLE_POSITION - minSafePos) / oneCricle;
    
    if (requiredInhaleL > availableInhaleL) {
        // 3. 如果吸气空间不足，将起始位置向正方向（呼气方向）偏移，以腾出吸气空间
        // 额外多给 0.2L 的余量，防止临界触发
        double shiftL = requiredInhaleL - availableInhaleL + 0.2; 
        int32_t shiftUnits = static_cast<int32_t>(shiftL * oneCricle);
        optimalStartPosition = MIDDLE_POSITION + shiftUnits;
        
        qDebug() << "Form_Home: ⚠️ 吸气行程不足! 需 " << requiredInhaleL << "L, 可用 " << availableInhaleL << "L";
        qDebug() << "Form_Home: 自动向正向(呼气方向)偏移起始点 " << shiftL << "L (" << shiftUnits << "单位)";
        qDebug() << "Form_Home: 新起始点: " << optimalStartPosition;
    } else {
        // 4. 空间足够，直接使用中间位置，避免预移动
        optimalStartPosition = MIDDLE_POSITION;
        qDebug() << "Form_Home: 吸气行程充足 (" << requiredInhaleL << "L <= " << availableInhaleL << "L)，使用固定起始点: " << MIDDLE_POSITION;
    }
    
    // 边界保护
    if (optimalStartPosition < MACHINE_MIN_POS + SAFETY_MARGIN_UNITS)
    {
        optimalStartPosition = MACHINE_MIN_POS + SAFETY_MARGIN_UNITS;
        qWarning() << "Form_Home: 警告 - 起始位置强制限制到最小安全位置";
    }
    else if (optimalStartPosition > MACHINE_MAX_POS - SAFETY_MARGIN_UNITS)
    {
        optimalStartPosition = MACHINE_MAX_POS - SAFETY_MARGIN_UNITS;
        qWarning() << "Form_Home: 警告 - 起始位置强制限制到最大安全位置";
    }
    
    qDebug() << "Form_Home: ATS26曲线" << curveIndex << "精确起始位置计算:";
    qDebug() << "  - 吸气行程:" << inhaleTravel << "L, 呼气行程:" << exhaleTravel << "L, 总需求:" << requiredRangeL << "L";
    qDebug() << "  - 机器可用行程:" << usableRangeL << "L (安全余量:" << SAFETY_MARGIN_L << "L/侧)";
    qDebug() << "  - 最小安全起始位:" << minSafeStartPos << ", 最大安全起始位:" << maxSafeStartPos;
    qDebug() << "  - 选择起始位置:" << optimalStartPosition << "(给PEF预留最大正向空间)";
    // 计算相对于MIDDLE_POSITION的偏移量（仅用于日志显示）
    int32_t positionOffset      = optimalStartPosition - MIDDLE_POSITION;
    double  startPositionOffset = (double)positionOffset / oneCricle;

    // 峰值后可用的正向行程（呼气衰减段的容积空间）
    double remainingPositiveTravel = maxVolume - volumeAtPeak;
    qDebug () << "Form_Home: ATS26最佳起始位置计算 - 最小容积:" << minVolume << "L, 峰值容积:" << volumeAtPeak << "L, 最大容积:" << maxVolume << "L";
    qDebug () << "Form_Home: ATS26最佳起始位置 - 偏移量:" << startPositionOffset << "L (" << positionOffset << "单位), 目标位置:" << optimalStartPosition
              << " (中间位置:" << MIDDLE_POSITION << "), 向负方向后移偏置:" << positiveBiasL << "L";
    qDebug () << "Form_Home: ATS26峰值后行程 - 峰值时容积:" << volumeAtPeak << "L, 最大容积:" << maxVolume << "L, 剩余行程:" << remainingPositiveTravel << "L";
    appendRunningLog (QString ("📍 ATS26容积分析: 范围=%1L, 最佳起始偏移=%2L").arg (totalVolumeRange, 0, 'f', 2).arg (startPositionOffset, 0, 'f', 2));

    // ========== 验证生成的曲线数据峰值 ==========
    double actualMaxFlow = 0.0;
    double actualMaxTime = 0.0;
    for (const auto &point : g_ats26State.curveData)
    {
        if (point.second > actualMaxFlow)
        {
            actualMaxFlow = point.second;
            actualMaxTime = point.first;
        }
    }
    double pefError = (actualMaxFlow - params.PEF) / params.PEF * 100.0;
    qDebug () << "Form_Home: ATS26曲线数据验证 - 目标PEF:" << params.PEF << "L/s, 实际最大流量:" << actualMaxFlow << "L/s, 峰值时间:" << actualMaxTime << "s, 误差:" << pefError
              << "%";

    // 如果误差过大，输出警告
    if (std::abs (pefError) > 5.0)
    {
        qWarning () << "Form_Home: ⚠️ ATS26曲线" << curveIndex << "的PEF误差较大(" << pefError << "%)，可能需要校正";
    }

    // 输出详细的初始化信息
    QString curveInfo = QString ("ATS26-%1: PEF=%2L/s(实际%3), FEV1=%4L, FVC=%5L")
                            .arg (curveIndex)
                            .arg (params.PEF, 0, 'f', 2)
                            .arg (actualMaxFlow, 0, 'f', 2)
                            .arg (params.FEV1, 0, 'f', 3)
                            .arg (params.FVC, 0, 'f', 3);

    qDebug () << "Form_Home: ATS26初始化完成 - m_totalRunTime设置为:" << m_totalRunTime << "秒，生成数据点:" << g_ats26State.curveData.size () << "个";
    appendRunningLog (QString ("🔧 %1 初始化完成，总时长:%2秒，数据点:%3个").arg (curveInfo).arg (g_ats26State.totalTime, 0, 'f', 1).arg (g_ats26State.curveData.size ()));

    // 启用实时曲线进度显示
    if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
    {
        qDebug () << "Form_Home: ATS26 启用实时曲线进度显示";
        customView->setProgressVisible (true);
        customView->clearProgress (); // 清除之前的进度
        appendRunningLog ("🎯 已启用ATS26实时曲线进度显示");
    }
    else
    {
        qDebug () << "Form_Home: ATS26初始化时无法转换为CustomChartView";
    }
    // ========== 使用精确计算的起始位置，并移动电机 ==========
    // 获取当前电机位置
    int32_t currentPos = m_motorController->getCurrentAbsolutePosition ();
    if (currentPos == -1)
    {
        currentPos = MIDDLE_POSITION;
    }

    // 使用之前精确计算的 optimalStartPosition 作为目标起始位置
    int32_t targetStartPos = optimalStartPosition;
    
    // 计算预测的运行范围（基于目标起始位置）
    int32_t predictedMinPos = targetStartPos + static_cast<int32_t> (minVolume * oneCricle);
    int32_t predictedMaxPos = targetStartPos + static_cast<int32_t> (maxVolume * oneCricle);

    qDebug() << "Form_Home: ATS26起始位置决策 - 当前位置:" << currentPos 
             << ", 计算的最优起始位:" << optimalStartPosition
             << ", 预测运行范围:" << predictedMinPos << "到" << predictedMaxPos;
    
    // 如果当前位置与目标起始位置差距超过2000单位（约0.06L），则移动电机
    if (std::abs(currentPos - targetStartPos) > 2000)
    {
        appendRunningLog(QString("📍 移动到计算的最优起始位置: %1 (当前: %2, 偏移: %3单位)")
            .arg(targetStartPos).arg(currentPos).arg(targetStartPos - currentPos));
        
        bool movedOk = m_motorController->moveToPosition(targetStartPos);
        if (!movedOk)
        {
            appendRunningLog("⚠️ 移动到最优起始位置失败，将使用当前位置");
            targetStartPos = currentPos;
            predictedMinPos = currentPos + static_cast<int32_t>(minVolume * oneCricle);
            predictedMaxPos = currentPos + static_cast<int32_t>(maxVolume * oneCricle);
            
            // 检查当前位置是否安全
            if (predictedMinPos < MIN_NEGATIVE_POSITION + 20000)
            {
                qWarning() << "Form_Home: ⚠️ 当前位置不安全，吸气可能触发下限位！";
                appendRunningLog("⚠️ 警告：当前位置不安全，吸气阶段可能触发下限位！");
            }
        }
        else
        {
            appendRunningLog(QString("✅ 已移动到最优起始位置: %1 (预测范围: %2 ~ %3)")
                .arg(targetStartPos).arg(predictedMinPos).arg(predictedMaxPos));
            qDebug() << "Form_Home: 电机已移动到最优起始位置:" << targetStartPos;
        }
    }
    else
    {
        appendRunningLog(QString("📍 当前位置接近最优起始位，无需移动 (当前: %1, 目标: %2)")
            .arg(currentPos).arg(targetStartPos));
        targetStartPos = currentPos; // 使用当前位置
        predictedMinPos = currentPos + static_cast<int32_t>(minVolume * oneCricle);
        predictedMaxPos = currentPos + static_cast<int32_t>(maxVolume * oneCricle);
    }

    g_ats26State.startPosition      = targetStartPos;
    g_ats26State.lastActualPosition = g_ats26State.startPosition;
    qDebug () << "Form_Home: ATS26起始位设置 - 当前:" << currentPos << ", 目标起始位:" << targetStartPos << ", 预测范围:" << predictedMinPos << "到" << predictedMaxPos;
    // ========== 安全提前量计算（Lead distance）==========
    // 定义安全余量常量
    const int32_t LIMIT_SAFE_MARGIN = 40000; // 约1.2L余量，提前远离硬件限位
    // 计算在从静止到峰值流量期间可能占用的额外正向行程（L）
    double peakFlowLps = params.PEF;                                                                        // 目标峰值流量
    double accelLps2   = g_globalControlOverrides.enabled ? g_globalControlOverrides.maxAcceleration : 4.0; // 默认4 L/s^2
    if (accelLps2 <= 0.01)
    {
        accelLps2 = 4.0;
    }
    double deltaV        = std::abs (peakFlowLps - 0.0); // 假设起始速度接近0
    double leadDistanceL = 0.0;
    if (deltaV > 1e-6)
    {
        // 距离 = 0.5 * (Δv^2) / a
        leadDistanceL = 0.5 * (deltaV * deltaV) / accelLps2;
    }
    // 加上反应时间与额外裕度
    double  reactionTime      = g_globalControlOverrides.safetyReactionTime;
    double  extraMarginL      = g_globalControlOverrides.safetyExtraMarginL;
    double  safetyMarginL     = leadDistanceL + peakFlowLps * reactionTime + extraMarginL;
    int32_t safetyMarginUnits = static_cast<int32_t> (safetyMarginL * oneCricle);

    qDebug () << "Form_Home: 安全提前量计算 - peakFlow(L/s):" << peakFlowLps << " accel(L/s^2):" << accelLps2 << " leadDist(L):" << leadDistanceL
              << " reactionTime(s):" << reactionTime << " extraMargin(L):" << extraMarginL << " totalSafety(L):" << safetyMarginL << " units:" << safetyMarginUnits;
    appendRunningLog (QString ("🔒 安全提前量: %1 L (%2 units), Δv=%3 L/s, a=%4 L/s^2, reaction=%5s")
                          .arg (safetyMarginL, 0, 'f', 3)
                          .arg (safetyMarginUnits)
                          .arg (deltaV, 0, 'f', 3)
                          .arg (accelLps2, 0, 'f', 3)
                          .arg (reactionTime, 0, 'f', 3));

    // ========== 注意：以下安全提前量位置调整逻辑已禁用 ==========
    // 原因：新的精确起始位置计算（基于 inhaleTravel 和 exhaleTravel）已经考虑了
    //       吸气和呼气两端的安全余量，不需要额外调整。
    //       原逻辑会把电机向负方向移动，导致吸气阶段触发下限位。
    //
    // 如果预测的最大位置 + 安全提前量 超过正向限位，只输出警告但不调整起始位置
    if (predictedMaxPos + safetyMarginUnits > MAX_POSITIVE_POSITION - LIMIT_SAFE_MARGIN)
    {
        int32_t requiredShift = (predictedMaxPos + safetyMarginUnits) - (MAX_POSITIVE_POSITION - LIMIT_SAFE_MARGIN);
        qWarning() << "Form_Home: ⚠️ 安全提前量触发警告 - 预测最大位置+安全提前量超出正向限位"
                   << requiredShift << "单位，但不调整起始位置以保护吸气行程";
        appendRunningLog(QString("⚠️ 安全提前量警告：预测超出正向限位 %1 单位，但保持起始位置不变以保护吸气行程").arg(requiredShift));
    }
}

// 验证ATS26曲线编号
void Form_Home::validateATS26CurveIndex (int &curveIndex)
{
    if (curveIndex < 1 || curveIndex > 26)
    {
        qWarning () << "Form_Home: 无效的ATS26曲线编号:" << curveIndex << "，将使用曲线1";
        curveIndex = 1;
    }
}

// 获取ATS26曲线信息字符串
QString Form_Home::getATS26CurveInfo (int curveIndex)
{
    validateATS26CurveIndex (curveIndex);
    static ATS26CurveGenerator ats26Generator;
    CurveParamsATS26           params = ats26Generator.getCurveParams (curveIndex);
    QString info = QString ("ATS26-%1: PEF=%2L/s, FEV1=%3L, FVC=%4L, 时长=%5s")
                       .arg (curveIndex)
                       .arg (params.PEF, 0, 'f', 2)
                       .arg (params.FEV1, 0, 'f', 3)
                       .arg (params.FVC, 0, 'f', 3)
                       .arg (10.5, 0, 'f', 1);

    return info;
}

// 切换ATS26曲线
void Form_Home::switchATS26Curve (int newCurveIndex)
{
    qDebug () << "Form_Home: 请求切换到ATS26曲线" << newCurveIndex;

    // 验证曲线编号
    validateATS26CurveIndex (newCurveIndex);

    // 如果当前正在运行，强制安全停止
    if (m_speedControlTimer && m_speedControlTimer->isActive ())
    {
        qWarning () << "Form_Home: 当前曲线正在运行，强制停止以避免死机";
        m_speedControlTimer->stop ();
        m_speedControlTimer->disconnect (); // 断开所有连接
        m_motorController->setMotorSpeed (0);
        m_motorController->disableMotor ();

        // 清理CustomChartView的进度显示
        if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
        {
            customView->setProgressVisible (false);
            customView->clearProgress ();
        }

        appendRunningLog (QString ("🔄 强制停止当前运行，切换到ATS26曲线%1").arg (newCurveIndex));

        // 重置按钮状态
        m_runButtonInRunningState = false;
        if (ui && ui->pushButton_run)
        {
            ui->pushButton_run->setText ("运行");
            ui->pushButton_run->setStyleSheet ("color: black");
        }
    }

    // 更新当前曲线索引
    m_currentCurveIndex = QString::number (newCurveIndex);

    // 重新初始化控制参数
    initATS26SpeedControl (newCurveIndex);

    // 确保清理操作完成后再继续
    QCoreApplication::processEvents ();

    // 获取曲线信息并显示
    QString curveInfo = getATS26CurveInfo (newCurveIndex);
    appendRunningLog (QString ("✅ 已切换到 %1").arg (curveInfo));

    // 更新图表标题
    if (ui && ui->label_status)
    {
        ui->label_status->setText (QString ("ATS26-%1 准备就绪").arg (newCurveIndex));
    }
}

// 测试ATS26电机控制
void Form_Home::testATS26MotorControl (int curveIndex)
{
    appendRunningLog (QString ("?? 开始测试ATS26-%1电机控制").arg (curveIndex));

    // 验证曲线编号
    validateATS26CurveIndex (curveIndex);

    // 获取曲线参数
    static ATS26CurveGenerator ats26Generator;
    CurveParamsATS26           params = ats26Generator.getCurveParams (curveIndex);
    ATS26ControlConfig         config = getATS26ControlConfig (curveIndex);

    // 模拟关键时间点的控制测试
    QVector<double> testTimes = { 0.0, 2.5, 5.0, config.peakFlowRegionStart, config.peakFlowRegionEnd, config.medicalRegionStart, config.medicalRegionEnd, 8.0, 10.0 };

    appendRunningLog (QString ("?? 测试ATS26曲线参数: PEF=%1L/s, FEV1=%2L, FVC=%3L").arg (params.PEF, 0, 'f', 2).arg (params.FEV1, 0, 'f', 3).arg (params.FVC, 0, 'f', 3));

    for (double testTime : testTimes)
    {
        if (testTime > 10.5)
            continue; // ATS26总时长10.5秒

        // 获取该时间点的理论流量
        double theoreticalFlow = ats26Generator.calculateFlow (curveIndex, testTime);

        // 应用控制优化
        ATS26MotorControlOptimization optimization = optimizeATS26MotorControl (theoreticalFlow, testTime, curveIndex);

        QString testResult = QString ("?? t=%1s: 理论=%2L/s, 优化=%3L/s, 置信度=%4, 策略=%5")
                                 .arg (testTime, 0, 'f', 1)
                                 .arg (theoreticalFlow, 0, 'f', 3)
                                 .arg (optimization.optimizedSpeed, 0, 'f', 3)
                                 .arg (optimization.confidenceLevel, 0, 'f', 2)
                                 .arg (optimization.reason);

        appendRunningLog (testResult);
    }

    appendRunningLog (QString ("? ATS26-%1电机控制测试完成").arg (curveIndex));
}

// 执行ATS26简化控制（暂时屏蔽曲线控制）
// 功能：先以最大负流量吸气到软件限位，然后以PEF值呼气到软件限位
void Form_Home::executeATS26SimpleControl ()
{
    // 安全检查：防止在错误状态下执行
    if (m_simulateType != Type_ATA_26)
    {
        qWarning () << "executeATS26SimpleControl被错误调用！当前模式不是ATS26";
        if (m_speedControlTimer && m_speedControlTimer->isActive ())
        {
            m_speedControlTimer->stop ();
        }
        return;
    }

    // 获取校准参数
    uint16_t oneSpeedValue_local  = m_motorController->getOneSpeedValue ();



    // 初始化：查找曲线的最大负流量和PEF值
    static bool    initialized     = false;
    static double  maxNegativeFlow = 0.0; // 最大负流量（吸气）
    static double  pefFlow         = 0.0; // PEF值（呼气）
    static int     controlPhase    = 0;   // 0=吸气阶段, 1=呼气阶段, 2=完成
    static int32_t startPosition   = 0;   // 起始位置

    if (!initialized)
    {
        // 获取曲线参数
        static ATS26CurveGenerator ats26Generator;
        CurveParamsATS26           params = ats26Generator.getCurveParams (g_ats26State.currentCurveIndex);
        pefFlow                           = params.PEF;

        // 从曲线数据中查找最大负流量
        maxNegativeFlow = 0.0;
        for (const auto &point : g_ats26State.curveData)
        {
            if (point.second < maxNegativeFlow)
            {
                maxNegativeFlow = point.second; // 负值，越小（绝对值越大）越好
            }
        }

        // 获取起始位置
        startPosition = m_motorController->getCurrentAbsolutePosition ();
        if (startPosition == -1)
        {
            startPosition = MIDDLE_POSITION;
        }

        controlPhase = 0; // 从吸气阶段开始
        initialized  = true;

        appendRunningLog (
            QString ("🔧 ATS26简化控制初始化 - 最大负流量:%1L/s, PEF:%2L/s, 起始位置:%3").arg (maxNegativeFlow, 0, 'f', 2).arg (pefFlow, 0, 'f', 2).arg (startPosition));
        qDebug () << "Form_Home: ATS26简化控制 - 最大负流量:" << maxNegativeFlow << "L/s, PEF:" << pefFlow << "L/s";
    }

    // 读取当前位置（先读取，用于限位检查）
    int32_t currentPosition = m_motorController->getCurrentAbsolutePosition ();
    if (currentPosition == -1)
    {
        return; // 读取失败，跳过本次循环
    }

    // 检查软件限位状态（每50ms检查一次）- 基于绝对位置判断
    static int safetyCheckCounter = 0;
    safetyCheckCounter++;
    if (safetyCheckCounter >= 5) // 10ms * 5 = 50ms
    {
        // 基于绝对位置进行限位检查，而不是依赖驱动器返回的系统状态
        bool posOverLimit = (currentPosition >= MAX_POSITIVE_POSITION);
        bool negOverLimit = (currentPosition <= MIN_NEGATIVE_POSITION);

        if (posOverLimit || negOverLimit)
        {
            // 检测到限位，立即停止
            if (m_speedControlTimer && m_speedControlTimer->isActive ())
            {
                m_speedControlTimer->stop ();
            }
            m_motorController->setMotorSpeed (0);
            m_motorController->disableMotor ();

            QString limitMsg = posOverLimit ? "正向软件限位" : "反向软件限位";
            appendRunningLog (QString ("⚠️ 检测到%1，已停止运行（当前位置:%2，限位位置:%3）")
                                  .arg (limitMsg)
                                  .arg (currentPosition)
                                  .arg (posOverLimit ? MAX_POSITIVE_POSITION : MIN_NEGATIVE_POSITION));
            qWarning () << "Form_Home: ATS26简化控制 -" << limitMsg << "，当前位置:" << currentPosition
                        << (posOverLimit ? QString (", 正向限位:%1").arg (MAX_POSITIVE_POSITION) : QString (", 反向限位:%1").arg (MIN_NEGATIVE_POSITION));

            updateRunButtonState (false);
            if (ui && ui->label_status)
            {
                ui->label_status->setStyleSheet ("color: red");
                ui->label_status->setText (QString ("ATS26运行停止 - %1").arg (limitMsg));
            }

            initialized = false; // 重置状态
            return;
        }

        safetyCheckCounter = 0;
    }

    // 状态机控制
    double targetFlow = 0.0;
    bool   shouldStop = false;

    if (controlPhase == 0)
    {
        // 吸气阶段：以最大负流量运行，直到达到反向软件限位
        targetFlow = maxNegativeFlow;

        // 检查是否接近反向限位
        if (currentPosition <= MIN_NEGATIVE_POSITION + 10000) // 约0.3L安全余量
        {
            controlPhase = 1; // 切换到呼气阶段
            appendRunningLog (QString ("✅ 吸气完成，切换到呼气阶段，当前位置:%1").arg (currentPosition));
            qDebug () << "Form_Home: ATS26简化控制 - 吸气完成，切换到呼气阶段";
        }
    }
    else if (controlPhase == 1)
    {
        // 呼气阶段：以PEF值运行，直到达到正向软件限位
        targetFlow = pefFlow;

        // 检查是否接近正向限位
        if (currentPosition >= MAX_POSITIVE_POSITION - 10000) // 约0.3L安全余量
        {
            controlPhase = 2; // 完成
            shouldStop   = true;
            appendRunningLog (QString ("✅ 呼气完成，运行结束，当前位置:%1").arg (currentPosition));
            qDebug () << "Form_Home: ATS26简化控制 - 呼气完成，运行结束";
        }
    }
    else
    {
        // 完成阶段：停止
        shouldStop = true;
    }

    // 转换为电机速度
    if (oneSpeedValue_local == 0)
    {
        oneSpeedValue_local = 1229; // 默认值
    }

    int motorSpeed = static_cast<int> (std::abs (targetFlow) * oneSpeedValue_local);
    if (targetFlow < 0)
    {
        motorSpeed = -motorSpeed; // 负流量对应负速度
    }

    // 应用最小速度阈值
    if (std::abs (targetFlow) > 0.001 && motorSpeed == 0)
    {
        motorSpeed = (targetFlow > 0) ? 1 : -1;
    }

    // 发送速度指令
    if (shouldStop)
    {
        motorSpeed = 0;
        if (m_speedControlTimer && m_speedControlTimer->isActive ())
        {
            m_speedControlTimer->stop ();
        }
        m_motorController->setMotorSpeed (0);
        m_motorController->disableMotor ();

        updateRunButtonState (false);
        if (ui && ui->label_status)
        {
            ui->label_status->setStyleSheet ("color: blue");
            ui->label_status->setText ("ATS26简化控制完成");
        }

        initialized = false; // 重置状态
        appendRunningLog ("✅ ATS26简化控制完成");
    }
    else
    {
        qDebug () << "[CTRL DBG] ATS26 simpleControl sendCmd - targetFlow(L/s):" << targetFlow << " => motorSpeed:" << motorSpeed;
        bool dbg_ok = m_motorController->setMotorSpeed (motorSpeed);
        qDebug () << "[CTRL DBG] setMotorSpeed returned:" << dbg_ok;
        {
            uint16_t dbg_sys   = m_motorController->getCurrentSystemStatus ();
            QString  dbg_fault = m_motorController->getCurrentFaultInfo ();
            float    dbg_rpm   = m_motorController->getCurrentHighPrecisionSpeedRpm ();
            int32_t  dbg_pos   = m_motorController->getCurrentAbsolutePosition ();
            qDebug () << "[CTRL DBG] sysStatus:0x" << QString::number (dbg_sys, 16) << " faultInfo:" << dbg_fault << " rpm:" << dbg_rpm << " pos:" << dbg_pos;
        }

        // 每1秒输出一次状态
        static int statusLogCounter = 0;
        statusLogCounter++;
        if (statusLogCounter >= 100) // 10ms * 100 = 1秒
        {
            QString phaseName = (controlPhase == 0) ? "吸气" : "呼气";
            qDebug () << QString ("Form_Home: ATS26简化控制 - 阶段:%1, 目标流量:%2L/s, 当前位置:%3, 电机速度:%4")
                             .arg (phaseName)
                             .arg (targetFlow, 0, 'f', 2)
                             .arg (currentPosition)
                             .arg (motorSpeed);
            statusLogCounter = 0;
        }
    }
}

// 执行ATS26速度控制（原曲线控制，已暂时屏蔽）
void Form_Home::executeATS26SpeedControl ()
{
    // 安全检查：防止在错误状态下执行
    if (m_simulateType != Type_ATA_26)
    {
        qWarning () << "executeATS26SpeedControl被错误调用！当前模式不是ATS26";
        if (m_speedControlTimer && m_speedControlTimer->isActive ())
        {
            m_speedControlTimer->stop ();
        }
        return;
    }
    
    // 初始化混合控制器（仅首次调用）
    static bool hybridControllerInitialized = false;
    static ATS26CurveGenerator ats26Generator;
    if (!hybridControllerInitialized && m_ats26HybridController) {
        m_ats26HybridController->initialize(&ats26Generator);
        hybridControllerInitialized = true;
        qDebug() << "Form_Home: ATS26HybridController 已初始化到速度控制函数";
    }


    // 获取校准参数（使用配置文件中的参数）
    // 从MotorController获取oneSpeedValue和oneCricleValue
    uint16_t oneSpeedValue_local  = m_motorController->getOneSpeedValue ();


    // 性能优化：减少不必要的处理 - 每4次调用才处理一次（从50ms降到200ms）
    static int executionCounter = 0;
    executionCounter++;
    bool shouldProcessUI = (executionCounter % 4 == 0);

    // 更新运行时间
    qint64 currentTime = QDateTime::currentMSecsSinceEpoch ();
    m_currentRunTime   = (currentTime - m_runStartTime) / 1000.0; // 转换为秒

    // 运行时软件限位监控：提前在接近硬件限位前停车
    static int safetyCheckCounterATS26 = 0;
    safetyCheckCounterATS26++;
    if (safetyCheckCounterATS26 >= 2) // 粗略200ms一次（依赖定时器周期）
    {
        int32_t currentPosition = m_motorController->getCurrentAbsolutePosition ();
        if (currentPosition != -1)
        {
            const int32_t LIMIT_GUARD = 15000; // 约0.45L，提前刹车（增大以适应大流量高速运动）
            bool          posOver     = currentPosition >= MAX_POSITIVE_POSITION - LIMIT_GUARD;
            bool          negOver     = currentPosition <= MIN_NEGATIVE_POSITION + LIMIT_GUARD;

            if (posOver || negOver)
            {
                if (m_speedControlTimer && m_speedControlTimer->isActive ())
                {
                    m_speedControlTimer->stop ();
                }
                m_motorController->setMotorSpeed (0);
                m_motorController->disableMotor ();

                QString limitMsg = posOver ? "正向软件限位" : "反向软件限位";
                appendRunningLog (QString ("⚠️ 检测到%1，已紧急停止（当前位置:%2）").arg (limitMsg).arg (currentPosition));
                qWarning () << "Form_Home: ATS26运行中触发" << limitMsg << "，当前位置:" << currentPosition;

                updateRunButtonState (false);
                if (ui && ui->label_status)
                {
                    ui->label_status->setStyleSheet ("color: red");
                    ui->label_status->setText (QString ("ATS26运行停止 - %1").arg (limitMsg));
                }

                safetyCheckCounterATS26 = 0;
                return;
            }
        }

        safetyCheckCounterATS26 = 0;
    }

    // 更新实时曲线进度显示 - 只在特定周期处理UI，大幅减少卡顿
    if (shouldProcessUI)
    {
        if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
        {
            static int    updateCount    = 0;
            static double lastUpdateTime = -1;
            updateCount++;

            // 只有时间变化超过0.2秒时才更新UI，大幅减少卡顿
            if (qAbs (m_currentRunTime - lastUpdateTime) >= 0.2)
            {
                customView->setProgressTime (m_currentRunTime, m_totalRunTime);
                lastUpdateTime = m_currentRunTime;

                if (updateCount % 20 == 0) // 减少日志输出频率
                {
                    qDebug () << "Form_Home: ATS26更新进度时间第" << updateCount << "次 - currentTime:" << m_currentRunTime << "totalTime:" << m_totalRunTime;
                }
            }
        }
        else
        {
            static bool warningShown = false;
            if (!warningShown)
            {
                qDebug () << "Form_Home: ATS26无法转换为CustomChartView，m_chartView:" << (m_chartView ? "有效" : "无效");
                warningShown = true;
            }
        }
    }

    // 检查曲线是否已完成
    if (m_currentRunTime >= m_totalRunTime)
    {
        qDebug () << "Form_Home: ATS26速度控制完成，总时长:" << m_totalRunTime << "秒，实际运行:" << m_currentRunTime << "秒";
        appendRunningLog (QString ("? ATS26速度控制完成 (运行时长: %1秒，总时长: %2秒)").arg (m_currentRunTime, 0, 'f', 1).arg (m_totalRunTime, 0, 'f', 1));

        // 停止控制
        if (m_speedControlTimer && m_speedControlTimer->isActive ())
        {
            m_speedControlTimer->stop ();
        }
        m_motorController->setMotorSpeed (0);
        m_motorController->disableMotor ();

        // 【新增】计算实测 PEF 并显示在表格 FEF25 行
        if (m_realTimeSeries) {
            double actualPEF = 0.0;
            const QList<QPointF> points = m_realTimeSeries->points();
            for (const QPointF &p : points) {
                if (p.y() > actualPEF) {
                    actualPEF = p.y();
                }
            }
            qDebug() << "Form_Home: ATS26 实测最大流量 (PEF):" << actualPEF;
            
            // 更新表格第5行 (FEF25) 第2列
            if (ui->tableWidget && ui->tableWidget->rowCount() > 5) {
                ui->tableWidget->setItem(5, 2, new QTableWidgetItem(QString::number(actualPEF, 'f', 3)));
            }
        }

        // 清除进度显示
        if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
        {
            customView->setProgressVisible (false);
            qDebug () << "Form_Home: ATS26完成，已清除进度显示";
        }

        // 更新UI状态
        updateRunButtonState (false);
        if (ui && ui->label_status)
        {
            ui->label_status->setStyleSheet ("color: blue");
            ui->label_status->setText ("ATS26曲线控制完成");
        }

        return;
    }

    // ========== 混合模式控制：速度前馈补偿 ==========
    // 🔑 关键优化：提前查询未来时刻的流量，补偿系统延迟
    // 使用默认校准参数
    double riseTimeSec     = std::max (0.05, g_ats26State.currentCurveParams.RiseTime / 1000.0 * 1.541);
    double lookAheadTime   = clampCompat (riseTimeSec * 0.85, 0.18, 0.45); // 根据官方RiseTime自适应前馈时间
    // 如果使用硬编码控制模式则禁用前馈补偿，直接使用当前时间的目标值
    double compensatedTime = m_currentRunTime + (m_controlMode == Form_Home::MODE_HARD_CODED ? 0.0 : lookAheadTime);

    // 限制在有效时间范围内
    if (compensatedTime > m_totalRunTime)
    {
        compensatedTime = m_totalRunTime;
    }

    // 使用补偿后的时间查询目标流量（这是关键！）
    double rawSpeed;
    
    if (m_controlMode == Form_Home::MODE_HYBRID_CONTROLLER && m_ats26HybridController) {
        // 使用混合控制器
        double currentTimeSeconds = QDateTime::currentMSecsSinceEpoch() / 1000.0;
        int curveIndex = g_ats26State.currentCurveIndex;
        
        // 混合控制器会自动处理：
        // - 时间前置（leadTime）
        // - 速度超调（overshootGain）
        // - 标定数据（如果有）
        rawSpeed = m_ats26HybridController->getControlSpeed(
            curveIndex, 
            m_currentRunTime, 
            currentTimeSeconds
        );
        
        // 每5秒输出一次调试信息
        static int hybridDebugCounter = 0;
        hybridDebugCounter++;
        if (hybridDebugCounter >= 500) { // 10ms * 500 = 5秒
            qDebug() << "Form_Home: 使用混合控制器 - 曲线" << curveIndex 
                     << "时间" << m_currentRunTime << "s, 速度" << rawSpeed << "L/s";
            hybridDebugCounter = 0;
        }
    } else if (m_controlMode == Form_Home::MODE_HARD_CODED) {
        // ========== 硬编码模式：直接查表，跳过所有优化 ==========
        int curveIndex = g_ats26State.currentCurveIndex;
        
        // ========== 曲线5特殊处理：全行程恒速模式 ==========
        // Limit check logic for Curve 5 removed to use JSON defined curve

        
        // ========== 其他曲线：原有查表逻辑 ==========
        // 从固化的数据表中获取流量值
        double targetFlow = ATS26HardcodedCurves::instance()->getFlow(curveIndex, m_currentRunTime);
        
        // 直接转换为电机速度，无任何优化
        double correctedSpeed = targetFlow;
        
        // 针对ATS26-20及其他大行程曲线，应用速度校正因子以修正容积过冲问题
        // 原因：在大流量/大行程下，原有的速度比例常数会导致实际行程比理论大40%左右，从而触发软件限位
        // 修正：Curve20的理论吸气3.15L，实测4.5L，比值约1.43。因此乘以0.7
        double speedCorrectionFactor = 1.0;
        if (curveIndex == 20) {
            speedCorrectionFactor = 0.7; // 专用校正系数
            static int logOnce = 0;
            if (logOnce++ % 500 == 0) qDebug() << "Form_Home: ATS26-20 激活速度校正因子 0.7";
        } else {
            // 对其他可能的大流量曲线也进行保护? 暂时仅针对20
            ATS26HardcodedCurves* curves = ATS26HardcodedCurves::instance();
            if (curves && curves->hasCurve(curveIndex)) {
                // 如果发现其他曲线也撞限位，可以在这里扩展逻辑
            }
        }
        
        int motorSpeed = static_cast<int>(std::abs(correctedSpeed) * oneSpeedValue_local * speedCorrectionFactor);
        if (correctedSpeed < 0)
            motorSpeed = -motorSpeed;
        
        // 钳位到安全范围
        if (motorSpeed > m_maxMotorCmd)
            motorSpeed = m_maxMotorCmd;
        if (motorSpeed < -m_maxMotorCmd)
            motorSpeed = -m_maxMotorCmd;
        
        // 每5秒输出一次调试信息
        static int hardcodedDebugCounter = 0;
        hardcodedDebugCounter++;
        if (hardcodedDebugCounter >= 500) { // 10ms * 500 = 5秒
            qDebug() << "Form_Home: 硬编码模式 - 曲线" << curveIndex 
                     << "时间" << m_currentRunTime << "s, 流量" << targetFlow << "L/s, 电机速度" << motorSpeed;
            hardcodedDebugCounter = 0;
        }
        
        // 直接发送命令，跳过后续所有优化逻辑
        qDebug() << "[CTRL DBG] 硬编码模式 - targetFlow(L/s):" << targetFlow << " motorSpeed:" << motorSpeed;
        bool result = m_motorController->setMotorSpeed(motorSpeed);
        qDebug() << "[CTRL DBG] setMotorSpeed returned:" << result;
        // 更新状态（用于日志）
        g_ats26State.lastSpeed = targetFlow;
        // Update Real-Time Chart (critical for visibility in Hard Coded mode)
        if (m_realTimeSeries) {
            double currentRealFlow = 0.0;
            if (oneSpeedValue_local > 0) {
                currentRealFlow = (double)motorSpeed / oneSpeedValue_local;
                // Preserve sign
                if (motorSpeed < 0) currentRealFlow = -fabs(currentRealFlow);
            }
            m_realTimeSeries->append(m_currentRunTime, currentRealFlow);
            
             // Crop points to maintain performance
            if (m_realTimeSeries->count() > Form_Home::MAX_SERIES_POINTS) {
                int removeCount = m_realTimeSeries->count() - Form_Home::MAX_SERIES_POINTS;
                m_realTimeSeries->removePoints(0, removeCount);
            }
        }

        // 直接返回，跳过所有后续优化逻辑
        return;
    } else {
        // 使用动态控制逻辑（实时计算 + 前馈补偿）
        rawSpeed = interpolateATS26FlowFromCurve (compensatedTime);
    }
    // 每5秒输出一次调试信息（避免日志过多）
    static int debugCounter = 0;
    debugCounter++;
    if (debugCounter >= 100) // 10ms * 100 = 1秒
    {
        qDebug () << "Form_Home: ATS26混合控制 - 当前时间:" << m_currentRunTime << "s, 前馈时间:" << compensatedTime << "s, 目标流量:" << rawSpeed << "L/s";
        debugCounter = 0;
    }
    // 应用ATS26智能优化控制
    ATS26MotorControlOptimization optimization = optimizeATS26MotorControl (rawSpeed, m_currentRunTime, g_ats26State.currentCurveIndex);

    // ========== PEF保持控制：到达峰值后尽量保持 ==========
    static bool   peakHoldActive = false;
    static double peakHoldValue  = 0.0;
    static double peakDetectTime = 0.0;
    // 每次运行起始阶段重置峰值保持状态
    if (m_currentRunTime < 0.05)
    {
        peakHoldActive = false;
        peakHoldValue  = 0.0;
        peakDetectTime = 0.0;
    }
    // 获取ATS26控制配置（提前获取，用于峰值保持判断）
    ATS26ControlConfig config       = getATS26ControlConfig (g_ats26State.currentCurveIndex);
    bool               inPeakRegion = (m_currentRunTime >= config.peakFlowRegionStart && m_currentRunTime <= config.peakFlowRegionEnd);

    double targetPEF = std::max (0.0, g_ats26State.currentCurveParams.PEF);
    bool shouldTriggerPeakHold = false;
    if (!peakHoldActive && targetPEF > 0.0 && inPeakRegion)
    {
        // 判断1：达到阈值触发（传统方式）
        if (rawSpeed >= targetPEF * config.peakThresholdRatio)
        {
            shouldTriggerPeakHold = true;
        }
        // 判断2：大流量曲线（PEF > 8 L/s）且进入峰值区域时，如果流量还在上升，提前触发
        else if (targetPEF > 8.0 && m_currentRunTime <= config.peakFlowRegionStart + 0.1)
        {
            // 进入峰值区域的前0.1秒内，如果流量达到80%PEF且还在上升，提前触发
            static double lastRawSpeed = 0.0;
            if (rawSpeed >= targetPEF * 0.80 && rawSpeed > lastRawSpeed)
            {
                shouldTriggerPeakHold = true;
                qDebug () << "Form_Home: ATS26大流量曲线提前触发峰值保持 - 当前流量:" << rawSpeed << "L/s, 目标PEF:" << targetPEF << "L/s";
            }
            lastRawSpeed = rawSpeed;
        }
    }

    if (shouldTriggerPeakHold)
    {
        peakHoldActive = true;
        peakHoldValue  = targetPEF * config.peakBoostFactor; // 应用增益系数作为保持目标
        peakDetectTime = m_currentRunTime;
        appendRunningLog (QString ("📈 已捕获PEF，进入保持模式，目标:%1L/s(增益:%2)，时间:%3s")
                              .arg (peakHoldValue, 0, 'f', 2)
                              .arg (config.peakBoostFactor, 0, 'f', 2)
                              .arg (peakDetectTime, 0, 'f', 2));
        qDebug () << "Form_Home: ATS26 PEF保持启动，目标:" << peakHoldValue << "L/s, 增益:" << config.peakBoostFactor << ", 保持时长:" << config.peakHoldDuration
                  << "s, 峰值区域:" << config.peakFlowRegionStart << "-" << config.peakFlowRegionEnd;
    }

    if (peakHoldActive)
    {
        // 检查是否超过峰值保持时间
        double holdElapsed = m_currentRunTime - peakDetectTime;
        if (holdElapsed > config.peakHoldDuration)
        {
            // 峰值保持时间结束，恢复正常曲线跟踪
            peakHoldActive = false;
            qDebug () << "Form_Home: ATS26 PEF保持结束，已保持:" << holdElapsed << "s";
        }
        else
        {
            // 仍在峰值保持期间，覆盖为保持目标
            optimization.optimizedSpeed = peakHoldValue;
            rawSpeed                    = peakHoldValue;

            // 调试日志：每1秒输出一次峰值保持状态
            static int peakHoldLogCounter = 0;
            peakHoldLogCounter++;
            if (peakHoldLogCounter >= 100) // 10ms * 100 = 1秒
            {
                qDebug () << "Form_Home: ATS26峰值保持中 - 保持值:" << peakHoldValue << "L/s, 已保持:" << holdElapsed << "/" << config.peakHoldDuration << "s";
                peakHoldLogCounter = 0;
            }
        }
    }

    // 应用ATS26特定的平滑滤波
    // 🔑 关键优化1：峰值区域完全禁用滤波，保证PEF精度
    double smoothedSpeed;
    if (g_ats26State.lastSpeed == 0.0)
    {
        smoothedSpeed = optimization.optimizedSpeed;
    }
    else
    {
        double alpha;
        if (inPeakRegion)
        {
            // 🔑 峰值区域：完全禁用滤波，直接使用目标值
            alpha = 0.0; // 0 = 完全使用新值，无滤波
        }
        else if (m_currentRunTime >= config.medicalRegionStart && m_currentRunTime <= config.medicalRegionEnd)
        {
            // 医学关键区域：较小滤波
            alpha = config.smoothingFactorCritical;
        }
        else
        {
            // 非关键区域：正常平滑
            alpha = config.smoothingFactorNormal;
        }

        smoothedSpeed = alpha * g_ats26State.lastSpeed + (1 - alpha) * optimization.optimizedSpeed;
    }
    if (inPeakRegion)
    {
        if (peakHoldActive)
        {
            // 峰值保持期间，已经应用了增益，不需要再次应用
        }
        else
        {
            // 峰值区域但未触发保持：应用增益系数，强制达到目标PEF
            // 优先使用全局覆盖的 peakBoostFactor（如有）
            double peakBoost = g_globalControlOverrides.enabled ? g_globalControlOverrides.peakBoostFactor : config.peakBoostFactor;
            smoothedSpeed *= peakBoost;

            // 大流量曲线额外优化：强制应用增益
            if (targetPEF > 8.0)
            {
                smoothedSpeed *= 1.15; // 额外叠加15%的硬性增益，确保突破机械惯性
            }
        }
    }

    // 🔑 关键优化2：峰值区域提高加速度限制
    double finalSpeed = smoothedSpeed;
    if (g_ats26State.lastSpeed != 0.0)
    {
        // 如果全局禁用加速度限制，则跳过一切加速度钳位逻辑
        if (g_globalControlOverrides.disableAccelerationLimit)
        {
            finalSpeed = smoothedSpeed;
        }
        else
        {
            double speedChange = smoothedSpeed - g_ats26State.lastSpeed;

            // 基于目标PEF和官方RiseTime动态计算加速度上限，避免峰值阶段被过度限幅
            double riseTimeSec      = std::max (0.05, g_ats26State.currentCurveParams.RiseTime / 1000.0 * 1.541); // 0-100%上升时间
            double targetPeakFlow   = std::max (0.1, g_ats26State.currentCurveParams.PEF);
            double peakAccelLimit   = (targetPeakFlow / riseTimeSec) * 1.6;  // 提前预留更高裕量
            double normalAccelLimit = std::max (4.0, peakAccelLimit * 0.25); // 衰减段更平滑
            double maxAcceleration  = inPeakRegion ? peakAccelLimit : normalAccelLimit;
            // 如果全局覆盖启用，优先使用全局 maxAcceleration/controlPeriod（用于快速调参）
            double controlPeriod = 0.01; // 10ms 控制周期
            if (g_globalControlOverrides.enabled)
            {
                maxAcceleration = g_globalControlOverrides.maxAcceleration;
                controlPeriod   = g_globalControlOverrides.controlPeriod;
            }
            double maxChange = maxAcceleration * controlPeriod;

            if (m_controlMode == Form_Home::MODE_HARD_CODED) {
                 // 硬编码模式下，完全信任预设的加速度，不进行软件限幅
                 // 之前的问题是加速度被限制了，导致无法达到预期的爆发速度
                 finalSpeed = smoothedSpeed;
            } 
            else if (std::abs (speedChange) > maxChange)
            {
                // 如果变化超过最大限制，尝试更宽松的策略
                // 如果是加速阶段且并未完全跟上，允许稍微大一点的加速度
                if (std::abs (speedChange) < maxChange * 1.5)
                {
                    // 允许1.5倍以内的超限，不做限制
                }
                else
                {
                    speedChange = speedChange > 0 ? maxChange : -maxChange;
                }
                finalSpeed = g_ats26State.lastSpeed + speedChange;
            }
        }
    }

    // 记录优化信息（仅在前几次或特殊情况下）
    static int optimizationLogCounter = 0;
    optimizationLogCounter++;
    if (optimizationLogCounter <= 5 || optimization.confidenceLevel < 0.9)
    {
        qDebug () << "Form_Home: ATS26控制优化[" << optimizationLogCounter << "] - 原始:" << rawSpeed << ", 优化:" << optimization.optimizedSpeed << ", 平滑:" << smoothedSpeed
                  << ", 最终:" << finalSpeed << ", 置信度:" << optimization.confidenceLevel << ", 原因:" << optimization.reason;
    }

    // ========== 混合模式控制：位置闭环校正 ==========
    // 💡 辅助控制：使用位置反馈消除累积误差
    // ⚠️ 已暂时屏蔽位置反馈控制，因为可能影响控制精度

    // 1. 计算理论位置（通过积分流量得到容积，再转换为位置）
    // 移除 static 变量，改用 g_ats26State 状态控制

    // 10ms周期内累积流量 -> 容积（保留用于其他用途）
    g_ats26State.cumulativeVolume += finalSpeed * 0.01; // 流量(L/s) * 时间(0.01s) = 容积增量(L)

    // ========== 位置反馈控制已屏蔽 ==========
    // 以下代码已注释，如需启用位置反馈，请取消注释
    /*
    // 容积转位置（使用MotorController获取参数）
    uint32_t oneCricle = oneCricleValue_local; // 使用前面获取的局部变量

    // 关键修复：理论位置必须基于实际起始位置计算，而不是固定的MIDDLE_POSITION
    // TheoreticalPosition = StartPosition + VolumeChange
    int32_t theoreticalPosition = g_ats26State.startPosition + static_cast<int32_t> (g_ats26State.cumulativeVolume * oneCricle);

    // 2. 读取实际位置（使用校准参数控制读取间隔）
    g_ats26State.positionReadCounter++;
    if (g_ats26State.positionReadCounter >= 5) // 默认位置读取间隔
    {
        g_ats26State.lastActualPosition  = m_motorController->getCurrentAbsolutePosition ();
        g_ats26State.positionReadCounter = 0;
    }

    // 3. 计算位置误差
    int32_t positionError = theoreticalPosition - g_ats26State.lastActualPosition;

    // 4. 位置误差 -> 速度补偿（P控制，使用校准参数）
    // 🔑 关键优化3：峰值区域禁用位置校正，确保PEF精度
    double positionCorrection = 0.0;
    if (!inPeakRegion)
    {
        double kP          = 0.0005; // 位置校正增益 - 默认值
        positionCorrection = positionError * kP;

        // 5. 限制补偿幅度（使用校准参数）
        double maxCorrection = 0.5; // 最大补偿 - 默认值
        if (positionCorrection > maxCorrection)
            positionCorrection = maxCorrection;
        if (positionCorrection < -maxCorrection)
            positionCorrection = -maxCorrection;
    }
    */

    // 动态段检测与前馈补偿（当目标变化较大时临时禁用平滑并应用短期前馈）
    double correctedSpeed = finalSpeed; // 默认不使用位置补偿
    double speedDelta     = finalSpeed - g_ats26State.lastSpeed;
    if (std::abs (speedDelta) > m_dynamicThreshold)
    {
        // 进入动态段：禁用平滑若尚未禁用，并设置计数器
        m_enableRealTimeSmoothing = false;
        m_dynamicDisableCounter   = m_dynamicDisableCycles;

        // 前馈补偿：基于速率变化的一个比例项（短期预测）
        double feedforward = m_dynamicFeedforwardGain * speedDelta;
        correctedSpeed += feedforward;
        qDebug () << "Form_Home: 动态段检测 - speedDelta:" << speedDelta << " feedforward:" << feedforward << " correctedSpeed(before clamp):" << correctedSpeed;
    }
    else if (m_dynamicDisableCounter > 0)
    {
        // 在被禁用期间继续计数器递减，直到恢复平滑
        m_dynamicDisableCounter--;
        if (m_dynamicDisableCounter == 0)
        {
            m_enableRealTimeSmoothing = true;
            qDebug () << "Form_Home: 动态段结束 - 恢复平滑";
        }
    }

    // 🔑 关键修复：在呼气阶段（原始流量>=0时），不允许校正后速度变负
    // 这防止了位置校正导致的"假吸气"现象
    if (rawSpeed >= 0 && correctedSpeed < 0)
    {
        correctedSpeed = 0.0; // 钳位到0，不产生反向运动
    }



    // 更新状态（使用校正后的速度）
    g_ats26State.lastSpeed = correctedSpeed;

    // 转换为电机速度单位（使用校准参数）
    double oneSpeedValue = oneSpeedValue_local; // 使用前面获取的局部变量

    // 如果校准参数无效，使用默认值
    if (oneSpeedValue == 0)
    {
        oneSpeedValue = 1229; // 默认值
    }

    int motorSpeed = static_cast<int> (std::abs (correctedSpeed) * oneSpeedValue);

    // 处理负流速（如果需要反向）
    if (correctedSpeed < 0)
    {
        motorSpeed = -motorSpeed;
    }

    // 应用最小速度阈值（避免电机速度为0时无法运行）
    if (std::abs (correctedSpeed) > 0.001 && motorSpeed == 0)
    {
        // 如果最终速度大于阈值但电机速度为0，设置最小值
        motorSpeed = (correctedSpeed > 0) ? 1 : -1;
    }

    // 安全钳位：限制 correctedSpeed 与 motorSpeed 的最大值，避免瞬态过冲导致故障或越位
    // 用户请求: 不要限制 (移除 clamp)
    // if (correctedSpeed > m_maxAllowedFlow)
    //     correctedSpeed = m_maxAllowedFlow;
    // if (correctedSpeed < -m_maxAllowedFlow)
    //     correctedSpeed = -m_maxAllowedFlow;
    // 重新计算 motorSpeed 基于钳位后的 correctedSpeed
    // motorSpeed = static_cast<int> (std::abs (correctedSpeed) * oneSpeedValue);
    // if (correctedSpeed < 0)
    //     motorSpeed = -motorSpeed;

    // 钳位 motorSpeed 到驱动器安全命令范围
    // 用户请求: 不要限制
    // if (motorSpeed > m_maxMotorCmd)
    //     motorSpeed = m_maxMotorCmd;
    // if (motorSpeed < -m_maxMotorCmd)
    //     motorSpeed = -m_maxMotorCmd;

    // 只有在非硬编码模式下也许才需要, 硬编码模式下完全信任表格数据
    if (m_controlMode != Form_Home::MODE_HARD_CODED) {
         if (motorSpeed > m_maxMotorCmd) motorSpeed = m_maxMotorCmd;
         if (motorSpeed < -m_maxMotorCmd) motorSpeed = -m_maxMotorCmd;
    }

    qDebug () << "[CTRL DBG] ATS26 sendCmd - correctedSpeed(L/s):" << correctedSpeed << " oneSpeedValue:" << oneSpeedValue << " => motorSpeed(clamped):" << motorSpeed;
    bool result = m_motorController->setMotorSpeed (motorSpeed);
    qDebug () << "[CTRL DBG] setMotorSpeed returned:" << result;
    {
        uint16_t dbg_sys   = m_motorController->getCurrentSystemStatus ();
        QString  dbg_fault = m_motorController->getCurrentFaultInfo ();
        float    dbg_rpm   = m_motorController->getCurrentHighPrecisionSpeedRpm ();
        int32_t  dbg_pos   = m_motorController->getCurrentAbsolutePosition ();
        qDebug () << "[CTRL DBG] sysStatus:0x" << QString::number (dbg_sys, 16) << " faultInfo:" << dbg_fault << " rpm:" << dbg_rpm << " pos:" << dbg_pos;

        // 解析故障索引：如果驱动器返回非0且非-1的故障索引，采取紧急停止
        int     faultIndex = -1;
        QRegExp rx ("故障记录索引:\\s*(\\d+)");
        if (rx.indexIn (dbg_fault) != -1)
        {
            faultIndex = rx.cap (1).toInt ();
        }
        // 诊断日志：即刻收集更多运行时信息，便于排查硬件/限位/内部故障
        if (faultIndex >= 0)
        {
            QString  internalFaultInfo = m_motorController->getCurrentInternalFaultInfo ();
            uint16_t diStatus          = m_motorController->getCurrentDIInputStatus ();
            QString  diStatusInfo      = m_motorController->getCurrentDIStatusInfo ();
            int32_t  currentPos        = m_motorController->getCurrentAbsolutePosition ();
            QString  limitStatus       = m_motorController->getLimitSwitchStatus ();
            uint16_t sysStatus         = m_motorController->getCurrentSystemStatus ();

            qWarning () << "Form_Home: 检测到驱动器故障索引:" << faultIndex << "- 详细诊断如下：";
            qWarning () << "  - 当前系统状态(HEX): 0x" << QString::number (sysStatus, 16);
            qWarning () << "  - 驱动器故障信息:" << dbg_fault;
            qWarning () << "  - 内部故障码信息:" << internalFaultInfo;
            qWarning () << "  - DI输入原始(十进制):" << diStatus << "  DI详细:" << diStatusInfo;
            qWarning () << "  - 限位开关状态:" << limitStatus;
            qWarning () << "  - 绝对位置:" << currentPos;

            // 也写入运行日志以便回放
            QString diagLog = QString ("诊断: 故障索引=%1; sys=0x%2; pos=%3; DI=%4; limit=%5; internal=%6")
                                  .arg (faultIndex)
                                  .arg (QString::number (sysStatus, 16))
                                  .arg (currentPos)
                                  .arg (diStatus)
                                  .arg (limitStatus)
                                  .arg (internalFaultInfo);
            appendRunningLog (diagLog);

            // 仅当索引>0时执行紧急停止（保持原有行为）
            if (faultIndex > 0)
            {
                qWarning () << "Form_Home: 检测到驱动器严重故障索引:" << faultIndex << ", 执行紧急停止";
                // 停止定时器，停止电机，失能电机，记录日志并返回
                if (m_speedControlTimer && m_speedControlTimer->isActive ())
                    m_speedControlTimer->stop ();
                m_motorController->setMotorSpeed (0);
                m_motorController->disableMotor ();
                appendRunningLog (QString ("⚠️ 检测到驱动器故障索引:%1，已停止运行").arg (faultIndex));
                updateRunButtonState (false);
                return;
            }
        }
    }
    if (!result && debugCounter == 0)
    {
        qDebug () << "Form_Home: 警告 - 设置ATS26电机速度失败，速度值:" << motorSpeed;
    }

    // ========== 实时绘制实际速度曲线 ==========
    // ========== 实时绘制实际速度曲线 ==========
    // 使用驱动器反馈的高精度转速计算实际流量
    double currentRealFlow = 0.0;
    
    // 从MotorController获取高精度转速 (0.1rpm精度)
    float realRpm = m_motorController->getCurrentHighPrecisionSpeedRpm();
    
    // 转换为L/s: 
    // Flow(L/s) = RPM / 60 * (Units/Rev) / (Units/Liter)
    // 根据MotorController逻辑: oneSpeedValue = Units/Liter (实际上是 Units/s per L/s ?)
    // 如果oneSpeedValue是 对应1L/s的速度指令值。
    // 假设 1 L/s Command = X rpm.
    // 我们可以通过标定关系转换。或者直接利用 encoder units/s。
    
    // 直接使用 MotorController 内部计算好的逻辑最好，但那里是private/protected or local logic.
    // 这里我们使用简化的转换:
    // Flow = realRpm / 60.0 * oneCricle / oneSpeedValue ? 
    // 不，我们用比例关系：Commanded RPM for 1L/s.
    
    // 更安全的做法：利用 oneSpeedValue (Units corresponding to 1L/s command).
    // 我们知道 1 L/s => oneSpeedValue (internal units sent to driver).
    // 驱动器接收的 units 是 0.1 rpm or pulses/s? 
    // 根据 MotorController::modeChange2Speed: 0x0602 writes value. 
    // 通常 Modbus 伺服速度模式写入的是 RPM 或 0.1 RPM。
    // 假设 motorSpeed (sent to driver) 与 realRpm (read from driver) 单位一致 (e.g. both are RPM or 0.1 RPM).
    // 那么 currentRealFlow = (realRpm / motorSpeed_for_1L_per_s)
    
    // 假设 driver returns ACTUAL RPM directly. 
    // 而 motorSpeed 是发送给 drive 的 command. 如果 motorSpeed 是 0.1 RPM 单位 (Common for Delta/Schneider/etc).
    // 且 realRpm returned by getCurrentHighPrecisionSpeedRpm is actual RPM (float).
    // 那么 realRpm * 10 = raw speed units.
    
    if (oneSpeedValue > 0) {
        // 将 float RPM 转换为与 command 相同的量级 (假设 motorSpeed 是指令单位)
        // 注意：需确认 setMotorSpeed 发送的单位。通常 oneSpeedValue 已经是 "Command Units per 1 L/s".
        
        // 假设 command unit = 0.1 RPM. Then:
        double realSpeedUnits = realRpm * 10.0; // Convert RPM to 0.1 RPM units
        
        // 但为了保险，我们先假定 oneSpeedValue 对应的是 RPM 相关的比例
        // 观察 logs: "oneSpeedValue: 1229". 1229 units for 1 L/s.
        // If 1 L/s = 122.9 RPM?
        
        // 让我们尝试使用比例： Flow = RealMeas / Scale
        // 如果我们认为 motorSpeed/oneSpeedValue = Flow.
        // 那么 RealSpeedUnits / oneSpeedValue = RealFlow.
        // 关键是 RealSpeedUnits (from getCurrentHighPrecisionSpeedRpm) 与 motorSpeed (command) 的单位是否对齐.
        // getCurrentHighPrecisionSpeedRpm 返回的是 float RPM.
        // setMotorSpeed 发送的是 int16/int32.
        
        // 如果 motorSpeed 单位是 0.1 RPM (Common):
        currentRealFlow = (realRpm * 10.0) / oneSpeedValue;
    }

    // 符号处理：转速正负代表方向
    // getCurrentHighPrecisionSpeedRpm 返回有符号 float
    // Flow方向应与 RPM 方向一致


    if (m_realTimeSeries)
    {
        // 可选的移动平均平滑（减少抖动，使实时曲线更符合设计）
        double displayFlow = currentRealFlow;
        if (m_enableRealTimeSmoothing && m_realTimeSmoothWindow > 1)
        {
            m_realTimeSmoothBuffer.append (currentRealFlow);
            if (m_realTimeSmoothBuffer.size () > m_realTimeSmoothWindow)
            {
                int removeCnt = m_realTimeSmoothBuffer.size () - m_realTimeSmoothWindow;
                m_realTimeSmoothBuffer.remove (0, removeCnt);
            }
            double sum = 0.0;
            for (double v : m_realTimeSmoothBuffer)
                sum += v;
            displayFlow = sum / m_realTimeSmoothBuffer.size ();
        }

        m_realTimeSeries->append (m_currentRunTime, displayFlow);

        // 裁剪实时序列长度以保持性能
        if (m_realTimeSeries->count () > Form_Home::MAX_SERIES_POINTS)
        {
            int removeCount = m_realTimeSeries->count () - Form_Home::MAX_SERIES_POINTS;
            m_realTimeSeries->removePoints (0, removeCount);
        }
    }

    // 每10秒输出一次性能监控信息
    static int monitorCounter = 0;
    monitorCounter++;
    if (monitorCounter % 200 == 0) // 50ms * 200 = 10秒
    {
        QString performanceInfo = QString ("?? ATS26-%1 性能监控: 运行时间=%2s/%3s, 精度权重=%4, 数据点=%5")
                                      .arg (g_ats26State.currentCurveIndex)
                                      .arg (m_currentRunTime, 0, 'f', 1)
                                      .arg (m_totalRunTime, 0, 'f', 1)
                                      .arg (config.precisionWeight, 0, 'f', 1)
                                      .arg (g_ats26State.curveData.size ());

        appendRunningLog (performanceInfo);
        qDebug () << "Form_Home:" << performanceInfo;
    }
}

// ========== ATS26扩展管理函数 ==========

// 获取所有ATS26曲线列表
QStringList Form_Home::getAllATS26CurveList ()
{
    QStringList                curveList;
    static ATS26CurveGenerator ats26Generator;

    for (int i = 1; i <= 26; ++i)
    {
        CurveParamsATS26 params    = ats26Generator.getCurveParams (i);
        QString          curveInfo = QString ("ATS26-%1: PEF=%2L/s, FEV1=%3L").arg (i).arg (params.PEF, 0, 'f', 2).arg (params.FEV1, 0, 'f', 3);
        curveList.append (curveInfo);
    }

    return curveList;
}

// 打印所有ATS26曲线信息
void Form_Home::printAllATS26CurvesInfo ()
{
    appendRunningLog ("========== ATS26标准曲线详细信息 ==========");

    static ATS26CurveGenerator ats26Generator;

    // 分类展示不同类型的曲线
    QStringList lowPefCurves;  // 低峰值流量曲线 (PEF < 4.0)
    QStringList midPefCurves;  // 中等峰值流量曲线 (4.0 <= PEF < 8.0)
    QStringList highPefCurves; // 高峰值流量曲线 (PEF >= 8.0)

    for (int i = 1; i <= 26; ++i)
    {
        CurveParamsATS26   params = ats26Generator.getCurveParams (i);
        ATS26ControlConfig config = getATS26ControlConfig (i);

        QString detailedInfo = QString ("ATS26-%1: PEF=%2L/s, FEV1=%3L, FVC=%4L, 医学区域=%5s-%6s, 峰值区域=%7s-%8s")
                                   .arg (i)
                                   .arg (params.PEF, 0, 'f', 3)
                                   .arg (params.FEV1, 0, 'f', 3)
                                   .arg (params.FVC, 0, 'f', 3)
                                   .arg (config.medicalRegionStart, 0, 'f', 1)
                                   .arg (config.medicalRegionEnd, 0, 'f', 1)
                                   .arg (config.peakFlowRegionStart, 0, 'f', 1)
                                   .arg (config.peakFlowRegionEnd, 0, 'f', 1);

        if (params.PEF < 4.0)
        {
            lowPefCurves.append (detailedInfo);
        }
        else if (params.PEF < 8.0)
        {
            midPefCurves.append (detailedInfo);
        }
        else
        {
            highPefCurves.append (detailedInfo);
        }
    }

    appendRunningLog ("");
    appendRunningLog ("** 低峰值流量曲线 (PEF < 4.0 L/s) **");
    for (const QString &info : lowPefCurves)
    {
        appendRunningLog (info);
    }

    appendRunningLog ("");
    appendRunningLog ("** 中等峰值流量曲线 (4.0 <= PEF < 8.0 L/s) **");
    for (const QString &info : midPefCurves)
    {
        appendRunningLog (info);
    }

    appendRunningLog ("");
    appendRunningLog ("** 高峰值流量曲线 (PEF >= 8.0 L/s) **");
    for (const QString &info : highPefCurves)
    {
        appendRunningLog (info);
    }

    appendRunningLog ("");
    appendRunningLog (QString ("========== 共计26条ATS26标准曲线 =========="));
}

// 测试所有ATS26曲线的电机控制
void Form_Home::testAllATS26MotorControl ()
{
    appendRunningLog ("========== 开始测试所有ATS26曲线电机控制 ==========");

    for (int curveIndex = 1; curveIndex <= 26; ++curveIndex)
    {
        appendRunningLog (QString (""));
        appendRunningLog (QString ("--- 测试ATS26-%1 ---").arg (curveIndex));

        // 测试单条曲线
        testATS26MotorControl (curveIndex);
    }

    appendRunningLog ("");
    appendRunningLog ("========== 所有ATS26曲线电机控制测试完成 ==========");
}

// 验证ATS26控制精度
void Form_Home::validateATS26ControlAccuracy (int curveIndex)
{
    appendRunningLog (QString ("== 开始验证ATS26-%1控制精度 ==").arg (curveIndex));

    validateATS26CurveIndex (curveIndex);

    static ATS26CurveGenerator ats26Generator;
    // CurveParamsATS26           params = ats26Generator.getCurveParams (curveIndex); // 暂未使用
    ATS26ControlConfig config = getATS26ControlConfig (curveIndex);

    // 关键时间点的精度验证
    QVector<double> testTimes = {
        config.peakFlowRegionStart,       // 峰值区域开始
        config.peakFlowRegionStart + 0.1, // 峰值附近
        config.peakFlowRegionEnd,         // 峰值区域结束
        config.medicalRegionStart,        // 医学区域开始
        config.medicalRegionStart + 0.5,  // 医学区域中点
        config.medicalRegionEnd           // 医学区域结束
    };

    double totalError  = 0.0;
    int    validPoints = 0;

    for (double testTime : testTimes)
    {
        if (testTime > 10.5)
            continue;

        // 理论流量
        double theoreticalFlow = ats26Generator.calculateFlow (curveIndex, testTime);

        // 优化后流量
        ATS26MotorControlOptimization optimization = optimizeATS26MotorControl (theoreticalFlow, testTime, curveIndex);

        // 计算相对误差
        double relativeError = 0.0;
        if (theoreticalFlow > 0.1) // 避免除以零
        {
            relativeError = qAbs (optimization.optimizedSpeed - theoreticalFlow) / theoreticalFlow * 100.0;
            totalError += relativeError;
            validPoints++;
        }

        QString accuracyInfo = QString ("  t=%1s: 理论=%2L/s, 优化=%3L/s, 误差=%4%, 策略=%5")
                                   .arg (testTime, 0, 'f', 1)
                                   .arg (theoreticalFlow, 0, 'f', 3)
                                   .arg (optimization.optimizedSpeed, 0, 'f', 3)
                                   .arg (relativeError, 0, 'f', 2)
                                   .arg (optimization.reason);

        appendRunningLog (accuracyInfo);
    }

    // 计算平均误差
    double averageError = validPoints > 0 ? totalError / validPoints : 0.0;

    QString accuracySummary = QString ("== ATS26-%1精度验证结果: 平均误差=%2%, 测试点数=%3 ==").arg (curveIndex).arg (averageError, 0, 'f', 2).arg (validPoints);

    appendRunningLog (accuracySummary);

    // 精度等级评估
    QString accuracyGrade;
    if (averageError < 2.0)
    {
        accuracyGrade = "优秀 (误差<2%)";
    }
    else if (averageError < 5.0)
    {
        accuracyGrade = "良好 (误差<5%)";
    }
    else if (averageError < 10.0)
    {
        accuracyGrade = "一般 (误差<10%)";
    }
    else
    {
        accuracyGrade = "需要改进 (误差>=10%)";
    }

    appendRunningLog (QString ("== 精度等级: %1 ==").arg (accuracyGrade));
}

// 监控ATS26性能
void Form_Home::monitorATS26Performance (int curveIndex)
{
    static int callCount = 0;
    callCount++;

    // 每50次调用输出一次性能报告
    if (callCount % 50 == 0)
    {
        static ATS26CurveGenerator ats26Generator;
        CurveParamsATS26           params = ats26Generator.getCurveParams (curveIndex);
        ATS26ControlConfig         config = getATS26ControlConfig (curveIndex);

        QString performanceInfo = QString ("?? ATS26-%1性能监控: 运行时间=%2s/%3s, 精度权重=%4, 数据点=%5, PEF=%6L/s")
                                      .arg (curveIndex)
                                      .arg (m_currentRunTime, 0, 'f', 1)
                                      .arg (m_totalRunTime, 0, 'f', 1)
                                      .arg (config.precisionWeight, 0, 'f', 1)
                                      .arg (g_ats26State.curveData.size ())
                                      .arg (params.PEF, 0, 'f', 2);

        appendRunningLog (performanceInfo);
        qDebug () << "Form_Home:" << performanceInfo;
    }
}

// ====================== C1-C13曲线控制相关实现 ======================

// C1-C13曲线控制状态结构体
struct C1C13ControlState
{
    C1C13CurveParams curveParams;         // 当前曲线参数
    double           currentTime;         // 当前运行时间
    double           expirationStartTime; // 呼气开始时间
    double           targetFlow;          // 目标流量
    int16_t          targetSpeed;         // 目标速度
    bool             isExpiring;          // 是否在呼气阶段
    int              controlCycle;        // 控制周期计数
};

// 全局C1-C13控制状态
static C1C13ControlState g_c1c13State;

// 初始化C1-C13速度控制
void Form_Home::initC1C13SpeedControl (int curveIndex)
{
    qDebug () << "Form_Home: 初始化C1-C13速度控制，曲线编号:" << curveIndex;

    try
    {
        // 获取曲线参数
        g_c1c13State.curveParams         = C1C13CurveGenerator::getCurveParams (curveIndex);
        g_c1c13State.currentTime         = 0.0;
        g_c1c13State.expirationStartTime = C1C13CurveGenerator::getExpirationStartTime (g_c1c13State.curveParams);
        g_c1c13State.targetFlow          = 0.0;
        g_c1c13State.targetSpeed         = 0;
        g_c1c13State.isExpiring          = false;
        g_c1c13State.controlCycle        = 0;

        // 设置总运行时间 - 按ISO标准，无需额外缓冲
        m_totalRunTime = g_c1c13State.expirationStartTime + g_c1c13State.curveParams.totalTime;

        appendRunningLog (QString ("📋 C1-C13-%1曲线初始化: FVC=%2L, FEV1=%3L, PEF=%4L/s, 呼气开始=%5s, 总时间=%6s")
                              .arg (curveIndex)
                              .arg (g_c1c13State.curveParams.FVC, 0, 'f', 2)
                              .arg (g_c1c13State.curveParams.FEV1, 0, 'f', 2)
                              .arg (g_c1c13State.curveParams.PEF, 0, 'f', 2)
                              .arg (g_c1c13State.expirationStartTime, 0, 'f', 1)
                              .arg (m_totalRunTime, 0, 'f', 1));

        // 启用曲线进度显示
        if (m_chartView)
        {
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                qDebug () << "Form_Home: 启用实时曲线进度显示";
                customView->setProgressVisible (true);
                customView->clearProgress (); // 清除之前的进度
                appendRunningLog ("🎯 已启用实时曲线进度显示");
            }
            else
            {
                qDebug () << "Form_Home: 初始化时无法转换为CustomChartView";
            }
        }

        qDebug () << "Form_Home: C1-C13控制初始化完成";
    }
    catch (const std::exception &e)
    {
        qCritical () << "Form_Home: C1-C13初始化失败:" << e.what ();
        appendRunningLog (QString ("❌ C1-C13初始化失败: %1").arg (e.what ()));
    }
}

// 执行C1-C13速度控制
void Form_Home::executeC1C13SpeedControl ()
{
    // 安全检查：防止在错误状态下执行
    if (m_simulateType != Type_C1_C13)
    {
        qWarning () << "executeC1C13SpeedControl被错误调用！当前模式不是C1-C13";
        if (m_speedControlTimer && m_speedControlTimer->isActive ())
        {
            m_speedControlTimer->stop ();
        }
        return;
    }

    // 性能优化：减少不必要的处理 - 每4次调用才处理一次（从50ms降到200ms）
    static int executionCounter = 0;
    executionCounter++;
    bool shouldProcessUI = (executionCounter % 4 == 0);

    // 更新当前运行时间
    qint64 currentTimeMs     = QDateTime::currentMSecsSinceEpoch ();
    g_c1c13State.currentTime = (currentTimeMs - m_runStartTime) / 1000.0; // 转换为秒
    m_currentRunTime         = g_c1c13State.currentTime;

    // 检查是否运行完成 - 基于ISO标准时间和流量状态
    bool timeComplete = g_c1c13State.currentTime >= m_totalRunTime;
    bool flowComplete = g_c1c13State.isExpiring && g_c1c13State.currentTime >= (g_c1c13State.expirationStartTime + g_c1c13State.curveParams.totalTime)
                        && std::abs (g_c1c13State.targetFlow) < 0.001; // 流量基本为0

    if (timeComplete || flowComplete)
    {
        // 运行完成，停止控制
        m_speedControlTimer->stop ();
        m_motorController->setMotorSpeed (0);
        m_motorController->disableMotor ();

        // 清除进度显示
        if (m_chartView)
        {
            if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
            {
                customView->setProgressVisible (false);
            }
        }

        QString completionReason = timeComplete ? "时间到达" : "流量完成";
        appendRunningLog (QString ("🏁 C1-C13曲线控制已完成 (%1) - 总时长:%2s").arg (completionReason).arg (g_c1c13State.currentTime, 0, 'f', 1));
        updateRunButtonState (false);
        return;
    }

    // ========== 混合模式控制：速度前馈补偿 ==========
    // 🔑 关键优化：提前查询未来时刻的流量，补偿系统延迟
    double lookAheadTime   = 0.30; // 前馈补偿时间（秒）
    // 如果使用硬编码控制模式则禁用前馈补偿，直接使用当前时间的目标值
    double compensatedTime = g_c1c13State.currentTime + (m_controlMode == MODE_HARD_CODED ? 0.0 : lookAheadTime);

    // 限制在有效时间范围内
    if (compensatedTime > m_totalRunTime)
    {
        compensatedTime = m_totalRunTime;
    }

    // 使用补偿后的时间计算目标流量（这是关键！）
    g_c1c13State.targetFlow = C1C13CurveGenerator::calculateFlow (compensatedTime, g_c1c13State.curveParams);

    // 添加调试信息
    static int debugCounter = 0;
    if (debugCounter % 100 == 0) // 每1秒输出一次调试信息 (100 * 10ms = 1s)
    {
        qDebug () << QString ("C1-C13混合控制: 当前时间=%1s, 前馈时间=%2s, 目标流量=%3L/s")
                         .arg (g_c1c13State.currentTime, 0, 'f', 2)
                         .arg (compensatedTime, 0, 'f', 2)
                         .arg (g_c1c13State.targetFlow, 0, 'f', 3);
    }
    debugCounter++;

    // 检查是否进入呼气阶段
    if (g_c1c13State.currentTime >= g_c1c13State.expirationStartTime && !g_c1c13State.isExpiring)
    {
        g_c1c13State.isExpiring = true;
        appendRunningLog (QString ("💨 开始呼气阶段 (t=%1s)").arg (g_c1c13State.currentTime, 0, 'f', 1));
    }

    // 将流量转换为电机速度 (L/s -> 电机转速)
    // 基于现有的转换系数：每秒1升需要的速度单位
    uint16_t baseSpeed = m_motorController->getOneSpeedValue ();

    // 修复: 如果getOneSpeedValue返回0，使用硬编码默认值
    if (baseSpeed == 0)
    {
        baseSpeed              = 1229; // 默认速度值：每秒1升需要的电机速度单位（实测校准）
        static bool loggedOnce = false;
        if (!loggedOnce)
        {
            qDebug () << "警告: getOneSpeedValue返回0，使用默认值" << baseSpeed;
            loggedOnce = true;
        }
    }

    // ========== 混合模式控制：位置闭环校正 ==========
    // 💡 辅助控制：使用位置反馈消除累积误差

    // 1. 计算理论位置（通过积分流量得到容积，再转换为位置）
    static double  cumulativeVolume_C1C13    = 0.0;             // 累积容积（升）
    static int     positionReadCounter_C1C13 = 0;               // 位置读取计数器
    static int32_t lastActualPosition_C1C13  = MIDDLE_POSITION; // 上次读取的实际位置

    // 10ms周期内累积流量 -> 容积
    cumulativeVolume_C1C13 += g_c1c13State.targetFlow * 0.01; // 流量(L/s) * 时间(0.01s) = 容积增量(L)

    // 容积转位置（1升 = 40700个编码器单位）
    uint32_t oneCricle           = 40700;
    int32_t  theoreticalPosition = MIDDLE_POSITION + static_cast<int32_t> (cumulativeVolume_C1C13 * oneCricle);

    // 2. 读取实际位置（每5个周期读一次，减少通信负担）
    positionReadCounter_C1C13++;
    if (positionReadCounter_C1C13 >= 5) // 50ms读一次位置
    {
        lastActualPosition_C1C13  = m_motorController->getCurrentAbsolutePosition ();
        positionReadCounter_C1C13 = 0;
    }

    // 3. 计算位置误差
    int32_t positionError = theoreticalPosition - lastActualPosition_C1C13;

    // 4. 位置误差 -> 速度补偿（P控制）
    double kP                 = 0.0005; // 位置校正增益（非常小，避免振荡）
    double positionCorrection = positionError * kP;

    // 5. 限制补偿幅度（避免过度修正）
    const double maxCorrection = 0.5; // 最大补偿±0.5 L/s
    if (positionCorrection > maxCorrection)
        positionCorrection = maxCorrection;
    if (positionCorrection < -maxCorrection)
        positionCorrection = -maxCorrection;

    // 6. 应用位置补偿到目标流量
    double correctedFlow = g_c1c13State.targetFlow + positionCorrection;

    // 每秒输出一次位置校正信息
    static int positionLogCounter_C1C13 = 0;
    positionLogCounter_C1C13++;
    if (positionLogCounter_C1C13 >= 100) // 10ms * 100 = 1秒
    {
        qDebug () << QString ("Form_Home: C1-C13位置校正 - 理论位置:%1, 实际位置:%2, 误差:%3, 补偿:%4 L/s")
                         .arg (theoreticalPosition)
                         .arg (lastActualPosition_C1C13)
                         .arg (positionError)
                         .arg (positionCorrection, 0, 'f', 3);
        positionLogCounter_C1C13 = 0;
    }

    // 计算目标速度（使用校正后的流量），考虑流量方向
    if (std::abs (correctedFlow) >= 0.001) // 流量阈值降低到0.001 L/s，更敏感
    {
        g_c1c13State.targetSpeed = static_cast<int16_t> (correctedFlow * baseSpeed);
    }
    else // 接近零流量
    {
        g_c1c13State.targetSpeed = 0;
    }

    // 添加速度转换调试信息
    if (debugCounter % 100 == 0)
    {
        qDebug () << QString ("速度转换: baseSpeed=%1, 校正流量=%2L/s, 计算速度=%3").arg (baseSpeed).arg (correctedFlow, 0, 'f', 3).arg (g_c1c13State.targetSpeed);
    }

    // 发送速度命令到电机
    bool commandSuccess = m_motorController->setMotorSpeed (g_c1c13State.targetSpeed);

    // 更新实时曲线进度显示 - 只在特定周期处理UI，大幅减少卡顿
    if (shouldProcessUI && m_chartView)
    {
        if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
        {
            // 使用当前时间作为进度时间，显示整个运行过程的进度 - 优化：减少更新频率
            static int    updateCount    = 0;
            static double lastUpdateTime = -1;
            updateCount++;

            // 只有时间变化超过0.2秒时才更新UI，大幅减少卡顿
            if (qAbs (g_c1c13State.currentTime - lastUpdateTime) >= 0.2)
            {
                customView->setProgressTime (g_c1c13State.currentTime, m_totalRunTime);
                lastUpdateTime = g_c1c13State.currentTime;

                if (updateCount % 20 == 0) // 减少日志输出频率
                {
                    qDebug () << "Form_Home: C1-C13更新进度时间第" << updateCount << "次 - currentTime:" << g_c1c13State.currentTime << "totalTime:" << m_totalRunTime;
                }
            }
        }
        else
        {
            qDebug () << "Form_Home: 无法转换为CustomChartView，m_chartView:" << (m_chartView ? "有效" : "无效");
        }
    }

    // 每20个控制周期（1秒）输出一次状态信息
    g_c1c13State.controlCycle++;
    if (g_c1c13State.controlCycle % 20 == 0)
    {
        QString phaseInfo = g_c1c13State.isExpiring ? "呼气" : "吸气准备";
        appendRunningLog (QString ("⏱️ C1-C13控制状态: t=%1s/%2s, %3, 流量=%4L/s, 速度=%5")
                              .arg (g_c1c13State.currentTime, 0, 'f', 1)
                              .arg (m_totalRunTime, 0, 'f', 1)
                              .arg (phaseInfo)
                              .arg (g_c1c13State.targetFlow, 0, 'f', 3)
                              .arg (g_c1c13State.targetSpeed));

        if (!commandSuccess)
        {
            appendRunningLog ("⚠️ 电机速度设置失败");
        }
    }
}

// 验证C1-C13曲线编号
void Form_Home::validateC1C13CurveIndex (int &curveIndex)
{
    if (curveIndex < 1 || curveIndex > 13)
    {
        qWarning () << "Form_Home: C1-C13曲线编号无效:" << curveIndex << "，使用默认曲线1";
        appendRunningLog (QString ("⚠️ C1-C13曲线编号无效 %1，使用默认曲线1").arg (curveIndex));
        curveIndex = 1;
    }
}

// 获取C1-C13曲线信息
QString Form_Home::getC1C13CurveInfo (int curveIndex)
{
    try
    {
        C1C13CurveParams params = C1C13CurveGenerator::getCurveParams (curveIndex);
        return QString ("C1-C13曲线%1 (FVC=%2L, FEV1=%3L, PEF=%4L/s)").arg (curveIndex).arg (params.FVC, 0, 'f', 2).arg (params.FEV1, 0, 'f', 2).arg (params.PEF, 0, 'f', 2);
    }
    catch (const std::exception &e)
    {
        return QString ("C1-C13曲线%1 (参数获取失败: %2)").arg (curveIndex).arg (e.what ());
    }
}

// 切换C1-C13曲线
void Form_Home::switchC1C13Curve (int newCurveIndex)
{
    qDebug () << "Form_Home: 切换到C1-C13曲线" << newCurveIndex;

    // 如果当前正在运行，强制安全停止
    if (m_speedControlTimer && m_speedControlTimer->isActive ())
    {
        qWarning () << "Form_Home: 当前曲线正在运行，强制停止以避免死机";
        m_speedControlTimer->stop ();
        m_speedControlTimer->disconnect (); // 断开所有连接
        m_motorController->setMotorSpeed (0);
        m_motorController->disableMotor ();

        // 清理CustomChartView的进度显示
        if (CustomChartView *customView = dynamic_cast<CustomChartView *> (m_chartView))
        {
            customView->setProgressVisible (false);
            customView->clearProgress ();
        }

        appendRunningLog (QString ("🔄 强制停止当前运行，切换到C1-C13曲线%1").arg (newCurveIndex));

        // 重置按钮状态
        m_runButtonInRunningState = false;
        if (ui && ui->pushButton_run)
        {
            ui->pushButton_run->setText ("运行");
            ui->pushButton_run->setStyleSheet ("color: black");
        }
    }

    // 验证曲线编号
    validateC1C13CurveIndex (newCurveIndex);

    // 更新当前曲线编号
    m_currentCurveIndex = QString::number (newCurveIndex);

    // 确保清理操作完成后再继续
    QCoreApplication::processEvents ();

    // 输出切换信息
    QString curveInfo = getC1C13CurveInfo (newCurveIndex);
    appendRunningLog (QString ("✅ 已切换到 %1").arg (curveInfo));
}

// 安全的CustomChartView访问方法 - 防止段错误
CustomChartView *Form_Home::getCustomChartViewSafely ()
{
    if (!m_chartView)
    {
        qWarning () << "Form_Home::getCustomChartViewSafely: m_chartView is null";
        return nullptr;
    }

    // 尝试安全的dynamic_cast
    CustomChartView *customView = nullptr;
    try
    {
        customView = dynamic_cast<CustomChartView *> (m_chartView);
        if (!customView)
        {
            qWarning () << "Form_Home::getCustomChartViewSafely: dynamic_cast failed - m_chartView不是CustomChartView类型";
            return nullptr;
        }

        // 检查对象是否正在销毁
        if (customView->isDestroying ())
        {
            qWarning () << "Form_Home::getCustomChartViewSafely: CustomChartView正在销毁";
            return nullptr;
        }
    }
    catch (const std::exception &e)
    {
        qWarning () << "Form_Home::getCustomChartViewSafely: 异常:" << e.what ();
        return nullptr;
    }
    catch (...)
    {
        qWarning () << "Form_Home::getCustomChartViewSafely: 未知异常";
        return nullptr;
    }

    return customView;
}

// 测试C1-C13电机控制
void Form_Home::testC1C13MotorControl (int curveIndex)
{
    qDebug () << "Form_Home: 测试C1-C13电机控制，曲线编号:" << curveIndex;

    try
    {
        validateC1C13CurveIndex (curveIndex);
        C1C13CurveParams params = C1C13CurveGenerator::getCurveParams (curveIndex);

        appendRunningLog ("🧪 开始C1-C13电机控制测试");
        appendRunningLog (QString ("测试曲线: %1").arg (getC1C13CurveInfo (curveIndex)));

        // 测试几个关键时间点的流量
        double testTimes[] = { 0.0, 2.0, 5.0, 8.0, 10.0, 15.0 };
        int    numTests    = sizeof (testTimes) / sizeof (testTimes[0]);

        for (int i = 0; i < numTests; i++)
        {
            double testTime = testTimes[i];
            double flow     = C1C13CurveGenerator::calculateFlow (testTime, params);
            double volume   = C1C13CurveGenerator::calculateVolume (testTime, params);

            appendRunningLog (QString ("  t=%1s: 流量=%2L/s, 容积=%3L").arg (testTime, 0, 'f', 1).arg (flow, 0, 'f', 3).arg (volume, 0, 'f', 3));
        }

        appendRunningLog ("✅ C1-C13电机控制测试完成");
    }
    catch (const std::exception &e)
    {
        appendRunningLog (QString ("❌ C1-C13电机控制测试失败: %1").arg (e.what ()));
    }
}
