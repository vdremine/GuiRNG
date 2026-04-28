#ifndef CUSTOMPLOTWIDGET_H
#define CUSTOMPLOTWIDGET_H

#include "i_plotter_widget.h"
#include "qcustomplot.h"

#include <mutex>
#include <condition_variable>

namespace qotlabs
{
namespace guirng
{

class CustomPlotWidget final : public IPlotterWidget
{
    Q_OBJECT

    using point_t           = std::pair<double, double>;
    using array_points_t    = std::vector<point_t>;
public:
    CustomPlotWidget(QWidget *parent = nullptr);

    ~CustomPlotWidget() final = default;

    void InitChart(const size_t &count) override;

    void AddXY(const size_t &index, const double &x, const double &y) override;

    void AddData(const size_t& index, const std::vector<double>& x, const std::vector<double>& y) final;

    void DeleteGraph(const size_t& index) final;

    void RescaleAxys() override;

    void GetPoints(const size_t &index, std::vector<double> &x, std::vector<double> &y) override;

    size_t GetNumberOfGraphics() const override;

    void ShowGraph(const size_t& index, bool view) final;

    QPen GetPen(const size_t &index) const override;

private:
    bool                        m_bInitComplete{false};
    bool                        m_bAddComplete{false};
    QCustomPlot                 m_plot;

    std::recursive_mutex        m_plotMutex;
    std::vector<array_points_t> m_pointsData;

    std::condition_variable_any m_initComplete;
    std::condition_variable_any m_addComplete;

    virtual QSize minimumSizeHint() const override;
    virtual QSize sizeHint() const override;
    virtual void paintEvent(QPaintEvent *event) override;
    virtual void resizeEvent(QResizeEvent *event) override;
    virtual void mouseDoubleClickEvent(QMouseEvent *event) override;
    virtual void mousePressEvent(QMouseEvent *event) override;
    virtual void mouseMoveEvent(QMouseEvent *event) override;
    virtual void mouseReleaseEvent(QMouseEvent *event) override;
    virtual void wheelEvent(QWheelEvent *event) override;

signals:
    void EmitAddXY(const size_t &index, const double &x, const double &y);
    void EmitAddData(const size_t &index, const QVector<double> &x, const QVector<double> &y);
    void EmitInitChart(const size_t &count);

private slots:
    void SlotAddXY(const size_t &index, const double &x, const double &y);
    void SlotAddData(const size_t &index, const QVector<double> &x, const QVector<double> &y);
    void SlotInitChart(const size_t &count);
};

inline std::shared_ptr<CustomPlotWidget> CreateCustomPlotWidget(QWidget *parent = nullptr)
{
    return std::make_shared<CustomPlotWidget>(parent);
}

} 
} 

#endif 
