#pragma once

#include <QWidget>
#include "./Common/Common.h"
#include "./Common/ObjectPool.h"
#include "./Common/LungFunctionCalculator.h"
#include <QVector>
#include <QPushButton>
#include <QMap>
#include <QLabel>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

QT_CHARTS_USE_NAMESPACE

namespace Ui
{
class Form_C1_C13;
}

class Form_C1_C13 : public QWidget
{
    Q_OBJECT

  public:
    explicit Form_C1_C13 (QWidget *parent = nullptr);
    ~Form_C1_C13 ();

  signals:
    // 发送曲线
    void signal_sendCurve (QString name, QString index, const ATSCurveData *atsData);
    // 设置首页
    void signal_setHome ();
    // 发送模拟类型
    void signal_simulateType (Type_Simulate type);

  private:
    Ui::Form_C1_C13 *ui;

    // 曲线主数据
    QVector<ATSCurveData *> *m_c1c13Data = new QVector<ATSCurveData *>;

    // 初始化曲线主数据
    void InitC1C13Data ();

    // 初始化所有按钮绑定事件
    void InitButtons ();

    // 设置预览图表
    void setupPreviewCharts ();
};
