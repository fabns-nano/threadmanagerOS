#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <set>

struct GraphNode {
    std::string name;                    // friendly name
    std::string proto_type;              // proto rpc/message name (unique key)
    std::vector<std::string> predecessors;
    std::vector<std::string> successors;
    std::vector<std::string> required_devices;
};

class GraphRules {
public:
    GraphRules() = default;

    //    load YAML config file. Returns true on success.
    bool loadFromFile(const std::string& path);

    //    query helpers
    bool hasNode(const std::string& proto) const;
    const GraphNode* getNode(const std::string& proto) const;

    //    returns true if all predecessors of 'proto_type' are in doneSet
    bool predecessorsSatisfied(const std::string& proto_type,
                               const std::set<std::string>& doneSet) const;

    //    given proto_type and a set of completed proto_types (doneSet),
    // returns list of predecessor proto_types that are already satisfied.
    std::vector<std::string> findParentsFor(const std::string& proto_type,
                                            const std::set<std::string>& doneSet) const;

    //    returns required devices for proto_type (empty if none)
    std::vector<std::string> requiredDevicesFor(const std::string& proto_type) const;

    //    topological sort (Kahn) - returns empty vector if cycle detected
    std::vector<std::string> topologicalSort() const;

    //    debug print
    void printAdjacency() const;

private:
    std::unordered_map<std::string, GraphNode> nodes_;
};
