#include "async_component.h"
#include <unistd.h>     // getpid(), gettid()
#include <sys/syscall.h>// SYS_gettid
#include <pthread.h>    // for pthread_setname_np
#include <sys/prctl.h>  // for prctl, PR_SET_NAME
#include <iostream>

AsyncComponent::AsyncComponent()
    : _running(false), _started(false)
{
    _threadName = const_cast<char*>("AsyncComponent");
}

AsyncComponent::~AsyncComponent() {
    _started = false;
    stop();
    join();
}

void AsyncComponent::start() {
    if(AsyncComponent::isStarted()){
        std::cout << "[AsyncComponent] " << _threadName << "::start() called but already started" << std::endl;
        return;
    }
    AsyncComponent::setStarted(true);
    std::cout << "[AsyncComponent] " << _threadName << "::start() called" << std::endl;
    _thread = std::thread([this]() {
        try {
            AsyncComponent::setRunning(true);
            std::cout << "[AsyncComponent] Calling " << _threadName << "::run()" << std::endl;
            this->run(); // user-implemented run() must SET AsyncComponent::setRunning(true), and false when stopping
        } catch (const std::exception& ex) {
            std::cerr << "[AsyncComponent] In: " << _threadName << "::run() Exception: " << ex.what() << std::endl;
            _started = false;
        }
    });
}

void AsyncComponent::stop() {
    AsyncComponent::setRunning(false); // user-implemented stop() must set this when exiting
    AsyncComponent::setStarted(false);
    std::cout << "[AsyncComponent] " << _threadName << "::stop() called" << std::endl;
    _thread = std::thread(); // reset thread object
    _cv.notify_all();
}

void AsyncComponent::join() {
    std::cout << "[AsyncComponent] " << _threadName << "::join() called" << std::endl;
    if (_thread.joinable()) {
        _thread.join();
    }
}
