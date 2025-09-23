#include <iostream>

#include "communication_thread.h"
// #include "grpc_transmitter_thread.h" 

CommunicationThread::CommunicationThread(ConcurrentDeque<std::shared_ptr<Command>>& incoming, ConcurrentDeque<std::shared_ptr<Command>>& outgoing)
    : _incoming(incoming), _outgoing(outgoing)
{
    AsyncComponent::setThreadName((char*)"CommunicationThread");
    // create protocol threads and pass references to the shared incoming queue
    //    note: GrpcReceiverThread ctor was modified to accept a queue reference (see its header).
    _grpcReceiver = std::make_unique<GrpcReceiverThread>(std::ref(_incoming));
    _npipe        = std::make_unique<NPipeThread>(std::ref(_incoming));
    // _grpcTransmitter = std::make_unique<GrpcTransmitterThread>(std::ref(_outgoing));
}

CommunicationThread::~CommunicationThread() {
    stop();
    AsyncComponent::stop();
}

bool CommunicationThread::initialize() {
    std::cout << "[CommunicationThread] CommunicationThread::initialize() called" << std::endl;
    try{
        if(!_grpcReceiver->initialize()){
            return false;
        }
        if(!_npipe->initialize()){
            return false;
        }
    } catch(const std::exception& ex) {
        std::cerr << "[CommunicationThread] CommunicationThread::initialize() Exception: " << ex.what() << std::endl;
        return false;
    }
    // _grpcTransmitter->initialize();
    return true;
}

void CommunicationThread::start() {
    //    asyncComponent::start(); // we dont have a run loop here to be run in another thread

    if(_started.exchange(true)) return; // already started
    _started = true;
    std::cout << "[CommunicationThread] " << _threadName << "::start() called" << std::endl;
    // _thread = std::thread([this]() {
    try
    {
        _npipe->start();
        _grpcReceiver->start();
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
    }
    
}

void CommunicationThread::run() {
    // start receiver (its initialize() must be called before run)
    AsyncComponent::setRunning(true);
    _grpcReceiver->run(); // assuming AsyncComponent style; if not, spawn a thread manually inside GrpcReceiverThread // non blocking
    _npipe -> run();
    // start optional transmitter similarly
    // _grpcTransmitter->initialize();
    // _grpcTransmitter->start();

    // communication manager loop (optional): can manage outgoing queue -> transmitter
    _thread = std::thread([this](){ mainLoop(); });
}

void CommunicationThread::stop() {
    if (!AsyncComponent::isRunning()) {
        std::cout << "[CommunicationThread] CommunicationThread::stop() called but not running" << std::endl;
        return;
    }

    std::cout << "[CommunicationThread] CommunicationThread::stop() called" << std::endl;
    // stop receiver/transmitter
    if (_grpcReceiver) {
        _grpcReceiver->stop();
        //    if GrpcReceiverThread has an internal thread join behavior, it's handled there.
    }
    if (_grpcTransmitter) {
        _grpcTransmitter->stop();
    }
    if (_npipe) {
        _npipe->stop();
    }

    // notify queues so they unblock waits
    _incoming.stop_and_notify();
    _outgoing.stop_and_notify();
}

ConcurrentDeque<std::shared_ptr<Command>>& CommunicationThread::incomingQueue() {
    return _incoming;
}

void CommunicationThread::sendCommand(const Command& cmd) {
    // called by Commander when it wants to transmit a command to PC
    // _outgoing.push(cmd);
}

void CommunicationThread::setTransmitCallback(std::function<void(const Command&)> cb) {
    _transmitCb = std::move(cb);
}

void CommunicationThread::mainLoop() {
    // simple loop: pop outgoing commands and deliver them to the transmitter (or callback).
    while (AsyncComponent::isRunning()) {
        // whenever we have an update, and only when its updated(not periodically), in _incoming deque log it(output contents)
        std::shared_ptr<Command> cmd = _incoming.wait_and_pop_front();
        // wait_and_pop returns default-constructed Command if queue stopped & empty
        // std::shared_ptr<Command> cmd = _outgoing.wait_and_pop();
        // if default (no id and running false) -> break
        std::cout << "[CommThread] mainLoop popped command: " << (cmd ? cmd->toString() : "<null>") << std::endl;
        if (!AsyncComponent::isRunning() && !cmd) break;
        // if (_transmitCb) {
        //     _transmitCb(cmd);
        // } else if (_grpcTransmitter) {
        //     // forward to grpc transmitter (not implemented in this snippet)
        //     // _grpcTransmitter->enqueue(cmd);
        // } else {
        //     std::cerr << "[CommThread] No transmitter available, dropping command: " << cmd.toString() << std::endl;
        // }
    }
}