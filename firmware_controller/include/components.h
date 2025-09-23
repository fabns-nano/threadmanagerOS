#pragma once

#include <iostream>
#include "async_component.h"
// #include "npipe_thread.h"
#include "communication_thread.h"
#include "concurrent_queues.h"
// #include "grpc_receiver_thread.h"
// #include "grpc_transmitter_thread.h"
// #include "graph.h"
// #include "tree.h"
#include "commander.h"
#include "device_manager.h"
#include "pico_motor_driver.h"
#include "MoveElement.grpc.pb.h"
#include "MoveElement.pb.h"


// class GrpcReceiverThread;
// class GrpcTransmitterThread;
// class NPipeThread;
// class CommunicationThread;

class Components {
public:
	// using CommandPtr = std::shared_ptr<Command>;
	// using QueueType  = ConcurrentDeque<CommandPtr>;
    
    explicit Components();
    ~Components();

    // no duplicates allowed
    Components(const Components&) = delete;
    Components& operator=(const Components&) = delete;

    // helpers
    bool initializeAll();
    void startAll();
    void stopAll();
    void joinAll();

    // getters
    // std::shared_ptr<GrpcReceiverThread> getGrpcServer() const noexcept { return _grpc; }
    // std::shared_ptr<CommunicationThread> getCommunicationThread() const noexcept { return _comm; }
    // std::shared_ptr<Commander> getCommander() const noexcept { return _commander; }
    // std::shared_ptr<DeviceManager> getDeviceManager() const noexcept { return _devices; }
    // std::shared_ptr<ThreadPool> getWorkerPool() const noexcept { return _workerPool; }
    // std::shared_ptr<TreeExecutionExecution> getTreeExecutionExecution() const noexcept { return _treeExecution; }
    // return the address of components and dont transfer ownership
    // std::vector<std::shared_ptr<AsyncComponent>> getAllComponents() const noexcept { return _components; }
    const std::vector<std::shared_ptr<AsyncComponent>>& getAllComponents() const noexcept { return _components; }
    // queues
    ConcurrentDeque<std::shared_ptr<Command>>& incomingQueue() noexcept { return *_incoming; }
    ConcurrentDeque<std::shared_ptr<Command>>& outgoingQueue() noexcept { return *_outgoing; }
private:
    void buildQueues();
    void buildDriversAndDevices();
    void buildComponentsList();
private:
    // core shared resources
    std::unique_ptr<ConcurrentDeque<std::shared_ptr<Command>>> _incoming;
    std::unique_ptr<ConcurrentDeque<std::shared_ptr<Command>>> _outgoing;

    // drivers and devices
    // std::vector<std::shared_ptr<Driver>> _drivers;
    // std::vector<std::shared_ptr<Device>> _deviceList;
    // std::shared_ptr<DeviceManager> _devices;

    // components owned
    std::shared_ptr<ThreadPool> _workerPool;
    std::shared_ptr<DeviceManager> _deviceManager;
    // std::shared_ptr<Drivers> _drivers;
    std::shared_ptr<CommunicationThread> _comm;
    std::shared_ptr<Commander> _commander;

    // generic list of AsyncComponents
    std::vector<std::shared_ptr<AsyncComponent>> _components;
};
