#include "command.h"

using namespace std::chrono;

Command::Command()
    : _origin(FW::Command::Origin::UNKNOWN),
      _status(FW::Command::Status::CREATED),
      _arrivalTime(system_clock::now()),
      _createdTime(system_clock::now()) { }

const int& Command::id() const noexcept { return _id; }
void Command::setId(int& i) noexcept { _id = i;}
const std::string& Command::protoType() const noexcept { return _proto_type; }
FW::Command::Origin Command::origin() const noexcept { return _origin; }
FW::Command::Status Command::status() const noexcept { return _status.load(); }

// future work
// const NamoComm::GenericCommand& Command::payload() const noexcept { return _proto; }

void Command::setPriority(int p) {
    std::lock_guard<std::mutex> g(_mtx);
    _priority = p;
}
int Command::priority() const noexcept {
    std::lock_guard<std::mutex> g(_mtx);
    return _priority;
}

void Command::incrementPolling() {
    std::lock_guard<std::mutex> g(_mtx);
    ++_pollingCount;
}
int Command::pollingCount() const noexcept {
    std::lock_guard<std::mutex> g(_mtx);
    return _pollingCount;
}
void Command::setMaxPolling(int max) {
    std::lock_guard<std::mutex> g(_mtx);
    _maxPolling = max;
}
int Command::maxPolling() const noexcept {
    std::lock_guard<std::mutex> g(_mtx);
    return _maxPolling;
}
bool Command::pollingExceeded() const noexcept {
    std::lock_guard<std::mutex> g(_mtx);
    return _pollingCount > _maxPolling;
}

void Command::setRequiredDevices(const std::set<std::string>& devs) {
    std::lock_guard<std::mutex> g(_mtx);
    _requiredDevices = devs;
}
const std::set<std::string>& Command::requiredDevices() const noexcept {
    return _requiredDevices;
}

void Command::setLocks(const std::vector<FW::LockRequest>& locks) {
    std::lock_guard<std::mutex> g(_mtx);
    _locks = locks;
}
const std::vector<FW::LockRequest>& Command::locks() const noexcept {
    return _locks;
}

void Command::setPredecessorTypes(const std::set<std::string>& preds) {
    std::lock_guard<std::mutex> g(_mtx);
    _predecessorTypes = preds;
}
const std::set<std::string>& Command::predecessorTypes() const noexcept {
    return _predecessorTypes;
}

void Command::setExclusionGroup(const std::string& group) {
    std::lock_guard<std::mutex> g(_mtx);
    _exclusionGroup = group;
}
const std::string& Command::exclusionGroup() const noexcept {
    return _exclusionGroup;
}

void Command::setFixedByCmdr(bool v) {
    _fixedByCmdr.store(v);
}
bool Command::fixedByCmdr() const noexcept { return _fixedByCmdr.load(); }

void Command::setStatus(FW::Command::Status s) {
    _status.store(s);
}
void Command::markIssued() {
    _status.store(FW::Command::Status::ISSUED);
    _issuedTime = system_clock::now();
}
void Command::markDone() {
    _status.store(FW::Command::Status::DONE);
    _endedTime = system_clock::now();
}
void Command::markFailed(const std::string& reason) {
    _status.store(FW::Command::Status::FAILED);
    _endedTime = system_clock::now();
    addJustification(reason);
}

void Command::requestCancel() { _cancelRequested.store(true); }
bool Command::isCancelRequested() const noexcept { return _cancelRequested.load(); }

void Command::addJustification(const std::string& line) {
    std::lock_guard<std::mutex> g(_mtx);
    _justification.push_back(line);
}
std::vector<std::string> Command::getJustificationTrace() const {
    std::lock_guard<std::mutex> g(_mtx);
    return _justification;
}

Command::TimePoint Command::arrivalTime() const noexcept { return _arrivalTime; }
Command::TimePoint Command::createdTime() const noexcept { return _createdTime; }
Command::TimePoint Command::issuedTime() const noexcept { return _issuedTime; }
Command::TimePoint Command::startedTime() const noexcept { return _startedTime; }
Command::TimePoint Command::endedTime() const noexcept { return _endedTime; }

std::string Command::timepointToString(TimePoint tp) {
    if (tp == TimePoint{}) return std::string();
    std::time_t t = system_clock::to_time_t(tp);
    std::tm tm = *std::localtime(&t);
    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string Command::toString() const {
    std::ostringstream ss;
    ss << "Command(id=" << _id << ", type=" << _proto_type << ", origin=" << static_cast<int>(_origin)
       << ", status=" << static_cast<int>(_status.load()) << ", prio=" << priority()
       << ", _payload=" <<  _payload.get()
       << ", poll=" << pollingCount() << ")";
    return ss.str();
}

void Command::setPayloadClone(const google::protobuf::Message& msg) {
    // allocate a new instance of the same concrete message type and copy
    std::unique_ptr<google::protobuf::Message> clone(msg.New());
    clone->CopyFrom(msg);
    // set proto_type using descriptor full name
    _proto_type = msg.GetDescriptor() ? msg.GetDescriptor()->full_name() : std::string();
    // store clone
    _payload = std::move(clone);
}

const google::protobuf::Message* Command::payload() const noexcept {
    return _payload.get();
}

google::protobuf::Message* Command::payload() noexcept {
    return _payload.get();
}

const std::string& Command::payloadType() const noexcept {
    return _proto_type;
}

std::shared_ptr<Command> Command::fromProto(const google::protobuf::Message& msg,
                                            FW::Command::Origin origin,
                                            int priority) {
    auto c = std::make_shared<Command>();
    c->_origin = origin;
    {
        std::lock_guard<std::mutex> g(c->_mtx);
        c->_priority = priority;
    }
    c->setPayloadClone(msg);
    return c;
}
