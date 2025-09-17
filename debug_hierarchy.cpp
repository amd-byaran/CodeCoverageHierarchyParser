#include "HierarchyParser.h"
#include <iostream>
#include <fstream>
#include <functional>

using namespace CodeCoverageHierarchyParser;

int main() {
    std::cout << "=== Debug Deep Hierarchy Test ===" << std::endl;
    
    // Create a simple deep hierarchy test
    std::string testContent = R"(Design Hierarchy
SCORE  LINE   COND   TOGGLE FSM          
 50.0  60.0  70.0  80.0  90.0 level0
  51.0  61.0  71.0  81.0  91.0 level1
   52.0  62.0  72.0  82.0  92.0 level2
    53.0  63.0  73.0  83.0  93.0 level3
)";

    // Create test file
    std::ofstream file("debug_hierarchy.txt");
    file << testContent;
    file.close();
    
    std::vector<HierarchyNode> hierarchy;
    bool success = HierarchyParser::parseHierarchyFile("debug_hierarchy.txt", hierarchy);
    
    if (!success) {
        std::cout << "Failed to parse file" << std::endl;
        return 1;
    }
    
    std::cout << "Root nodes: " << hierarchy.size() << std::endl;
    
    // Print the entire hierarchy structure
    std::function<void(const std::vector<HierarchyNode>&, int)> printHierarchy = 
        [&](const std::vector<HierarchyNode>& nodes, int depth) {
            for (const auto& node : nodes) {
                std::cout << std::string(depth * 2, ' ') << "Node: " << node.name 
                          << " [" << node.hierarchicalName << "] "
                          << "(level=" << node.indentLevel << ", children=" << node.children.size() << ")"
                          << std::endl;
                
                std::vector<HierarchyNode> childNodes;
                for (const auto& [hierName, child] : node.children) {
                    childNodes.push_back(child);
                }
                if (!childNodes.empty()) {
                    printHierarchy(childNodes, depth + 1);
                }
            }
        };
    
    printHierarchy(hierarchy, 0);
    
    // Clean up
    std::remove("debug_hierarchy.txt");
    
    return 0;
}