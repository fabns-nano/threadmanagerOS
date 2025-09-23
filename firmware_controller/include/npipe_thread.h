#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <iostream>
#include <string>
#include <fstream>
#include <sys/stat.h>   // for mkfifo
#include <unistd.h>     // for access()
#include <sys/syscall.h>//    sYS_gettid

#include "async_component.h"
#include "command.h"
#include "concurrent_queues.h"

// #include "MoveElement.grpc.pb.h"

class NPipeThread : public AsyncComponent {
public:
    explicit NPipeThread(ConcurrentDeque<std::shared_ptr<Command>>& incomingQueue);
    ~NPipeThread();

    bool initialize() override;
    void stop();
    void run();
    void start();

    //    commands:
    // fabnsfw 

    //    simulated method to receive a figo command (e.g., from users' cmd)
    bool receiveCommand(const std::string& command);
    void parseCommand(const std::string& command);
    //    command getCommand() { return _commandQueue.front(); }

private:
    // std::queue<Commmand> _commandQueue;
    std::vector<std::string> _commandStrVet;
    ConcurrentDeque<std::shared_ptr<Command>>& _incomingQueue;
    std::mutex _queueMutex;
};
