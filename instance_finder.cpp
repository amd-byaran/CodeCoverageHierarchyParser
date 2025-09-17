#include "HierarchyParser.h"
#include <iostream>
#include <functional>

using namespace CodeCoverageHierarchyParser;

// Utility function to find all instances matching a pattern
std::vector<std::string> findInstancesByName(const std::vector<HierarchyNode>& hierarchy, const std::string& searchPattern) {
    std::vector<std::string> foundPaths;
    
    std::function<void(const std::vector<HierarchyNode>&)> searchNodes = 
        [&](const std::vector<HierarchyNode>& nodes) {
            for (const auto& node : nodes) {
                // Check if the node name contains the search pattern
                if (node.name.find(searchPattern) != std::string::npos) {
                    foundPaths.push_back(node.hierarchicalName);
                }
                
                // Recursively search children
                std::vector<HierarchyNode> childNodes;
                for (const auto& [hierName, child] : node.children) {
                    childNodes.push_back(child);
                }
                if (!childNodes.empty()) {
                    searchNodes(childNodes);
                }
            }
        };
    
    searchNodes(hierarchy);
    return foundPaths;
}

// Utility function to get coverage info for a specific instance
bool getInstanceCoverage(const std::vector<HierarchyNode>& hierarchy, const std::string& instancePath, CoverageMetrics& metrics) {
    std::function<bool(const std::vector<HierarchyNode>&)> searchForInstance = 
        [&](const std::vector<HierarchyNode>& nodes) -> bool {
            for (const auto& node : nodes) {
                if (node.hierarchicalName == instancePath) {
                    metrics = node.metrics;
                    return true;
                }
                
                // Recursively search children
                std::vector<HierarchyNode> childNodes;
                for (const auto& [hierName, child] : node.children) {
                    childNodes.push_back(child);
                }
                if (!childNodes.empty() && searchForInstance(childNodes)) {
                    return true;
                }
            }
            return false;
        };
    
    return searchForInstance(hierarchy);
}

int main(int argc, char* argv[]) {
    std::cout << "🔍 Instance Finder Utility" << std::endl;
    std::cout << "=========================" << std::endl;
    
    std::string searchPattern = "uapg_glue_logic";
    if (argc > 1) {
        searchPattern = argv[1];
    }
    
    std::cout << "Searching for instances containing: '" << searchPattern << "'" << std::endl;
    std::cout << "Loading hierarchy file: data/hierarchy.txt" << std::endl;
    
    std::vector<HierarchyNode> hierarchy;
    bool success = HierarchyParser::parseHierarchyFile("data/hierarchy.txt", hierarchy);
    
    if (!success) {
        std::cerr << "❌ Failed to parse hierarchy file" << std::endl;
        return 1;
    }
    
    auto foundPaths = findInstancesByName(hierarchy, searchPattern);
    
    std::cout << "\n📊 Results:" << std::endl;
    std::cout << "Found " << foundPaths.size() << " instances matching '" << searchPattern << "'" << std::endl;
    
    if (foundPaths.empty()) {
        std::cout << "No instances found." << std::endl;
        return 0;
    }
    
    std::cout << "\n📝 Instance Paths and Coverage:" << std::endl;
    for (size_t i = 0; i < foundPaths.size(); i++) {
        const auto& path = foundPaths[i];
        CoverageMetrics metrics;
        
        if (getInstanceCoverage(hierarchy, path, metrics)) {
            std::cout << "  " << (i + 1) << ". " << path << std::endl;
            std::cout << "     Coverage: Score=" << metrics.score << "%, Line=" << metrics.line 
                      << "%, Condition=" << metrics.condition << "%, Toggle=" << metrics.toggle 
                      << "%, FSM=" << metrics.fsm << "%" << std::endl;
        } else {
            std::cout << "  " << (i + 1) << ". " << path << " (coverage data not found)" << std::endl;
        }
    }
    
    // Calculate average coverage
    double totalScore = 0.0, totalLine = 0.0, totalCondition = 0.0, totalToggle = 0.0, totalFsm = 0.0;
    int validMetrics = 0;
    
    for (const auto& path : foundPaths) {
        CoverageMetrics metrics;
        if (getInstanceCoverage(hierarchy, path, metrics)) {
            totalScore += metrics.score;
            totalLine += metrics.line;
            totalCondition += metrics.condition;
            totalToggle += metrics.toggle;
            totalFsm += metrics.fsm;
            validMetrics++;
        }
    }
    
    if (validMetrics > 0) {
        std::cout << "\n📊 Average Coverage for '" << searchPattern << "' instances:" << std::endl;
        std::cout << "     Score: " << (totalScore / validMetrics) << "%" << std::endl;
        std::cout << "     Line: " << (totalLine / validMetrics) << "%" << std::endl;
        std::cout << "     Condition: " << (totalCondition / validMetrics) << "%" << std::endl;
        std::cout << "     Toggle: " << (totalToggle / validMetrics) << "%" << std::endl;
        std::cout << "     FSM: " << (totalFsm / validMetrics) << "%" << std::endl;
    }
    
    return 0;
}