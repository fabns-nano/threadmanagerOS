#include "grpc_transmitter_thread.h"

GrpcTransmitterThread::GrpcTransmitterThread() {
    AsyncComponent::setThreadName((char*)"Grpc_Transmitter_Thread");
}

GrpcTransmitterThread::~GrpcTransmitterThread() {
    stop();
}

bool GrpcTransmitterThread::initialize() {
    std::cout << "[GrpcTransmitter] GrpcTransmitterThread::initialize() called" << std::endl;

    // adjust path as need; this matches earlier transmitter example
    std::ifstream cfg("grpc_client.cfg");
    std::string line, ip, port;
    while (std::getline(cfg, line)) {
        if (line.rfind("server_address=", 0) == 0) ip = line.substr(15);
        else if (line.rfind("server_port=", 0) == 0) port = line.substr(12);
    }

    if (ip.empty() || port.empty()) {
        std::cerr << "[GrpcTransmitter] grpc_client.cfg missing server_address/server_port" << std::endl;
        return false;
    }

    address = ip + ":" + port;
    std::cout << "[GrpcTransmitter] will send to " << address << std::endl;

    auto channel = grpc::CreateChannel(address, grpc::InsecureChannelCredentials());
    stub_ = NamoComm::CommandStream::NewStub(channel);

    return true;
}

void GrpcTransmitterThread::run() {
    _sending = true;
    std::cout << "[GrpcTransmitter] run loop started." << std::endl;

    //    start the actual sender worker thread that processes the queue
    _senderThread = std::thread(&GrpcTransmitterThread::senderLoop, this);

    //    keep the run() method alive until AsyncComponent stops the thread.
    //    no busy-waiting or sleep with chrono used here; the senderLoop does the work.
    while (AsyncComponent::isRunning()) {
        //    idle: just yield control to allow stop() to set _running = false.
        std::unique_lock<std::mutex> lock(_queueMutex);
        //    wait until either stopping or queue has new items. This keeps run() responsive to stop().
        _cv.wait(lock, [&]() { return !AsyncComponent::isRunning() || !_sendQueue.empty(); });
        //    loop continues; senderLoop is the real worker.
    }

    //    shutdown: ensure senderLoop exits and join the thread
    _sending = false;
    _cv.notify_all();
    if (_senderThread.joinable()) _senderThread.join();

    std::cout << "[GrpcTransmitter] run loop exiting." << std::endl;
}

void GrpcTransmitterThread::stop() {
    std::cout << "[GrpcTransmitterThread] GrpcTransmitterThread::stop() called" << std::endl;
    if (_senderThread.joinable()) _senderThread.join();
    _sending = false;
    AsyncComponent::stop();
}

void GrpcTransmitterThread::senderLoop() {
    if (!stub_) {
        std::cerr << "[GrpcTransmitter] stub not initialized, sender loop will not run." << std::endl;
        return;
    }

    while (_sending) {
        NamoComm::GenericCommand toSend;

        //    wait until there is something to send or we are asked to stop
        {
            std::unique_lock<std::mutex> lock(_queueMutex);
            _cv.wait(lock, [&]() { return !_sendQueue.empty() || !_sending; });

            if (!_sending && _sendQueue.empty()) {
                break; // shutting down and nothing left to send
            }

            if (_sendQueue.empty()) {
                continue; // spurious wake or stopping condition
            }

            toSend = _sendQueue.front();
            _sendQueue.pop();
        }

        //    perform unary RPC: SendCommand(GenericCommand) returns Empty
        grpc::ClientContext ctx;
        NamoComm::Empty reply;
        grpc::Status status = stub_->SendCommand(&ctx, toSend, &reply);

        if (!status.ok()) {
            std::cout << "[GrpcTransmitter] Sent command id=" << toSend.command_id() << std::endl;
        } else {
            std::cerr << "[GrpcTransmitter] RPC failed sending command id="
                      << toSend.command_id() << ": "
                      << status.error_code() << " - " << status.error_message() << std::endl;

            //    policy: drop failed message after logging. If prefer retries, implement them here.
        }
    }

    std::cout << "[GrpcTransmitter] senderLoop exiting." << std::endl;
}
void GrpcTransmitterThread::sendRequest(const NamoComm::GenericCommand& req) {
    {
        std::lock_guard<std::mutex> lock(_queueMutex);
        _sendQueue.push(req);
    }
    _cv.notify_one();
}

bool GrpcTransmitterThread::tryPopLocal(NamoComm::GenericCommand& out) {
    std::lock_guard<std::mutex> lock(_queueMutex);
    if (_sendQueue.empty()) return false;
    out = _sendQueue.front();
    _sendQueue.pop();
    return true;
}