#ifndef GUI_HELPS_H
#define GUI_HELPS_H

#include <QObject>
#include <QThread>

namespace qotlabs
{
namespace guirng
{

void ShowCriticalError(const QString& error);

void ShowWarning(const QString& warn);

class WaitThread final : public QThread
{
    Q_OBJECT
public:
    using opertation_t       = std::future<double>;

    explicit WaitThread(QObject *parent = nullptr);

    ~WaitThread() final = default;

    void SetOperation(std::function<double()> oper);

    void SetTimeout( const uint32_t& millis );

    double GetResult();

signals:
    void UpdateProgress(quint64 val);

private:
    std::chrono::milliseconds m_timeout{0};
    opertation_t              m_operarion;

    void run() override;
};

inline std::shared_ptr<WaitThread> CreateWaitThread(QObject* parent)
{
    return std::make_shared<WaitThread>(parent);
}

template<typename T>
inline bool SendCmd(T command)
{
    try
    {
        command();
        return true;
    }
    catch (const std::exception& ex)
    {
        ShowCriticalError(ex.what());
        return false;
    }
}

bool DoubleFromLine(QObject* obj, double& val);

bool UintFromLine(QObject* obj, uint32_t& val);

} 
} 

#endif 
