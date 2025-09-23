#pragma once
#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>

template<typename T>
class ConcurrentQueue {
public:
    ConcurrentQueue() = default;
    ~ConcurrentQueue() = default;
    
    // push to back (normal priority). Accept by value to allow moves.
    void push_back(T item) {
        {
            std::lock_guard<std::mutex> lk(_mtx);
            _q.push_back(std::move(item));
        }
        _cv.notify_one();
    }

    // alias: push (keeps older code working if it used push(...))
    void push(T item) { push_back(std::move(item)); }

    // push to front (high priority)
    void push_front(T item) {
        {
            std::lock_guard<std::mutex> lk(_mtx);
            _q.push_front(std::move(item));
        }
        _cv.notify_one();
    }

    //    blocking pop from front (waits until non-empty).
    T wait_and_pop_front() {
        std::unique_lock<std::mutex> lk(_mtx);
        _cv.wait(lk, [this]{ return !_q.empty(); });
        T out = std::move(_q.front());
        _q.pop_front();
        return out;
    }

    //    blocking pop from back (if want oldest-first semantics)
    T wait_and_pop_back() {
        std::unique_lock<std::mutex> lk(_mtx);
        _cv.wait(lk, [this]{ return !_q.empty(); });
        T out = std::move(_q.back());
        _q.pop_back();
        return out;
    }

    //    try-pop (non-blocking). Returns true if popped.
    bool try_pop_front(T& out) {
        std::lock_guard<std::mutex> lk(_mtx);
        if (_q.empty()) return false;
        out = std::move(_q.front());
        _q.pop_front();
        return true;
    }

    bool try_pop_back(T& out) {
        std::lock_guard<std::mutex> lk(_mtx);
        if (_q.empty()) return false;
        out = std::move(_q.back());
        _q.pop_back();
        return true;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lk(_mtx);
        return _q.empty();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lk(_mtx);
        return _q.size();
    }
    
    // void push(std::shared_ptr<T> item) {
    //     {
    //         std::lock_guard<std::mutex> lk(_mtx);
    //         _q.push(std::move(item));
    //     }
    //     _cv.notify_one();
    // }

    // // push by copy
    // void push(const T& item) {
    //     std::lock_guard<std::mutex> g(_mtx);
    //     _q.push(item);
    //     _cv.notify_one();
    // }
    // // push by move
    // void push(T&& item) {
    //     std::lock_guard<std::mutex> g(_mtx);
    //     _q.push(std::move(item));
    //     _cv.notify_one();
    // }

    // std::shared_ptr<T> wait_and_pop() {
    //     std::unique_lock<std::mutex> lk(_m);
    //     _cv.wait(lk, [this]{ return !_q.empty(); });
    //     auto out = std::move(_q.front());
    //     _q.pop();
    //     return out;
    // }

    // wait and pop (blocks until available) please just use auto to attributions
    // T wait_and_pop() {
    //     std::unique_lock<std::mutex> lk(_mtx);
    //     _cv.wait(lk, [&] { return !_q.empty() || _stopped; });
    //     if (_q.empty()) return T{}; // when stopped and empty, return default T
    //     T out = std::move(_q.front());
    //     _q.pop();
    //     return out;
    // }

    // bool try_pop(std::shared_ptr<T>& out) {
    //     std::lock_guard<std::mutex> lk(_mtx);
    //     if (_q.empty()) return false;
    //     out = std::move(_q.front());
    //     _q.pop();
    //     return true;
    // }

    // // try pop (non-blocking)
    // std::optional<T> try_pop() {
    //     std::lock_guard<std::mutex> g(_mtx);
    //     if (_q.empty()) return std::nullopt;
    //     T out = std::move(_q.front());
    //     _q.pop();
    //     return out;
    // }

    // notify all waiting threads and mark queue as stopped
    // void stop_and_notify() {
    //     {
    //         std::lock_guard<std::mutex> g(_mtx);
    //         _stopped = true;
    //     }
    //     _cv.notify_all();
    // }


private:
    mutable std::mutex _mtx;
    std::condition_variable _cv;
    std::queue<T> _q;
    // std::queue<std::shared_ptr<T>> _q;
    bool _stopped{false};
};

//    thread-safe double-ended queue.
//    t is the element type (e.g. std::shared_ptr<Command>).
template<typename T>
class ConcurrentDeque {
public:
    ConcurrentDeque() : _stopped(false) {}
    ~ConcurrentDeque() { stop_and_notify(); }

    // push to back (normal priority)
    void push(T item) {
        {
            std::lock_guard<std::mutex> lk(_mtx);
            _dq.push_back(std::move(item));
        }
        _cv.notify_one();
    }

    // push to front (high priority)
    void push_front(T item) {
        {
            std::lock_guard<std::mutex> lk(_mtx);
            _dq.push_front(std::move(item));
        }
        _cv.notify_one();
    }

    //    blocking pop from front (wait until item or stopped)
    //    returns default-constructed T if stopped and queue empty.
    T wait_and_pop_front() {
        std::unique_lock<std::mutex> lk(_mtx);
        _cv.wait(lk, [this]() { return !_dq.empty() || _stopped; });
        if (_dq.empty()) return T();
        T out = std::move(_dq.front());
        _dq.pop_front();
        return out;
    }

    //    blocking pop from back (wait until item or stopped)
    T wait_and_pop_back() {
        std::unique_lock<std::mutex> lk(_mtx);
        _cv.wait(lk, [this]() { return !_dq.empty() || _stopped; });
        if (_dq.empty()) return T();
        T out = std::move(_dq.back());
        _dq.pop_back();
        return out;
    }

    //    non-blocking try-pop front
    bool try_pop_front(T& out) {
        std::lock_guard<std::mutex> lk(_mtx);
        if (_dq.empty()) return false;
        out = std::move(_dq.front());
        _dq.pop_front();
        return true;
    }

    bool try_pop_back(T& out) {
        std::lock_guard<std::mutex> lk(_mtx);
        if (_dq.empty()) return false;
        out = std::move(_dq.back());
        _dq.pop_back();
        return true;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lk(_mtx);
        return _dq.empty();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lk(_mtx);
        return _dq.size();
    }

    //    stop the queue and notify waiting threads. After stop, wait_and_pop returns default T.
    void stop_and_notify() {
        {
            std::lock_guard<std::mutex> lk(_mtx);
            _stopped = true;
        }
        _cv.notify_all();
    }

private:
    mutable std::mutex _mtx;
    std::condition_variable _cv;
    std::deque<T> _dq;
    bool _stopped;
};

/*
void producer(ConcurrentQueueUnique<Command>& q) {
    for (int i=0;i<3;++i) {
        auto cmd = std::make_unique<Command>();
        cmd->setPriority(10+i);
        cmd->addJustification("created by producer");
        q.push(std::move(cmd)); // queue now owns cmd
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
}

void consumer_spawn_workers(ConcurrentQueueUnique<Command>& q) {
    while (true) {
        auto cmd = q.wait_and_pop(); // takes ownership
        if (!cmd) break; // queue stopped & empty
        // we own cmd here. spawn a worker thread and move ownership into it.
        std::thread worker([c = std::move(cmd)]() mutable {
            // c is unique_ptr<Command> inside worker lambda
            std::cout << "Worker processing: " << c->toString() << std::endl;
            // do work...
            // when this lambda returns, c is destroyed -> Command freed
        });
        worker.detach();
    }
}
*/