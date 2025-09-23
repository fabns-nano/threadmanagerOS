#pragma once

#include <iostream>

// gRPC and protobuf
#include <google/protobuf/empty.pb.h>
#include <google/protobuf/timestamp.pb.h>
#include <grpcpp/grpcpp.h>


#include "namoenumerations.grpc.pb.h"
#include "ControllerServices.grpc.pb.h"
#include "ScanheadServices.grpc.pb.h"


#include "async_component.h"
#include "command.h"
#include "concurrent_queues.h"

// #include "grpc_serviceImpl.h"

#include "Generic.grpc.pb.h" // generated protobuf header (NamoComm definitions)

// forward declare grpc types
namespace grpc { class ClientContext; template<typename T> class ClientReader; }

using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::Status;
using google::protobuf::Empty;

class GrpcReceiverThread : AsyncComponent {
public:
    // accept reference to the system-wide incoming command queue
    explicit GrpcReceiverThread(ConcurrentDeque<std::shared_ptr<Command>>& incomingQueue);
    ~GrpcReceiverThread();

    bool initialize() override; // sets address, stub, etc.
    void run() override;        // run loop (optional)
    void start();
    void stop();       // stop the thread and the reader loop

    //    for unit tests may want to expose tryPopRequest but now not needed
private:
    void readerLoop();
    Command constructCommandFromProto(const NamoComm::GenericCommand& proto);

private:
    // queue reference where this receiver will push created Command objects
    ConcurrentDeque<std::shared_ptr<Command>>& _incomingQueue;

    std::thread _readerThread;
    std::atomic<bool> _streamRunning{false};
    
    std::thread _serverThread;
    std::unique_ptr<grpc::Server> _server;
    int server_error_polling = 0;
    const int max_polling = 5;
    std::atomic<bool> _serverRunning{false};
    
    // grpc stub pointer
    std::unique_ptr<NamoComm::CommandStream::Stub> stub_;
    std::condition_variable _cv;
    std::string _address;

    //    implementations
    class ControllerServiceImpl;
    class ScanheadServiceImpl;
    std::unique_ptr<ControllerServiceImpl> _controllerSvc;
    std::unique_ptr<ScanheadServiceImpl> _scanheadSvc;

};
