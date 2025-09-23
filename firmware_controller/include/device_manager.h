#pragma once

#include <unordered_map>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <algorithm>
#include <chrono>
#include <iostream>

#include <memory>
#include <string>
#include <vector>

#include "command.h"

class Command;

struct DeviceLocks {
    // owns device names (for bookkeeping). Actual lock handles are implementation-dependent.
    std::vector<std::string> devices;
    bool ownsAll = false;
    DeviceLocks() = default;
    DeviceLocks(std::vector<std::string> d, bool owns): devices(std::move(d)), ownsAll(owns) {}
    virtual ~DeviceLocks() = default; // <-- make virtual so implementation can derive
    // ~DeviceLocks() { /* implement release inside concrete DeviceManager */ }
};

class DeviceManager {
public:
    DeviceManager();
    ~DeviceManager();

    using DeviceLocksPtr = std::unique_ptr<DeviceLocks>;
    using ExecHandler = std::function<bool(const std::shared_ptr<Command>&)>;


    void registerDevice(const std::string& deviceId, ExecHandler handler);

    DeviceLocksPtr tryLockDevices(const std::vector<std::string>& deviceIds,
                                  std::chrono::milliseconds timeout);

    bool executeCommandOnDevices(const std::shared_ptr<Command>& cmd);

private:
    struct Entry {
        ExecHandler handler;
        bool locked = false;
    };

    //    concrete DeviceLocks that releases locks in destructor
    struct ConcreteLocks : public DeviceLocks {
        ConcreteLocks(std::vector<std::string> d, bool owns, DeviceManager* manager)
            : DeviceLocks(std::move(d), owns), owner(manager) {}
        ~ConcreteLocks() override;
        DeviceManager* owner = nullptr;
    };

    // releases specified device locks (used by ConcreteLocks dtor)
    void releaseLocks(const std::vector<std::string>& deviceIds);

    std::mutex _mtx;
    std::condition_variable _cv;
    std::unordered_map<std::string, Entry> _devices;
};
