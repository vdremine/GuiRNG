#ifndef I_PLOTTERWIDGET_H
#define I_PLOTTERWIDGET_H

#include <QWidget>

#include <memory>

namespace qotlabs
{
namespace guirng
{

class IPlotterWidget : public QWidget
{
    Q_OBJECT
public:
    IPlotterWidget(QWidget* parent = nullptr) : QWidget(parent) {}

    virtual ~IPlotterWidget() = default;

    virtual void InitChart(const size_t& count) = 0;

    virtual void AddXY(const size_t& index, const double& x, const double& y) = 0;

    virtual void DeleteGraph(const size_t& index) = 0;

    virtual void AddData(const size_t& index, const std::vector<double>& x, const std::vector<double>& y) = 0;

    virtual void GetPoints(const size_t& index, std::vector<double>& x, std::vector<double>& y) = 0;

    virtual size_t GetNumberOfGraphics() const = 0;

    virtual QPen GetPen(const size_t& index) const = 0;

    virtual void ShowGraph(const size_t& index, bool view) = 0;

    virtual void RescaleAxys() = 0;

signals:
  void mouseDoubleClick(QMouseEvent *event);
  void mousePress(QMouseEvent *event);
  void mouseMove(QMouseEvent *event);
  void mouseRelease(QMouseEvent *event);
  void mouseWheel(QWheelEvent *event);

private:
  virtual QSize minimumSizeHint() const = 0;
  virtual QSize sizeHint() const = 0;
  virtual void paintEvent(QPaintEvent *event) = 0;
  virtual void resizeEvent(QResizeEvent *event) = 0;
  virtual void mouseDoubleClickEvent(QMouseEvent *event) = 0;
  virtual void mousePressEvent(QMouseEvent *event) = 0;
  virtual void mouseMoveEvent(QMouseEvent *event) = 0;
  virtual void mouseReleaseEvent(QMouseEvent *event) = 0;
  virtual void wheelEvent(QWheelEvent *event) = 0;
};

} 
} 

#endif 
