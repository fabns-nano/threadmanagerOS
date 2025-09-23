#include "command_tree.h"
#include <algorithm>
#include <iostream>

CommandTree::CommandTree() = default;
CommandTree::~CommandTree() = default;

// void CommandTree::prettyprint() {
    
// }

static inline const char* nodeStateToString(CommandTree::NodeState s) {
    switch (s) {
        case CommandTree::NodeState::WAITING: return "WAITING";
        case CommandTree::NodeState::READY:   return "READY";
        case CommandTree::NodeState::ISSUED:  return "ISSUED";
        case CommandTree::NodeState::DONE:    return "DONE";
        case CommandTree::NodeState::FAILED:  return "FAILED";
        default: return "UNKNOWN";
    }
}


void CommandTree::prettyprint() {
    std::lock_guard<std::mutex> g(_mtx);

    std::cout << "[CommandTree] -------- SUMMARY --------\n";

    // Nodes
    std::cout << "\tNodes (" << _nodes.size() << "):\n";
    for (const auto &kv : _nodes) {
        const Node &n = kv.second;
        std::ostringstream parents_ss, children_ss;
        bool first = true;
        for (int pid : n.parents) {
            if (!first) parents_ss << ", ";
            parents_ss << pid;
            first = false;
        }
        first = true;
        for (int cid : n.children) {
            if (!first) children_ss << ", ";
            children_ss << cid;
            first = false;
        }

        std::string cmdstr;
        if (n.cmd) {
            try {
                cmdstr = n.cmd->toString();
            } catch (...) {
                cmdstr = "<cmd toString() threw>";
            }
        } else {
            cmdstr = "<null>";
        }

        std::cout << "\t\t- id: " << n.id
                  << "\n\t\t\tstate:      " << nodeStateToString(n.state)
                  << "\n\t\t\tproto_type: " << n.proto_type
                  << "\n\t\t\tparents:    [" << parents_ss.str() << ']'
                  << "\n\t\t\tchildren:   [" << children_ss.str() << ']'
                  << "\n\t\t\tcommand:    " << cmdstr
                  << "\n";
    }

    // nodesByProto
    std::cout << "\n\tNodesByProto (" << _nodesByProto.size() << "):\n";
    for (const auto &kv : _nodesByProto) {
        std::cout << "\t\t- proto: " << kv.first << " -> [";
        for (size_t i = 0; i < kv.second.size(); ++i) {
            if (i) std::cout << ", ";
            std::cout << kv.second[i];
        }
        std::cout << "]\n";
    }

    // doneProtoTypes
    std::cout << "\n\tDoneProtoTypes (" << _doneProtoTypes.size() << "):\n\t\t";
    if (_doneProtoTypes.empty()) {
        std::cout << "<none>\n";
    } else {
        bool first = true;
        for (const auto &p : _doneProtoTypes) {
            if (!first) std::cout << ", ";
            std::cout << p;
            first = false;
        }
        std::cout << "\n";
    }

    std::cout << "[CommandTree] -------------------------\n";
}

int CommandTree::insertNode(const CommandPtr& cmd) {
    if (!cmd) return -1;
    Node node;
    node.id = _nextId.fetch_add(1);
    node.cmd = cmd; // will node.cmd be updated whenever cmd->set ?
    node.proto_type = cmd->protoType();
    node.state = NodeState::WAITING;

    std::lock_guard<std::mutex> g(_mtx);
    _nodes.emplace(node.id, std::move(node));
    auto &nref = _nodes.at(node.id);
    _nodesByProto[nref.proto_type].push_back(node.id);
    return node.id;
}

std::optional<CommandTree::CommandPtr> CommandTree::getCommand(int nodeId) const {
    std::lock_guard<std::mutex> g(_mtx);
    auto it = _nodes.find(nodeId);
    if (it == _nodes.end()) return std::nullopt;
    return it->second.cmd;
}

bool CommandTree::predecessorsSatisfied(int nodeId, const GraphRules* rules) const {
    if (!rules) return false;
    std::lock_guard<std::mutex> g(_mtx);
    auto it = _nodes.find(nodeId);
    if (it == _nodes.end()) return false;
    const std::string &ptype = it->second.proto_type;
    return rules->predecessorsSatisfied(ptype, _doneProtoTypes);
}

void CommandTree::setNodeWaiting(int nodeId) {
    std::lock_guard<std::mutex> g(_mtx);
    auto it = _nodes.find(nodeId);
    if (it == _nodes.end()) return;
    it->second.state = NodeState::WAITING;
}

void CommandTree::setNodeReady(int nodeId) {
    std::lock_guard<std::mutex> g(_mtx);
    auto it = _nodes.find(nodeId);
    if (it == _nodes.end()) return;
    it->second.state = NodeState::READY;
}

void CommandTree::markNodeIssued(int nodeId) {
    std::lock_guard<std::mutex> g(_mtx);
    auto it = _nodes.find(nodeId);
    if (it == _nodes.end()) return;
    it->second.state = NodeState::ISSUED;
}

void CommandTree::markNodeDone(int nodeId) {
    std::vector<int> toPromote;
    std::string protoDone;
    {
        std::lock_guard<std::mutex> g(_mtx);
        auto it = _nodes.find(nodeId);
        if (it == _nodes.end()) return;
        it->second.state = NodeState::DONE;
        protoDone = it->second.proto_type;
        // record done proto
        _doneProtoTypes.insert(protoDone);

        // collect children to evaluate
        for (int childId : it->second.children) {
            toPromote.push_back(childId);
        }
    }

    // For each child, check if its predecessors are satisfied; if so mark READY.
    for (int cid : toPromote) {
        bool ok = false;
        {
            std::lock_guard<std::mutex> g(_mtx);
            auto cit = _nodes.find(cid);
            if (cit == _nodes.end()) continue;
            // skip if already DONE/ISSUED
            if (cit->second.state == NodeState::DONE || cit->second.state == NodeState::ISSUED) continue;
            // use a local copy of doneProtoTypes to evaluate: but we already updated _doneProtoTypes above
            // check predecessors using GraphRules is typically called by caller; here we only check that all parents are DONE
            bool allParentsDone = true;
            for (int pid : cit->second.parents) {
                auto pit = _nodes.find(pid);
                if (pit == _nodes.end() || pit->second.state != NodeState::DONE) { allParentsDone = false; break; }
            }
            if (allParentsDone) {
                cit->second.state = NodeState::READY;
                ok = true;
            }
        }
        if (ok) {
            // nothing else to do; commander will query findCandidatesForIssuance() and pick it
        }
    }
}

void CommandTree::markNodeFailed(int nodeId) {
    std::lock_guard<std::mutex> g(_mtx);
    auto it = _nodes.find(nodeId);
    if (it == _nodes.end()) return;
    it->second.state = NodeState::FAILED;
    // we DO NOT add failed proto to done set; semantics decide whether failed counts as predecessor satisfied
}

std::vector<int> CommandTree::findCandidatesForIssuance(const GraphRules* rules) const {
    std::vector<int> out;
    if (!rules) return out;
    std::lock_guard<std::mutex> g(_mtx);
    for (const auto &kv : _nodes) {
        const Node &n = kv.second;
        if (n.state == NodeState::WAITING) {
            // check graph-level preds using done set
            // if (rules->predecessorsSatisfied(n.proto_type, _doneProtoTypes)) {
                out.push_back(n.id);
            // }
        } else if (n.state == NodeState::READY) {
            out.push_back(n.id);
        }
    }
    return out;
}

std::optional<CommandTree::NodeState> CommandTree::nodeState(int nodeId) const {
    std::lock_guard<std::mutex> g(_mtx);
    auto it = _nodes.find(nodeId);
    if (it == _nodes.end()) return std::nullopt;
    return it->second.state;
}

std::set<std::string> CommandTree::doneProtoTypesSnapshot() const {
    std::lock_guard<std::mutex> g(_mtx);
    return _doneProtoTypes;
}
