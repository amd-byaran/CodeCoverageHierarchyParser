#pragma once
#include "CoverageData.h"
#include <string>
#include <fstream>

namespace CodeCoverageHierarchyParser {

    class HierarchyParser {
    public:
        static bool parseHierarchyFile(const std::string& filename, std::vector<HierarchyNode>& hierarchy);
        
    private:
        // Original methods (kept for compatibility)
        static int getIndentLevel(const std::string& line);
        static HierarchyNode parseHierarchyLine(const std::string& line);
        static void buildHierarchyTree(std::vector<HierarchyNode>& flatList, std::vector<HierarchyNode>& tree);
        static CoverageMetrics parseCoverageMetrics(const std::string& line);
        static std::string extractModuleName(const std::string& line);
        static std::string trim(const std::string& str);
        static std::vector<std::string> split(const std::string& str, char delimiter);
        
        // ULTRA-FAST methods for maximum performance
        static bool parseHierarchyLineFast(const char* lineStart, size_t lineLength, HierarchyNode& node);
        static double parseDoubleFast(const char*& p, const char* end);
        static void buildHierarchyTreeFast(std::vector<HierarchyNode>& flatList, std::vector<HierarchyNode>& tree);
    };

} // namespace CodeCoverageHierarchyParser
