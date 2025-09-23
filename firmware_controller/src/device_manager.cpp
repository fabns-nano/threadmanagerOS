#include "device_manager.h"


DeviceManager::DeviceManager() = default;

DeviceManager::~DeviceManager() {
    //    ensure all locks released (for safety)
    std::unique_lock<std::mutex> lk(_mtx);
    for (auto &kv : _devices) kv.second.locked = false;
    _cv.notify_all();
}

void DeviceManager::registerDevice(const std::string& deviceId, ExecHandler handler) {
    std::unique_lock<std::mutex> lk(_mtx);
    auto it = _devices.find(deviceId);
    if (it == _devices.end()) {
        Entry e;
        e.handler = std::move(handler);
        e.locked = false;
        _devices.emplace(deviceId, std::move(e));
    } else {
        it->second.handler = std::move(handler);
    }
}

//    rAII destructor: release locks
DeviceManager::ConcreteLocks::~ConcreteLocks() {
    if (owner && !devices.empty()) {
        owner->releaseLocks(devices);
    }
}

void DeviceManager::releaseLocks(const std::vector<std::string>& deviceIds) {
    std::unique_lock<std::mutex> lk(_mtx);
    for (const auto &id : deviceIds) {
        auto it = _devices.find(id);
        if (it != _devices.end()) {
            it->second.locked = false;
        } else {
            // unknown device: ignore
        }
    }
    lk.unlock();
    _cv.notify_all();
}

//    attempt to lock all deviceIds within the timeout. Simple algorithm:
//  - sort deviceIds to have deterministic order
//  - try to take the global _mtx and mark entries locked when available
//  - if any required device is locked, release acquired ones and wait/ retry until timeout
DeviceManager::DeviceLocksPtr DeviceManager::tryLockDevices(const std::vector<std::string>& deviceIds,
                                                                std::chrono::milliseconds timeout) {
    if (deviceIds.empty()) {
        // trivially succeed: no locks required
        return std::make_unique<ConcreteLocks>(std::vector<std::string>{}, true, this);
    }

    std::vector<std::string> ordered = deviceIds;
    std::sort(ordered.begin(), ordered.end());
    auto deadline = std::chrono::steady_clock::now() + timeout;
    std::unique_lock<std::mutex> lk(_mtx);

    while (true) {
        bool allFree = true;
        //    ensure all devices exist in registry
        for (const auto &id : ordered) {
            if (_devices.find(id) == _devices.end()) {
                // unknown device — cannot lock
                return nullptr;
            }
        }

        //    check if any is locked
        for (const auto &id : ordered) {
            if (_devices[id].locked) { allFree = false; break; }
        }

        if (allFree) {
            // acquire (mark as locked)
            for (const auto &id : ordered) _devices[id].locked = true;
            //    return locks RAII object tied to this manager
            return std::make_unique<ConcreteLocks>(ordered, true, this);
        }

        //    not all free — wait until someone releases, with timeout
        if (std::chrono::steady_clock::now() >= deadline) {
            // timed out
            return nullptr;
        }
        // wait for a small period (or until notified)
        auto rem = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
        if (rem <= std::chrono::milliseconds{0}) return nullptr;
        _cv.wait_for(lk, std::min(rem, std::chrono::milliseconds(50)));
    }
}

//    execute command by looking up registered handlers for required devices (or a primary device).
//    behavior: try to run the handler for the first registered device in requiredDevices.
//    if no requiredDevices or no handler found, returns false.
bool DeviceManager::executeCommandOnDevices(const std::shared_ptr<Command>& cmd) {
    if (!cmd) return false;
    auto reqDevices = cmd->requiredDevices(); // assumes Command::requiredDevices() exists and returns set<string>
    if (reqDevices.empty()) {
        //    fallback: maybe command's proto_type names target a single device id; can extend this lookup.
        std::cerr << "[DeviceManager] executeCommandOnDevices: cmd has no required devices\n";
        return false;
    }

    // choose first device that has a handler registered
    std::string chosen;
    DeviceManager::ExecHandler handler = nullptr;
    {
        std::unique_lock<std::mutex> lk(_mtx);
        for (const auto &d : reqDevices) {
            auto it = _devices.find(d);
            if (it != _devices.end() && it->second.handler) {
                chosen = d;
                handler = it->second.handler;
                break;
            }
        }
    }

    if (!handler) {
        std::cerr << "[DeviceManager] No handler registered for any of required devices\n";
        return false;
    }

    // call handler (handler should be thread-safe and expect that locks were obtained by caller)
    try {
        return handler(cmd);
    } catch (const std::exception &ex) {
        std::cerr << "[DeviceManager] handler exception: " << ex.what() << std::endl;
        return false;
    } catch (...) {
        std::cerr << "[DeviceManager] handler unknown exception\n";
        return false;
    }
}
