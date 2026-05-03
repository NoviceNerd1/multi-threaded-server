#include <iostream>
#include <memory>
#include <csignal>
#include <thread>
#include "util/config.h"
#include "log/logger.h"
#include "server/reactor.h"
#include "server/acceptor.h"
#include "server/thread_pool.h"

std::unique_ptr<ThreadPool> g_thread_pool;
std::unique_ptr<Reactor> g_reactor;

void enqueue_task(std::function<void()> task) {
    if (g_thread_pool) {
        g_thread_pool->enqueue(std::move(task));
    }
}

void signal_handler(int sig) {
    std::cout << "Received signal " << sig << ", shutting down..." << std::endl;
    if (g_reactor) {
        g_reactor->stop();
    }
}

int main(int argc, char* argv[]) {
    Config config = Config::parse(argc, argv);
    Logger::init(config.log_file);

    LOG_INFO("Starting WebServer v1.0.0");
    LOG_INFO("Port: ", config.port);
    LOG_INFO("Root: ", config.root_dir);
    LOG_INFO("Threads: ", config.num_threads);

    struct sigaction sa;
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; // Disable SA_RESTART so epoll/kqueue gets interrupted
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);

    // Keyboard listener thread
    std::thread input_thread([]() {
        char c;
        while (std::cin >> c) {
            if (c == 'c' || c == 'C' || c == 'e' || c == 'E' || c == 'q' || c == 'Q') {
                std::cout << "Received exit key '" << c << "', shutting down..." << std::endl;
                if (g_reactor) {
                    g_reactor->stop();
                }
                break;
            }
        }
    });
    input_thread.detach();

    try {
        g_thread_pool = std::make_unique<ThreadPool>(config.num_threads);
        g_reactor = std::make_unique<Reactor>();
        
        Acceptor acceptor(g_reactor.get(), config);
        acceptor.start();

        g_reactor->run();

    } catch (const std::exception& e) {
        LOG_ERROR("Fatal error: ", e.what());
    }

    LOG_INFO("Shutting down ThreadPool...");
    g_thread_pool.reset();
    
    LOG_INFO("Server stopped");
    Logger::stop();

    return 0;
}
