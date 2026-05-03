#pragma once
#include <string>
#include "reactor.h"
#include "../util/config.h"

class Acceptor {
public:
    Acceptor(Reactor* reactor, const Config& config);
    ~Acceptor();

    void start();
    void on_readable();

private:
    void set_nonblocking(int fd);

    int listen_fd_;
    Reactor* reactor_;
    Config config_;
};
