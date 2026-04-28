#ifndef ABOUT_DIALOG_H
#define ABOUT_DIALOG_H

#include <QDialog>

namespace Ui {
class AboutDialog;
}

namespace qotlabs
{
namespace guirng
{

class AboutDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AboutDialog(QString moduleInfo, QWidget *parent = nullptr);
    ~AboutDialog();

private:
    Ui::AboutDialog *ui;
};

} 
} 

#endif 
