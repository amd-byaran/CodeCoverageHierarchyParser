#pragma once
#include <string>
#include <vector>

namespace CodeCoverageHierarchyParser {

    class Utils {
    public:
        static std::string trim(const std::string& str);
        static std::vector<std::string> split(const std::string& str, char delimiter);
        static std::vector<std::string> split(const std::string& str, const std::string& delimiter);
        static bool isNumber(const std::string& str);
        static double parseDouble(const std::string& str);
        static bool startsWith(const std::string& str, const std::string& prefix);
        static bool endsWith(const std::string& str, const std::string& suffix);
        static std::string toLower(const std::string& str);
        static bool fileExists(const std::string& filename);
        static size_t getFileSize(const std::string& filename);
    };

} // namespace CodeCoverageHierarchyParser
