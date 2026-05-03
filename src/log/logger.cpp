#include "logger.h"
#include "async_logger.h"

static AsyncLogger* g_logger = nullptr;

void Logger::init(const std::string& log_file) {
    if (!g_logger) {
        g_logger = new AsyncLogger(log_file);
        g_logger->start();
    }
}

void Logger::stop() {
    if (g_logger) {
        g_logger->stop();
        delete g_logger;
        g_logger = nullptr;
    }
}

void Logger::log(LogLevel level, const std::string& msg) {
    if (g_logger) {
        g_logger->log(level, msg);
    }
}
