#include "customplotwidget.h"

namespace qotlabs
{
namespace guirng
{

namespace
{
constexpr int penWidth = 3;
}

CustomPlotWidget::CustomPlotWidget(QWidget *parent) :
    IPlotterWidget(parent),
    m_plot(this)
{
    connect(this, &CustomPlotWidget::EmitAddXY, this, &CustomPlotWidget::SlotAddXY);
    connect(this, &CustomPlotWidget::EmitAddData, this, &CustomPlotWidget::SlotAddData);
    connect(this, &CustomPlotWidget::EmitInitChart, this, &CustomPlotWidget::SlotInitChart);
    m_plot.setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
}

void CustomPlotWidget::InitChart(const size_t &count)
{
    std::unique_lock<decltype (m_plotMutex)> lock(m_plotMutex);
    m_bInitComplete = false;
    emit EmitInitChart(count);

    m_initComplete.wait(lock, [&](){ return m_bInitComplete;});
}

void CustomPlotWidget::AddXY(const size_t &index, const double &x, const double &y)
{
    std::unique_lock<decltype (m_plotMutex)> lock(m_plotMutex);

    m_bAddComplete = false;
    emit EmitAddXY( index, x, y );

    m_addComplete.wait(lock, [&](){ return m_bAddComplete; });
}

void CustomPlotWidget::AddData(const size_t &index, const std::vector<double> &x, const std::vector<double> &y)
{
    std::unique_lock<decltype (m_plotMutex)> lock(m_plotMutex);

    m_bAddComplete = false;
    emit EmitAddData( index, QVector<double>(x.begin(), x.end()), QVector<double>(y.begin(), y.end()) );

    m_addComplete.wait(lock, [&](){ return m_bAddComplete; });
}

void CustomPlotWidget::DeleteGraph(const size_t &index)
{
    std::unique_lock<decltype (m_plotMutex)> lock(m_plotMutex);
    m_plot.graph(index)->data().data()->clear();
}

void CustomPlotWidget::RescaleAxys()
{
    m_plot.rescaleAxes(true);
}

void CustomPlotWidget::GetPoints(const size_t &index, std::vector<double> &x, std::vector<double> &y)
{
    std::unique_lock<decltype (m_plotMutex)> lock(m_plotMutex);

    if(static_cast<int>(index) >= m_plot.graphCount())
    {
        return;
    }

    const auto& data = m_plot.graph(index)->data();

    x.reserve(data->size());
    y.reserve(data->size());

    for(auto el : *data)
    {

        x.emplace_back(el.key);
        y.emplace_back(el.value);
    }
}

void CustomPlotWidget::resizeEvent(QResizeEvent *event)
{
    std::lock_guard<decltype (m_plotMutex)> lock(m_plotMutex);
    m_plot.resize(event->size());
}

QSize CustomPlotWidget::sizeHint() const
{
    return m_plot.sizeHint();
}

void CustomPlotWidget::mousePressEvent(QMouseEvent *event)
{
    std::lock_guard<decltype (m_plotMutex)> lock(m_plotMutex);
    m_plot.mousePressEvent(event);
}

void CustomPlotWidget::mouseReleaseEvent(QMouseEvent *event)
{
    std::lock_guard<decltype (m_plotMutex)> lock(m_plotMutex);
    m_plot.mouseReleaseEvent(event);
}

QSize CustomPlotWidget::minimumSizeHint() const
{
    return m_plot.minimumSizeHint();
}

void CustomPlotWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
    std::lock_guard<decltype (m_plotMutex)> lock(m_plotMutex);
    m_plot.mouseDoubleClickEvent(event);
}

void CustomPlotWidget::mouseMoveEvent(QMouseEvent *event)
{
    std::lock_guard<decltype (m_plotMutex)> lock(m_plotMutex);
    m_plot.mouseMoveEvent(event);
}

void CustomPlotWidget::wheelEvent(QWheelEvent *event)
{
    std::lock_guard<decltype (m_plotMutex)> lock(m_plotMutex);
    m_plot.wheelEvent(event);
}

void CustomPlotWidget::SlotAddXY(const size_t &index, const double &x, const double &y)
{
    std::unique_lock<decltype (m_plotMutex)> lock(m_plotMutex);
    m_pointsData[index].emplace_back(std::make_pair(x,y));

    m_plot.graph(index)->addData(x, y);
    RescaleAxys();
    m_plot.replot();

    m_bAddComplete = true;
    m_addComplete.notify_one();
}

void CustomPlotWidget::SlotAddData(const size_t &index, const QVector<double> &x, const QVector<double> &y)
{
    m_plot.graph(index)->addData(x, y, true);
    RescaleAxys();
    m_plot.replot();

    m_bAddComplete = true;
    m_addComplete.notify_one();
}

size_t CustomPlotWidget::GetNumberOfGraphics() const
{
    return static_cast<size_t>(m_plot.graphCount());
}

void CustomPlotWidget::ShowGraph(const size_t &index, bool view)
{
    std::unique_lock<decltype (m_plotMutex)> lock(m_plotMutex);

    if(static_cast<int>(index) >= m_plot.graphCount())
    {
        return;
    }

    m_plot.graph(index)->setVisible(view);
    RescaleAxys();
    m_plot.replot();
}

QPen CustomPlotWidget::GetPen(const size_t &index) const
{
    return m_plot.graph(index)->pen();
}

void CustomPlotWidget::SlotInitChart(const size_t &count)
{
    std::lock_guard<decltype (m_plotMutex)> lock(m_plotMutex);
    m_plot.clearGraphs();
    m_plot.xAxis->setRange(-1, 1);
    m_plot.yAxis->setRange(-1, 1);
    m_plot.rescaleAxes(true);
    m_plot.replot();

    m_pointsData.clear();
    m_pointsData.resize(count);

    static QPen pens[] =
    {
        QPen(QColor(255, 0, 0), penWidth),
        QPen(QColor(0, 125, 0), penWidth),
        QPen(QColor(0, 0, 255), penWidth),
        QPen(QColor(125, 255, 0), penWidth),
        QPen(QColor(125, 0, 125), penWidth),
        QPen(QColor(0, 255, 255), penWidth),
        QPen(QColor(255, 100, 0), penWidth),
        QPen(QColor(100, 100, 0), penWidth),
        QPen(QColor(0, 100, 100), penWidth),
        QPen(QColor(255, 100, 255), penWidth)
    };

    for (int i = 0; i < static_cast<int>(count); ++i)
    {
        m_plot.addGraph();
        m_plot.graph(i)->setPen(pens[i]);
    }

    m_bInitComplete = true;
    m_initComplete.notify_one();
}

void CustomPlotWidget::paintEvent(QPaintEvent *event)
{
    std::lock_guard<decltype (m_plotMutex)> lock(m_plotMutex);
    m_plot.paintEvent(event);
}

} 
} 
