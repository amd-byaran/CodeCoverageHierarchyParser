#pragma once

#include "HierarchyParser.h"
#include "CoverageData.h"
#include <msclr\marshal_cppstd.h>
#include <vector>

using namespace System;
using namespace System::Collections::Generic;
using namespace msclr::interop;

namespace CodeCoverageHierarchyParserNet {

    // Managed wrapper for CoverageMetrics
    public ref class CoverageMetricsNet {
    public:
        property double Score;
        property double Line;
        property double Condition;
        property double Toggle;
        property double Fsm;

        CoverageMetricsNet() {
            Score = 0.0;
            Line = 0.0;
            Condition = 0.0;
            Toggle = 0.0;
            Fsm = 0.0;
        }

        CoverageMetricsNet(const CodeCoverageHierarchyParser::CoverageMetrics& native) {
            Score = native.score;
            Line = native.line;
            Condition = native.condition;
            Toggle = native.toggle;
            Fsm = native.fsm;
        }
    };

    // Managed wrapper for HierarchyNode (simplified)
    public ref class HierarchyNodeNet {
    public:
        property String^ Name;
        property String^ HierarchicalName;
        property int IndentLevel;
        property CoverageMetricsNet^ Metrics;

        HierarchyNodeNet() {
            Name = "";
            HierarchicalName = "";
            IndentLevel = 0;
            Metrics = gcnew CoverageMetricsNet();
        }

        HierarchyNodeNet(const CodeCoverageHierarchyParser::HierarchyNode& native) {
            Name = marshal_as<String^>(native.name);
            HierarchicalName = marshal_as<String^>(native.hierarchicalName);
            IndentLevel = native.indentLevel;
            Metrics = gcnew CoverageMetricsNet(native.metrics);
        }
    };

    // Main managed wrapper class
    public ref class HierarchyParserNet {
    private:
        std::vector<CodeCoverageHierarchyParser::HierarchyNode>* m_nativeHierarchy;

        // Helper method for recursive search
        void SearchNodesByName(const std::vector<CodeCoverageHierarchyParser::HierarchyNode>& nodes, 
                              const std::string& pattern, 
                              List<String^>^ results) {
            for (const auto& node : nodes) {
                if (node.name.find(pattern) != std::string::npos) {
                    results->Add(marshal_as<String^>(node.hierarchicalName));
                }
                
                // Search children
                std::vector<CodeCoverageHierarchyParser::HierarchyNode> childNodes;
                for (const auto& pair : node.children) {
                    childNodes.push_back(pair.second);
                }
                if (!childNodes.empty()) {
                    SearchNodesByName(childNodes, pattern, results);
                }
            }
        }

        // Helper method to find a specific node
        bool FindNodeByPath(const std::vector<CodeCoverageHierarchyParser::HierarchyNode>& nodes,
                           const std::string& path,
                           CodeCoverageHierarchyParser::CoverageMetrics& metrics) {
            for (const auto& node : nodes) {
                if (node.hierarchicalName == path) {
                    metrics = node.metrics;
                    return true;
                }
                
                // Search children
                std::vector<CodeCoverageHierarchyParser::HierarchyNode> childNodes;
                for (const auto& pair : node.children) {
                    childNodes.push_back(pair.second);
                }
                if (!childNodes.empty() && FindNodeByPath(childNodes, path, metrics)) {
                    return true;
                }
            }
            return false;
        }

        // Helper method to count nodes
        int CountNodes(const std::vector<CodeCoverageHierarchyParser::HierarchyNode>& nodes) {
            int count = nodes.size();
            for (const auto& node : nodes) {
                std::vector<CodeCoverageHierarchyParser::HierarchyNode> childNodes;
                for (const auto& pair : node.children) {
                    childNodes.push_back(pair.second);
                }
                if (!childNodes.empty()) {
                    count += CountNodes(childNodes);
                }
            }
            return count;
        }

    public:
        HierarchyParserNet() {
            m_nativeHierarchy = new std::vector<CodeCoverageHierarchyParser::HierarchyNode>();
        }

        ~HierarchyParserNet() {
            this->!HierarchyParserNet();
        }

        !HierarchyParserNet() {
            delete m_nativeHierarchy;
            m_nativeHierarchy = nullptr;
        }

        // Parse hierarchy file
        bool ParseHierarchyFile(String^ filePath) {
            std::string nativePath = marshal_as<std::string>(filePath);
            return CodeCoverageHierarchyParser::HierarchyParser::parseHierarchyFile(nativePath, *m_nativeHierarchy);
        }

        // Get all hierarchy nodes (top level only for simplicity)
        List<HierarchyNodeNet^>^ GetHierarchy() {
            List<HierarchyNodeNet^>^ managedHierarchy = gcnew List<HierarchyNodeNet^>();
            
            for (const auto& node : *m_nativeHierarchy) {
                managedHierarchy->Add(gcnew HierarchyNodeNet(node));
            }
            
            return managedHierarchy;
        }

        // Find instances by name pattern
        List<String^>^ FindInstancesByName(String^ searchPattern) {
            std::string nativePattern = marshal_as<std::string>(searchPattern);
            List<String^>^ foundPaths = gcnew List<String^>();
            
            SearchNodesByName(*m_nativeHierarchy, nativePattern, foundPaths);
            return foundPaths;
        }

        // Get coverage metrics for a specific instance
        CoverageMetricsNet^ GetInstanceCoverage(String^ instancePath) {
            std::string nativePath = marshal_as<std::string>(instancePath);
            CodeCoverageHierarchyParser::CoverageMetrics metrics;
            
            if (FindNodeByPath(*m_nativeHierarchy, nativePath, metrics)) {
                return gcnew CoverageMetricsNet(metrics);
            }
            
            return nullptr;
        }

        // Get node count for performance metrics
        int GetNodeCount() {
            return CountNodes(*m_nativeHierarchy);
        }
    };
}