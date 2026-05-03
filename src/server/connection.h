#pragma once
#include "../util/buffer.h"
#include "../util/config.h"
#include "../http/parser.h"
#include "../http/request.h"
#include "../http/response.h"
#include <memory>

class Reactor;
class Acceptor;

enum class ConnectionState {
    READING,
    PROCESSING,
    WRITING,
    CLOSED
};

class Connection : public std::enable_shared_from_this<Connection> {
public:
    Connection(int fd, Reactor* reactor, const Config& config, bool is_acceptor, Acceptor* acceptor);
    ~Connection();

    void start(); // Called after shared_ptr creation

    void on_readable();
    void on_writable();
    void on_error();
    
    void process_request();
    void send_response();
    void close_conn();

    // To be called by thread pool
    void execute_task();

private:
    int fd_;
    Reactor* reactor_;
    Config config_;
    bool is_acceptor_;
    Acceptor* acceptor_;
    
    ConnectionState state_;
    
    Buffer read_buffer_;
    Buffer write_buffer_;
    
    HttpParser parser_;
    Request request_;
    Response response_;
    
    bool processing_in_thread_;
    size_t file_bytes_remaining_;
    int timer_id_;
    void reset_timer();
};
