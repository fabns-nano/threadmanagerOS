#include <grpcpp/grpcpp.h>
#include <iostream>
#include <fstream>

#include "grpc_receiver_thread.h"
#include <unistd.h> 


using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::Status;
using google::protobuf::Empty;


class GrpcReceiverThread::ControllerServiceImpl: public NamoComm::ControllerService::Service {
public:
    ControllerServiceImpl(ConcurrentDeque<std::shared_ptr<Command>>& q)
        : _q(q) {}

    //    example: NoOp: respond immediately with Empty
    Status NoOp(ServerContext* ctx, const Empty* req, Empty* resp) override {
        //    create an "empty" command? Usually NoOp might not create a command.
        //    we simply acknowledge.
        (void)ctx; (void)req; (void)resp;
        return Status::OK;
    }

    //    example: initController (create command from the incoming proto)
    Status initController(ServerContext* ctx,
                          const NamoComm::InitControllerRequest* req,
                          NamoComm::InitControllerResponse* resp) override {
        (void)ctx;
        // build a Command that contains this incoming proto
        auto cmd = Command::fromProto(*req, FW::Command::Origin::GRPC, /*priority=*/100);
        if (cmd) {
            _q.push(cmd);
        }
        // immediate ack: return updated response (echoing or fill fields as protocol expects)
        if (resp) resp->CopyFrom(*req); // minimal echo behavior
        return Status::OK;
    }

    // setOperationMode
    Status setOperationMode(ServerContext* ctx,
                            const NamoComm::SetOperationModeRequest* req,
                            NamoComm::SetOperationModeResponse* resp) override {
        (void)ctx;
        auto cmd = Command::fromProto(*req, FW::Command::Origin::GRPC, 90);
        if (cmd) _q.push(cmd);
        if (resp) resp->CopyFrom(*req);
        return Status::OK;
    }

    // setOperationTechnique
    Status setOperationTechnique(ServerContext* ctx,
                                 const NamoComm::SetOperationTechniqueRequest* req,
                                 NamoComm::SetOperationTechniqueResponse* resp) override {
        (void)ctx;
        auto cmd = Command::fromProto(*req, FW::Command::Origin::GRPC, 90);
        if (cmd) _q.push(cmd);
        if (resp) resp->CopyFrom(*req);
        return Status::OK;
    }

    // sendProtocolVersion (example)
    Status sendProtocolVersion(ServerContext* ctx,
                               const NamoComm::Version* req,
                               NamoComm::Version* resp) override {
        (void)ctx;
        auto cmd = Command::fromProto(*req, FW::Command::Origin::GRPC, 80);
        if (cmd) _q.push(cmd);
        if (resp) resp->CopyFrom(*req);
        return Status::OK;
    }

    // sendDeviceReport (fire-and-forget style)
    Status sendDeviceReport(ServerContext* ctx,
                            const NamoComm::DeviceReport* req,
                            Empty* resp) override {
        (void)ctx;
        auto cmd = Command::fromProto(*req, FW::Command::Origin::GRPC, 70);
        if (cmd) _q.push(cmd);
        (void)resp;
        return Status::OK;
    }

    //    add other ControllerService RPCs similarly: responseInitController,
    // responseOperationMode, etc. If they are response messages the controller sends
    // back, said we can ignore them.

private:
    ConcurrentDeque<std::shared_ptr<Command>>& _q;
};

class GrpcReceiverThread::ScanheadServiceImpl
    : public NamoComm::ScanheadService::Service {
public:
    ScanheadServiceImpl(ConcurrentDeque<std::shared_ptr<Command>>& q)
        : _q(q) {}

    // moveElement: Accept MoveElementRequest, create a Command, push it, return MoveElementResponse
    Status moveElement(ServerContext* ctx,
                       const NamoComm::MoveElementRequest* req,
                       NamoComm::MoveElementResponse* resp) override {
        (void)ctx;
        std::cout << "[GrpcReceiverThread] Received moveElement request" << std::endl;
        auto cmd = Command::fromProto(*req, FW::Command::Origin::GRPC, /*priority=*/120);
        if (cmd) {
            _q.push(cmd);
        }
        //    provide an immediate response (ack). Fill response.request with incoming request.
        if (resp) {
            resp->set_status(namoenums::kDoing);
            resp->mutable_request()->CopyFrom(*req);
        }
        return Status::OK;
    }

    // responseMoveElement is a "response" from controller — skip or just ack.
    Status responseMoveElement(ServerContext* ctx,
                               const NamoComm::MoveElementResponse* req,
                               Empty* resp) override {
        (void)ctx;
        std::cout << "[GrpcReceiverThread] Received moveElement reponse" << std::endl;

        //    optionally enqueue the response as command for auditing
        auto cmd = Command::fromProto(*req, FW::Command::Origin::GRPC, 50);
        if (cmd) _q.push(cmd);
        (void)resp;
        return Status::OK;
    }

    // setCalibrationValues, getCalibrationValues, sendStreamRawData, etc.
    Status setCalibrationValues(ServerContext* ctx,
                                const NamoComm::CalibrationValuesRequest* req,
                                NamoComm::CalibrationValuesResponse* resp) override {
        (void)ctx;
        auto cmd = Command::fromProto(*req, FW::Command::Origin::GRPC, 80);
        if (cmd) _q.push(cmd);
        if (resp) resp->CopyFrom(*req);
        return Status::OK;
    }

    // sendStreamRawData (if client streams raw data as a unary message)
    Status sendStreamRawData(ServerContext* ctx,
                             const NamoComm::StreamRawData* req,
                             Empty* resp) override {
        (void)ctx;
        auto cmd = Command::fromProto(*req, FW::Command::Origin::GRPC, 60);
        if (cmd) _q.push(cmd);
        (void)resp;
        return Status::OK;
    }

private:
    ConcurrentDeque<std::shared_ptr<Command>>& _q;
};

GrpcReceiverThread::GrpcReceiverThread(ConcurrentDeque<std::shared_ptr<Command>>& incomingQueue)
    : _incomingQueue(incomingQueue) {
    AsyncComponent::setThreadName("GrpcReceiverThread");
    _controllerSvc = std::make_unique<ControllerServiceImpl>(_incomingQueue);
    _scanheadSvc  = std::make_unique<ScanheadServiceImpl>(_incomingQueue);
}

GrpcReceiverThread::~GrpcReceiverThread() {
    stop();
    if (_readerThread.joinable()) _readerThread.join();
    if (_serverThread.joinable())  _serverThread.join();
}

bool GrpcReceiverThread::initialize() {
    std::cout << "[GrpcReceiverThread] GrpcReceiverThread::initialize() called" << std::endl;

    std::ifstream cfg("../include/grpc_server.cfg");
    std::string line, ip, port;
    while (std::getline(cfg, line)) {
        if (line.rfind("server_address=", 0) == 0) ip = line.substr(15);
        else if (line.rfind("server_port=", 0) == 0) port = line.substr(12);
    }
    char buffer[FILENAME_MAX]; 
    if (getcwd(buffer, sizeof(buffer)) != nullptr) {
        std::cout << "Current working directory: " << buffer << std::endl;
    } else {
        std::cerr << "Error getting current working directory." << std::endl;
    }

    if (ip.empty() || port.empty()) {
        std::cerr << "[GrpcReceiver] grpc_server.cfg missing, server_address/server_port undefied, path: "  << std::endl;
        throw std::runtime_error("[GrpcReceiver] Invalid gRPC server configuration");
        return false;
    }

    _address = ip + ":" + port;
    std::cout << "[GrpcReceiverThread] Connecting to " << _address << std::endl;

    // auto channel = grpc::CreateChannel(_address, grpc::InsecureChannelCredentials());
    // stub_ = NamoComm::CommandStream::NewStub(channel);

    //    set up and start the server -> Moved to run()

    //    serverBuilder builder;
    // builder.AddListeningPort(_address, grpc::InsecureServerCredentials());
    // //    register service implementations
    // builder.RegisterService(_controllerSvc.get());
    // builder.RegisterService(_scanheadSvc.get());

    // _server = builder.BuildAndStart();
    // if (!_server) {
    //     std::cerr << "[GrpcReceiverThread] Failed to start server on " << _address << std::endl;
    //     _server.reset();
    //     return;
    // }
    //  std::cout << "[GrpcReceiverThread] Listening on " << _address << std::endl;

    return true;
}

void GrpcReceiverThread::start() {
    std::cout << "[GrpcReceiverThread] GrpcReceiverThread::start() called" << std::endl;
    AsyncComponent::start();
}

void GrpcReceiverThread::run() {
    AsyncComponent::setRunning(true);
    std::cout << "[GrpcReceiverThread] GrpcReceiverThread::run() called" << std::endl;
    // _readerThread = std::thread(&GrpcReceiverThread::readerLoop, this);

    // put in readerThread the try-attempt to run the readerLoop instead
    // _readerThread = std::thread([this]() {
    _serverThread = std::thread([this]() {
        try {
            if(!_server) {
                _serverRunning.store(false);
                // _server->Wait();
                std::cout << "[GrpcReceiverThread] Server Running" << std::endl;
                while(AsyncComponent::isRunning() && !_serverRunning.load() && !_server) {
                    ServerBuilder builder;
                    builder.AddListeningPort(_address, grpc::InsecureServerCredentials());
                    builder.RegisterService(_controllerSvc.get());
                    builder.RegisterService(_scanheadSvc.get());

                    // start server
                    _server = builder.BuildAndStart();
                    if (!_server) {
                        std::cerr << "[GrpcReceiverThread] Failed to start server on " << _address << ". Retrying in 1s...\n";
                        _server.reset();
                        server_error_polling++;
                        if (server_error_polling >= max_polling) {
                            std::cerr << "[GrpcReceiverThread] Too many errors starting server. Exiting server loop.\n";
                            //    asyncComponent::setRunning(false);
                            _serverRunning.store(false);
                            throw std::runtime_error("[GrpcReceiverThread] Failed to start gRPC server after multiple attempts");
                            break;
                        }
                        std::this_thread::sleep_for(std::chrono::seconds(1));
                        continue;
                    }

                    if(_server){
                        std::cout << "[GrpcReceiverThread] Server started on " << _address << std::endl;
                        _serverRunning.store(true);
                        //    this blocks until Shutdown() is called or server stops
                        _server->Wait();
                        //    after Wait returns, server has stopped or shutdown was called.
                        _serverRunning.store(false);
                        _server.reset();
                        std::cout << "[GrpcReceiverThread] Server stopped.";
                    }
                } // while running
            }; // non blocking
            // this->readerLoop();
        } catch (const std::exception& ex) {
            // std::cerr << "[GrpcReceiverThread] Exception in GrpcReceiverThread::readerLoop(): " << ex.what() << std::endl;
            std::cerr << "[GrpcReceiverThread] Exception in _serverThread: " << ex.what() << std::endl;
        }
    });

    // implement _streamRunning for readerThread

    // //    run server_->Wait() in a separate thread so start() is non-blocking.
    // _serverThread = std::thread([this](){
    //     if (_server) _server->Wait();
    // });
}

void GrpcReceiverThread::stop() {
    std::cout<<"[GrpcReceiverThread] GrpcReceiverThread::stop() called" << std::endl;
    
    AsyncComponent::stop();
    // readerLoop will finish by checking _streamRunning
    _streamRunning.store(false);
    _cv.notify_all();
    
    if (_server) {
        //    initiate shutdown: stops accepting new calls and tries to finish existing
        _server->Shutdown();
        _serverRunning.store(false);
        //    optionally, can force cancel later: _server->Shutdown(std::chrono::system_clock::now());
        //    wait for Wait() to return
        // if (_serverThread.joinable()) _serverThread.join(); // only if _server is running in _serverThread(need to set this up in run())
        _server.reset();
        std::cout << "[GrpcReceiverThread] Server Shutdown complete" << std::endl;
    }
}

// void GrpcReceiverThread::readerLoop() {
//     if (!stub_) {
//         std::cerr << "[GrpcReceiver] stub not initialized, can't start stream." << std::endl;
//         return;
//     }

//     _streamRunning = true;
//    namoComm::Empty empty;
//     grpc::ClientContext ctx;

//     std::unique_ptr<grpc::ClientReader<NamoComm::GenericCommand>> reader(
//         stub_->StreamCommands(&ctx, empty)
//     );

//    namoComm::GenericCommand incoming;
//     while (_streamRunning && reader->Read(&incoming)) {
//         // construct a runtime Command from the proto message
//         //    command runtime = constructCommandFromProto(incoming);
//         // push into the global incoming queue
//         // _incomingQueue.push(std::move(runtime));
//         std::cout << "[GrpcReceiver] Received command: " << incoming.DebugString() << std::endl;
//     }

//     grpc::Status status = reader->Finish();
//     if (!status.ok()) {
//         std::cerr << "[GrpcReceiver] Stream finished with error: "
//                   << status.error_code() << " - " << status.error_message() << std::endl;
//     } else {
//         std::cout << "[GrpcReceiver] Stream finished normally." << std::endl;
//     }

//     _streamRunning = false;
// }

Command GrpcReceiverThread::constructCommandFromProto(const NamoComm::GenericCommand& proto) {
    
    //    this is the place to parse the GenericCommand and produce
    // a fully-populated Command object with proto_type, required devices, etc.

    //    command cmd = Command::fromGeneric(proto, FW::Commands::FW::Command::Origin::GRPC);

    //    example heuristic: if GenericCommand contains a serialized inner message (raw),
    // attempt to parse it into known message types and set the protoType accordingly.
    //    pseudo-code (must replace with actual field names and parsing):
    /*
    if (proto.has_raw()) {
        InitControllerRequest ic;
        if (ic.ParseFromString(proto.raw())) {
            cmd.setProtoType("InitControllerRequest");
            cmd.setRequiredDevices({});
            cmd.setPredecessorTypes({}); // none
            cmd.setPriority(100);
            return cmd;
        }
        OnOffDeviceRequest od;
        if (od.ParseFromString(proto.raw())) {
            cmd.setProtoType("OnOffDeviceRequest");
            cmd.setRequiredDevices({ deviceIdFrom(od.device()) });
            cmd.setPredecessorTypes({ "InitControllerRequest" });
            ...
        }
        // ... other types
    }
    */

    //    fallback: set a generic proto type based on payload_case
    // cmd.setExclusionGroup("default");
    // cmd.setPriority(50);

    // return cmd;
    // return
}

