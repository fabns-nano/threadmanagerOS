#pragma once

#include <yaml-cpp/yaml.h>
#include <iostream>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <set>

struct Node {
    std::string name;                    // (e.g. InitControllerRequest)
    std::string proto_type;              // proto rpc/message name
    std::vector<std::string> predecessors; // list of proto_type names that must precede this node
    std::vector<std::string> successors;   // built from predecessors
    std::vector<std::string> required_devices;
};

class GraphRules_old {
public:
    // load YAML and construct nodes
    bool loadFromFile(const std::string &path) {
        try {
            YAML::Node root = YAML::LoadFile(path);
            if (!root["commands"]) return false;
            for (const auto &cmd : root["commands"]) {
                Node n;
                n.name = cmd["name"].as<std::string>();
                n.proto_type = cmd["proto_type"].as<std::string>();
                if (cmd["predecessors"]) {
                    for (const auto &p : cmd["predecessors"]) n.predecessors.push_back(p.as<std::string>());
                }
                if (cmd["required_devices"]) {
                    for (const auto &d : cmd["required_devices"]) n.required_devices.push_back(d.as<std::string>());
                }
                nodes_[n.proto_type] = n;
            }

            // build successors
            for (auto &kv : nodes_) {
                for (const auto &pred : kv.second.predecessors) {
                    auto it = nodes_.find(pred);
                    if (it != nodes_.end()) {
                        it->second.successors.push_back(kv.first);
                    } else {
                        std::cerr << "Warning: predecessor '" << pred << "' referenced by '" << kv.first << "' not found in config\n";
                    }
                }
            }
            return true;
        } catch (const YAML::Exception &e) {
            std::cerr << "YAML load error: " << e.what() << '\n';
            return false;
        }
    }

    // print adjacency
    void printAdjacency() const {
        for (const auto &kv : nodes_) {
            std::cout << kv.first << " -> ";
            for (size_t i = 0; i < kv.second.successors.size(); ++i) {
                std::cout << kv.second.successors[i] << (i + 1 < kv.second.successors.size() ? ", " : "");
            }
            std::cout << '\n';
        }
    }

    // check if a proto_type exists in the graph
    bool hasNode(const std::string &ptype) const { return nodes_.count(ptype) > 0; }

    // get node by proto_type
    const Node* getNode(const std::string &ptype) const {
        auto it = nodes_.find(ptype);
        if (it == nodes_.end()) return nullptr;
        return &it->second;
    }

    // returns true if all predecessors of 'ptype' are present in doneSet
    bool predecessorsSatisfied(const std::string &ptype, const std::set<std::string> &doneSet) const {
        auto it = nodes_.find(ptype);
        if (it == nodes_.end()) return false; // unknown node -> consider false
        for (const auto &pred : it->second.predecessors) {
            if (doneSet.find(pred) == doneSet.end()) return false;
        }
        return true;
    }

    // find a set of candidate parent proto_types for a new command using its predecessor list
    // given a set of completed leaf types (doneSet). Returns empty vector if none.
    std::vector<std::string> findParentsFor(const std::string &proto_type, const std::set<std::string> &doneSet) const {
        auto it = nodes_.find(proto_type);
        if (it == nodes_.end()) return {};
        std::vector<std::string> parents;
        for (const auto &pred : it->second.predecessors) {
            if (doneSet.find(pred) != doneSet.end()) parents.push_back(pred);
        }
        return parents;
    }

    // perform topological sort using Kahn's algorithm
    // std::vector<Node> topologicalSort(GraphRules &g = this) returns a vector<Node> in topological order
    // or empty vector if graph has cycles
    std::vector<std::string> topologicalSort() const {
        //    compute in-degrees
        std::unordered_map<std::string, int> inDegree;
        for (const auto &kv : nodes_) {
            inDegree[kv.first] = 0; // ensure all nodes are present
            for (const auto &succ : kv.second.successors) {
                inDegree[succ]++;
            }
        }

        //    collect nodes with zero in-degree
        std::vector<std::string> zeroInDegree;
        for (const auto &kv : inDegree) {
            if (kv.second == 0) zeroInDegree.push_back(kv.first);
        }

        std::vector<std::string> sorted;
        while (!zeroInDegree.empty()) {
            std::string n = zeroInDegree.back();
            zeroInDegree.pop_back();
            sorted.push_back(n);

            //    decrease in-degree of successors
            auto it = nodes_.find(n);
            if (it != nodes_.end()) {
                for (const auto &succ : it->second.successors) {
                    inDegree[succ]--;
                    if (inDegree[succ] == 0) {
                        zeroInDegree.push_back(succ);
                    }
                }
            }
        }

        //    if sorted size != number of nodes, there was a cycle
        if (sorted.size() != nodes_.size()) {
            std::cerr << "GraphRules has at least one cycle; topological sort not possible.\n";
            return {};
        }

        return sorted;
    }

private:
    std::unordered_map<std::string, Node> nodes_;
};