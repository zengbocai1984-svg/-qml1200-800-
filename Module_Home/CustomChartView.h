#ifndef CUSTOMCHARTVIEW_H
#define CUSTOMCHARTVIEW_H

#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QSplineSeries>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QDebug>
#include <QPointer>
#include <limits>
#include <cmath>
#include <stdexcept>

QT_CHARTS_USE_NAMESPACE

// 自定义ChartView类，用于处理鼠标事件
class CustomChartView : public QChartView
{
    Q_OBJECT

  public:
    CustomChartView (QChart *chart, QWidget *parent = nullptr);
    virtual ~CustomChartView ();

    void cleanupResources ();
    void setSeries (QLineSeries *series);

    // 实时进度显示功能
    void             setProgressTime (double currentTime, double totalTime);
    Q_INVOKABLE void clearProgress ();
    void             setProgressVisible (bool visible);
    bool             isDestroying () const
    {
        return m_isDestroying;
    } // 检查是否正在销毁

  protected:
    void mouseMoveEvent (QMouseEvent *event) override;
    void leaveEvent (QEvent *event) override;
    void wheelEvent (QWheelEvent *event) override; // 添加鼠标滚轮事件处理
    void mousePressEvent (QMouseEvent *event) override;
    void mouseReleaseEvent (QMouseEvent *event) override;

  private:
    void hideVisualElements ();
    void updateProgressOverlay ();

    QChart                  *m_chart;
    QLineSeries             *m_series;
    QGraphicsSimpleTextItem *m_coordLabel;
    QGraphicsLineItem       *m_hLine;
    QGraphicsLineItem       *m_vLine;
    QPointF                  m_lastMousePos;
    bool                     m_isDragging = false;
    qreal                    m_zoomFactor = 1.15; // 缩放因子

    // 进度显示相关成员
    QPointer<QLineSeries> m_progressSeries;      // 绿色进度曲线线条（使用QPointer防悬空）
    double                m_currentProgressTime; // 当前进度时间
    double                m_totalProgressTime;   // 总时间
    bool                  m_progressVisible;     // 进度是否可见
    bool                  m_isDestroying;        // 对象正在销毁的标志
};

#endif // CUSTOMCHARTVIEW_H