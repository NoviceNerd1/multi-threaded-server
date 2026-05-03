#include "thread_pool.h"
#include "../log/logger.h"

#include "../util/affinity.h"

ThreadPool::ThreadPool(size_t num_threads) : queue_(65536), stop_(false) {
    for (size_t i = 0; i < num_threads; ++i) {
        workers_.emplace_back([this, i]() {
            set_thread_affinity(static_cast<int>(i + 1));
            while (true) {
                std::function<void()> task;
                if (queue_.dequeue(task)) {
                    try {
                        task();
                    } catch (const std::exception& e) {
                        LOG_ERROR("Worker unhandled exception: ", e.what());
                    } catch (...) {
                        LOG_ERROR("Worker unhandled unknown exception");
                    }
                } else {
                    std::unique_lock<std::mutex> lock(queue_mutex_);
                    condition_.wait(lock, [this, &task]() {
                        return stop_.load() || queue_.dequeue(task);
                    });
                    
                    if (stop_.load() && !task) {
                        return;
                    }
                    if (task) {
                        try {
                            task();
                        } catch (const std::exception& e) {
                            LOG_ERROR("Worker unhandled exception: ", e.what());
                        } catch (...) {
                            LOG_ERROR("Worker unhandled unknown exception");
                        }
                    }
                }
            }
        });
    }
}

ThreadPool::~ThreadPool() {
    stop();
}

void ThreadPool::enqueue(std::function<void()> task) {
    if (stop_.load()) return;
    while (!queue_.enqueue(std::move(task))) {
        if (stop_.load()) return;
        std::this_thread::yield();
    }
    condition_.notify_one();
}

void ThreadPool::stop() {
    if (!stop_.exchange(true)) {
        condition_.notify_all();
        for (std::thread& worker : workers_) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }
}
