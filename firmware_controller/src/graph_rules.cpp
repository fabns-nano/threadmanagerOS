#include "graph_rules.h"

bool GraphRules::loadFromFile(const std::string& path) {
  nodes_.clear();
  // try {
  //   YAML::Node root = YAML::LoadFile(path);
  //   if (!root["commands"]) {
  //     std::cerr << "[GraphRules] Missing 'commands' node in " << path
  //               << std::endl;
  //     return false;
  //   }

  //   for (const auto& cmdNode : root["commands"]) {
  //     GraphNode n;
  //     if (!cmdNode["proto_type"]) {
  //       std::cerr << "[GraphRules] command missing proto_type field\n";
  //       continue;
  //     }
  //     n.proto_type = cmdNode["proto_type"].as<std::string>();
  //     if (cmdNode["name"])
  //       n.name = cmdNode["name"].as<std::string>();
  //     if (cmdNode["predecessors"]) {
  //       for (const auto& p : cmdNode["predecessors"])
  //         n.predecessors.push_back(p.as<std::string>());
  //     }
  //     if (cmdNode["required_devices"]) {
  //       for (const auto& d : cmdNode["required_devices"])
  //         n.required_devices.push_back(d.as<std::string>());
  //     }
  //     nodes_.emplace(n.proto_type, std::move(n));
  //   }

  //   // build successors
  //   for (auto& kv : nodes_) {
  //     for (const auto& pred : kv.second.predecessors) {
  //       auto it = nodes_.find(pred);
  //       if (it != nodes_.end()) {
  //         it->second.successors.push_back(kv.first);
  //       } else {
  //         std::cerr << "[GraphRules] Warning: predecessor '" << pred
  //                   << "' referenced by '" << kv.first << "' not found\n";
  //       }
  //     }
  //   }

  //   return true;
  // } catch (const YAML::Exception& e) {
  //   std::cerr << "[GraphRules] YAML load error: " << e.what() << std::endl;
  //   return false;
  // }
  GraphNode n;
  n.name = "ScanService_moveElement";
  n.proto_type = "ScanService_moveElement";
  // if (cmd["predecessors"]) {
  //   for (const auto& p : cmd["predecessors"])
  //     n.predecessors.push_back(p.as<std::string>());
  // }
  // if (cmd["required_devices"]) {
  // for (const auto& d : cmd["required_devices"])
  //     n.required_devices.push_back(d.as<std::string>());
  // }
  n.required_devices.push_back("kScanHeadCoarseDriveZ");
  nodes_[n.proto_type] = n;
  return true;
}

bool GraphRules::hasNode(const std::string& proto) const {
  return nodes_.count(proto) > 0;
}

const GraphNode* GraphRules::getNode(const std::string& proto) const {
  auto it = nodes_.find(proto);
  if (it == nodes_.end())
    return nullptr;
  return &it->second;
}

bool GraphRules::predecessorsSatisfied(
    const std::string& proto_type,
    const std::set<std::string>& doneSet) const {
  auto it = nodes_.find(proto_type);
  if (it == nodes_.end())
    return false;  // unknown node -> false
  for (const auto& p : it->second.predecessors) {
    if (doneSet.find(p) == doneSet.end())
      return false;
  }
  return true;
}

std::vector<std::string> GraphRules::findParentsFor(
    const std::string& proto_type,
    const std::set<std::string>& doneSet) const {
  std::vector<std::string> parents;
  auto it = nodes_.find(proto_type);
  if (it == nodes_.end())
    return parents;
  for (const auto& p : it->second.predecessors) {
    if (doneSet.find(p) != doneSet.end())
      parents.push_back(p);
  }
  return parents;
}

std::vector<std::string> GraphRules::requiredDevicesFor(
    const std::string& proto_type) const {
  auto it = nodes_.find(proto_type);
  if (it == nodes_.end())
    return {};
  return it->second.required_devices;
}

std::vector<std::string> GraphRules::topologicalSort() const {
  std::unordered_map<std::string, int> indeg;
  for (const auto& kv : nodes_) {
    if (indeg.find(kv.first) == indeg.end())
      indeg[kv.first] = 0;
  }
  for (const auto& kv : nodes_) {
    for (const auto& s : kv.second.successors) {
      indeg[s]++;
    }
  }
  std::vector<std::string> q;
  for (const auto& kv : indeg)
    if (kv.second == 0)
      q.push_back(kv.first);
  std::vector<std::string> out;
  while (!q.empty()) {
    std::string n = q.back();
    q.pop_back();
    out.push_back(n);
    auto it = nodes_.find(n);
    if (it != nodes_.end()) {
      for (const auto& s : it->second.successors) {
        indeg[s]--;
        if (indeg[s] == 0)
          q.push_back(s);
      }
    }
  }
  if (out.size() != nodes_.size()) {
    std::cerr << "[GraphRules] topologicalSort: cycle detected" << std::endl;
    return {};
  }
  return out;
}

void GraphRules::printAdjacency() const {
  for (const auto& kv : nodes_) {
    std::cout << kv.first << " -> ";
    for (size_t i = 0; i < kv.second.successors.size(); ++i) {
      std::cout << kv.second.successors[i]
                << (i + 1 < kv.second.successors.size() ? ", " : "");
    }
    std::cout << "\n";
  }
}
