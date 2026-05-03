#pragma once
#include <unordered_map>
#include <vector>
#include <memory>
#include <functional>
#include <mutex>
#include <atomic>
#include "../util/timer.h"

#ifdef __APPLE__
#include <sys/event.h>
#elif __linux__
#include <sys/epoll.h>
#endif

class Connection;

class Reactor {
public:
    Reactor();
    ~Reactor();

    void add_fd(int fd, uint32_t events, std::shared_ptr<Connection> conn);
    void mod_fd(int fd, uint32_t events);
    void remove_fd(int fd);
    
    void run();
    void stop() noexcept;
    
    [[nodiscard]] TimerManager& get_timer_manager() noexcept { return timer_manager_; }

    // Event flags abstraction
    static const uint32_t EVENT_IN;
    static const uint32_t EVENT_OUT;
    static const uint32_t EVENT_ERR;

private:
    int epoll_fd_;
    std::atomic<bool> running_;
#ifdef __APPLE__
    std::vector<struct kevent> events_;
#elif __linux__
    std::vector<struct epoll_event> events_;
#endif
    std::unordered_map<int, std::shared_ptr<Connection>> fd_to_conn_;
    std::mutex map_mutex_;
    TimerManager timer_manager_;
};
