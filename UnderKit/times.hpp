
#pragma once
#ifndef TIMES_H
#define TIMES_H

#include <chrono>

namespace qotlabs
{

namespace times
{

class time
{
public:
    time() = default;
    ~time() noexcept = default;

    void start()
    {
        m_started = true;
        m_begin = std::chrono::high_resolution_clock::now();
    }

    uint32_t restart()
    {
        auto tmp = elapsed();
        start();

        return tmp;
    }

    uint32_t elapsed()
    {
        typedef std::chrono::duration<uint32_t, std::ratio<1, 1000>> milli;
        return std::chrono::duration_cast<milli>(std::chrono::high_resolution_clock::now() - m_begin).count();
    }

private:
    bool m_started = false;
    std::chrono::high_resolution_clock::time_point m_begin;
};

} 

} 

#endif 
