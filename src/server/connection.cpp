#include "connection.h"
#include "reactor.h"
#include "acceptor.h"
#include "metrics.h"
#include "../handler/file_handler.h"
#include "../log/logger.h"
#include <unistd.h>
#include <sys/socket.h>
#include <cerrno>

#ifdef __APPLE__
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/uio.h>
#else
#include <sys/sendfile.h>
#endif

// We need an extern for thread pool, or we pass it in. 
// For now, let's use an extern or singleton pattern for ThreadPool, 
// or include it in Server class.
// We'll declare an extern function to enqueue task.
extern void enqueue_task(std::function<void()> task);

Connection::Connection(int fd, Reactor* reactor, const Config& config, bool is_acceptor, Acceptor* acceptor)
    : fd_(fd), reactor_(reactor), config_(config), is_acceptor_(is_acceptor), acceptor_(acceptor), 
      state_(ConnectionState::READING), processing_in_thread_(false), file_bytes_remaining_(0), timer_id_(-1) {
    
    if (!is_acceptor_) {
        Metrics::active_connections++;
    }
}

Connection::~Connection() {
    if (fd_ >= 0) {
        close(fd_);
    }
}

void Connection::start() {
    if (!is_acceptor_) {
        reset_timer();
    }
}

void Connection::close_conn() {
    if (state_ == ConnectionState::CLOSED) return;
    state_ = ConnectionState::CLOSED;
    
    if (timer_id_ != -1) {
        reactor_->get_timer_manager().remove_timer(timer_id_);
        timer_id_ = -1;
    }
    
    reactor_->remove_fd(fd_);
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
    }
    if (!is_acceptor_) {
        Metrics::active_connections--;
        // The shared_ptr held by the Reactor's fd_to_conn_ map has been erased
        // in remove_fd(). The Connection will be destroyed when the last
        // shared_ptr reference goes out of scope (e.g., any thread pool lambda
        // still holding a copy).
    }
}

void Connection::on_error() {
    close_conn();
}

void Connection::on_readable() {
    if (is_acceptor_) {
        acceptor_->on_readable();
        return;
    }

    if (state_ != ConnectionState::READING) return;

    if (timer_id_ != -1) {
        reactor_->get_timer_manager().remove_timer(timer_id_);
        timer_id_ = -1;
    }

    while (true) {
        char buf[4096];
        ssize_t n = recv(fd_, buf, sizeof(buf), 0);
        
        if (n > 0) {
            read_buffer_.append(buf, static_cast<size_t>(n));
            size_t parsed_len = 0;
            ParseResult res = parser_.parse(read_buffer_.data(), read_buffer_.size(), parsed_len, request_);
            read_buffer_.consume(parsed_len);
            
            if (res == ParseResult::COMPLETE) {
                state_ = ConnectionState::PROCESSING;
                processing_in_thread_ = true;
                
                // Disable reactor events while processing to prevent pipelining data races
                reactor_->mod_fd(fd_, 0);
                
                // Capture a shared_ptr to prevent use-after-free if the
                // connection is closed before the worker picks up this task.
                auto self = shared_from_this();
                enqueue_task([self]() {
                    self->execute_task();
                });
                break; // Stop reading, wait for processing
            } else if (res == ParseResult::ERROR) {
                // Bad request
                response_.set_status(400, "Bad Request");
                response_.serialize(write_buffer_);
                state_ = ConnectionState::WRITING;
                reactor_->mod_fd(fd_, Reactor::EVENT_OUT);
                break;
            }
            // If NEED_MORE, continue reading
        } else if (n == 0) {
            // Client closed connection
            close_conn();
            break;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break; // No more data
            }
            close_conn();
            break;
        }
    }
}

void Connection::execute_task() {
    // Guard: if connection was already closed, bail out safely
    if (state_ == ConnectionState::CLOSED) return;

    Metrics::total_requests++;
    process_request();
    
    file_bytes_remaining_ = response_.get_file_size();
    
    // Once processed, switch to writing state and wake up reactor
    state_ = ConnectionState::WRITING;
    processing_in_thread_ = false;
    
    // We must modify epoll/kqueue from reactor thread typically, 
    // but doing it from worker thread is safe if event loop allows it.
    reactor_->mod_fd(fd_, Reactor::EVENT_OUT);
}

void Connection::process_request() {
    FileHandler handler(config_);
    (void)handler.handle(request_, response_);
    
    if (request_.keep_alive() && config_.enable_keepalive) {
        response_.set_header("Connection", "keep-alive");
    } else {
        response_.set_header("Connection", "close");
    }
    
    response_.serialize(write_buffer_);
    
    LOG_INFO(request_.method, " ", request_.uri, " ", response_.get_fd() != -1 ? "FILE" : "MEM");
}

void Connection::on_writable() {
    if (state_ != ConnectionState::WRITING) return;

    // Send headers/body in write_buffer_
    while (write_buffer_.size() > 0) {
        ssize_t n = send(fd_, write_buffer_.data(), write_buffer_.size(), 0);
        if (n > 0) {
            write_buffer_.consume(static_cast<size_t>(n));
        } else if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return; // Wait for next writable event
            }
            close_conn();
            return;
        }
    }

    // Send file if any
    if (response_.has_file()) {
        int file_fd = response_.get_fd();
        
        while (file_bytes_remaining_ > 0) {
#ifdef __APPLE__
            off_t len = static_cast<off_t>(file_bytes_remaining_);
            off_t offset = static_cast<off_t>(response_.get_file_size() - file_bytes_remaining_);
            int ret = sendfile(file_fd, fd_, offset, &len, nullptr, 0);
            
            if (ret == 0 || (ret == -1 && (errno == EAGAIN || errno == EWOULDBLOCK))) {
                if (len > 0) {
                    file_bytes_remaining_ -= static_cast<size_t>(len);
                }
                if (ret == -1) return;
            } else {
                close_conn();
                return;
            }
#else
            // Linux zero-copy sendfile
            off_t offset = static_cast<off_t>(response_.get_file_size() - file_bytes_remaining_);
            ssize_t sent = sendfile(fd_, file_fd, &offset, file_bytes_remaining_);
            
            if (sent > 0) {
                file_bytes_remaining_ -= static_cast<size_t>(sent);
            } else if (sent == -1) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    return; // Wait for next writable event
                }
                close_conn();
                return;
            } else {
                // sent == 0, EOF
                break;
            }
#endif
        }
    }
    
    // Done writing
    if (request_.keep_alive() && config_.enable_keepalive) {
        state_ = ConnectionState::READING;
        parser_.reset();
        request_.clear();
        response_.clear();
        reset_timer();
        reactor_->mod_fd(fd_, Reactor::EVENT_IN);
    } else {
        close_conn();
    }
}

void Connection::reset_timer() {
    if (timer_id_ != -1) {
        reactor_->get_timer_manager().remove_timer(timer_id_);
    }
    // Capture a weak_ptr to avoid preventing destruction if the timer fires
    // after the connection has been closed and all strong refs are gone.
    std::weak_ptr<Connection> weak_self = shared_from_this();
    timer_id_ = reactor_->get_timer_manager().add_timer(static_cast<uint64_t>(config_.keepalive_timeout_ms), [weak_self]() {
        if (auto self = weak_self.lock()) {
            self->close_conn();
        }
    });
}
