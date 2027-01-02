#include "types/ThreadPool.hpp"
#include <Math.hpp>

namespace V {
    ThreadPool::ThreadPool(const size_t maxThreads) {
        size_t threadCount = (size_t)glm::max(1, (int)maxThreads);

        for (size_t i = 0; i < threadCount; ++i) {
            threads.emplace_back([this] {
                ThreadLoop();
            });
        }
    }

    ThreadPool::~ThreadPool() {
        Stop();
    }

    void ThreadPool::ThreadLoop() {
        while(true) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(mutex);

                cv.wait(lock, [this] {
                    return stop || !tasks.empty();
                });

                if (tasks.empty())
                    return;

                task = std::move(tasks.front());
                tasks.pop();
            }

            task();
        }
    }

    void ThreadPool::Stop() {
        {
            std::lock_guard<std::mutex> lock(mutex);
            stop = true;
        }

        cv.notify_all();
        for (auto& t : threads) {
            if (t.joinable())
                t.join();
        }
    }
}