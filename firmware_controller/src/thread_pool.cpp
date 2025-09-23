#include "thread_pool.h"


ThreadPool::ThreadPool(size_t num_threads) {
    if (num_threads == 0) num_threads = 1;
    workers_.reserve(num_threads);

    for (size_t i = 0; i < num_threads; ++i) {
        workers_.emplace_back([this]() {
            while (true) {
                std::function<void()> task;
                {
                    std::unique_lock<std::mutex> lock(this->queue_mutex_);
                    this->cv_.wait(lock, [this]() {
                        return this->stop_.load() || !this->tasks_.empty();
                    });

                    if (this->stop_.load() && this->tasks_.empty()) {
                        return;
                    }

                    task = std::move(this->tasks_.front());
                    this->tasks_.pop();
                }

                try {
                    task();
                } catch (const std::exception& e) {
                    std::cerr << "[ThreadPool] Task exception: " << e.what() << std::endl;
                } catch (...) {
                    std::cerr << "[ThreadPool] Task unknown exception\n";
                }
            }
        });
    }
}

ThreadPool::~ThreadPool() {
    shutdown();
    for (auto &w : workers_) {
        if (w.joinable()) w.join();
    }
}

void ThreadPool::shutdown() {
    bool expected = false;
    if (stop_.compare_exchange_strong(expected, true)) {
        cv_.notify_all();
    }
}

// template <class F, class... Args>
// auto ThreadPool::enqueue(F&& f, Args&&... args)
//     -> std::future<std::invoke_result_t<std::decay_t<F>, std::decay_t<Args>...>>
// {
//     using return_type = std::invoke_result_t<std::decay_t<F>, std::decay_t<Args>...>;

//     //    create a packaged_task holding the bound call; use shared_ptr so it's copyable
//     auto task_ptr = std::make_shared<std::packaged_task<return_type()>>(
//         std::bind(std::forward<F>(f), std::forward<Args>(args)...)
//     );

//     std::future<return_type> res = task_ptr->get_future();

//     {
//         std::unique_lock<std::mutex> lock(queue_mutex_);
//         if (stop_.load()) {
//             throw std::runtime_error("enqueue on stopped ThreadPool");
//         }
//         // wrap invocation into a copyable void() function
//         tasks_.emplace([task_ptr]() { (*task_ptr)(); });
//     }
//     cv_.notify_one();
//     return res;
// }