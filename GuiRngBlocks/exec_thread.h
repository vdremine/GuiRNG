#ifndef EXECTHREAD_H
#define EXECTHREAD_H

#include <QThread>

namespace qotlabs
{
namespace guirng
{
class RngDev;
} 
} 

class ExecThread : public QThread
{
    Q_OBJECT

    using i_bridge  = qotlabs::guirng::RngDev;
public:
    explicit ExecThread(QObject *parent = nullptr);

    void setNumberOfBlocks(size_t numberOfBlock);

    void setBlockSize(size_t blockSize);

    void setBridge(std::shared_ptr<i_bridge> bridge);

    void getData(double &ones, double &zeroes, double &delta, double &ratio, double &speed);

private:
    std::exception_ptr          m_error;
    size_t                      m_blockSize{0};
    size_t                      m_numberOfBlocks{0};

    double                      m_zeroes{0};
    double                      m_ones{0};
    double                      m_ratio{0};
    double                      m_delta{0};
    double                      m_speed{0};

    std::shared_ptr<i_bridge>   m_bridge;

    QVector<double> m_distribution;

    void run() override;

signals:
    void updateProgress(quint32 percent, double ratio, double p, double ones, double zeroes);
};

#endif 
