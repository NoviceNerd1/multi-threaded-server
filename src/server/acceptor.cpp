#include "acceptor.h"
#include "connection.h"
#include "../log/logger.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdexcept>

Acceptor::Acceptor(Reactor* reactor, const Config& config) 
    : listen_fd_(-1), reactor_(reactor), config_(config) {}

Acceptor::~Acceptor() {
    if (listen_fd_ >= 0) {
        close(listen_fd_);
    }
}

void Acceptor::set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

void Acceptor::start() {
    listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ < 0) {
        throw std::runtime_error("Failed to create socket");
    }

    int opt = 1;
    setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(config_.port);

    if (bind(listen_fd_, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        throw std::runtime_error("Failed to bind socket");
    }

    if (listen(listen_fd_, SOMAXCONN) < 0) {
        throw std::runtime_error("Failed to listen on socket");
    }

    set_nonblocking(listen_fd_);
    
    // Register acceptor as a connection to the reactor
    // Since Acceptor doesn't inherit from Connection, we need a special connection object for it,
    // or we can make Acceptor inherit from a base Handler, or just create a special Connection for listening.
    // For simplicity here, Acceptor will create a Listening Connection.
    auto accept_conn = std::make_shared<Connection>(listen_fd_, reactor_, config_, true, this);
    accept_conn->start();
    reactor_->add_fd(listen_fd_, Reactor::EVENT_IN, accept_conn);
    
    LOG_INFO("Server listening on port ", config_.port);
}

void Acceptor::on_readable() {
    while (true) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        int client_fd = accept(listen_fd_, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break; // No more connections to accept
            }
            LOG_ERROR("Accept failed");
            break;
        }

        set_nonblocking(client_fd);
        
        // Disable Nagle's algorithm for lower latency
        // int opt = 1;
        // setsockopt(client_fd, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));

        auto conn = std::make_shared<Connection>(client_fd, reactor_, config_, false, nullptr);
        conn->start();
        reactor_->add_fd(client_fd, Reactor::EVENT_IN, conn);
    }
}
