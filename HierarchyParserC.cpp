#include "HierarchyParserC.h"
#include "HierarchyParser.h"
#include <vector>
#include <string>
#include <sstream>

using namespace CodeCoverageHierarchyParser;

struct HierarchyParserWrapper {
    std::vector<HierarchyNode> hierarchy;
};

// Helper functions for recursive operations
void searchNodesByName(const std::vector<HierarchyNode>& nodes, const std::string& pattern, std::vector<std::string>& results) {
    for (const auto& node : nodes) {
        if (node.name.find(pattern) != std::string::npos) {
            results.push_back(node.hierarchicalName);
        }
        
        // Search children
        std::vector<HierarchyNode> childNodes;
        for (const auto& pair : node.children) {
            childNodes.push_back(pair.second);
        }
        if (!childNodes.empty()) {
            searchNodesByName(childNodes, pattern, results);
        }
    }
}

bool findNodeByPath(const std::vector<HierarchyNode>& nodes, const std::string& path, CoverageMetrics& metrics) {
    for (const auto& node : nodes) {
        if (node.hierarchicalName == path) {
            metrics = node.metrics;
            return true;
        }
        
        // Search children
        std::vector<HierarchyNode> childNodes;
        for (const auto& pair : node.children) {
            childNodes.push_back(pair.second);
        }
        if (!childNodes.empty() && findNodeByPath(childNodes, path, metrics)) {
            return true;
        }
    }
    return false;
}

int countNodes(const std::vector<HierarchyNode>& nodes) {
    int count = static_cast<int>(nodes.size());
    for (const auto& node : nodes) {
        std::vector<HierarchyNode> childNodes;
        for (const auto& pair : node.children) {
            childNodes.push_back(pair.second);
        }
        if (!childNodes.empty()) {
            count += countNodes(childNodes);
        }
    }
    return count;
}

// C interface implementation
extern "C" {
    
HierarchyParserHandle CreateHierarchyParser() {
    return new HierarchyParserWrapper();
}

void DestroyHierarchyParser(HierarchyParserHandle handle) {
    delete static_cast<HierarchyParserWrapper*>(handle);
}

bool ParseHierarchyFile(HierarchyParserHandle handle, const char* filePath) {
    auto* wrapper = static_cast<HierarchyParserWrapper*>(handle);
    return HierarchyParser::parseHierarchyFile(std::string(filePath), wrapper->hierarchy);
}

int GetNodeCount(HierarchyParserHandle handle) {
    auto* wrapper = static_cast<HierarchyParserWrapper*>(handle);
    return countNodes(wrapper->hierarchy);
}

int FindInstancesByName(HierarchyParserHandle handle, const char* pattern, char* pathBuffer, int bufferSize) {
    auto* wrapper = static_cast<HierarchyParserWrapper*>(handle);
    std::vector<std::string> results;
    searchNodesByName(wrapper->hierarchy, std::string(pattern), results);
    
    if (pathBuffer && bufferSize > 0) {
        std::ostringstream oss;
        for (size_t i = 0; i < results.size(); i++) {
            if (i > 0) oss << "\n";
            oss << results[i];
        }
        std::string allPaths = oss.str();
        
        int copySize = std::min(static_cast<int>(allPaths.size()), bufferSize - 1);
        memcpy(pathBuffer, allPaths.c_str(), copySize);
        pathBuffer[copySize] = '\0';
    }
    
    return static_cast<int>(results.size());
}

bool GetInstanceCoverage(HierarchyParserHandle handle, const char* instancePath, 
                        double* score, double* line, double* condition, double* toggle, double* fsm) {
    auto* wrapper = static_cast<HierarchyParserWrapper*>(handle);
    CoverageMetrics metrics;
    
    if (findNodeByPath(wrapper->hierarchy, std::string(instancePath), metrics)) {
        if (score) *score = metrics.score;
        if (line) *line = metrics.line;
        if (condition) *condition = metrics.condition;
        if (toggle) *toggle = metrics.toggle;
        if (fsm) *fsm = metrics.fsm;
        return true;
    }
    
    return false;
}

}