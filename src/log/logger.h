#pragma once
#include <string>
#include <sstream>

enum class LogLevel {
    Debug,
    Info,
    Warn,
    Error
};

class Logger {
public:
    static void init(const std::string& log_file = "");
    static void stop();
    static void log(LogLevel level, const std::string& msg);
    
    // Helper to format logs easily
    template<typename... Args>
    static void info(Args... args) {
        std::ostringstream oss;
        (oss << ... << args);
        log(LogLevel::Info, oss.str());
    }

    template<typename... Args>
    static void error(Args... args) {
        std::ostringstream oss;
        (oss << ... << args);
        log(LogLevel::Error, oss.str());
    }
};

#define LOG_INFO(...) Logger::info(__VA_ARGS__)
#define LOG_ERROR(...) Logger::error(__VA_ARGS__)
