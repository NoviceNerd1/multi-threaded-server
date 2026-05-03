#include "reactor.h"
#include "connection.h"
#include "../log/logger.h"
#include <unistd.h>
#include <stdexcept>
#include <iostream>

#ifdef __APPLE__
const uint32_t Reactor::EVENT_IN = 1;
const uint32_t Reactor::EVENT_OUT = 2;
const uint32_t Reactor::EVENT_ERR = 4;

Reactor::Reactor() : running_(false), events_(1024) {
    epoll_fd_ = kqueue();
    if (epoll_fd_ < 0) {
        throw std::runtime_error("kqueue failed");
    }
}

Reactor::~Reactor() {
    if (epoll_fd_ >= 0) close(epoll_fd_);
}

void Reactor::add_fd(int fd, uint32_t events, std::shared_ptr<Connection> conn) {
    std::lock_guard<std::mutex> lock(map_mutex_);
    // Store the shared_ptr first so the raw pointer stays valid
    fd_to_conn_[fd] = conn;
    Connection* raw = conn.get();
    struct kevent ev[2];
    int n = 0;
    if (events & EVENT_IN) {
        EV_SET(&ev[n++], fd, EVFILT_READ, EV_ADD | EV_CLEAR, 0, 0, raw);
    }
    if (events & EVENT_OUT) {
        EV_SET(&ev[n++], fd, EVFILT_WRITE, EV_ADD | EV_CLEAR, 0, 0, raw);
    }
    if (n > 0) {
        kevent(epoll_fd_, ev, n, nullptr, 0, nullptr);
    }
}

void Reactor::mod_fd(int fd, uint32_t events) {
    std::lock_guard<std::mutex> lock(map_mutex_);
    // With kqueue, we just add/enable the specific filters
    auto it = fd_to_conn_.find(fd);
    if (it == fd_to_conn_.end() || !it->second) return;
    Connection* conn = it->second.get();

    struct kevent ev[2];
    int n = 0;
    
    if (events & EVENT_IN) {
        EV_SET(&ev[n++], fd, EVFILT_READ, EV_ADD | EV_ENABLE | EV_CLEAR, 0, 0, conn);
    } else {
        EV_SET(&ev[n++], fd, EVFILT_READ, EV_DISABLE, 0, 0, conn);
    }
    
    if (events & EVENT_OUT) {
        EV_SET(&ev[n++], fd, EVFILT_WRITE, EV_ADD | EV_ENABLE | EV_CLEAR, 0, 0, conn);
    } else {
        EV_SET(&ev[n++], fd, EVFILT_WRITE, EV_DISABLE, 0, 0, conn);
    }
    
    if (n > 0) {
        kevent(epoll_fd_, ev, n, nullptr, 0, nullptr);
    }
}

void Reactor::remove_fd(int fd) {
    std::lock_guard<std::mutex> lock(map_mutex_);
    struct kevent ev[2];
    EV_SET(&ev[0], fd, EVFILT_READ, EV_DELETE, 0, 0, nullptr);
    EV_SET(&ev[1], fd, EVFILT_WRITE, EV_DELETE, 0, 0, nullptr);
    kevent(epoll_fd_, ev, 2, nullptr, 0, nullptr);
    fd_to_conn_.erase(fd);
}

#include "../util/affinity.h"

void Reactor::run() {
    set_thread_affinity(0);
    running_ = true;
    while (running_) {
        int next_timeout = timer_manager_.get_next_timeout();
        struct timespec timeout;
        if (next_timeout == -1) {
            timeout = {1, 0}; // 1 second fallback
        } else {
            timeout.tv_sec = next_timeout / 1000;
            timeout.tv_nsec = (next_timeout % 1000) * 1000000;
        }
        
        int n = kevent(epoll_fd_, nullptr, 0, events_.data(), static_cast<int>(events_.size()), &timeout);
        
        timer_manager_.handle_expired_timers();
        
        if (n < 0) {
            if (errno == EINTR) continue;
            LOG_ERROR("kevent wait failed");
            break;
        }

        
        for (int i = 0; i < n; ++i) {
            size_t idx = static_cast<size_t>(i);
            Connection* conn = static_cast<Connection*>(events_[idx].udata);
            if (!conn) continue;
            
            if (events_[idx].flags & EV_ERROR) {
                conn->on_error();
                continue;
            }
            
            if (events_[idx].filter == EVFILT_READ) {
                conn->on_readable();
            } else if (events_[idx].filter == EVFILT_WRITE) {
                conn->on_writable();
            }
        }
    }
}

#elif __linux__
const uint32_t Reactor::EVENT_IN = EPOLLIN | EPOLLET;
const uint32_t Reactor::EVENT_OUT = EPOLLOUT | EPOLLET;
const uint32_t Reactor::EVENT_ERR = EPOLLERR | EPOLLHUP;

Reactor::Reactor() : running_(false), events_(1024) {
    epoll_fd_ = epoll_create1(0);
    if (epoll_fd_ < 0) {
        throw std::runtime_error("epoll_create1 failed");
    }
}

Reactor::~Reactor() {
    if (epoll_fd_ >= 0) close(epoll_fd_);
}

void Reactor::add_fd(int fd, uint32_t events, std::shared_ptr<Connection> conn) {
    std::lock_guard<std::mutex> lock(map_mutex_);
    fd_to_conn_[fd] = conn;
    struct epoll_event ev;
    ev.events = events;
    ev.data.ptr = conn.get();
    epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, fd, &ev);
}

void Reactor::mod_fd(int fd, uint32_t events) {
    std::lock_guard<std::mutex> lock(map_mutex_);
    auto it = fd_to_conn_.find(fd);
    if (it == fd_to_conn_.end() || !it->second) return;
    
    struct epoll_event ev;
    ev.events = events;
    ev.data.ptr = it->second.get();
    epoll_ctl(epoll_fd_, EPOLL_CTL_MOD, fd, &ev);
}

void Reactor::remove_fd(int fd) {
    std::lock_guard<std::mutex> lock(map_mutex_);
    epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, nullptr);
    fd_to_conn_.erase(fd);
}

void Reactor::run() {
    running_ = true;
    while (running_) {
        int next_timeout = timer_manager_.get_next_timeout();
        int timeout_ms = (next_timeout == -1) ? 1000 : next_timeout;
        int n = epoll_wait(epoll_fd_, events_.data(), events_.size(), timeout_ms);
        
        timer_manager_.handle_expired_timers();
        
        if (n < 0) {
            if (errno == EINTR) continue;
            LOG_ERROR("epoll_wait failed");
            break;
        }
        
        for (int i = 0; i < n; ++i) {
            Connection* conn = static_cast<Connection*>(events_[i].data.ptr);
            if (!conn) continue;
            
            uint32_t events = events_[i].events;
            if (events & EVENT_ERR) {
                conn->on_error();
                continue;
            }
            
            if (events & EPOLLIN) {
                conn->on_readable();
            }
            if (events & EPOLLOUT) {
                conn->on_writable();
            }
        }
    }
}

#endif

void Reactor::stop() noexcept {
    running_ = false;
}
