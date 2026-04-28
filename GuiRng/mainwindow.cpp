#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include "customplotwidget.h"
#include "gui_helps.h"
#include "about_dialog.h"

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

enum IndexOfCharts
{
    RAW_DATA        = 0,
    APPRXIMATE_DATA = 1,
    HIST_FROM_RNG   = 2,
    NUMBER_OF_CHART = 3
};

constexpr char rbProperty[] = "number";

constexpr size_t bitsInBlocks           = 128;
constexpr size_t numberOfWordsInBlock   = bitsInBlocks / 8;
constexpr double statTestThreshold      = 0.01;

constexpr char err_line_background[]        = "QLineEdit { background: rgb(243, 22, 90); color: rgb(0,0,0); }";
constexpr char ok_line_background[]         = "QLineEdit { background: rgb(15, 255, 60); color: rgb(0,0,0); }";
constexpr char disable_line_background[]    = "QLineEdit { background: rgb(235, 235, 235); color: rgb(0,0,0); }";

template<class T>
static size_t pop(T x)
{
    static_assert ( std::is_integral<T>::value, "");

    constexpr size_t    numOfBytes    = sizeof (T);
    constexpr size_t    degree        = (numOfBytes == 1) ? 0 : (numOfBytes == 2 ? 1 : (numOfBytes == 4 ? 2 : 3));
    constexpr T         firstMask     = (numOfBytes == 1) ? 0x55 : (numOfBytes == 2 ? 0x5555 : (numOfBytes == 4 ? 0x55555555 : 0x5555555555555555));
    constexpr T         secondMask    = (numOfBytes == 1) ? 0x33 : (numOfBytes == 2 ? 0x3333 : (numOfBytes == 4 ? 0x33333333 : 0x3333333333333333));
    constexpr T         thirdMask     = (numOfBytes == 1) ? 0x0f : (numOfBytes == 2 ? 0x0f0f : (numOfBytes == 4 ? 0x0f0f0f0f : 0x0f0f0f0f0f0f0f0f));

    x = x - ((x >> 1) & firstMask);
    x = (x & secondMask) + ((x >> 2) & secondMask);
    x = (x + (x >> 4)) & thirdMask;

    size_t bitsMove = 8;
    for(size_t i = 0; i < degree; ++i)
    {
        x = x + ( x >> bitsMove );
        bitsMove <<= 1;
    }

    return x & 0x3f;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(std::make_unique<Ui::MainWindow>())
    , timer_(this)
    , curSymbol_(updateSymbols_.begin())
{
    ui->setupUi(this);

    plot_ = CreateCustomPlotWidget(ui->plot);
    plot_->resize(ui->plot->size());

    plot_->InitChart(NUMBER_OF_CHART);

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

    getDataThread_ = CreateWaitThread(this);

    connect(getDataThread_.get(), &WaitThread::UpdateProgress, this, &MainWindow::setNewProgress);
    connect(getDataThread_.get(), &QThread::finished, this, &MainWindow::getDataFinished);

    timer_.start(updateTimeoutMilliseconds_);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);

    plot_->resize(ui->plot->size());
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

void MainWindow::DrawHistogramm()
{
    plot_->InitChart(NUMBER_OF_CHART);

    plot_->ShowGraph(RAW_DATA, ui->cbHistogramm->isChecked());
    plot_->ShowGraph(APPRXIMATE_DATA, ui->cbApproximate->isChecked());

    auto ones_count = std::async(std::launch::async,[&]() -> size_t
    {
        size_t ones = 0;
        for(const auto& el : rngNumbers_)
        {
            ones += pop(el);
        }

        return ones;
    });

    auto calc_blk_frequency = std::async(std::launch::async,[&]() -> double
    {
        size_t numberOfBlocks = rngNumbers_.size() / numberOfWordsInBlock;
        if(numberOfBlocks == 0)
        {
            return 0.0;
        }

        double sum = 0;
        auto cit = rngNumbers_.cbegin();
        for(size_t i = 0; i < numberOfBlocks; ++i)
        {
            size_t sumInBlock = 0;
            for(size_t j = 0; j < numberOfWordsInBlock; ++j)
            {
                sumInBlock += pop(*cit);
                ++cit;
            }
            double v = (static_cast<double>(sumInBlock) / static_cast<double>(bitsInBlocks)) - 0.5;
            sum += std::pow(v, 2);
        }

        double chi_squared = 4.0 * bitsInBlocks * sum;
        double P           = boost::math::gamma_q(numberOfBlocks/2.0, chi_squared/2.0);

        return P;
    });

    std::vector<double> x(histogramm_.size());
    {
        double i = 0;
        std::generate(x.begin(), x.end(), [&i]()
        {
            return i++;
        });
    }

    auto drawData = [&](const auto& data)
    {
        std::vector<double> raw_data(x.size());
        std::transform(data.begin(), data.end(), raw_data.begin(), [&](const uint32_t& data)
        {
            if(data != 0)
            {
                return std::log(static_cast<double>(data));
            }

            return static_cast<double>(data);
        });
        plot_->AddData(RAW_DATA, x, raw_data);

        auto it = std::find(raw_data.begin(), raw_data.end(), 0.0);

        auto size = std::distance(raw_data.begin(), it);

        CLinearFit fit(size, x.data(), raw_data.data());
        ui->leAppK->setText(QString::number(fit.GetSlope()));
        ui->leAppB->setText(QString::number(fit.GetConstant()));

        std::vector<double> approximate(size);
        size_t i = 0;
        std::transform(raw_data.begin(), it, approximate.begin(), [&fit, &i](const double& val)
        {
            return val - fit.GetY(i++) ;
        });

        plot_->AddData(APPRXIMATE_DATA, std::vector<double>(x.begin(), x.begin()+size), approximate);

    };

    auto getHist = [&x](const auto& data)
    {
        std::vector<uint32_t> res(x.size());
        for(const auto& el : data)
        {
            ++res.at(el);
        }

        return res;
    };

    auto ones = ones_count.get();

    if(ui->rbIntervals->isChecked())
    {
        histogramm_ = GetIntervals(rngNumbers_, ones);
    }

    if(ui->rbHistogramm->isChecked())
    {
        drawData(histogramm_);
    }

    uint32_t Pulse, src, slot;
    bridge_->GetMode(Pulse, src, slot);

    if(ui->rbRawData->isChecked())
    {
        drawData(getHist(src == RngDev::RANDOM ? rngNumbers_ : histogramm_));
    }

    const auto numberOfBits = rngNumbers_.size() * 8;
    auto zeros = numberOfBits - ones;

    quanlog::trace("Ones in mem:  {}", ones);
    quanlog::trace("Zeros in mem: {}", zeros);

    const double Sn   = static_cast<ssize_t>(ones) - static_cast<ssize_t>(zeros);
    const double Sobs = std::abs(Sn) / std::sqrt(numberOfBits);
    const double P    = std::erfc(Sobs/std::sqrt(2.0));

    const double ratio = std::fabs((static_cast<double>(ones) - static_cast<double>(zeros)) / static_cast<double>(ones + zeros));

    ui->leOnes->setText(QString::number(ones));
    ui->leZeros->setText(QString::number(zeros));

    ui->leRatio->setText(QString::number(ratio, 'e', 3));
    ui->leSn->setText(QString::number(Sn, 'f', 0));
    ui->leFrqPValue->setText(QString::number(P, 'f'));
    ui->leFrqPValue->setStyleSheet(P >= statTestThreshold ? ok_line_background : err_line_background);

    auto blkFreqP = calc_blk_frequency.get();
    ui->leBlkFrqPValue->setText(QString::number(blkFreqP, 'f'));
    ui->leBlkFrqPValue->setStyleSheet(blkFreqP >= statTestThreshold ? ok_line_background : err_line_background);
}

void MainWindow::RedrawApproximateData()
try
{
    if(ui->cbDrawPulseFreq->isChecked())
    {
        return;
    }

    double K;
    double B;

    if(!DoubleFromLine(ui->leAppB, B))
    {
        throw std::runtime_error("Failed get B!");
    }

    if(!DoubleFromLine(ui->leAppK, K))
    {
        throw std::runtime_error("Failed get K!");
    }

    std::vector<double> x;
    std::vector<double> y;
    plot_->GetPoints(RAW_DATA, x, y);
    plot_->DeleteGraph(APPRXIMATE_DATA);

    auto it = std::find(y.begin(), y.end(), 0.0);

    if(it == y.end())
    {
        throw std::runtime_error("Incorrect histogramm!");
    }

    auto size = std::distance(y.begin(), it);

    std::vector<double> approximate(size);
    auto it_x = x.begin();
    std::transform(y.begin(), it, approximate.begin(), [&](const double& data)
    {
        return data - (*(it_x++) * K + B) ;
    });

    x.resize(size);
    plot_->AddData(APPRXIMATE_DATA, x, approximate);
}
catch(const std::exception& ex)
{
    ShowWarning(QString(ex.what()));
}

void MainWindow::DrawPulseFreq(double newVal)
{
    plot_->AddXY(0, static_cast<double>(pulseFreqElapsed_.elapsed()) / 1e3, newVal);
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

    if(ui->cbDrawPulseFreq->isChecked())
    {
        DrawPulseFreq(dVal);
    }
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

    rngNumbers_.clear();
    rngNumbers_.shrink_to_fit();

    histogramm_.clear();
    histogramm_.shrink_to_fit();

    ui->pbStart->setEnabled(false);
    ui->pbSaveData->setEnabled(false);
    timer_.stop();

    SendCmd([&, nBytes]()
    {
        bridge_->ClearApdHistogram();
        bridge_->ClearPulsesHistogram();

        auto freq = bridge_->GetUsbSpeed_MBit();

        const size_t timeout = static_cast<size_t>(((static_cast<double>(nBytes * 8)) / freq) * 1e3); 
        getDataThread_->SetTimeout(timeout);
        getDataThread_->SetOperation([&, nBytes, freq]()
        {
            qotlabs::times::time t;
            t.start();
            rngNumbers_ = bridge_->GetRn(freq, nBytes);
            auto elap_s = static_cast<double>(t.elapsed()) / 1e3; 
            return 8.0 * nBytes/1e6 / elap_s; 
        });

        quanlog::trace("Start wait finished");
        getDataThread_->start();
    });
    quanlog::trace("Exit from {}", __func__);
}

void MainWindow::on_pbSaveData_clicked()
{
    if(rngNumbers_.empty() || histogramm_.empty())
    {
        ShowWarning("No data to save!");
        return;
    }

    QString file  = QFileDialog::getSaveFileName(this,
                                                 tr("Save files"), "",
                                                 tr("All Files (*)"));

    if(file.isEmpty())
    {
        return;
    }

    int it = file.indexOf('.');
    if(it != -1)
    {
        file = file.left(it);
    }

    quanlog::debug("Try to save to save: {}", file.toStdString());

    {
        QFile fileRng(file + ".rng");

        if(!fileRng.open(QIODevice::WriteOnly))
        {
            ShowWarning("Can't save raw data to " + fileRng.fileName());
            return;
        }

        uint64_t res = 0;
        while(res < rngNumbers_.size())
        {
            auto err = fileRng.write(reinterpret_cast<const char*>(rngNumbers_.data()) + res, rngNumbers_.size() - res);
            if(err < 0)
            {
                ShowCriticalError("Error write raw data to " + fileRng.fileName());
                return;
            }

            res += err;
        }
    }

    {
        QFile fileHist(file + ".hist");

        if(!fileHist.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            ShowWarning("Can't save raw data to " + fileHist.fileName());
            return;
        }

        QTextStream str(&fileHist);
        for(const auto& el : histogramm_)
        {
            str << el << "\n";
        }
    }

    quanlog::debug("File finished!");
}

void MainWindow::on_pbReplot_clicked()
{
    RedrawApproximateData();
}

void MainWindow::on_cbApproximate_stateChanged(int val)
{
    plot_->ShowGraph(APPRXIMATE_DATA, val);
}

void MainWindow::on_cbHistogramm_stateChanged(int val)
{
    plot_->ShowGraph(RAW_DATA, val);
}

void MainWindow::on_leAppK_returnPressed()
{
    RedrawApproximateData();
}

void MainWindow::on_leAppB_returnPressed()
{
    RedrawApproximateData();
}

void MainWindow::on_cbDrawPulseFreq_stateChanged(int val)
{
    bool check = val == 0 ? true : false;

    ui->pbStart->setEnabled(check);
    ui->pbSaveData->setEnabled(check);
    ui->pbReplot->setEnabled(check);

    pulseFreqElapsed_.start();

    if(!check)
    {
        plot_->InitChart(1);
    }
}

void MainWindow::getDataFinished()
{
    quanlog::trace(__func__);
    ui->pbStart->setEnabled(true);
    ui->pbSaveData->setEnabled(true);
    timer_.start(updateTimeoutMilliseconds_);

    SendCmd([&]()
    {
       auto rate = getDataThread_->GetResult();

       ui->leRate->setText(QString::number(rate));

       histogramm_ = bridge_->GetPulsesHistogram();

       DrawHistogramm();
    });

    ui->pbGetData->setValue(100);
}

void MainWindow::setNewProgress(quint32 val)
{
    ui->pbGetData->setValue(val);
}

} 
} 
