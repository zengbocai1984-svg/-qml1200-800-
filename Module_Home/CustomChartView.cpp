#include "CustomChartView.h"
#include <QDebug>
#include <QToolTip>
#include <QGraphicsSceneMouseEvent>
#include <QtCharts/QValueAxis>
#include <QBrush>
#include <QPen>
#include <QThread>
#include <QMetaObject>

CustomChartView::CustomChartView (QChart *chart, QWidget *parent)
    : QChartView (chart, parent), m_chart (chart), m_series (nullptr), m_progressSeries (nullptr), m_currentProgressTime (0.0), m_totalProgressTime (0.0),
      m_progressVisible (false), m_isDestroying (false)
{
    setMouseTracking (true);
    setRubberBand (QChartView::RectangleRubberBand);
    setRenderHint (QPainter::Antialiasing);

    qDebug () << "CustomChartView::构造函数 - 初始化进度相关变量";

    // 创建坐标标签
    m_coordLabel = new QGraphicsSimpleTextItem (chart);
    m_coordLabel->setZValue (11);
    m_coordLabel->setVisible (false);
    m_coordLabel->setBrush (QBrush (QColor (0, 0, 0)));

    // 创建水平和垂直线
    QPen linePen (QColor (100, 100, 100, 150));
    linePen.setStyle (Qt::DashLine);

    m_hLine = new QGraphicsLineItem (chart);
    m_hLine->setPen (linePen);
    m_hLine->setZValue (10);
    m_hLine->setVisible (false);

    m_vLine = new QGraphicsLineItem (chart);
    m_vLine->setPen (linePen);
    m_vLine->setZValue (10);
    m_vLine->setVisible (false);

    // 初始化进度显示相关成员
    m_progressSeries      = nullptr;
    m_currentProgressTime = 0.0;
    m_totalProgressTime   = 0.0;
    m_progressVisible     = false;
}

CustomChartView::~CustomChartView ()
{
    m_isDestroying = true; // 标记对象正在销毁
    qDebug () << "CustomChartView::~CustomChartView() - 开始销毁";
    cleanupResources ();
    qDebug () << "CustomChartView::~CustomChartView() - 销毁完成";
}

void CustomChartView::cleanupResources ()
{
    if (m_coordLabel)
    {
        delete m_coordLabel;
        m_coordLabel = nullptr;
    }

    if (m_hLine)
    {
        delete m_hLine;
        m_hLine = nullptr;
    }

    if (m_vLine)
    {
        delete m_vLine;
        m_vLine = nullptr;
    }

    // 清理进度显示资源
    // 已移除覆盖层清理 - 只使用绿色曲线线条

    if (m_progressSeries)
    {
        // 如果series已添加到chart，先移除
        if (m_chart && m_chart->series ().contains (m_progressSeries))
        {
            m_chart->removeSeries (m_progressSeries);
        }
        // QPointer 安全删除
        delete m_progressSeries.data ();
        m_progressSeries = nullptr;
    }
}

void CustomChartView::setSeries (QLineSeries *series)
{
    m_series = series;
    qDebug () << "CustomChartView::setSeries - 设置系列:" << (series ? "有效" : "无效") << "点数:" << (series ? series->count () : 0);

    // 如果chart当前没有坐标轴，延迟创建默认坐标轴以保证后续attachAxis安全使用
    if (m_chart && series && m_chart->axes ().isEmpty ())
    {
        qDebug () << "CustomChartView::setSeries - 检测到chart无坐标轴，创建默认坐标轴以保证attach安全";
        QValueAxis *defaultAxisX = new QValueAxis ();
        QValueAxis *defaultAxisY = new QValueAxis ();
        defaultAxisX->setTitleText (QString::fromUtf8 ("时间 (秒)"));
        defaultAxisY->setTitleText (QString::fromUtf8 ("流量 (L/s)"));
        m_chart->addAxis (defaultAxisX, Qt::AlignBottom);
        m_chart->addAxis (defaultAxisY, Qt::AlignLeft);
    }
}

void CustomChartView::mousePressEvent (QMouseEvent *event)
{
    if (event->button () == Qt::LeftButton)
    {
        m_lastMousePos = event->pos ();
        m_isDragging   = true;
        setCursor (Qt::ClosedHandCursor);

        // 在开始拖拽时隐藏所有视觉元�?
        hideVisualElements ();
    }
    QChartView::mousePressEvent (event);
}

void CustomChartView::mouseMoveEvent (QMouseEvent *event)
{
    // 处理拖动
    if (m_isDragging)
    {
        QPointF dPos = event->pos () - m_lastMousePos;
        chart ()->scroll (-dPos.x (), dPos.y ());
        m_lastMousePos = event->pos ();
        event->accept ();
        return;
    }

    // 原有的鼠标跟踪功�?
    if (!m_series)
    {
        hideVisualElements ();
        QChartView::mouseMoveEvent (event);
        return;
    }

    QPoint  pos      = event->pos ();
    QPointF scenePos = mapToScene (pos);
    QPointF chartPos = chart ()->mapFromScene (scenePos);

    // 再次检�? m_series，确保在查找数据点之前它仍然有效
    if (!m_series)
    {
        hideVisualElements ();
        return;
    }

    // 查找最近的数据�?
    double  minDistance = std::numeric_limits<double>::max ();
    QPointF closestPoint;
    bool    found = false;

    for (int i = 0; i < m_series->count (); ++i)
    {
        QPointF point    = m_series->at (i);
        QPointF pointPos = chart ()->mapToPosition (point);
        double  distance = std::sqrt (std::pow (pointPos.x () - chartPos.x (), 2) + std::pow (pointPos.y () - chartPos.y (), 2));

        if (distance < minDistance)
        {
            minDistance  = distance;
            closestPoint = point;
            found        = true;
        }
    }

    // 如果找到最近的点，且距离足够近，显示坐标信�?
    if (found && minDistance < 30)
    {
        QPointF closestPointPos = chart ()->mapToPosition (closestPoint);

        // 更新标签文本和位�?
        QString labelText = QString ("(%1, %2)").arg (closestPoint.x (), 0, 'f', 2).arg (closestPoint.y (), 0, 'f', 2);
        m_coordLabel->setText (labelText);
        m_coordLabel->setPos (closestPointPos.x () + 10, closestPointPos.y () - 20);
        m_coordLabel->setVisible (true);

        // 更新辅助�?
        QRectF plotArea = chart ()->plotArea ();
        m_hLine->setLine (plotArea.left (), closestPointPos.y (), plotArea.right (), closestPointPos.y ());
        m_vLine->setLine (closestPointPos.x (), plotArea.top (), closestPointPos.x (), plotArea.bottom ());
        m_hLine->setVisible (true);
        m_vLine->setVisible (true);
    }
    else
    {
        hideVisualElements ();
    }

    QChartView::mouseMoveEvent (event);
}

void CustomChartView::mouseReleaseEvent (QMouseEvent *event)
{
    if (event->button () == Qt::LeftButton)
    {
        m_isDragging = false;
        setCursor (Qt::ArrowCursor);
    }
    QChartView::mouseReleaseEvent (event);
}

void CustomChartView::wheelEvent (QWheelEvent *event)
{

    hideVisualElements ();
    const qreal factor = (event->angleDelta ().y () > 0) ? m_zoomFactor : 1 / m_zoomFactor;
    // 获取鼠标在图表中的位置（Qt版本兼容处理）
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    QPointF scenePos = mapToScene (event->position ().toPoint ());
#else
    QPointF scenePos = mapToScene (event->pos ());
#endif
    Q_UNUSED (scenePos); // 标记变量为使用过，避免警告

    chart ()->zoom (factor);
    event->accept ();
}

void CustomChartView::leaveEvent (QEvent *event)
{
    hideVisualElements ();
    QChartView::leaveEvent (event);
}

void CustomChartView::hideVisualElements ()
{
    if (m_coordLabel)
        m_coordLabel->setVisible (false);
    if (m_hLine)
        m_hLine->setVisible (false);
    if (m_vLine)
        m_vLine->setVisible (false);
}

// 设置当前进度时间
void CustomChartView::setProgressTime (double currentTime, double totalTime)
{
    // 检查对象是否正在销毁
    if (m_isDestroying)
    {
        qWarning () << "CustomChartView::setProgressTime() - 对象正在销毁，忽略调用";
        return;
    }

    m_currentProgressTime = currentTime;
    m_totalProgressTime   = totalTime;

    if (m_progressVisible)
    {
        updateProgressOverlay ();
    }
}

// 清除进度显示
void CustomChartView::clearProgress ()
{
    // 检查对象是否正在销毁
    if (m_isDestroying)
    {
        qWarning () << "CustomChartView::clearProgress() - 对象正在销毁，忽略调用";
        return;
    }

    // 线程安全：使用QMetaObject::invokeMethod确保在主线程中执行
    if (QThread::currentThread () != this->thread ())
    {
        QMetaObject::invokeMethod (this, "clearProgress", Qt::QueuedConnection);
        return;
    }

    m_currentProgressTime = 0.0;
    m_totalProgressTime   = 0.0;

    // 已移除覆盖层隐藏 - 只使用绿色曲线线条

    if (m_progressSeries)
    {
        // 从图表移除并删除，避免悬空
        if (m_chart && m_chart->series ().contains (m_progressSeries))
        {
            m_chart->removeSeries (m_progressSeries);
        }
        delete m_progressSeries.data ();
        m_progressSeries = nullptr;
    }

    qDebug () << "CustomChartView::clearProgress - 已清除进度显示";
}

// 设置进度显示的可见性
void CustomChartView::setProgressVisible (bool visible)
{
    // 检查对象是否正在销毁
    if (m_isDestroying)
    {
        qWarning () << "CustomChartView::setProgressVisible() - 对象正在销毁，忽略调用";
        return;
    }

    qDebug () << "CustomChartView::setProgressVisible - 设置可见性:" << visible;
    m_progressVisible = visible;

    if (!visible)
    {
        clearProgress ();
    }
    else
    {
        qDebug () << "CustomChartView::setProgressVisible - 已启用进度显示，等待setProgressTime调用";
        // 不立即调用updateProgressOverlay，等待setProgressTime调用时再更新
    }
}

// 更新进度覆盖层
void CustomChartView::updateProgressOverlay ()
{
    // 添加调试信息
    static int callCount = 0;
    callCount++;

    if (!m_chart || !m_series || !m_progressVisible || m_totalProgressTime <= 0.0)
    {
        if (callCount % 20 == 0)
        { // 较少输出失败信息
            qDebug () << "updateProgressOverlay - 条件不满足，退出。调用" << callCount << "次";
        }
        return;
    }

    if (callCount % 10 == 0)
    { // 每10次调用输出一次，减少日志量
        qDebug () << "updateProgressOverlay - 调用" << callCount << "次, 进度:" << m_currentProgressTime << "/" << m_totalProgressTime;
    }

    // 已移除覆盖层创建 - 只使用绿色曲线线条

    // 创建绿色曲线（如果尚未创建）
    if (!m_progressSeries)
    {
        m_progressSeries = new QLineSeries ();

        // 设置绿色曲线样式
        QPen pen (QColor (0, 180, 0), 3); // 深绿色，3像素宽
        m_progressSeries->setPen (pen);
        m_progressSeries->setName ("进度");

        if (m_chart)
        {
            m_chart->addSeries (m_progressSeries);
        }

        // 使用与原始曲线相同的坐标轴
        if (!m_chart->axes ().isEmpty ())
        {
            m_progressSeries->attachAxis (m_chart->axes (Qt::Horizontal).first ());
            m_progressSeries->attachAxis (m_chart->axes (Qt::Vertical).first ());
        }
    }

    // 计算进度范围
    double progressTime = qMin (m_currentProgressTime, m_totalProgressTime);

    // 已移除覆盖层矩形更新 - 只使用绿色曲线线条

    // 高级优化：智能缓存和增量更新，避免重复计算
    static double lastUpdateTime   = -1;
    static int    lastPointCount   = 0;
    static double lastProgressTime = -1;
    static int    lastSearchIndex  = 0; // 记录上次搜索的位置

    // 如果进度时间没有显著变化，直接返回
    if (qAbs (progressTime - lastProgressTime) < 0.05)
    {
        return;
    }

    // 使用增量搜索优化：从上次位置开始搜索
    int currentPointCount = lastPointCount;

    if (progressTime >= lastProgressTime)
    {
        // 进度向前：从上次位置继续搜索
        for (int i = lastSearchIndex; i < m_series->count (); ++i)
        {
            QPointF point = m_series->at (i);
            if (point.x () <= progressTime)
            {
                currentPointCount = i + 1;
                lastSearchIndex   = i;
            }
            else
            {
                break;
            }
        }
    }
    else
    {
        // 进度向后：重新搜索（较少情况）
        currentPointCount = 0;
        lastSearchIndex   = 0;
        for (int i = 0; i < m_series->count (); ++i)
        {
            QPointF point = m_series->at (i);
            if (point.x () <= progressTime)
            {
                currentPointCount++;
                lastSearchIndex = i;
            }
            else
            {
                break;
            }
        }
    }

    // 只有当点数发生变化或者时间变化较大时才更新曲线（大幅减少更新频率）
    if (currentPointCount != lastPointCount || qAbs (progressTime - lastUpdateTime) > 0.3)
    {
        // 更新绿色曲线部分
        m_progressSeries->clear ();

        // 批量添加点，提高效率
        QList<QPointF> points;
        points.reserve (currentPointCount); // 预分配内存

        for (int i = 0; i < currentPointCount; ++i)
        {
            points.append (m_series->at (i));
        }

        m_progressSeries->replace (points); // 使用replace替代多次append

        lastUpdateTime = progressTime;
        lastPointCount = currentPointCount;

        if (callCount % 20 == 0) // 减少日志输出频率
        {
            qDebug () << "updateProgressOverlay - 曲线已更新，点数:" << currentPointCount;
        }
    }

    // 更新最后进度时间记录
    lastProgressTime = progressTime;

    m_progressSeries->setVisible (true);
}
