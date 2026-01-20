#ifndef FORM_HOME_H
#define FORM_HOME_H

#include <QWidget>
#include "./Common/Common.h"
#include "./Common/ObjectPool.h"
#include "./Common/MotorController.h"
#include "./Common/LungFunctionCalculator.h"
#include "./Common/ATS24CurveGenerator.h"
#include "./Common/C1C13CurveGenerator.h"
#include "./Common/ATS26HybridController.h"
#include "../Module_Calibration/Form_Calibration.h"
#include <QButtonGroup>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QGraphicsDropShadowEffect>
#include <QVector>
#include <QList>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QStyleFactory>
#include <QMessageBox>
#include <QTimer>
#include <QtSerialPort/QSerialPortInfo>
#include <cmath>
#include <QSerialPort>
#include <QByteArray>
#include <QPointF>
#include <QElapsedTimer>

QT_CHARTS_USE_NAMESPACE

// 前向声明
class CustomChartView;

#define ATS24_TITLE "美国胸腔协会ATS24条标准曲线"
#define ATS26_TITLE "美国胸腔协会ATS26条标准曲线"
#define C1_C13 "C1-C13"

namespace Ui
{
class Form_Home;
}

class Form_Home : public QWidget
{
    Q_OBJECT

  public:
    explicit Form_Home (QWidget *parent = nullptr);
    ~Form_Home ();

  public slots:
    // 接收曲线
    void slot_recvCurve (QString name, QString index, const ATSCurveData *atsData);
    // 接收校准数据
    void slot_recvCustomizeData (CalibrationData data);
    // 设置图表标题
    void slot_recvQChartTitle (QString title);
    // 更新气缸行程显示
    void slot_updateCylinderTrip (double tripValue);
    // 接受曲线类型
    void slot_recvSimulateType (Type_Simulate type);
    // 设置当前曲线类型
    void slot_CurrentType (Type_Simulate type);

    // 电机运动完成监听
    void slot_motorMovementCompleted ();
    // 电机状态变化监听
    void slot_motorStatusChanged (bool isRunning);
    // 复位完成监听函数
    void slot_resetCompleted ();

    // ATS26混合控制器模式切换
    void slot_ats26ModeChanged (int index);
    void slot_ats26ModeSwitched (int curveNumber, ATS26ControlMode actualMode, QString reason);

    // ATS24速度控制相关槽函数
    void executeSimpleSpeedControl ();

    // ATS24速度控制辅助方法 - 支持所有24条曲线
    void initATS24SpeedControl (int curveIndex);
    void sendRealTimeSpeedCommand (int speed);

    // ATS24曲线切换和管理
    void    switchATS24Curve (int newCurveIndex);
    void    validateATS24CurveIndex (int &curveIndex);
    QString getATS24CurveInfo (int curveIndex);

    // ATS24性能监控
    void monitorATS24Performance ();

    // ATS24曲线列表和信息显示
    QStringList getAllATS24CurveList ();
    void        printAllATS24CurvesInfo ();

    // ATS24电机控制测试和验证
    void testATS24MotorControl (int curveIndex);
    void validateATS24ControlAccuracy ();

    // ATS26速度控制相关方法
    void    initATS26SpeedControl (int curveIndex);
    void    executeATS26SimpleControl (); // 简化控制模式（暂时屏蔽曲线控制）
    void    executeATS26SpeedControl ();  // 原曲线控制（已暂时屏蔽）
    void    switchATS26Curve (int newCurveIndex);
    void    validateATS26CurveIndex (int &curveIndex);
    QString getATS26CurveInfo (int curveIndex);
    void    testATS26MotorControl (int curveIndex);

    // ATS26扩展管理方法
    QStringList getAllATS26CurveList ();
    void        printAllATS26CurvesInfo ();
    void        testAllATS26MotorControl ();
    void        validateATS26ControlAccuracy (int curveIndex);
    void        monitorATS26Performance (int curveIndex);

    // C1-C13速度控制相关方法
    void    initC1C13SpeedControl (int curveIndex);
    void    executeC1C13SpeedControl ();
    void    switchC1C13Curve (int newCurveIndex);
    void    validateC1C13CurveIndex (int &curveIndex);
    QString getC1C13CurveInfo (int curveIndex);
    void    testC1C13MotorControl (int curveIndex);

    // 故障复位
    void slot_fault_reset ();
    // 软件复位
    void slot_soft_reset ();
    // 使能电机
    void slot_enableMotor ();
    // 失能电机
    void slot_disabledMotor ();

  private slots:
    // 流量-容积曲线
    void on_pushButton_flow_volume_clicked ();
    // 容积-时间曲线
    void on_pushButton_volume_time_clicked ();
    // 流量-时间曲线
    void on_pushButton_flow_time_clicked ();
    // 复位汽缸
    void on_pushButton_reset_clicked ();
    // 开始运行
    void on_pushButton_run_clicked (int newParameter = 24);
    // 保存数据
    void on_pushButton_save_clicked ();
    // 更新运行时的图表
    void updateRunningChart ();

    // 更新运行按键状态
    void updateRunButtonState (bool isRunning);

  public:
    // 电机句柄
    MotorController *m_motorController;
    // ATS26混合控制器
    ATS26HybridController *m_ats26HybridController;

  private:
    Ui::Form_Home *ui;

    // QChart
    QChart                *m_chart;
    QChartView            *m_chartView;
    QVector<QLineSeries *> m_seriesList;
    QLineSeries           *m_series = new QLineSeries;

    // 实时运行指示器
    QLineSeries *m_realTimeMarker = nullptr;
    // 实时运行曲线（实际速度/流量）
    QLineSeries *m_realTimeSeries = nullptr;
    // 补偿目标曲线（用于显示前馈补偿后的目标）
    QLineSeries *m_compensatedSeries = nullptr;
    // 原曲线的平移版本（用于显示平移后的目标，便于对齐）
    QLineSeries *m_shiftedSeries = nullptr;
    // 前馈补偿时间（用于平移显示，单位: 秒）
    double m_lookAheadTime = 0.30;
    // 实时曲线平滑缓冲（用于可选的移动平均平滑）
    QVector<double> m_realTimeSmoothBuffer;
    // 实时平滑窗口大小（采样点数）
    int m_realTimeSmoothWindow = 5;
    // 是否启用实时数据平滑
    bool m_enableRealTimeSmoothing = true;
    // 动态段控制：当目标变化较大时临时禁用平滑并使用前馈补偿
    int    m_dynamicDisableCounter     = 0;      // 剩余禁用平滑的控制周期计数
    int    m_dynamicDisableCycles      = 3;      // 动态段禁用平滑的周期数（默认3*10ms=30ms）
    double m_dynamicThreshold          = 0.08;   // L/s，视为动态变化的阈值
    double m_dynamicFeedforwardGain    = 0.35;   // 前馈增益（对速度变化的放大倍数，0.0-1.0）
    // 保守安全限制（直接在代码内使用，避免修改 config）
    double m_maxAllowedFlow            = 16.0;   // L/s，上限流量（提高以适应ATS26-25的14L/s需求）
    int    m_maxMotorCmd               = 25000;  // 驱动器安全命令上限（800太小导致的限幅，改为25000适配大流量）

    // 系列最大保留点数，超过则裁剪最旧点
    static const int MAX_SERIES_POINTS = 2000;

    // 运行定时器
    QTimer *m_runTimer = nullptr;

    // ATS24速度控制定时器
    QTimer *m_speedControlTimer = nullptr;

    // 运行计时变量
    double    m_currentRunTime = 0;
    long long m_runStartTime   = 0;
    double    m_totalRunTime   = 0;
    int       m_currentCycle   = 0;

    // 是否复位
    bool m_isReset = false;

    // 复位进行中标志
    bool m_resetInProgress = false;

    // QTable
    QTableWidget *m_tableMaster;

    // 曲线计算器
    LungFunctionCalculator m_calculator;

    // 校准数据
    CalibrationData m_calibrationData;

    // 初始化qchart
    void InitQchart ();

    // 初始化表格
    void InitTable ();

    // 初始化电机
    void init_motor ();

    // 曲线数据
    ATSCurveData *m_atsData = new ATSCurveData;

    // 当前选择的曲线信息
    QString m_currentCurveName;  // 曲线名称 (如 "美国胸腔协会C1-C13条标准曲线")
    QString m_currentCurveIndex; // 曲线编号 (如 "1", "2", "3"等)

    // 设置曲线数据
    void setupChart ();

    // 绘制校准数据曲线
    void drawCalibrationCurve ();

    // 安全清理图表资源
    void clearChartResources ();

    // 从校准模式切换回正常模式
    void switchFromCalibrationMode ();

    // 测试曲线类型
    uint8_t m_simulateType;

    // 控制模式枚举：动态补偿 或 硬编码（无前馈补偿）或 混合控制器
    enum ControlMode
    {
        MODE_DYNAMIC_COMPENSATION = 0,
        MODE_HARD_CODED = 1,
        MODE_HYBRID_CONTROLLER = 2  // 使用 ATS26HybridController
    };
    // 设置控制模式（外部可调用）
    void setControlMode (ControlMode mode);

    // 当前控制模式（默认在构造函数中初始化）
    ControlMode m_controlMode;

    // 运行按键状态（true=运行中显示停止，false=停止中显示运行）
    bool m_runButtonInRunningState;

    // RS485串口相关成员
    QSerialPort     *m_rs485Port;
    QByteArray       m_receiveBuffer;
    static const int RS485_BAUD_RATE = 115200;
    static const int RS485_DATA_BITS = 8;
    static const int RS485_STOP_BITS = 1;
    static const int RS485_PARITY    = QSerialPort::NoParity;

    // RS485相关函数
    void initRS485 ();
    void slot_handleRS485Data ();
    void handleRS485Command (uint8_t command, uint16_t value);
    void updateDigitalInputStatus (uint16_t status);
    void updateAnalogInput (uint16_t value);
    void appendRunningLog (const QString &msg);

    enum ChartType
    {
        FlowVolume,
        VolumeTime,
        FlowTime
    };

    ChartType m_currentChartType;
    void      updateChart (ChartType type);

    // 当前选择的曲线类型
    Type_Simulate m_currentSimulate;

  private:
    // 安全的CustomChartView访问方法
    CustomChartView *getCustomChartViewSafely ();
};

#endif // FORM_HOME_H
