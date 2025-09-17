#include "HierarchyParser.h"
#include <iostream>
#include <chrono>

using namespace CodeCoverageHierarchyParser;

int main() {
    std::cout << "=== Coverage Hierarchy Parser Test ===" << std::endl;
    
    // Test parsing the hierarchy file
    std::vector<HierarchyNode> hierarchy;
    
    auto start = std::chrono::high_resolution_clock::now();
    bool success = HierarchyParser::parseHierarchyFile("data/hierarchy.txt", hierarchy);
    auto end = std::chrono::high_resolution_clock::now();
    
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    if (success) {
        std::cout << "✓ Successfully parsed hierarchy file in " << duration.count() << "ms" << std::endl;
        std::cout << "Root nodes found: " << hierarchy.size() << std::endl;
        
        // Print summary of each root node
        for (const auto& root : hierarchy) {
            std::cout << "\nRoot: " << root.name << " [" << root.hierarchicalName << "]" << std::endl;
            std::cout << "  Coverage: Score=" << root.metrics.score << "%, Line=" << root.metrics.line 
                      << "%, Condition=" << root.metrics.condition << "%, Toggle=" << root.metrics.toggle 
                      << "%, FSM=" << root.metrics.fsm << "%" << std::endl;
            std::cout << "  Children: " << root.children.size() << std::endl;
            
            // Show first few children as examples
            int count = 0;
            for (const auto& [hierName, childNode] : root.children) {
                if (count++ < 3) {
                    std::cout << "    Child: " << childNode.name << " [" << hierName << "] "
                              << "(Score: " << childNode.metrics.score << "%)" << std::endl;
                }
            }
            if (root.children.size() > 3) {
                std::cout << "    ... and " << (root.children.size() - 3) << " more children" << std::endl;
            }
        }
        
        std::cout << "\n✓ Parser test completed successfully!" << std::endl;
        return 0;
    } else {
        std::cout << "✗ Failed to parse hierarchy file" << std::endl;
        return 1;
    }
}