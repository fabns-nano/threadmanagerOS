#pragma once

#include <atomic>
#include <condition_variable>
#include <thread>

class AsyncComponent {
public:
    char* _threadName;

    AsyncComponent();
    ~AsyncComponent();

    //    initialize resources (queues, hardware, etc.)
    virtual bool initialize() = 0; // pure virtual

    // //    the main loop executed in the spawned thread
    virtual void run() = 0; // pls implement an override

    //    signal the thread to stop
    void stop();

    //    start the thread
    void start();

    //    wait for thread to finish
    void join();

    void setThreadName(const char* name) {
        _threadName = const_cast<char*>(name);
    }

    std::thread::id get_id(){
        return _thread.get_id();
    }

    std::thread::id getThreadId() const { return _thread.get_id(); }
    const char* getThreadName() const { return _threadName; }

    // only modify _running _started through get-setters
    void setRunning(bool val) { _running.store(val, std::memory_order_release); }
    void setStarted(bool val) { _started.store(val, std::memory_order_release); }
    bool isRunning() const { return _running.load(std::memory_order_acquire); }
    bool isStarted() const { return _started.load(std::memory_order_acquire); }

    
protected:
    std::atomic<bool> _started;
    std::atomic<bool> _running;
    std::thread _thread;
    std::condition_variable _cv;
};
