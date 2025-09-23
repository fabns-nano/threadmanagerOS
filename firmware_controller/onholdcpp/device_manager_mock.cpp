#include "device_manager.h"
#include <thread>
#include <iostream>
#include <chrono>
#include "command.h" // adjust path if needed

class MockDeviceManager : public DeviceManager {
public:
    DeviceLocksPtr tryLockDevices(const std::vector<std::string>& deviceIds,
                                  std::chrono::milliseconds /*timeout*/) override {
        //    immediately succeed and return lock holder
        return std::make_unique<DeviceLocks>(deviceIds, true);
    }

    bool executeCommandOnDevices(const std::shared_ptr<Command>& cmd) override {
        //    simulate doing work on devices for 100ms
        std::cout << "[MockDeviceManager] executing command " << cmd->toString() << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        //    succeed for testing
        return true;
    }
};

// factory function (optional)
std::shared_ptr<DeviceManager> makeMockDeviceManager() {
    return std::make_shared<MockDeviceManager>();
}
