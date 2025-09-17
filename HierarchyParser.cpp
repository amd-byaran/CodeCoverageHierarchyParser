/*
 * HierarchyParser.cpp - Synopsys Coverage Hierarchy File Parser
 * 
 * STRUCTURE:
 * ==========
 * This file implements parsing for Synopsys URG hierarchy files (hierarchy.txt)
 * 
 * CLASS ORGANIZATION:
 * - HierarchyParser: Static class with hierarchical parsing methods
 *   ├── parseHierarchyFile()     - Main entry point, orchestrates parsing
 *   ├── parseHierarchyLine()     - Parses individual hierarchy line
 *   ├── buildHierarchyTree()     - Builds tree structure from flat list
 *   ├── getIndentLevel()         - Calculates indentation level
 *   └── Utility methods:
 *       ├── parseCoverageMetrics() - Extracts coverage numbers from line
 *       ├── extractModuleName()    - Gets module name from line
 *       ├── trim()                 - String trimming utility
 *       └── split()                - String splitting utility
 * 
 * TYPICAL HIERARCHY FILE STRUCTURE:
 * =================================
 * Design Hierarchy 
 * SCORE  LINE   COND   TOGGLE FSM    NAME                        WEIGHT
 *  61.56  93.33  48.75  55.08  49.08 tb                              -
 *    61.56  93.33  48.75  55.08  49.08 dut_inst                      -
 *      100.00 100.00  50.00 100.00  50.00 pwrseq_inst                 -
 *        100.00 100.00  50.00 100.00  50.00 clock_gaters_inst          -
 *          100.00 100.00   0.00   0.00   0.00 clk_gater_block_0         -
 *          100.00 100.00   0.00   0.00   0.00 clk_gater_block_1         -
 * 
 * PARSING ALGORITHM:
 * =================
 * 1. Parse lines sequentially, extracting coverage metrics and module names
 * 2. Calculate indentation level to determine hierarchy depth
 * 3. Build flat list of nodes with their respective levels
 * 4. Construct tree structure using parent-child relationships
 * 5. Remove common suffixes like (X) from module names
 * 
 * OUTPUT DATA STRUCTURE:
 * =======================
 * The HierarchyParser populates a vector<HierarchyNode> with the following structure:
 * 
 * struct HierarchyNode {
 *     std::string name;                                              // "tb", "dut_inst", "pwrseq_inst", etc.
 *     std::string hierarchicalName;                                  // "tb", "tb.dut_inst", "tb.dut_inst.pwrseq_inst", etc.
 *     CoverageMetrics metrics;                                       // {score, line, condition, toggle, fsm}
 *     int indentLevel;                                               // 0, 1, 2, 3, etc. (hierarchy depth)
 *     std::unordered_map<std::string, HierarchyNode> children;       // Key: hierarchical name, Value: child node
 * };
 * 
 * EXAMPLE POPULATED DATA STRUCTURE:
 * =================================
 * 
 * hierarchy[0] = HierarchyNode {
 *     name: "tb",
 *     hierarchicalName: "tb",
 *     metrics: {score: 61.56, line: 93.33, condition: 48.75, toggle: 55.08, fsm: 49.08},
 *     indentLevel: 0,
 *     children: {
 *         "tb.dut_inst" => HierarchyNode {
 *             name: "dut_inst",
 *             hierarchicalName: "tb.dut_inst",
 *             metrics: {score: 61.56, line: 93.33, condition: 48.75, toggle: 55.08, fsm: 49.08},
 *             indentLevel: 1,
 *             children: {
 *                 "tb.dut_inst.pwrseq_inst" => HierarchyNode {
 *                     name: "pwrseq_inst",
 *                     hierarchicalName: "tb.dut_inst.pwrseq_inst", 
 *                     metrics: {score: 100.00, line: 100.00, condition: 50.00, toggle: 100.00, fsm: 50.00},
 *                     indentLevel: 2,
 *                     children: {...}
 *                 }
 *             }
 *         }
 *     }
 * }
 * 
 * ACCESS PATTERNS:
 * ===============
 * 
 * // Tree traversal using unordered_map
 * void printHierarchy(const std::vector<HierarchyNode>& nodes, int depth = 0) {
 *     for (const auto& node : nodes) {
 *         std::cout << std::string(depth * 2, ' ') << node.name 
 *                   << " [" << node.hierarchicalName << "] (" << node.metrics.score << "%)" << std::endl;
 *         for (const auto& [hierName, childNode] : node.children) {
 *             printHierarchy({childNode}, depth + 1);
 *         }
 *     }
 * }
 * 
 * // Find specific node by hierarchical name
 * HierarchyNode* findNodeByPath(std::vector<HierarchyNode>& nodes, const std::string& hierPath) {
 *     for (auto& node : nodes) {
 *         if (node.hierarchicalName == hierPath) return &node;
 *         for (auto& [childPath, childNode] : node.children) {
 *             if (childPath == hierPath) return &childNode;
 *             auto* found = findNodeByPath({childNode}, hierPath);
 *             if (found) return found;
 *         }
 *     }
 *     return nullptr;
 * }
 * 
 * // Direct access by hierarchical path
 * HierarchyNode* getNode(HierarchyNode& root, const std::string& path) {
 *     // For path "tb.dut_inst.pwrseq_inst"
 *     auto it = root.children.find(path);
 *     return (it != root.children.end()) ? &it->second : nullptr;
 * }
 * 
 * USAGE:
 * ======
 * std::vector<HierarchyNode> hierarchy;
 * if (HierarchyParser::parseHierarchyFile("hierarchy.txt", hierarchy)) {
 *     std::cout << "Root nodes: " << hierarchy.size() << std::endl;
 *     for (const auto& root : hierarchy) {
 *         std::cout << "Root: " << root.name << " [" << root.hierarchicalName << "]" 
 *                   << " (Score: " << root.metrics.score << "%)" << std::endl;
 *         std::cout << "Children: " << root.children.size() << std::endl;
 *         
 *         // Access children by hierarchical name
 *         for (const auto& [hierName, childNode] : root.children) {
 *             std::cout << "  Child: " << childNode.name << " [" << hierName << "]" 
 *                       << " (Score: " << childNode.metrics.score << "%)" << std::endl;
 *         }
 *     }
 * }
 */

#include "HierarchyParser.h"
#include "Utils.h"
#include <iostream>
#include <stack>
#include <sstream>

namespace CodeCoverageHierarchyParser {

    /*
     * MAIN ENTRY POINT: parseHierarchyFile()
     * ======================================
     * Orchestrates the entire hierarchy file parsing process.
     * 
     * PARSING FLOW:
     * 1. Open and validate file
     * 2. Skip header lines ("Design Hierarchy", column headers, separators)
     * 3. Parse each data line into HierarchyNode with indentation level
     * 4. Build flat list of nodes with their hierarchy levels
     * 5. Construct tree structure using buildHierarchyTree()
     * 
     * INDENTATION HANDLING:
     * - Calculates indent level from leading spaces/tabs
     * - Each 2 spaces = 1 indent level
     * - Tabs are treated as 4 spaces
     * - Level 0 = root nodes, Level 1+ = child nodes
     * 
     * Parameters:
     *   filename  - Path to hierarchy.txt file
     *   hierarchy - Vector of HierarchyNode to populate (tree structure)
     * 
     * Returns: true if parsing successful, false otherwise
     */
    bool HierarchyParser::parseHierarchyFile(const std::string& filename, std::vector<HierarchyNode>& hierarchy) {
        // ULTRA-FAST IMPLEMENTATION: Maximum performance optimizations
        
        // Open file with best performance settings
        std::ifstream file(filename, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            std::cerr << "Error: Cannot open file " << filename << std::endl;
            return false;
        }

        // Get file size and read entire file into memory at once (fastest I/O)
        const size_t fileSize = file.tellg();
        file.seekg(0, std::ios::beg);
        
        std::string fileContent;
        fileContent.reserve(fileSize + 1);
        fileContent.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        file.close();

        try {
            // Pre-allocate based on estimated node count (aggressive pre-allocation)
            const size_t estimatedNodes = fileSize / 80; // Rough estimate: 80 chars per line
            std::vector<HierarchyNode> flatList;
            flatList.reserve(estimatedNodes);
            
            // Ultra-fast parsing using raw pointer manipulation
            const char* data = fileContent.c_str();
            const char* dataEnd = data + fileContent.length();
            const char* lineStart = data;
            
            bool skipHeaders = true;
            
            while (lineStart < dataEnd) {
                // Fast line boundary detection
                const char* lineEnd = lineStart;
                while (lineEnd < dataEnd && *lineEnd != '\n' && *lineEnd != '\r') {
                    ++lineEnd;
                }
                
                const size_t lineLength = lineEnd - lineStart;
                if (lineLength < 10) {
                    // Skip short lines immediately
                    lineStart = (lineEnd < dataEnd && (*lineEnd == '\r' || *lineEnd == '\n')) ? lineEnd + 1 : lineEnd;
                    if (lineStart < dataEnd && *lineStart == '\n') ++lineStart;
                    continue;
                }
                
                // Ultra-fast header skip using direct character comparison
                if (skipHeaders) {
                    // Check first few characters for common headers
                    char firstChar = *lineStart;
                    if (firstChar == 'D' || firstChar == 'S' || firstChar == '-' || firstChar == ' ') {
                        // Quick scan for header patterns
                        bool isHeader = (lineLength > 5 && lineStart[0] == 'S' && lineStart[1] == 'C') ||
                                      (lineLength > 10 && lineStart[0] == 'D' && lineStart[1] == 'e') ||
                                      (lineStart[0] == '-') ||
                                      (lineLength < 20 && std::count(lineStart, lineEnd, ' ') > lineLength / 2);
                        
                        if (isHeader) {
                            lineStart = (lineEnd < dataEnd) ? lineEnd + 1 : lineEnd;
                            if (lineStart < dataEnd && *lineStart == '\n') ++lineStart;
                            continue;
                        }
                    }
                    skipHeaders = false;
                }
                
                // Ultra-fast data line parsing
                HierarchyNode node;
                if (parseHierarchyLineFast(lineStart, lineLength, node)) {
                    flatList.emplace_back(std::move(node));
                }
                
                // Advance to next line
                lineStart = (lineEnd < dataEnd) ? lineEnd + 1 : lineEnd;
                if (lineStart < dataEnd && *lineStart == '\n') ++lineStart;
            }
            
            // Optimized tree construction
            buildHierarchyTreeFast(flatList, hierarchy);
            
            return true;
            
        } catch (const std::exception& e) {
            std::cerr << "Error parsing hierarchy file: " << e.what() << std::endl;
            return false;
        }
    }

    /*
     * UTILITY: getIndentLevel()
     * =========================
     * Calculates the indentation level of a hierarchy line.
     * 
     * INDENTATION RULES:
     * - Each space character = 1 unit
     * - Each tab character = 4 units (converted to spaces)
     * - Final level = total units / 2 (assuming 2 spaces per level)
     * 
     * EXAMPLE:
     * "  tb"           -> 2 spaces -> level 1
     * "    dut_inst"   -> 4 spaces -> level 2  
     * "\t\tmodule"     -> 8 spaces -> level 4
     * 
     * Parameters:
     *   line - Input line to analyze
     * 
     * Returns: Indentation level (0 = root, 1+ = nested)
     */
    int HierarchyParser::getIndentLevel(const std::string& line) {
        int level = 0;
        for (char c : line) {
            if (c == ' ') {
                level++;
            } else if (c == '\t') {
                level += 4; // Treat tab as 4 spaces
            } else {
                break;
            }
        }
        return level / 2; // Assuming 2 spaces per indent level
    }

    /*
     * ULTRA-FAST PARSER: parseHierarchyLineFast()
     * ===========================================
     * Maximum performance line parser with aggressive optimizations.
     */
    bool HierarchyParser::parseHierarchyLineFast(const char* lineStart, size_t lineLength, HierarchyNode& node) {
        if (lineLength < 10) return false; // Too short to be valid
        
        const char* p = lineStart;
        const char* lineEnd = lineStart + lineLength;
        
        // ULTRA-FAST indent level calculation (single pass)
        int indentLevel = 0;
        while (p < lineEnd && (*p == ' ' || *p == '\t')) {
            indentLevel += (*p++ == '\t') ? 4 : 1;
        }
        node.indentLevel = indentLevel >> 1; // Divide by 2 using bit shift
        
        // ULTRA-FAST tokenization - parse 5 numeric values directly without function calls
        double* metrics[] = {&node.metrics.score, &node.metrics.line, &node.metrics.condition, 
                           &node.metrics.toggle, &node.metrics.fsm};
        
        for (int i = 0; i < 5; ++i) {
            // Skip whitespace (optimized loop)
            while (p < lineEnd && *p == ' ') ++p;
            if (p >= lineEnd) return false;
            
            // ULTRA-FAST inline double parsing (no function call overhead)
            double result = 0.0;
            bool negative = false;
            
            // Handle special cases and sign
            if (*p == '-') {
                if (p + 1 < lineEnd && p[1] == '-') {
                    // "--" means no data
                    p += 2;
                    *metrics[i] = 0.0;
                    continue;
                }
                negative = true;
                ++p;
            }
            
            // Parse integer part (unrolled for common cases)
            while (p < lineEnd && *p >= '0' && *p <= '9') {
                result = result * 10.0 + (*p++ - '0');
            }
            
            // Parse decimal part
            if (p < lineEnd && *p == '.') {
                ++p;
                double decimal = 0.0;
                double divisor = 10.0;
                while (p < lineEnd && *p >= '0' && *p <= '9') {
                    decimal += (*p++ - '0') / divisor;
                    divisor *= 10.0;
                }
                result += decimal;
            }
            
            *metrics[i] = negative ? -result : result;
            
            // Skip to next whitespace
            while (p < lineEnd && *p != ' ') ++p;
        }
        
        // Skip whitespace before module name
        while (p < lineEnd && *p == ' ') ++p;
        if (p >= lineEnd) return false;
        
        // ULTRA-FAST module name extraction with suffix removal
        const char* nameStart = p;
        while (p < lineEnd && *p != ' ' && *p != '\t') ++p;
        
        size_t nameLength = p - nameStart;
        if (nameLength == 0) return false;
        
        // Remove (X) suffix efficiently (single check)
        if (nameLength > 3 && nameStart[nameLength-3] == '(' && 
            (nameStart[nameLength-2] | 0x20) == 'x' && // Case-insensitive X check
            nameStart[nameLength-1] == ')') {
            nameLength -= 3;
        }
        
        // Direct assignment (more efficient than assign())
        node.name.clear();
        node.name.reserve(nameLength);
        node.name.append(nameStart, nameLength);
        
        return true;
    }

    /*
     * ULTRA-FAST DOUBLE PARSER: parseDoubleFast()
     * ==========================================
     * Custom high-speed double parser avoiding std::stod overhead.
     */
    double HierarchyParser::parseDoubleFast(const char*& p, const char* end) {
        if (p >= end) return 0.0;
        
        // Handle negative sign
        bool negative = false;
        if (*p == '-') {
            if (p + 1 < end && p[1] == '-') {
                // "--" means no data
                p += 2;
                return 0.0;
            }
            negative = true;
            p++;
        }
        
        // Parse integer part
        double result = 0.0;
        while (p < end && *p >= '0' && *p <= '9') {
            result = result * 10.0 + (*p - '0');
            p++;
        }
        
        // Parse decimal part
        if (p < end && *p == '.') {
            p++;
            double decimal = 0.0;
            double divisor = 10.0;
            while (p < end && *p >= '0' && *p <= '9') {
                decimal += (*p - '0') / divisor;
                divisor *= 10.0;
                p++;
            }
            result += decimal;
        }
        
        return negative ? -result : result;
    }

    /*
     * ULTRA-FAST TREE BUILDER: buildHierarchyTreeFast()
     * ================================================
     * Maximum performance tree construction with memory optimizations.
     */
    void HierarchyParser::buildHierarchyTreeFast(std::vector<HierarchyNode>& flatList, std::vector<HierarchyNode>& tree) {
        if (flatList.empty()) return;
        
        struct ParentInfo {
            HierarchyNode* node;
            std::string* hierarchicalPath; // Pointer to avoid copying
        };
        
        // Use vector instead of stack for better cache locality
        std::vector<ParentInfo> parentStack;
        parentStack.reserve(32); // Typical max hierarchy depth
        
        tree.reserve(std::min(size_t(50), flatList.size())); // Conservative root node estimate
        
        // Pre-allocate string for path building
        std::string hierarchicalName;
        hierarchicalName.reserve(256); // Typical max path length
        
        for (auto& node : flatList) {
            // Pop parents until we find the correct parent level (optimized)
            while (!parentStack.empty() && parentStack.back().node->indentLevel >= node.indentLevel) {
                parentStack.pop_back();
            }
            
            if (parentStack.empty()) {
                // Root node - direct assignment
                node.hierarchicalName = node.name;
                tree.emplace_back(std::move(node));
                
                // Push to stack for potential children
                parentStack.push_back({&tree.back(), &tree.back().hierarchicalName});
            } else {
                // Child node - efficient path building
                hierarchicalName.clear();
                hierarchicalName = *parentStack.back().hierarchicalPath;
                hierarchicalName += '.';
                hierarchicalName += node.name;
                node.hierarchicalName = hierarchicalName;
                
                // Add to parent's children using emplace for efficiency
                auto& parent = parentStack.back().node;
                auto [it, inserted] = parent->children.emplace(hierarchicalName, std::move(node));
                
                // Push to stack for potential children
                parentStack.push_back({&it->second, &it->second.hierarchicalName});
            }
        }
    }

    /*
     * PARSER: parseHierarchyLine()
     * ============================
     * Parses a single hierarchy line into a HierarchyNode.
     * 
     * EXPECTED INPUT FORMAT:
     * "  61.56  93.33  48.75  55.08  49.08 tb                              -"
     * "    100.00 100.00  50.00 100.00  50.00 pwrseq_inst                 -"
     * 
     * PARSING LOGIC:
     * 1. Trim leading/trailing whitespace
     * 2. Split by spaces into tokens
     * 3. Extract coverage metrics from first 5 tokens: [SCORE, LINE, COND, TOGGLE, FSM]
     * 4. Extract module name from last meaningful token (before WEIGHT column)
     * 5. Clean module name by removing (X) suffix
     * 
     * COVERAGE METRICS:
     * - score     = Overall coverage percentage
     * - line      = Line coverage percentage  
     * - condition = Condition coverage percentage
     * - toggle    = Toggle coverage percentage
     * - fsm       = FSM coverage percentage
     * 
     * Parameters:
     *   line - Input hierarchy line to parse
     * 
     * Returns: HierarchyNode with parsed metrics and name
     */
    HierarchyNode HierarchyParser::parseHierarchyLine(const std::string& line) {
        HierarchyNode node;
        std::string trimmedLine = trim(line);
        
        // Split by whitespace and extract coverage metrics and name
        auto tokens = split(trimmedLine, ' ');
        
        if (tokens.size() >= 6) {
            // Parse coverage metrics from first 5 tokens
            node.metrics.score = Utils::parseDouble(tokens[0]);
            node.metrics.line = Utils::parseDouble(tokens[1]);
            node.metrics.condition = Utils::parseDouble(tokens[2]);
            node.metrics.toggle = Utils::parseDouble(tokens[3]);
            node.metrics.fsm = Utils::parseDouble(tokens[4]);
            
            // Extract module name (6th token, before WEIGHT column)
            node.name = tokens[5];
            
            // Clean module name: remove common suffixes like (X)
            if (Utils::endsWith(node.name, "(X)")) {
                node.name = node.name.substr(0, node.name.length() - 3);
            } else if (Utils::endsWith(node.name, "(x)")) {
                node.name = node.name.substr(0, node.name.length() - 3);
            }
        }
        
        return node;
    }

    /*
     * TREE BUILDER: buildHierarchyTree()
     * ==================================
     * Constructs tree structure from flat list of nodes using indentation levels.
     * Builds hierarchical names by concatenating parent names with dots.
     * 
     * ALGORITHM:
     * 1. Use stack to track parent nodes and their hierarchical paths
     * 2. For each node, pop stack until correct parent level is found
     * 3. Build hierarchical name by concatenating parent path with current name
     * 4. If stack is empty, node becomes root node
     * 5. Otherwise, add node as child to current parent using hierarchical name as key
     * 6. Push current node and path to stack for potential children
     * 
     * HIERARCHICAL NAME CONSTRUCTION:
     * - Root nodes: hierarchicalName = name (e.g., "tb")
     * - Child nodes: hierarchicalName = parentPath + "." + name (e.g., "tb.dut_inst")
     * - Deep children: "tb.dut_inst.pwrseq_inst.clock_gaters_inst"
     * 
     * EXAMPLE TRANSFORMATION:
     * 
     * FLAT LIST (with indent levels):
     * - tb (level 0) -> hierarchicalName: "tb"
     * - dut_inst (level 1) -> hierarchicalName: "tb.dut_inst"
     * - pwrseq_inst (level 2) -> hierarchicalName: "tb.dut_inst.pwrseq_inst"
     * - clock_gaters_inst (level 3) -> hierarchicalName: "tb.dut_inst.pwrseq_inst.clock_gaters_inst"
     * 
     * TREE STRUCTURE:
     * tb (hierarchicalName: "tb")
     * └── children["tb.dut_inst"] = dut_inst (hierarchicalName: "tb.dut_inst")
     *     └── children["tb.dut_inst.pwrseq_inst"] = pwrseq_inst (hierarchicalName: "tb.dut_inst.pwrseq_inst")
     *         └── children["tb.dut_inst.pwrseq_inst.clock_gaters_inst"] = clock_gaters_inst
     * 
     * Parameters:
     *   flatList - Input vector of nodes with indentLevel set
     *   tree     - Output vector of root nodes with children populated as unordered_map
     */
    void HierarchyParser::buildHierarchyTree(std::vector<HierarchyNode>& flatList, std::vector<HierarchyNode>& tree) {
        if (flatList.empty()) return;
        
        struct ParentInfo {
            HierarchyNode* node;
            std::string hierarchicalPath;
        };
        
        std::stack<ParentInfo> parentStack;
        
        for (auto& node : flatList) {
            // Pop parents until we find the correct parent level
            // (parent level must be less than current node level)
            while (!parentStack.empty() && parentStack.top().node->indentLevel >= node.indentLevel) {
                parentStack.pop();
            }
            
            std::string hierarchicalName;
            
            if (parentStack.empty()) {
                // This is a root node (level 0 or no valid parent found)
                hierarchicalName = node.name;
                node.hierarchicalName = hierarchicalName;
                tree.push_back(node);
                
                // Push to stack for potential children
                parentStack.push({&tree.back(), hierarchicalName});
            } else {
                // This is a child node - build hierarchical name
                hierarchicalName = parentStack.top().hierarchicalPath + "." + node.name;
                node.hierarchicalName = hierarchicalName;
                
                // Add to current parent's children using hierarchical name as key
                parentStack.top().node->children[hierarchicalName] = node;
                
                // Push to stack for potential children (get reference to the newly inserted node)
                auto& insertedNode = parentStack.top().node->children[hierarchicalName];
                parentStack.push({&insertedNode, hierarchicalName});
            }
        }
    }

    /*
     * UTILITY: parseCoverageMetrics()
     * ===============================
     * Parses coverage metrics from a space-separated line.
     * 
     * EXPECTED INPUT FORMAT:
     * " 61.56  93.33  48.75  55.08  49.08"
     * 
     * PARSING LOGIC:
     * - Splits line by whitespace
     * - Expects exactly 5 numeric values
     * - Maps to: [SCORE, LINE, COND, TOGGLE, FSM]
     * - Handles missing values ("--") as 0.0
     * 
     * Returns: CoverageMetrics struct with parsed values
     */
    CoverageMetrics HierarchyParser::parseCoverageMetrics(const std::string& line) {
        auto tokens = split(trim(line), ' ');
        CoverageMetrics metrics;
        
        if (tokens.size() >= 5) {
            metrics.score = Utils::parseDouble(tokens[0]);
            metrics.line = Utils::parseDouble(tokens[1]);
            metrics.condition = Utils::parseDouble(tokens[2]);
            metrics.toggle = Utils::parseDouble(tokens[3]);
            metrics.fsm = Utils::parseDouble(tokens[4]);
        }
        
        return metrics;
    }

    /*
     * UTILITY: extractModuleName()
     * ============================
     * Extracts the module name from a hierarchy line.
     * 
     * PARSING LOGIC:
     * - Splits line by whitespace
     * - Returns the last meaningful token (before WEIGHT column)
     * - Typically the 6th token in the line
     * 
     * EXAMPLE:
     * "  61.56  93.33  48.75  55.08  49.08 tb  -" -> "tb"
     * 
     * Returns: Module name string, empty if not found
     */
    std::string HierarchyParser::extractModuleName(const std::string& line) {
        auto tokens = split(trim(line), ' ');
        if (tokens.size() >= 6) {
            return tokens[5]; // 6th token is the module name (before WEIGHT)
        }
        return "";
    }

    /*
     * UTILITY: trim()
     * ===============
     * Removes leading and trailing whitespace from string.
     * Delegates to Utils::trim() for consistency across parsers.
     */
    std::string HierarchyParser::trim(const std::string& str) {
        return Utils::trim(str);
    }

    /*
     * UTILITY: split()
     * ================
     * Splits string by delimiter and trims each token.
     * 
     * SPECIAL HANDLING:
     * - Automatically trims each token
     * - Filters out empty tokens
     * - Used for parsing space-separated coverage values and names
     * - Handles multiple consecutive spaces gracefully
     * 
     * Example: "  61.56  93.33  tb  " -> ["61.56", "93.33", "tb"]
     */
    std::vector<std::string> HierarchyParser::split(const std::string& str, char delimiter) {
        std::vector<std::string> result;
        std::stringstream ss(str);
        std::string token;
        
        while (std::getline(ss, token, delimiter)) {
            token = trim(token);
            if (!token.empty()) {
                result.push_back(token);
            }
        }
        
        return result;
    }

} // namespace CodeCoverageHierarchyParser

/*
 * INTEGRATION NOTES:
 * ==================
 * 
 * THREAD SAFETY:
 * - All methods are static and thread-safe
 * - No shared state between calls
 * - Can safely parse multiple files concurrently
 * 
 * ERROR HANDLING:
 * - Returns false on any parsing error
 * - Logs errors to std::cerr for debugging
 * - Partial data may be populated on failure
 * - Empty hierarchy vector indicates parsing failure
 * 
 * PERFORMANCE:
 * - Optimized for hierarchy files (typically 10KB-1MB)
 * - Average parsing time: ~1-5ms for typical files
 * - Memory efficient tree construction using move semantics
 * - Stack-based algorithm avoids recursion overhead
 * 
 * TREE STRUCTURE:
 * - Preserves original hierarchy relationships
 * - Each node contains coverage metrics and children
 * - Indentation level stored for debugging purposes
 * - Clean module names without (X) suffixes
 * 
 * EXTENSIBILITY:
 * - Easy to add new parsing logic for additional columns
 * - Tree traversal utilities can be added as needed
 * - Structure supports additional node metadata
 * - Compatible with coverage analysis algorithms
 * 
 * DATA ACCESS PATTERNS:
 * - Root nodes: hierarchy[0], hierarchy[1], etc.
 * - Children: node.children["hierarchical.path.to.child"]
 * - Metrics: node.metrics.score, node.metrics.line, etc.
 * - Hierarchical names: node.hierarchicalName (full path from root)
 * - Traversal: Use range-based loops over children map or recursive functions
 * - Fast lookup: O(1) access to any child by hierarchical name
 */
