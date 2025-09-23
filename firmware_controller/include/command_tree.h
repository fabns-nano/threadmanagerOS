#pragma once

#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <set>
#include <mutex>
#include <atomic>
#include <optional>

#include "command.h"
#include "graph_rules.h"
#include "namoenumerations.grpc.pb.h"


//    thread-safe command tree / history structure.
//
//    responsibilities:
// - Insert commands as nodes, maintain parent/child relationships by proto types.
// - Track node state (WAITING, READY, ISSUED, DONE, FAILED).
// - Maintain a fast set of completed proto-types (doneProtoTypes).
// - Provide queries: which waiting nodes could be issued now (predecessors satisfied).
// - Promote children automatically when a parent becomes DONE.
//
//    the methods are safe to call from Commander and worker threads (with locking).
class CommandTree {
public:
    using CommandPtr = std::shared_ptr<Command>;
    enum class NodeState { WAITING, READY, ISSUED, DONE, FAILED };

    struct Node {
        int id = -1;
        CommandPtr cmd;
        std::string proto_type;
        NodeState state = NodeState::WAITING;
        std::set<int> parents;
        std::set<int> children;
    };

    CommandTree();
    ~CommandTree();
    
    void prettyprint();

    //    insert a command as a tree node. Returns assigned node id.
    //    new nodes are inserted in WAITING state; promotion to READY is driven by
    // predecessorsSatisfied checks made by caller or markNodeDone().
    int insertNode(const CommandPtr& cmd);

    //    return the command pointer for a node id, or empty optional if not found.
    std::optional<CommandPtr> getCommand(int nodeId) const;

    //    check if node's predecessors are satisfied according to GraphRules
    bool predecessorsSatisfied(int nodeId, const GraphRules* rules) const;

    //    markers to update node state (thread-safe). markNodeDone will update done set and
    // promote children whose predecessors become satisfied to READY.
    void setNodeWaiting(int nodeId);
    void setNodeReady(int nodeId);
    void markNodeIssued(int nodeId);
    void markNodeDone(int nodeId);
    void markNodeFailed(int nodeId);

    //    return a snapshot vector of waiting node ids that have their predecessors satisfied.
    //    caller commonly provides the GraphRules pointer so we can check preds.
    std::vector<int> findCandidatesForIssuance(const GraphRules* rules) const;

    //    return current state of a node (if exists)
    std::optional<NodeState> nodeState(int nodeId) const;

    //    convenience: returns set of proto types that have finished (DONE)
    std::set<std::string> doneProtoTypesSnapshot() const;

private:
    mutable std::mutex _mtx;
    std::unordered_map<int, Node> _nodes;
    std::unordered_map<std::string, std::vector<int>> _nodesByProto;
    std::set<std::string> _doneProtoTypes;
    std::atomic<int> _nextId{1};
};