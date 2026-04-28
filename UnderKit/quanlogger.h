
#pragma once
#ifndef QUANLOGGER_H
#define QUANLOGGER_H

#include <spdlog/spdlog.h>

namespace quanlog
{
namespace level
{
enum level_enum
{
    trace,
    debug,
    info,
    warn,
    err,
    critical,
    off,
    n_levels
};
}

spdlog::logger* logger_raw();

void InitSyncLogger(const std::string& name);

void InitAsyncLogger(const std::string& name);

void AppendSink(spdlog::sink_ptr sink);

void AppendSyslogSink(const std::string& name);

void AppendFileSink(const std::string& filename);

void AppendConsoleSink();

void SetLevel(level::level_enum l);

void SetPattern(const std::string &pattern);

template<typename T>
inline void trace(const T &msg)
{
    logger_raw()->trace(msg);
}

template<typename T>
inline void debug(const T &msg)
{
    logger_raw()->debug(msg);
}

template<typename T>
inline void info(const T &msg)
{
    logger_raw()->info(msg);
}

template<typename T>
inline void warn(const T &msg)
{
    logger_raw()->warn(msg);
}

template<typename T>
inline void error(const T &msg)
{
    logger_raw()->error(msg);
}

template<typename T>
inline void critical(const T &msg)
{
    logger_raw()->critical(msg);
}

template<typename FormatString, typename... Args>
inline void trace(const FormatString &fmt, Args&&...args)
{
    logger_raw()->trace(fmt, std::forward<Args>(args)...);
}

template<typename FormatString, typename... Args>
inline void debug(const FormatString &fmt, Args&&...args)
{
    logger_raw()->debug(fmt, std::forward<Args>(args)...);
}

template<typename FormatString, typename... Args>
inline void info(const FormatString &fmt, Args&&...args)
{
    logger_raw()->info(fmt, std::forward<Args>(args)...);
}

template<typename FormatString, typename... Args>
inline void warn(const FormatString &fmt, Args&&...args)
{
    logger_raw()->warn(fmt, std::forward<Args>(args)...);
}

template<typename FormatString, typename... Args>
inline void error(const FormatString &fmt, Args&&...args)
{
    logger_raw()->error(fmt, std::forward<Args>(args)...);
}

template<typename FormatString, typename... Args>
inline void critical(const FormatString &fmt, Args&&...args)
{
    logger_raw()->critical(fmt, std::forward<Args>(args)...);
}

} 

#endif 
