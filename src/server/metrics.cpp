#include "metrics.h"
#include <sstream>

std::atomic<uint64_t> Metrics::total_requests{0};
std::atomic<uint64_t> Metrics::total_errors{0};
std::atomic<uint64_t> Metrics::active_connections{0};
std::chrono::steady_clock::time_point Metrics::start_time = std::chrono::steady_clock::now();

std::string Metrics::get_prometheus_metrics() {
    auto now = std::chrono::steady_clock::now();
    auto uptime = std::chrono::duration_cast<std::chrono::seconds>(now - start_time).count();

    std::ostringstream oss;
    oss << "# HELP webserver_uptime_seconds Server uptime in seconds\n"
        << "# TYPE webserver_uptime_seconds counter\n"
        << "webserver_uptime_seconds " << uptime << "\n\n"
        
        << "# HELP webserver_requests_total Total number of HTTP requests\n"
        << "# TYPE webserver_requests_total counter\n"
        << "webserver_requests_total " << total_requests.load() << "\n\n"
        
        << "# HELP webserver_errors_total Total number of HTTP errors (4xx, 5xx)\n"
        << "# TYPE webserver_errors_total counter\n"
        << "webserver_errors_total " << total_errors.load() << "\n\n"
        
        << "# HELP webserver_active_connections Current number of active connections\n"
        << "# TYPE webserver_active_connections gauge\n"
        << "webserver_active_connections " << active_connections.load() << "\n";
        
    return oss.str();
}
