#pragma once
#include <string>
#include <unordered_map>
#include <shared_mutex>
#include <sys/stat.h>

struct StatEntry {
    struct stat st;
    uint64_t timestamp_ms;
};

class StatCache {
public:
    [[nodiscard]] static StatCache& get_instance() noexcept {
        static StatCache instance;
        return instance;
    }

    [[nodiscard]] bool get_stat(const std::string& path, struct stat& out_st);

    void set_ttl(uint64_t ttl_ms) noexcept { ttl_ms_ = ttl_ms; }

private:
    StatCache() : ttl_ms_(5000) {} // 5 seconds default TTL
    
    std::unordered_map<std::string, StatEntry> cache_;
    std::shared_mutex mutex_;
    uint64_t ttl_ms_;
};
