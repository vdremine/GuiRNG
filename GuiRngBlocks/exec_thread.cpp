#include "exec_thread.h"

#include <QFileInfo>
#include <QMessageBox>
#include <QVector>
#include <QElapsedTimer>

#include <rng_dev.h>

#include <cmath>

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

template<class It>
static size_t getOnesInMem( It begin, It end )
{
    using it_t = typename std::iterator_traits<It>::value_type;

    auto res = std::accumulate(begin, end, 0u,
                               []( const size_t& a, const it_t& b )
        {
            return a + pop(b);
        });

    return res;
}

ExecThread::ExecThread(QObject *parent) : QThread(parent)
{}

void ExecThread::setNumberOfBlocks(size_t numberOfBlock)
{
    m_numberOfBlocks = numberOfBlock;
}

void ExecThread::setBlockSize(size_t blockSize)
{
    m_blockSize = blockSize;
}

void ExecThread::setBridge(std::shared_ptr<i_bridge> bridge)
{
    m_bridge = std::move(bridge);
}

void ExecThread::getData(double& ones, double& zeroes, double& delta, double& ratio, double& speed)
{
    if(m_error)
    {
         std::rethrow_exception(m_error);
    }
    ones    = m_ones;
    zeroes  = m_zeroes;
    delta   = m_delta;
    ratio   = m_ratio;
    speed   = m_speed;
}

void ExecThread::run()
try
{
    m_error = nullptr;
    const double step = 100.0 / static_cast<double>(m_numberOfBlocks);

    m_zeroes = 0.0;
    m_ones   = 0.0;
    m_ratio  = 0.0;
    m_delta  = 0.0;
    m_speed  = 0.0;

    const double numberOfBits = static_cast<double>(m_blockSize) * 8.0;

    for(size_t i = 0; i < m_numberOfBlocks; ++i)
    {
        QElapsedTimer t;
        t.start();

        auto data = m_bridge->GetRn(m_bridge->GetUsbSpeed_MBit(), m_blockSize);

        const auto elap_s = static_cast<double>(t.elapsed()) / 1e3; 
        const auto speed = 8.0 * m_blockSize/1e6 / elap_s; 

        const double ones   = getOnesInMem(data.begin(), data.end());
        const double zeroes = numberOfBits - ones;

        const double delta  = ones - zeroes;
        const double ratio  = delta / numberOfBits;

        const double Sobs = std::abs(delta) / std::sqrt(numberOfBits);
        const double P    = std::erfc(Sobs / std::sqrt(2.0));

        m_ones   += ones;
        m_zeroes += zeroes;
        m_ratio  += ratio;
        m_delta  += delta;
        m_speed  += speed;

        emit updateProgress(static_cast<quint32>(i * step), delta, P, ones, zeroes);
    }

    m_speed /= static_cast<double>(m_numberOfBlocks);
}
catch(...)
{
    m_error = std::current_exception();
}
