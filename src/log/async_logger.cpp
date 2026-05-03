#include "async_logger.h"
#include <chrono>

AsyncLogger::AsyncLogger(const std::string& log_file) 
    : log_file_(log_file), buffer_(16384), running_(false) {
    if (!log_file_.empty()) {
        file_stream_.open(log_file_, std::ios::app);
    }
}

AsyncLogger::~AsyncLogger() {
    stop();
}

void AsyncLogger::start() {
    running_ = true;
    thread_ = std::thread(&AsyncLogger::thread_func, this);
}

void AsyncLogger::stop() {
    if (running_) {
        running_ = false;
        if (thread_.joinable()) {
            thread_.join();
        }
    }
}

void AsyncLogger::log(LogLevel level, const std::string& msg) {
    if (running_) {
        std::lock_guard<std::mutex> lock(log_mutex_);
        buffer_.push({level, msg});
    }
}

void AsyncLogger::thread_func() {
    while (running_) {
        bool idle = true;
        while (auto entry = buffer_.pop()) {
            idle = false;
            std::string prefix;
            if (entry->level == LogLevel::Info) prefix = "[INFO] ";
            else if (entry->level == LogLevel::Error) prefix = "[ERROR] ";
            else if (entry->level == LogLevel::Debug) prefix = "[DEBUG] ";
            else if (entry->level == LogLevel::Warn) prefix = "[WARN] ";
            
            if (file_stream_.is_open()) {
                file_stream_ << prefix << entry->message << "\n";
            } else {
                std::cout << prefix << entry->message << "\n";
            }
        }
        
        if (idle) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        } else if (file_stream_.is_open()) {
            file_stream_.flush();
        }
    }
    
    // Flush remaining
    while (auto entry = buffer_.pop()) {
        if (file_stream_.is_open()) {
            file_stream_ << entry->message << "\n";
        } else {
            std::cout << entry->message << "\n";
        }
    }
    if (file_stream_.is_open()) {
        file_stream_.flush();
    }
}
