#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QElapsedTimer>
#include <fstream>

#include <array>
#include <memory>
#include <mutex>
#include <future>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

namespace qotlabs
{
namespace guirng
{
class libusb_wrapper;
class RngDev;
class IPlotterWidget;
class WaitThread;

class MainWindow : public QMainWindow
{
    Q_OBJECT

    using arraySymol_t = std::array<QString, 3>;
    using it_symbol_t  = arraySymol_t::iterator;
    using i_bridge     = RngDev;
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void CreateBridge(std::unique_ptr<libusb_wrapper> dev);

private:
    std::recursive_mutex                                    updateMut_;
    std::unique_ptr<Ui::MainWindow>                         ui;

    std::shared_ptr<IPlotterWidget>                         plot_;
    std::shared_ptr<i_bridge>                               bridge_;
    QTimer                                                  timer_;
    QElapsedTimer                                           pulseFreqElapsed_;
    uint32_t                                                updateTimeoutMilliseconds_{1000};
    arraySymol_t                                            updateSymbols_{{"ЭТО", "НЕ", "ЖОПА"}};
    it_symbol_t                                             curSymbol_;
    QString                                                 moduleInfo_;

    std::shared_ptr<WaitThread>                             getDataThread_;
    std::vector<uint8_t>                                    rngNumbers_;
    std::vector<uint8_t>                                    histogramm_;

    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

    void SetCtrl();

    uint32_t GetMode();

    uint32_t GetSrc();

    void DrawHistogramm();

    void RedrawApproximateData();

    void DrawPulseFreq(double newVal);

    std::vector<uint8_t>    GetIntervals(const std::vector<uint8_t>& data, size_t ones);

private slots:
    void UpdateValues();

    void StartUpdateTimer();

    void on_actionAbout_triggered();

    void on_rbWorkFreq_clicked();

    void on_rbHigh_clicked();

    void on_rbAsync_clicked();

    void on_rbTest_clicked();

    void on_rbRundom_clicked();

    void on_rbIntervals_clicked();

    void on_slotN_currentIndexChanged(int);

    void on_pbStart_clicked();

    void on_pbSaveData_clicked();

    void on_pbReplot_clicked();

    void on_cbApproximate_stateChanged(int);

    void on_cbHistogramm_stateChanged(int);

    void on_leAppK_returnPressed();

    void on_leAppB_returnPressed();

    void on_cbDrawPulseFreq_stateChanged(int);

    void getDataFinished();

    void setNewProgress(quint32 val);
};

} 
} 

#endif 
