#include "commander.h"

Commander::Commander(
		ConcurrentDeque<std::shared_ptr<Command>>& incoming, ConcurrentDeque<std::shared_ptr<Command>>& outgoing,
		std::shared_ptr<DeviceManager>& devices,
		std::shared_ptr<ThreadPool>& workerPool
		// std::shared_ptr<Drivers> drivers,
	): _incoming(incoming), _outgoing(outgoing),
	_devices(devices), _workerPool(workerPool)
	// _drivers(drivers)
{
	AsyncComponent::setThreadName((char*)"CommanderThread");
}

bool Commander::initialize() {
	std::cout << "[CommanderThread] Commander::initialize() called" << std::endl;
	//    load rules from config file
	if (!_graphRules.loadFromFile("../include/rules.yaml")) {
		std::cerr << "[Commander] Failed to load rules from config/rules.yaml" << std::endl;
		throw std::runtime_error("[Commander] Failed to load rules from config/rules.yaml");
		return false;
	}

    std::cout << "[Commander] Loaded rules from config/rules.yaml" << std::endl;
    _graphRules.printAdjacency();
    return true;
}

void Commander::stop() {
	if(!AsyncComponent::isRunning()) return; // already stopped

	std::cout << "[CommanderThread] Commander::stop() called" << std::endl;
	AsyncComponent::stop();
}

void Commander::start(){
	std::cout << "[CommanderThread] Commander::start() called" << std::endl;
	AsyncComponent::start();
}

void Commander::run() {
    std::cout << "[CommanderThread] Commander::run() called" << std::endl;
    while (AsyncComponent::isRunning()) {
        //    wait for next command (blocking)
        auto cmd = _incoming.wait_and_pop_front();
        if (!cmd) {
            if (!AsyncComponent::isRunning()) break;
            continue;
        }

        // assign id
        std::cout << "[CommanderThread] dequeued command: " << cmd->toString() << std::endl;
        cmd->setStatus(FW::Command::Status::CONSUMED);
        //    insert into tree
        int _treenodeId = _tree.insertNode(cmd); // return tree's nodeId
        int nodeId = _commandCount.fetch_add(1); // id's from commander for commadns are different from tree's id for their nodes

        cmd->setId(nodeId);
        if (nodeId < 0) {
            std::cerr << "[CommanderThread] failed to insert command into tree\n";
            cmd->markFailed("internal tree insertion error");
            _outgoing.push(cmd);
            cmd->setStatus(FW::Command::Status::REFUSED);

            continue;
        }
        cmd->setStatus(FW::Command::Status::ACCEPTED);
        _tree.prettyprint();
        std::cout << "[Commander] parent: " << std::endl;
        std::set<std::string> done;
        done.insert("ControllerService_initController");
        done.insert("ControllerService_setOperationMode");

        auto parents = _graphRules.findParentsFor(cmd->protoType(), done);
        for(const auto& parent : parents){
            std::cout<< "   "<<parent<<std::endl;
        }

        // _tree.prettyprint(); // internally: _tree.DFS()

        //    evaluate all candidates: include newly inserted + existing waiting nodes
        notifyWaitingNodes();
    }

    std::cout << "[CommanderThread] exiting run()" << std::endl;
}

//    try to issue a node (acquire locks, respect exclusion groups, dispatch worker).
bool Commander::tryIssueNode(int nodeId) {
    //    get command
    auto optcmd = _tree.getCommand(nodeId);
    if (!optcmd) return false;
    auto cmd = *optcmd;

    //    if already issued/done/failed, skip
    auto st = _tree.nodeState(nodeId);
    if (!st || *st == CommandTree::NodeState::ISSUED || *st == CommandTree::NodeState::DONE || *st == CommandTree::NodeState::FAILED)
        return false;

    //    graph-level predecessor check
	if (!_graphRules.predecessorsSatisfied(cmd->protoType(), _tree.doneProtoTypesSnapshot())) {
		// not ready by graph rules
		_tree.setNodeWaiting(nodeId);
		return false;
	}

    //    exclusion group check (if command defines one)
    std::string exGroup;
    try { exGroup = cmd->exclusionGroup(); } catch (...) { exGroup = ""; }
    {
        std::lock_guard<std::mutex> lg(_stateMtx);
        if (!exGroup.empty() && _activeExclusionGroups.count(exGroup)) {
            _tree.setNodeWaiting(nodeId);
            return false;
        }
    }

    //    determine required devices: prefer per-command requiredDevices(); if empty use graph hint.
    std::vector<std::string> requiredDevices;
    {
        auto r = cmd->requiredDevices();
        for (const auto &d : r) requiredDevices.push_back(d);
        if (requiredDevices.empty()) {
            auto graphReq = _graphRules.requiredDevicesFor(cmd->protoType());
            for (auto &g : graphReq) requiredDevices.push_back(g);
        }
    }

    // canonical order for locking (avoid deadlocks)
    std::sort(requiredDevices.begin(), requiredDevices.end());
    // try to acquire locks (non-blocking short try)
    DeviceManager::DeviceLocksPtr locks = nullptr;
    if (!requiredDevices.empty()) {
        locks = _devices ? _devices->tryLockDevices(requiredDevices, std::chrono::milliseconds(200)) : nullptr;
        if (!locks || !locks->ownsAll) {
            // couldn't get locks; mark waiting, will be reconsidered later
            _tree.setNodeWaiting(nodeId);
            return false;
        }
    }

    //    passed checks: issue the command
    _tree.markNodeIssued(nodeId);
    cmd->markIssued();

    //    register exclusion group
    if (!exGroup.empty()) {
        std::lock_guard<std::mutex> lg(_stateMtx);
        _activeExclusionGroups.insert(exGroup);
    }

    //    dispatch worker — move locks into worker closure to keep devices locked while needed.
    auto workerTask = [this, cmd, nodeId, locks = std::move(locks)]() mutable {
        bool success = false;
        try {
            //    perform device operations via DeviceManager (locks preserved by RAII if necessary).
            if (_devices) {
                success = _devices->executeCommandOnDevices(cmd);
            } else {
                //    no devices -> treat as success
                success = true;
            }
        } catch (const std::exception &ex) {
            success = false;
            cmd->addJustification(std::string("worker exception: ") + ex.what());
        } catch (...) {
            success = false;
            cmd->addJustification("worker unknown exception");
        }

        if (success) {
            cmd->markDone();
            _tree.markNodeDone(nodeId);
        } else {
            cmd->markFailed("execution failed");
            _tree.markNodeFailed(nodeId);
        }

        // release exclusion group if set
        std::string exg;
        try { exg = cmd->exclusionGroup(); } catch (...) { exg = ""; }
        if (!exg.empty()) {
            std::lock_guard<std::mutex> lg(_stateMtx);
            _activeExclusionGroups.erase(exg);
        }

        // push update to outgoing
        _outgoing.push(cmd);

        // notify commander to re-evaluate waiting nodes
        this->notifyWaitingNodes();
    };

    // enqueue worker
    if (_workerPool) {
        // _workerPool->enqueue(workerTask);
    } else {
        // synchronous fallback (not recommended) — run in current thread (will block!)
        workerTask();
    }

    std::cout << "[Commander] Issued node " << nodeId << " (cmd " << cmd->id() << ")\n";
    return true;
}

void Commander::notifyWaitingNodes() {
    //    find candidate node ids from tree according to graph rules
    auto candidates = _tree.findCandidatesForIssuance(&_graphRules); // waiting nodes whose graph predecessors satisfied
    // print cadidates
    if (candidates.empty()) return;

    //    iterate candidates — prefer higher priority? For now use fifo order of IDs (increasing)
    std::sort(candidates.begin(), candidates.end());

    for (int nid : candidates) {
        // tryIssueNode handles exclusion, locking, and marking
        bool issued = tryIssueNode(nid);
        (void)issued; // we don't need to do anything here; tryIssueNode logs
    }
}


// // in commander.h
// std::mutex _stateMtx;
// std::unordered_set<std::string> _activeExclusionGroups; // currently active exclusion groups

// //    treeExecution interface (suggestion):
// // - int insertNode(CommandPtr cmd);
// // - bool predecessorsSatisfied(int nodeId, GraphRules* rules);
// // - void setNodeWaiting(int nodeId);
// // - void markNodeIssued(int nodeId);
// // - void markNodeDone(int nodeId);
// // - void markNodeFailed(int nodeId);
// // - std::vector<int> findReadyNodes(); // nodes waiting but potentially issuable

// void Commander::notifyWaitingNodes() {
//     //    called after a command finishes or a device becomes free.
//     //    strategy: scan small set of waiting nodes and re-attempt issuance.
//     //    do this asynchronously (enqueue to pool) to avoid reentrancy/blocking the worker.
//     _workerPool->enqueue([this](){
//         std::vector<int> ready = _treeExecution->findWaitingNodes(); // nodes in waiting
//         for (int nid : ready) {
//             // quick check: predecessor & exclusion & devices
//             auto cmd = _treeExecution->getCommand(nid);
//             if (!cmd) continue;
//             // attempt the same quick checks used in run(): preds, exclusion, try lock devices
//             bool preds = _treeExecution->predecessorsSatisfied(nid, _graphRules.get());
//             if (!preds) continue;
//             std::string exg = cmd->exclusionGroup();
//             {
//                 std::lock_guard<std::mutex> lg(_stateMtx);
//                 if (!exg.empty() && _activeExclusionGroups.count(exg)) continue;
//             }
//             // try devices
//             auto req = cmd->requiredDevices();
//             std::vector<std::string> devList(req.begin(), req.end());
//             std::sort(devList.begin(), devList.end());
//             auto locks = _devices->tryLockDevices(devList, std::chrono::milliseconds(50));
//             if (!locks) continue;
//             // we can issue this node now: markNodeIssued and schedule worker as above
//             _treeExecution->markNodeIssued(nid);
//             cmd->markIssued();
//             // transfer locks to worker task
//             _workerPool->enqueue([this, cmd, nid, locks = std::move(locks)]() mutable {
//                 bool ok = _devices->executeCommandOnDevices(cmd);
//                 if (ok) { cmd->markDone(); _treeExecution->markNodeDone(nid); }
//                 else { cmd->markFailed("execution failed"); _treeExecution->markNodeFailed(nid); }
//                 _outgoing.push(cmd);
//                 // release exclusion & notify other waiting nodes
//                 if (!cmd->exclusionGroup().empty()) {
//                     std::lock_guard<std::mutex> lg(_stateMtx);
//                     _activeExclusionGroups.erase(cmd->exclusionGroup());
//                 }
//                 notifyWaitingNodes();
//             });
//         }
//     });
// }



// commander_run_impl.hpp  (include from commander.cpp or paste into commander.cpp)
//
//    assumptions (rename to match code):
// - CommandPtr = std::shared_ptr<Command>
// - Command has methods: setId(..), setStatus(..), markIssued(), markDone(), markFailed(string), protoType(), requiredDevices(), exclusionGroup(), priority(), etc.
// - TreeExecution provides: insertNode(CommandPtr) -> node_id, markNodeIssued(node_id), markNodeDone(node_id), getNodeState(node_id), getPredecessorTypes(node_id), setNodeWaiting(node_id), setNodeReady(node_id), findNodesReady()
// - GraphRules provides validate(CommandPtr) -> {ok,bool; reasons}
// - DeviceManager provides lockDevices(vector<string> devices, std::chrono::milliseconds timeout) -> vector<unique_lock> or bool; unlock happens automatically by RAII.
// - ThreadPool has enqueue(std::function<void()>)
// - Queues: _incoming.wait_and_pop_front() -> CommandPtr
//
//    the code below is a detailed skeleton.

// #include <algorithm>
// #include <chrono>
// #include <unordered_set>
// #include <sstream>

// using namespace std::chrono_literals;

// void Commander::run() {
//     std::cout << "[CommanderThread] Commander::run() called" << std::endl;

//     while (AsyncComponent::isRunning()) {
//         auto cmd = _incoming.wait_and_pop_front();   // blocking
//         if (!cmd) {
//             if (!AsyncComponent::isRunning()) break;
//             continue;
//         }

//         // 1) assign id and timestamps
//         cmd->setId(++commandCount);
//         // arrival/created timestamps already set in Command ctor, but adjust if needed

//         std::cout << "[CommanderThread] Processing command: " << cmd->toString() << std::endl;

//         // 2) basic validation via GraphRules
//         {
//             std::vector<std::string> reasons;
//             bool ok = _graphRules->validate(cmd, reasons); // returns false + reasons if invalid
//             if (!ok) {
//                 std::ostringstream ss;
//                 ss << "Validation failed: ";
//                 for (auto &r : reasons) ss << r << "; ";
//                 cmd->markFailed(ss.str());
//                 _outgoing.push(cmd); // inform upstream
//                 std::cout << "[CommanderThread] Command validation failed: " << ss.str() << std::endl;
//                 continue; // drop from pipeline
//             }
//         }

//         // 3) insert to tree/history and determine relationships
//         auto nodeId = _treeExecution->insertNode(cmd); // returns an integer node id
//         // tree will store command pointer, parent/children, etc.

//         // 4) check predecessor constraints (GraphRules may provide required predecessor types)
//         bool preds_ok = _treeExecution->predecessorsSatisfied(nodeId, _graphRules.get());
//         if (!preds_ok) {
//             // cannot issue yet: leave in waiting state; the tree keeps node for re-evaluation
//             _treeExecution->setNodeWaiting(nodeId);
//             std::cout << "[CommanderThread] Node " << nodeId << " waiting for predecessors" << std::endl;
//             continue; // next queued command
//         }

//         // 5) check exclusion group and global locks
//         std::string exGroup = cmd->exclusionGroup();
//         {
//             std::lock_guard<std::mutex> lg(_stateMtx);
//             // if exclusion group active, set node waiting
//             if (!exGroup.empty() && _activeExclusionGroups.count(exGroup)) {
//                 _treeExecution->setNodeWaiting(nodeId);
//                 std::cout << "[CommanderThread] Node " << nodeId << " waiting for exclusion group " << exGroup << std::endl;
//                 continue;
//             }
//         }

//         // 6) attempt to acquire required devices locks (non-blocking with short timeout)
//         auto requiredDevices = cmd->requiredDevices(); // std::set<string>
//         bool locks_acquired = false;
//         std::unique_ptr<DeviceManager::DeviceLocks> acquiredLocks; //    rAII holder type - implement in DeviceManager

//         if (!requiredDevices.empty()) {
//             //    acquire locks in canonical order to avoid deadlocks
//             std::vector<std::string> devList(requiredDevices.begin(), requiredDevices.end());
//             std::sort(devList.begin(), devList.end());
//             // try lock with short timeout (choose strategy: try immediately or try for a short time)
//             acquiredLocks = _devices->tryLockDevices(devList, std::chrono::milliseconds(100));
//             locks_acquired = (acquiredLocks != nullptr && acquiredLocks->ownsAll());
//         } else {
//             // no devices required -> immediate success
//             locks_acquired = true;
//         }

//         if (!locks_acquired) {
//             // couldn't acquire devices right now -> mark waiting (so later re-evaluation may run)
//             _treeExecution->setNodeWaiting(nodeId);
//             //    optionally record that this node is blocked on devices: for monitoring/logging
//             std::cout << "[CommanderThread] Node " << nodeId << " waiting for device locks" << std::endl;
//             continue;
//         }

//         // 7) All checks passed: issue the command
//         cmd->markIssued();
//         _treeExecution->markNodeIssued(nodeId);

//         //    if this command enables an exclusion group, register it
//         if (!exGroup.empty()) {
//             std::lock_guard<std::mutex> lg(_stateMtx);
//             _activeExclusionGroups.insert(exGroup);
//         }

//         // 8) dispatch to worker thread pool
//         //    we capture the RAII 'acquiredLocks' to hold locks during initial device interaction if needed.
//         //    if want the worker to hold locks for entire execution, transfer ownership to the worker.
//         _workerPool->enqueue([this, cmd, nodeId, acquiredLocks = std::move(acquiredLocks)]() mutable {
//             //    worker context (executed in a pool thread)
//             try {
//                 //    optionally update command started time/status
//                 cmd->setStatus(FW::Command::Status::ISSUED);
//                 //    call device-specific work via DeviceManager
//                 bool success = _devices->executeCommandOnDevices(cmd); // returns true/false
//                 if (success) {
//                     cmd->markDone();
//                     _treeExecution->markNodeDone(nodeId);
//                     std::cout << "[Worker] Command " << cmd->id() << " done" << std::endl;
//                 } else {
//                     cmd->markFailed("Device execution failed");
//                     _treeExecution->markNodeFailed(nodeId);
//                     std::cout << "[Worker] Command " << cmd->id() << " failed during execution" << std::endl;
//                 }
//             } catch (const std::exception &ex) {
//                 cmd->markFailed(std::string("Exception: ") + ex.what());
//                 _treeExecution->markNodeFailed(nodeId);
//             }

//             // release exclusion group if any
//             auto exg = cmd->exclusionGroup();
//             if (!exg.empty()) {
//                 std::lock_guard<std::mutex> lg(_stateMtx);
//                 _activeExclusionGroups.erase(exg);
//             }

//             //    put notification on outgoing queue
//             _outgoing.push(cmd);

//             //    after finishing, we should wake commander re-evaluation for waiting nodes
//             this->notifyWaitingNodes(); // implement: scan waiting nodes and attempt reissue
//         });

//         std::cout << "[CommanderThread] Command " << cmd->id() << " issued and enqueued to worker" << std::endl;
//     } // while
// }
