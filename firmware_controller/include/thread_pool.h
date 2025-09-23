#pragma once

#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include <atomic>
#include <type_traits>
#include <utility>
#include <stdexcept>
#include <iostream>

/*
  ThreadPool (header-only for the templated enqueue):

  - Worker threads pop std::function<void()> tasks.
  - enqueue accepts arbitrary callables (including move-only lambdas),
    wraps them into a std::packaged_task, stores a copyable std::function
    that invokes the packaged_task.
  - enqueue returns a std::future for the task result.
*/


class ThreadPool {
public:
    explicit ThreadPool(size_t num_threads = std::thread::hardware_concurrency());

    //    non-copyable
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    ~ThreadPool();

    //    enqueue a task. Returns future<R>. This is a template and must be defined
    // in the header (so local lambda types can be instantiated).
    template <class F, class... Args>
    auto enqueue(F&& f, Args&&... args)
        -> std::future<std::invoke_result_t<std::decay_t<F>, std::decay_t<Args>...>>;

    //    stop the pool and notify all workers (idempotent)
    void shutdown();

private:
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;

    std::mutex queue_mutex_;
    std::condition_variable cv_;
    std::atomic<bool> stop_{false};
};


template <class F, class... Args>
auto ThreadPool::enqueue(F&& f, Args&&... args)
    -> std::future<std::invoke_result_t<std::decay_t<F>, std::decay_t<Args>...>>
{
    using return_type = std::invoke_result_t<std::decay_t<F>, std::decay_t<Args>...>;

    // create a packaged_task with the bound callable
    auto task_ptr = std::make_shared<std::packaged_task<return_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );

    std::future<return_type> res = task_ptr->get_future();

    {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        if (stop_.load()) {
            throw std::runtime_error("enqueue on stopped ThreadPool");
        }

        // wrap packaged_task invocation into copyable std::function<void()>
        tasks_.emplace([task_ptr]() { (*task_ptr)(); });
    }

    cv_.notify_one();
    return res;
}

