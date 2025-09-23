#pragma once

#include <memory>
#include <thread>
#include <atomic>
#include <vector>
#include <functional>

#include "grpc_receiver_thread.h"
#include "grpc_transmitter_thread.h"

#include "npipe_thread.h"

#include "concurrent_queues.h"
#include "command.h"

// forward-declare GrpcReceiverThread / GrpcTransmitterThread classes
// class GrpcReceiverThread;
// class GrpcTransmitterThread;

// using CommandPtr = std::shared_ptr<Command>;
// using CommandQueue = ConcurrentDeque<CommandPtr>;

class CommunicationThread : public AsyncComponent {
public:
    CommunicationThread(ConcurrentDeque<std::shared_ptr<Command>>& incoming, ConcurrentDeque<std::shared_ptr<Command>>& outgoing);
    ~CommunicationThread();

    //    start/stop lifecycle
    bool initialize() override;
    void run() override;
    void start();
    void stop();

    //    access to the Command queue (for Commander to read commands)
    ConcurrentDeque<std::shared_ptr<Command>>& incomingQueue();

    //    enqueue a command to be sent to the PC via grpc (used by Commander)
    void sendCommand(const Command& cmd);

    //    optionally register transmitter callback (for unit tests or other protocols)
    void setTransmitCallback(std::function<void(const Command&)> cb);

private:
    void mainLoop();

private:
    ConcurrentDeque<std::shared_ptr<Command>>& _incoming;
    ConcurrentDeque<std::shared_ptr<Command>>& _outgoing;
    //    concurrentDeque& _incoming;
    //    concurrentDeque& _outgoing;
    //    concurrentDeque<std::shared_ptr<Command>> _incoming;  // commands created by receivers (e.g. grpc receiver)
    //    concurrentDeque<std::shared_ptr<Command>> _outgoing;  // commands that should be transmitted (to PC)

    std::unique_ptr<GrpcReceiverThread> _grpcReceiver;
    std::unique_ptr<GrpcTransmitterThread> _grpcTransmitter; // optional
    std::unique_ptr<NPipeThread> _npipe; // optional

    std::thread _thread;

    // simple transmitter callback (if don't want to instantiate transmitter)
    std::function<void(const Command&)> _transmitCb;
};
