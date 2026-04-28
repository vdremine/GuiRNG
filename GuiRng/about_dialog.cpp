#include "about_dialog.h"
#include "ui_about_dialog.h"

#include <version.h>

namespace qotlabs
{
namespace guirng
{

AboutDialog::AboutDialog(QString moduleInfo, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AboutDialog)
{
    ui->setupUi(this);

    ui->labModuleInfo->setText(moduleInfo);
    ui->labVersion->setText(version::str);
}

AboutDialog::~AboutDialog()
{
    delete ui;
}

} 
} 
