#include "timer.h"

uint64_t TimerManager::current_time_ms() noexcept {
    auto now = std::chrono::steady_clock::now();
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
}

int TimerManager::add_timer(uint64_t timeout_ms, std::function<void()> cb) {
    std::lock_guard<std::mutex> lock(mutex_);
    int id = next_timer_id_++;
    uint64_t expire = current_time_ms() + timeout_ms;
    timers_[id] = Timer(id, expire, std::move(cb));
    timer_queue_.insert({expire, id});
    return id;
}

void TimerManager::remove_timer(int id) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = timers_.find(id);
    if (it != timers_.end()) {
        timer_queue_.erase({it->second.get_expire_time(), id});
        timers_.erase(it);
    }
}

void TimerManager::handle_expired_timers() {
    std::lock_guard<std::mutex> lock(mutex_);
    uint64_t now = current_time_ms();
    while (!timer_queue_.empty()) {
        auto it = timer_queue_.begin();
        if (it->first > now) break;
        
        int id = it->second;
        timer_queue_.erase(it);
        
        auto timer_it = timers_.find(id);
        if (timer_it != timers_.end()) {
            Timer t = std::move(timer_it->second);
            timers_.erase(timer_it);
            t.execute();
        }
    }
}

int TimerManager::get_next_timeout() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (timer_queue_.empty()) return -1;
    
    uint64_t now = current_time_ms();
    uint64_t expire = timer_queue_.begin()->first;
    if (expire <= now) return 0;
    return static_cast<int>(expire - now);
}
