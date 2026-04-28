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

#include "qcustomplot.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class ExecThread;

namespace qotlabs
{
namespace guirng
{
class libusb_wrapper;
class RngDev;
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
    double                                                  blckFrqSum_{0};
    std::recursive_mutex                                    updateMut_;
    std::unique_ptr<Ui::MainWindow>                         ui;

    QVector<double>                                         pValueDistribution_;
    size_t                                                  blockNumber_{0};

    std::shared_ptr<i_bridge>                               bridge_;
    QTimer                                                  timer_;
    QElapsedTimer                                           pulseFreqElapsed_;
    uint32_t                                                updateTimeoutMilliseconds_{1000};
    arraySymol_t                                            updateSymbols_{{"ЭТО", "НЕ", "ЖОПА"}};
    it_symbol_t                                             curSymbol_;
    QString                                                 moduleInfo_;

    std::shared_ptr<ExecThread>                             getDataThread_;

    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

    void SetCtrl();

    uint32_t GetMode();

    uint32_t GetSrc();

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

    void getDataFinished();

    void setNewProgress(quint32 val, double delta, double p, double ones, double zeroes);
};

} 
} 

#endif 
