#include "async_component.h"
#include "tree.h"
// #include "graph.h"
#include "command.h"
#include "command_tree.h"
#include "concurrent_queues.h"
#include "thread_pool.h"

#include "device_manager.h"
#include "graph_rules.h"
#include "thread_pool.h"

// forward declare concurrent deque/queue type
template <typename T>
class ConcurrentDeque;

class Commander : public AsyncComponent {
 public:
  // using CommandPtr = std::shared_ptr<Command>;
  // using QueueType  = ConcurrentDeque<CommandPtr>;

  explicit Commander(ConcurrentDeque<std::shared_ptr<Command>>& incoming,
                     ConcurrentDeque<std::shared_ptr<Command>>& outgoing,
                     std::shared_ptr<DeviceManager>& devices,
                     std::shared_ptr<ThreadPool>& workerPool
                     // std::shared_ptr<GraphRules> graphRules = nullptr,
                     // std::shared_ptr<Drivers> drivers
  );

  ~Commander() = default;

  bool initialize() override;
  void run() override;
  void start();
  void stop();

 private:
  // attempt to issue a single candidate node id; returns true if issued
  bool tryIssueNode(int nodeId);
  // re-evaluate waiting nodes and try issuing
  void notifyWaitingNodes();

 private:
  //    treeExecution _treeExecution;
  CommandTree _tree;
  GraphRules _graphRules;

  ConcurrentDeque<std::shared_ptr<Command>>& _incoming;
  ConcurrentDeque<std::shared_ptr<Command>>& _outgoing;
  int commandCount = 0;
  // std::shared_ptr<GraphRules> _graphRules;
  // std::shared_ptr<TreeExecution> _treeExecution;

  std::shared_ptr<DeviceManager> _devices;
  std::shared_ptr<ThreadPool> _workerPool;
  // std::shared_ptr<GraphRules> _graphRules;

  // commander state
  std::mutex _stateMtx;
  std::unordered_set<std::string> _activeExclusionGroups;
  std::atomic<int> _commandCount{0};
};