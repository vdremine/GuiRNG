#include "gui_helps.h"

#include <QLineEdit>
#include <QMessageBox>

#include <thread>

namespace qotlabs
{
namespace guirng
{

using namespace std::chrono_literals;

void WaitThread::run()
{
    auto start = std::chrono::high_resolution_clock::now();
    auto delta = std::chrono::high_resolution_clock::now() - start;

    while (delta < m_timeout && m_operarion.wait_for(1ms) == std::future_status::timeout)
    {
        auto val = std::chrono::duration<double, std::milli>(delta).count() / std::chrono::duration<double, std::milli>(m_timeout).count() * 100;
        emit UpdateProgress(val);

        std::this_thread::sleep_for(10ms);
        delta = std::chrono::high_resolution_clock::now() - start;
    }

    m_operarion.wait();
}

WaitThread::WaitThread(QObject *parent) :
    QThread(parent)
{
}

void WaitThread::SetOperation(std::function<double ()> oper)
{
    std::packaged_task<double()> task(std::move(oper));
    m_operarion = task.get_future();

    std::thread thr(std::move(task));
    thr.detach();
}

void WaitThread::SetTimeout(const uint32_t &millis)
{
    m_timeout = std::chrono::milliseconds(millis);
}

double WaitThread::GetResult()
{
    return m_operarion.get();
}

bool DoubleFromLine(QObject *obj, double& val)
{
    QLineEdit* le = qobject_cast<QLineEdit*>(obj);

    bool ok = false;

    QString str = le->text();
    str.replace(',', '.');
    val = str.toDouble(&ok);

    if(!ok)
    {

    }

    return ok;
}

bool UintFromLine(QObject *obj, uint32_t& val)
{
    QLineEdit* le = qobject_cast<QLineEdit*>(obj);

    bool ok = false;
    val = le->text().toUInt(&ok);

    if(!ok)
    {

    }

    return ok;
}

void ShowCriticalError(const QString &error)
{
    QMessageBox::critical(nullptr, "Error",
                                   error,
                                   QMessageBox::Ok);
}

void ShowWarning(const QString &warn)
{
    QMessageBox::warning(nullptr, "Warning",
                                   warn,
                                   QMessageBox::Ok);
}

} 
} 
