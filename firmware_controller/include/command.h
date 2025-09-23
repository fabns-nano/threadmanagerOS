#pragma once
#include <string>
#include <vector>
#include <set>
#include <atomic>
#include <chrono>
#include <mutex>
#include <memory>
#include <queue>
#include <condition_variable>
#include <optional>
#include <sstream>
#include <iomanip>
#include <ctime>

#include <google/protobuf/message.h>
// this is where NamoComm::GenericCommand is defined
#include "enums.h"

using MessagePtr = std::unique_ptr<google::protobuf::Message>;

class Command {
public:
    //    construct empty command
    Command();

    //    accessors
    const int& id() const noexcept;
    void setId(int& i) noexcept;
    const std::string& protoType() const noexcept; // a textual type (mapped by dispatcher)
    FW::Command::Origin origin() const noexcept;
    FW::Command::Status status() const noexcept;
    FW::Command::Type type() const noexcept { return _type; }
    void setType(FW::Command::Type t) noexcept { _type = t; }

    // // future work
    // //    payload: the wrapped protobuf message (copied)
    // const NamoComm::GenericCommand& payload() const noexcept;

    // // keep proto payload copy if needed (GenericCommand or concrete)
    // const NamoComm::GenericCommand& originalProto() const noexcept { return _proto; }
    // void setOriginalProto(const NamoComm::GenericCommand& p) { _proto = p; }

    static std::shared_ptr<Command> fromProto(const google::protobuf::Message &msg, 
                                              const std::string &origin = "", int priority = 50);

    //    priority management
    void setPriority(int p);
    int priority() const noexcept;

    //    polling counters
    void incrementPolling();
    int pollingCount() const noexcept;
    void setMaxPolling(int max);
    int maxPolling() const noexcept;
    bool pollingExceeded() const noexcept;

    //    device/locks
    void setRequiredDevices(const std::set<std::string>& devs);
    const std::set<std::string>& requiredDevices() const noexcept;

    void setLocks(const std::vector<FW::LockRequest>& locks);
    const std::vector<FW::LockRequest>& locks() const noexcept;

    //    predecessors / exclusion groups (from rules)
    void setPredecessorTypes(const std::set<std::string>& preds);
    const std::set<std::string>& predecessorTypes() const noexcept;

    void setExclusionGroup(const std::string& group);
    const std::string& exclusionGroup() const noexcept;

    //    mark that a cmdr_cmd fixed this command's blocking condition
    void setFixedByCmdr(bool v);
    bool fixedByCmdr() const noexcept;

    //    state transitions
    void setStatus(FW::Command::Status s);
    void markIssued();
    void markDone();
    void markFailed(const std::string& reason);

    //    cancel token (cooperative)
    void requestCancel();
    bool isCancelRequested() const noexcept;

    //    add justification trace lines (for audit & responses)
    void addJustification(const std::string& line);
    std::vector<std::string> getJustificationTrace() const;

    //    timestamps (arrival/created/issued/started/ended)
    using TimePoint = std::chrono::system_clock::time_point;
    TimePoint arrivalTime() const noexcept;
    TimePoint createdTime() const noexcept;
    TimePoint issuedTime() const noexcept;
    TimePoint startedTime() const noexcept;
    TimePoint endedTime() const noexcept;

    std::string toString() const; // one-line debug representation

     //    clone an arbitrary protobuf message into this Command
    //    this will allocate a new instance of the same concrete type
    void setPayloadClone(const google::protobuf::Message& msg);

    //    return a raw pointer to the stored payload (may be null)
    const google::protobuf::Message* payload() const noexcept;
    google::protobuf::Message* payload() noexcept;

    //    return the stored proto full type name (descriptor full_name()).
    //    this is helpful to decide how to handle the payload.
    const std::string& payloadType() const noexcept;

    //    factory that creates a Command owning a clone of the provided proto message
    // origin and priority are optional metadata fields.
    static std::shared_ptr<Command> fromProto(const google::protobuf::Message& msg,
                                              FW::Command::Origin origin = FW::Command::Origin::UNKNOWN,
                                              int priority = 50);

    //    typed accessor helper (convenience) - returns nullptr if cast fails
    template<typename Msg>
    const Msg* payload_as() const {
        return dynamic_cast<const Msg*>(_payload.get());
    }
    template<typename Msg>
    Msg* payload_as() {
        return dynamic_cast<Msg*>(_payload.get());
    }

private:
    // internal helper to get a printable timestamp
    static std::string timepointToString(TimePoint tp);

private:
    MessagePtr _payload; // the actual protobuf message (InitControllerRequest, OnOffDeviceRequest, etc.)

    FW::Command::Type _type = FW::Command::Type::UNKNOWN;
    //    namoComm::GenericCommand _proto;   // full protobuf message copy

    int _id;          // command id (from proto)
    std::string _proto_type;  // a textual "type" inferred by dispatcher (e.g. "InitControllerRequest"), here we stringify the proto message type
    FW::Command::Origin _origin;

    std::atomic<FW::Command::Status> _status;

    // runtime fields protected by mutex for compound updates
    mutable std::mutex _mtx;
    int _priority{0};

    int _pollingCount{0};
    int _maxPolling{5};

    std::set<std::string> _requiredDevices;
    std::vector<FW::LockRequest> _locks;

    std::set<std::string> _predecessorTypes;
    std::string _exclusionGroup;

    std::atomic<bool> _fixedByCmdr{false};
    std::atomic<bool> _cancelRequested{false};

    std::vector<std::string> _justification;

    TimePoint _arrivalTime;
    TimePoint _createdTime;
    TimePoint _issuedTime;
    TimePoint _startedTime;
    TimePoint _endedTime;
};
