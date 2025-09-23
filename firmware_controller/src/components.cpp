#include "components.h"

Components::Components() {
    //builds
    try{
        buildQueues();
        buildDriversAndDevices();
        // _comm = std::make_shared<CommunicationThread>(*_incoming, *_outgoing);
        // _commander = std::make_shared<Commander>(*_incoming, *_outgoing, *_deviceManager, *_workerPool);
        buildComponentsList();
    } catch (const std::exception& e) {
        std::cerr << "[Components] Exception during construction: " << e.what() << std::endl;
        throw;
    }

    std::cout << "[Components] Constructed" << std::endl;
}

Components::~Components() {
    try{
        stopAll();
        joinAll();
    } catch (const std::exception& e) {
        std::cerr << "[Components] Exception during destruction: " << e.what() << std::endl;
        // throw;
    }
        std::cout << "[Components] Destructed" << std::endl;
}


void Components::buildQueues() {
    _incoming = std::make_unique<ConcurrentDeque<std::shared_ptr<Command>>>();
    _outgoing = std::make_unique<ConcurrentDeque<std::shared_ptr<Command>>>();
}


void Components::buildDriversAndDevices() {
    _deviceManager = std::make_shared<DeviceManager>();

    // buildThreadPool
    size_t pool_size = std::max<size_t>(1, static_cast<size_t>(std::thread::hardware_concurrency()));
    _workerPool = std::make_shared<ThreadPool>(pool_size);

    //    build comm & commander; note constructors expect shared_ptr<DeviceManager>, shared_ptr<ThreadPool>
    _comm = std::make_shared<CommunicationThread>(*_incoming, *_outgoing);
    _commander = std::make_shared<Commander>(*_incoming, *_outgoing, _deviceManager, _workerPool);

    //    create driver (use actual PicoMotorDriver ctor)
    auto picoDriver = std::make_shared<PicoMotorDriver>(/*gpio_DIR=*/10, /*gpio_CLK=*/11, /*gpio_EN=*/12, /*gpio_FAULT=*/13);

    //    register device and handler. Handler parses MoveElementRequest and uses driver to move.
    _deviceManager->registerDevice("kScanHeadCoarseDriveZ",
        [picoDriver](const std::shared_ptr<Command>& cmd) -> bool {
            //    example extraction patterns: adjust to match Command implementation.

            //    option A: Command stores a shared_ptr<google::protobuf::Message> (preferred)
            // auto payloadPtr = cmd->payloadMessagePtr(); // <- *your* API
            // if (payloadPtr) {
            //     if (auto me = dynamic_cast<const NamoComm::MoveElementRequest*>(payloadPtr.get())) {
            //         // use me->axes() and me->speed() etc
            //     }
            // }

            //    option B: Command stores serialized payload string and a proto_type() -> parse manually
            if (cmd->protoType() != "MoveElementRequest") return false;

            NamoComm::MoveElementRequest req;
            //    suppose Command offers string rawPayload() with serialized proto
            // bool ok = req.ParseFromString(cmd->rawPayload());
            //    alternatively: if stored the proto pointer inside Command, use that instead
            bool ok = false;
            //    try to parse from a raw buffer if available:
            try {
                //    if Command provides a method to extract serialized payload:
                std::string raw;
                // try calling a method Command might implement:
                // raw = cmd->rawPayload(); // <<--- change to actual API
                if (!raw.empty()) {
                    ok = req.ParseFromString(raw);
                }
            } catch (...) { ok = false; }

            if (!ok) {
                //    if Command stores a google::protobuf::Message pointer:
                // auto protoPtr = cmd->getProtoMessage(); // change to API
                // if (protoPtr) {
                //     if (auto me = dynamic_cast<const NamoComm::MoveElementRequest*>(protoPtr.get())) {
                //         req = *me;
                //         ok = true;
                //     }
                // }

                //    if nothing works, fail:
                if (!ok) {
                    std::cerr << "[Device handler] Could not extract MoveElementRequest from Command\n";
                    return false;
                }
            }

            //    now `req` is ready — extract values and call picoDriver accordingly:
            auto axes = req.axes(); // proto message Point3D
            double speed = req.speed();
            //    example: interpret axes.z as steps delta and speed as speed
            int steps = static_cast<int>(std::abs(axes.z()));
            if (axes.z() < 0) picoDriver->setDirection(StepperMotor::Direction::kAnticlockwise);
            else picoDriver->setDirection(StepperMotor::Direction::kClockwise);
            picoDriver->setSpeed(static_cast<float>(speed));
            picoDriver->steps(steps);

            //    if the above driver operations succeed return true
            return true;
        }
    );
}

void Components::buildComponentsList() {
    // create top-level runtime components and keep pointer to them and to _components vector
    // constructor signatures **must** match the ones used here
    _components.clear();
    _components.push_back(std::static_pointer_cast<AsyncComponent>(_comm)); // somehow cast this back as asyncomp
    _components.push_back(std::static_pointer_cast<AsyncComponent>(_commander));
    // _components.push_back(std::static_pointer_cast<AsyncComponent>(_workerPool));
    // _components.push_back(std::static_pointer_cast<AsyncComponent>(_devices));
    // _components.push_back(std::static_pointer_cast<AsyncComponent>(_drivers));
}

bool Components::initializeAll() {
    std::cout << "[Components] initializeAll()" << std::endl;
    for (auto &c : _components) {
        if (!c) {std::cout << "[Components] auto &c : _components fail" << std::endl;continue;}
        try {
            std::cout << "[Components] initialize " << c->getThreadName() << std::endl;
            if(!c->initialize()){
                return false; // init error
            }
        } catch (const std::exception& e) {
            std::cerr << "[Components] initialize exception " << c->getThreadName() << ": " << e.what() << std::endl;
            return false;
        }
    }
    return true;
}

void Components::startAll() {
    std::cout << "[Components] startAll()" << std::endl;
    for (auto &c : _components) {
        if (!c) continue;
        try {
            std::cout << "[Components] starting " << c->getThreadName() << std::endl;
            c->start();
        } catch (const std::exception& e) {
            std::cerr << "[Components] start exception " << c->getThreadName() << ": " << e.what() << std::endl;
        }
    }
}

void Components::stopAll() {
    std::cout << "[Components] stopAll()" << std::endl;
    //    stop in reverse order (commander first so it stops consuming)
    for (auto it = _components.rbegin(); it != _components.rend(); ++it) {
        auto &c = *it;
        if (!c) continue;
        try {
            std::cout << "[Components] stopping " << c->getThreadName() << std::endl;
            c->stop();
        } catch (const std::exception& e) {
            std::cerr << "[Components] stop exception " << c->getThreadName() << ": " << e.what() << std::endl;
        }
    }
    //    also notify queues so waiting threads unblock
    // if (_incoming) _incoming->stop_and_notify(); //btw implement stop_and_notify in ConcurrentDeque
    // if (_outgoing) _outgoing->stop_and_notify();

    // shutdown worker pool gracefully
    // if (_workerPool) _workerPool->shutdown();
}

void Components::joinAll() {
    std::cout << "[Components] joinAll()" << std::endl;
    for (auto &c : _components) {
        if (!c) continue;
        try {
            std::cout << "[Components] joining " << c->getThreadName() << std::endl;
            c->join();
        } catch (const std::exception& e) {
            std::cerr << "[Components] join exception " << c->getThreadName() << ": " << e.what() << std::endl;
        }
    }
    // join worker pool if needed (ThreadPool::shutdown already called)
}
