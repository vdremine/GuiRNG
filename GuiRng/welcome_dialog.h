#ifndef QOTLABS_GUIRNG_WELCOME_DIALOG_H
#define QOTLABS_GUIRNG_WELCOME_DIALOG_H

#include "ui_welcome_dialog.h"

#include <libusb_wrapper/libusb_wrapper.h>

namespace qotlabs
{
namespace guirng
{
class libusb_wrapper;

class WelcomeDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WelcomeDialog(QWidget *parent = nullptr);

    std::unique_ptr<libusb_wrapper> GetUsb();

private:
    Ui::WelcomeDialog ui;

    std::unique_ptr<libusb_wrapper>     dev_;

    std::vector<libusb_wrapper::UsbInfo>list_;

private slots:
    void finished();
    void on_buttonBox_accepted();
    void on_buttonBox_rejected();
};

} 
} 
#endif 
