#pragma once

#include <mutex>
#include <queue>
#include <thread>
#include <atomic>
#include <memory>
#include <iostream>
#include <fstream>

#include <grpcpp/grpcpp.h>

#include "async_component.h"
// #include "generic_command.pb.h"
#include "Generic.grpc.pb.h"
// #include "generic_command.grpc.pb.h"

class GrpcTransmitterThread : public AsyncComponent {
public:
    GrpcTransmitterThread();
    ~GrpcTransmitterThread();

    bool initialize() override;
    void stop();
    void run();

    //    enqueue a GenericCommand to be sent by the transmitter thread.
    void sendRequest(const NamoComm::GenericCommand& req);

    //    non-blocking attempt to pop a locally queued message (optional helper).
    bool tryPopLocal(NamoComm::GenericCommand& out);

private:
    void senderLoop();

    std::string address;
    std::unique_ptr<NamoComm::CommandStream::Stub> stub_;

    std::thread _senderThread;
    std::atomic<bool> _sending{false};

    std::mutex _queueMutex;
    std::queue<NamoComm::GenericCommand> _sendQueue;
};
