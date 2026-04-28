#include "welcome_dialog.h"

#include <UnderKit/quanlogger.h>

namespace qotlabs
{
namespace guirng
{

namespace
{
constexpr char name[] = "RNG";
}

WelcomeDialog::WelcomeDialog(QWidget *parent) :
    QDialog(parent)
{
    ui.setupUi(this);

    dev_ = std::make_unique<libusb_wrapper>();
    dev_->init();

    list_ = dev_->GetDeviceList();

    for(const auto& el : list_)
    {
        ui.cbDevs->addItem(QString::fromStdString(el.description));
    }

    int ind;
    if((ind = ui.cbDevs->findText(name, Qt::MatchContains)) >= 0)
    {
        ui.cbDevs->setCurrentIndex(ind);
    }

    connect(this, &QDialog::finished, this, &WelcomeDialog::finished);
}

std::unique_ptr<libusb_wrapper> WelcomeDialog::GetUsb()
{
    quanlog::trace("Opening device...");
    dev_->open(list_[ui.cbDevs->currentIndex()]);
    quanlog::trace("Device open!");

    return std::move(dev_);
}

void WelcomeDialog::finished()
{
}

void WelcomeDialog::on_buttonBox_accepted()
{

}

void WelcomeDialog::on_buttonBox_rejected()
{

}

} 
} 
