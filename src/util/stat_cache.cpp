#include "stat_cache.h"
#include <chrono>

bool StatCache::get_stat(const std::string& path, struct stat& out_st) {
    auto now = std::chrono::steady_clock::now();
    uint64_t current_ms = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());

    {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        auto it = cache_.find(path);
        if (it != cache_.end()) {
            if (current_ms - it->second.timestamp_ms < ttl_ms_) {
                out_st = it->second.st;
                return true;
            }
        }
    }

    // Cache miss or expired, perform stat
    if (stat(path.c_str(), &out_st) != 0) {
        return false;
    }

    {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        cache_[path] = {out_st, current_ms};
    }

    return true;
}
