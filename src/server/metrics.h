#pragma once
#include <atomic>
#include <string>
#include <chrono>

class Metrics {
public:
    static std::atomic<uint64_t> total_requests;
    static std::atomic<uint64_t> total_errors;
    static std::atomic<uint64_t> active_connections;
    static std::chrono::steady_clock::time_point start_time;

    static std::string get_prometheus_metrics();
};
