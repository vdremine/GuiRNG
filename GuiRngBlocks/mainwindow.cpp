#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include "gui_helps.h"
#include "about_dialog.h"
#include "exec_thread.h"

#include <libusb_wrapper/libusb_wrapper.h>
#include "rng_dev.h"

#include <UnderKit/linearfit.h>
#include <UnderKit/quanlogger.h>
#include <UnderKit/times.hpp>

#include <boost/math/special_functions/gamma.hpp>

#include <chrono>
#include <bitset>
#include <set>

namespace qotlabs
{
namespace guirng
{

using namespace std::chrono_literals;

constexpr char rbProperty[] = "number";

constexpr double statTestThreshold      = 0.01;
constexpr double statChiPfromP          = 0.0001;

constexpr char err_line_background[]        = "QLineEdit { background: rgb(243, 22, 90); color: rgb(0,0,0); }";
constexpr char ok_line_background[]         = "QLineEdit { background: rgb(15, 255, 60); color: rgb(0,0,0); }";
constexpr char disable_line_background[]    = "QLineEdit { background: rgb(235, 235, 235); color: rgb(0,0,0); }";

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(std::make_unique<Ui::MainWindow>())
    , timer_(this)
    , curSymbol_(updateSymbols_.begin())
{
    ui->setupUi(this);

    ui->plPValue->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    ui->plDelta->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

    connect(&timer_, &QTimer::timeout, this, &MainWindow::UpdateValues);

    auto allCL = findChildren<CustomLineEdit*>();

    ui->updateButton->setFocus();

    for(auto& el : allCL)
    {
        connect(el, &CustomLineEdit::Focussed, &timer_, &QTimer::stop);
        connect(el, &CustomLineEdit::returnPressed, this, &MainWindow::StartUpdateTimer);
        connect(el, &CustomLineEdit::LostFocus, this, &MainWindow::StartUpdateTimer);

        if(!el->isEnabled())
        {
            el->setStyleSheet(disable_line_background);
        }
    }
    connect(ui->updateButton, &QPushButton::clicked, this, &MainWindow::UpdateValues);

    ui->rbWorkFreq->setProperty(rbProperty, RngDev::MODE_WORK_FREQ);
    ui->rbHigh->setProperty(rbProperty,     RngDev::MODE_HIGH_FREQ);
    ui->rbAsync->setProperty(rbProperty,    RngDev::MODE_ASYNCHRO);
    ui->rbTest->setProperty(rbProperty,     RngDev::MODE_TEST);

    ui->rbRundom->setProperty(rbProperty,   RngDev::RANDOM);
    ui->rbIntervals->setProperty(rbProperty,RngDev::INTERVALS);
}

MainWindow::~MainWindow() = default;

void MainWindow::CreateBridge(std::unique_ptr<libusb_wrapper> dev)
{
    bridge_ = std::make_shared<i_bridge>();
    bridge_->SetUsb(std::move(dev));

    moduleInfo_ = QString::fromStdString(bridge_->GetModuleInfo());

    getDataThread_ = std::make_shared<::ExecThread>(this);

    connect(getDataThread_.get(), &ExecThread::updateProgress, this, &MainWindow::setNewProgress);
    connect(getDataThread_.get(), &QThread::finished, this, &MainWindow::getDataFinished);

    getDataThread_->setBridge(bridge_);

    timer_.start(updateTimeoutMilliseconds_);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    QMainWindow::mousePressEvent(event);

    if(event->button() == Qt::LeftButton)
    {
        setFocus();
    }
}

void MainWindow::SetCtrl()
{
    std::lock_guard<decltype (updateMut_)> lock(updateMut_);

    auto mode = GetMode();
    auto src  = GetSrc();
    uint32_t slot = ui->slotN->currentText().toUInt();

    SendCmd([&]()
    {
        bridge_->SetMode(mode, src, slot);
    });
}

uint32_t MainWindow::GetMode()
{
    static std::set<QRadioButton*> rbs = {ui->rbAsync, ui->rbHigh, ui->rbWorkFreq, ui->rbTest};

    for(auto& el : rbs)
    {
        if(el->isChecked())
        {
            return el->property(rbProperty).toUInt();
        }
    }

    return 0;
}

uint32_t MainWindow::GetSrc()
{
    static std::set<QRadioButton*> rbs = {ui->rbRundom, ui->rbIntervals};

    for(auto& el : rbs)
    {
        if(el->isChecked())
        {
            return el->property(rbProperty).toUInt();
        }
    }

    return 0;
}

std::vector<uint8_t> MainWindow::GetIntervals(const std::vector<uint8_t> &data, size_t ones)
{
    std::vector<uint8_t> res;
    res.reserve(ones);
    size_t prev_in_word = 0;
auto find_first = [](const std::bitset<8>& data) -> size_t
{
    for(size_t i = 0; i < data.size(); ++i)
    {
        if(data[i])
            return i;
    }
    return data.size();
};
auto find_next = [](const std::bitset<8>& data, size_t pos) -> size_t
{
    for(size_t i = pos + 1; i < data.size(); ++i)
    {
        if(data[i])
            return i;
    }
    return data.size();
};

    for(const auto& el : data)
    {
        if(el == 0)
        {
            prev_in_word += 8;
            continue;
        }

        std::bitset<8> tmp(el);

        auto cur = find_first(tmp);

        size_t prev = 0;
        while(cur != tmp.size())
        {
            res.emplace_back(prev_in_word + cur - prev);

            if(prev_in_word)
            {
                prev_in_word = 0;
            }

            prev = cur + 1;
            cur = find_next(tmp, cur);
        }

        prev_in_word = tmp.size() - prev;
    }

    return res;
}

void MainWindow::UpdateValues()
try
{
    std::lock_guard<decltype (updateMut_)> lock(updateMut_);
    ui->leUpdate->setText(QString(*curSymbol_));
    if(++curSymbol_ == updateSymbols_.end())
    {
        curSymbol_ =  updateSymbols_.begin();
    }

    uint32_t mode, src, slot;
    bridge_->GetMode(mode, src, slot);

    switch (static_cast<RngDev::work_mode>(mode))
    {
    case RngDev::MODE_WORK_FREQ:
        ui->rbWorkFreq->setChecked(true);
        break;
    case RngDev::MODE_ASYNCHRO:
        ui->rbAsync->setChecked(true);
        break;
    case RngDev::MODE_HIGH_FREQ:
        ui->rbHigh->setChecked(true);
        break;
    case RngDev::MODE_TEST:
        ui->rbTest->setChecked(true);
        break;
    }

    switch (static_cast<RngDev::src_mode>(src))
    {
    case RngDev::RANDOM:
        ui->rbRundom->setChecked(true);
        break;
    case RngDev::INTERVALS:
        ui->rbIntervals->setChecked(true);
        break;
    }

    ui->slotN->setCurrentIndex(slot);

    double dVal = bridge_->GetUsbSpeed_MBit();
    ui->leUsbSpeed->setText( QString::number(dVal, 'f') );

    dVal = bridge_->GetPulsesFreq_MHz();
    ui->lePulseFreq->setText( QString::number(dVal, 'f') );

    uint32_t uVal = bridge_->GetBufOverloads();
    ui->leBufOver->setText( QString::number(uVal) );
}
catch(const std::exception& ex)
{
    ShowCriticalError(ex.what());

    QApplication::exit(-1);
}

void MainWindow::StartUpdateTimer()
{
    ui->updateButton->setFocus();
    timer_.start(updateTimeoutMilliseconds_);
}

void MainWindow::on_actionAbout_triggered()
{
    AboutDialog dlg(moduleInfo_, this);

    dlg.exec();
}

void MainWindow::on_rbWorkFreq_clicked()
{
    SetCtrl();
}

void MainWindow::on_rbHigh_clicked()
{
    SetCtrl();
}

void MainWindow::on_rbAsync_clicked()
{
    SetCtrl();
}

void MainWindow::on_rbTest_clicked()
{
    SetCtrl();
}

void MainWindow::on_rbRundom_clicked()
{
    SetCtrl();
}

void MainWindow::on_rbIntervals_clicked()
{
    SetCtrl();
}

void MainWindow::on_slotN_currentIndexChanged(int)
{
    SetCtrl();
}

void MainWindow::on_pbStart_clicked()
{
    std::lock_guard<decltype (updateMut_)> lock(updateMut_);

    uint32_t nBytes;
    if(!UintFromLine(ui->leNBytes, nBytes))
    {
        return;
    }

    uint32_t nBlocks;
    if(!UintFromLine(ui->leNBytes_2, nBlocks))
    {
        return;
    }

    ui->pbStart->setEnabled(false);
    ui->leNBytes->setEnabled(false);
    ui->leNBytes_2->setEnabled(false);
    timer_.stop();

    blockNumber_ = 0;
    blckFrqSum_ = 0.0;

    pValueDistribution_.resize(10);
    std::fill(pValueDistribution_.begin(), pValueDistribution_.end(), 0.0);

    ui->plDelta->clearGraphs();
    ui->plDelta->clearPlottables();
    ui->plPValue->clearGraphs();
    ui->plPValue->clearPlottables();

    ui->plDelta->addGraph();

    SendCmd([&, nBytes]()
    {
        bridge_->ClearApdHistogram();
        bridge_->ClearPulsesHistogram();

        getDataThread_->setBlockSize(nBytes);
        getDataThread_->setNumberOfBlocks(nBlocks);

        getDataThread_->start();
    });
    quanlog::trace("Exit from {}", __func__);
}

void MainWindow::getDataFinished()
{
    quanlog::trace(__func__);
    ui->pbStart->setEnabled(true);
    ui->leNBytes->setEnabled(true);
    ui->leNBytes_2->setEnabled(true);
    timer_.start(updateTimeoutMilliseconds_);

    double ones;
    double zeroes;
    double ratio;
    double delta;
    double speed;

    SendCmd([&]()
    {
        getDataThread_->getData(ones, zeroes, delta, ratio, speed);

        ratio = (ones - zeroes) / (ones + zeroes);

        ui->leOnes->setText(QString::number(ones, 'f', 0));
        ui->leZeros->setText(QString::number(zeroes, 'f', 0));
        ui->leSn->setText(QString::number(delta, 'f', 0));
        ui->leRatio->setText(QString::number(std::abs(ratio), 'e', 2));
        ui->leRate->setText(QString::number(speed, 'f', 1));

        auto setPValue = [](const double P, CustomLineEdit* line, const double threshold)
        {
            line->setText(QString::number(P, 'f', 5));
            line->setStyleSheet(P >= threshold ? ok_line_background : err_line_background);
        };

        {
            const double Sobs = std::abs(delta) / std::sqrt(ones + zeroes);
            const double P    = std::erfc(Sobs / std::sqrt(2.0));

            setPValue(P, ui->leFrqPValue, statTestThreshold);
        }

        {
            const double chi2 = 4.0 * ((ones + zeroes) / static_cast<double>(blockNumber_)) * blckFrqSum_;
            const double P    = boost::math::gamma_q(static_cast<double>(blockNumber_) / 2.0, chi2 / 2.0);

            setPValue(P, ui->leBlckFrqPValue, statTestThreshold);
        }

        {
            const double sum = std::accumulate(pValueDistribution_.begin(), pValueDistribution_.end(), 0.0);
            const ssize_t cTmp = static_cast<ssize_t>(std::floor(static_cast<double>(sum) / 10.0));

            double chi2 = 0.0;

            for(const auto& el : qAsConst(pValueDistribution_))
            {
                chi2 += std::pow(static_cast<ssize_t>(el) - cTmp, 2.0);
            }
            chi2 /= cTmp;

            const double P = boost::math::gamma_q(9.0/2.0, chi2 / 2.0);

            setPValue(P, ui->lePFromP, statChiPfromP);
        }

        static QVector<double> xKeysHist = {0.05, 0.15, 0.25, 0.35, 0.45, 0.55, 0.65, 0.75, 0.85, 0.95};
        QCPBars* bars = new QCPBars(ui->plPValue->xAxis, ui->plPValue->yAxis);
        bars->setWidth(0.1);
        bars->addData(xKeysHist, pValueDistribution_);
        ui->plPValue->rescaleAxes();
        ui->plPValue->replot();
    });

    ui->pbGetData->setValue(100);
}

void MainWindow::setNewProgress(quint32 val, double delta, double p, double ones, double zeroes)
{
    ui->pbGetData->setValue(val);

    ++blockNumber_;

    {
        double v = (ones / (ones + zeroes)) - 0.5;
        blckFrqSum_ += std::pow(v, 2);
    }

    {
        const auto pos = std::min(static_cast<std::size_t>(std::floor(p * 10.0)), static_cast<std::size_t>(9));
        ++pValueDistribution_[pos];
    }

    ui->plDelta->graph(0)->addData(blockNumber_, delta);

    ui->plDelta->rescaleAxes();
    ui->plPValue->rescaleAxes();

    ui->plDelta->replot();
    ui->plPValue->replot();
}

} 
} 
