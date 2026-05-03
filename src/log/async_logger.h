#pragma once
#include "logger.h"
#include "../util/ring_buffer.h"
#include <string>
#include <thread>
#include <atomic>
#include <fstream>
#include <iostream>
#include <mutex>

struct LogEntry {
    LogLevel level;
    std::string message;
};

class AsyncLogger {
public:
    AsyncLogger(const std::string& log_file = "");
    ~AsyncLogger();

    void start();
    void stop();
    void log(LogLevel level, const std::string& msg);

private:
    void thread_func();

    std::string log_file_;
    std::ofstream file_stream_;
    RingBuffer<LogEntry> buffer_;
    std::thread thread_;
    std::atomic<bool> running_;
    std::mutex log_mutex_;
};
