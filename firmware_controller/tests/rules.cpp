#include <iostream>
#include <string.h>
#include "../../include/graph.h"

int main(int argc, char** argv) {
    std::string cfg = "../config/rules.yaml";
    if (argc > 1) cfg = argv[1];

    GraphRules g; // G_rules
    if (!g.loadFromFile(cfg)) {
        std::cerr << "Failed to load config: " << cfg << '\n';
        return 1;
    }

    std::cout << "Adjacency from config:\n";
    g.printAdjacency();

    // Example: check if cmd can be issued given doneSet
    std::set<std::string> done;
    done.insert("ControllerService_initController");
    done.insert("ControllerService_setOperationMode");

    std::string candidate = "MoveElementRequest";
    bool ok = g.predecessorsSatisfied(candidate, done);
  
    std::cout << "Can issue " << candidate << " with doneSet? " << (ok ? "YES" : "NO") << '\n';
    
    done.insert("ControllerService_setOperationTechnique");
    done.insert("ControllerService_OnOffDeviceRequest");
    done.insert("ScanService_setScanParameters");
    done.insert("ScanService_startFinishStream");
    done.insert("ScanService_startFinishScan");
    candidate = "ScanService_sendScanStatus";
    ok = g.predecessorsSatisfied(candidate, done);
    std::cout << "Can issue " << candidate << " with doneSet? " << (ok ? "YES" : "NO") << '\n';
    std::cout << "Done set: " << '\n';
    for (auto ele : done) {
        std::cout << ele << " ";
    }

    // find parent example
    auto parent = g.findParentsFor(candidate, done);
    if (!parent.empty()) std::cout << "\nParents candidates for " << candidate<< '\n';
    for (const auto &p : parent) {
        std::cout << p << " ";
    }
    std::cout << '\n';

    //try topo sort
    auto sorted = g.topologicalSort();
    std::cout << "\nTopological sort result:\n";
    for (const auto &s : sorted) {
        std::cout << s << " ";
    }
    std::cout << '\n';

    return 0;
}
