#include "quanlogger.h"

#include <spdlog/spdlog.h>

#include <spdlog/async.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>

#ifdef __linux__
#include <spdlog/sinks/syslog_sink.h>
#endif 

#include <memory>
#include <vector>

std::vector<spdlog::sink_ptr> sinks_;

constexpr size_t thread_pool_size = 1000;

auto logger = spdlog::details::registry::instance().default_logger();

namespace quanlog
{

void InitAsyncLogger(const std::string &name)
{
    auto &registry_inst = spdlog::details::registry::instance();

    auto &mutex = registry_inst.tp_mutex();
    std::lock_guard<std::recursive_mutex> tp_lock(mutex);
    auto tp = registry_inst.get_tp();
    if (tp == nullptr)
    {
        tp = std::make_shared<spdlog::details::thread_pool>(spdlog::details::default_async_q_size, thread_pool_size);
        registry_inst.set_tp(tp);
    }

    logger = std::make_shared<spdlog::async_logger>(std::move(name), sinks_.begin(), sinks_.end(), std::move(tp), spdlog::async_overflow_policy::block);
    spdlog::register_logger(logger);
}

void AppendSink(spdlog::sink_ptr sink)
{
    sinks_.emplace_back( std::move(sink) );
}

void AppendSyslogSink( const std::string& name )
{
#ifdef __linux__
    auto sin = std::make_shared<spdlog::sinks::syslog_sink_mt>(std::move(name), 0, LOG_PID, true);
    sin->set_pattern("[%^%l%$] %v");
    sinks_.emplace_back( std::move(sin) );
#endif 
}

void AppendConsoleSink()
{
    auto sin = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    sin->set_pattern("[%d-%m-%Y %H:%M:%S] [%^%l%$] %v");
    sinks_.emplace_back( std::move(sin) );
}

void AppendFileSink(const std::string &filename)
{
    auto sin = std::make_shared<spdlog::sinks::basic_file_sink_mt>(filename, true);
    sin->set_pattern("[%d-%m-%Y %H:%M:%S] [%^%l%$] %v");
    sinks_.emplace_back( std::move(sin) );
}

void InitSyncLogger(const std::string &name)
{
    auto &registry_inst = spdlog::details::registry::instance();

    auto &mutex = registry_inst.tp_mutex();
    std::lock_guard<std::recursive_mutex> tp_lock(mutex);

    logger = std::make_shared<spdlog::logger>(std::move(name), sinks_.begin(), sinks_.end());
    spdlog::register_logger(logger);
}

void SetLevel(quanlog::level::level_enum l)
{
    switch (l)
    {
    case decltype(l)::trace:
        logger->set_level(spdlog::level::trace);
        return;
    case decltype(l)::debug:
        logger->set_level(spdlog::level::debug);
        return;
    case decltype(l)::info:
        logger->set_level(spdlog::level::info);
        return;
    case decltype(l)::warn:
        logger->set_level(spdlog::level::warn);
        return;
    case decltype(l)::err:
        logger->set_level(spdlog::level::err);
        return;
    case decltype(l)::critical:
        logger->set_level(spdlog::level::critical);
        return;
    case decltype(l)::off:
        logger->set_level(spdlog::level::off);
        return;
    case decltype(l)::n_levels:
        logger->set_level(spdlog::level::n_levels);
        return;
    }
}

spdlog::logger *logger_raw()
{
    return logger.get();
}

void SetPattern(const std::string &pattern)
{
    logger->set_pattern( pattern );
}

} 
