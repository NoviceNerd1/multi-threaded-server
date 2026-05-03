#pragma once
#include <cstdint>
#include <functional>
#include <mutex>
#include <chrono>
#include <unordered_map>
#include <set>

class Timer {
public:
    Timer() = default;
    Timer(int id, uint64_t expire_time, std::function<void()> cb) 
        : id_(id), expire_time_(expire_time), cb_(std::move(cb)) {}
    int get_id() const { return id_; }
    uint64_t get_expire_time() const { return expire_time_; }
    void execute() { if (cb_) cb_(); }
private:
    int id_;
    uint64_t expire_time_;
    std::function<void()> cb_;
};

class TimerManager {
public:
    TimerManager() : next_timer_id_(1) {}
    int add_timer(uint64_t timeout_ms, std::function<void()> cb);
    void remove_timer(int id);
    void handle_expired_timers();
    int get_next_timeout();
private:
    uint64_t current_time_ms();
    int next_timer_id_;
    std::unordered_map<int, Timer> timers_;
    std::set<std::pair<uint64_t, int>> timer_queue_;
    std::mutex mutex_;
};
