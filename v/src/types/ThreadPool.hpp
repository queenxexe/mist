#pragma once
#include <vector>
#include <queue>
#include <thread>
#include <future>
#include <functional>
#include <mutex>
#include <condition_variable>

namespace V {
	class ThreadPool {
	public:
		ThreadPool(const size_t maxThreads = std::thread::hardware_concurrency());
		~ThreadPool();

		ThreadPool(const ThreadPool&) = delete;
		ThreadPool& operator=(const ThreadPool&) = delete;

		template<typename F>
		auto Enqueue(F&& function) -> std::future<std::invoke_result_t<F>> {
			auto task = std::make_shared<std::packaged_task<std::invoke_result_t<F>()>>(std::forward<F>(function));
			auto result = task->get_future();

			{
				std::lock_guard<std::mutex> lock(mutex);
				tasks.emplace([task] {
					(*task)();
				});
			}

			cv.notify_one();
			return result;
		}
	private:
		void ThreadLoop();
		void Stop();

		std::vector<std::thread> threads;
		std::queue<std::function<void()>> tasks;
		std::mutex mutex;
		std::condition_variable cv;
		bool stop = false;
	};
}