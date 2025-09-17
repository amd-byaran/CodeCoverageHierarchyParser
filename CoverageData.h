#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <chrono>
#include <memory>

namespace CodeCoverageHierarchyParser {

    // Coverage metrics structure
    struct CoverageMetrics {
        double score = 0.0;
        double line = 0.0;
        double condition = 0.0;
        double toggle = 0.0;
        double fsm = 0.0;
        double branch = 0.0;
        
        CoverageMetrics() = default;
        CoverageMetrics(double s, double l, double c, double t, double f, double b = 0.0)
            : score(s), line(l), condition(c), toggle(t), fsm(f), branch(b) {}
    };    // Test execution information structure
    struct TestInfo {
        std::string testNumber;                     // T4, T5, T271, etc.
        std::string testLocation;                   // Full path to test executable
        std::string testName;                       // Extracted test name from location
        std::string name;                          // Test name (for parser compatibility)
        std::string status;                         // Test execution status
        std::string startTime;                      // Started timestamp
        std::string finishTime;                     // Finished timestamp  
        std::string simulationTime;                // Simulation time (e.g., "492612865304 fs")
        uint64_t simulationTimeFs = 0;             // Simulation time in femtoseconds (parsed)
        double coverageContribution = 0.0;         // Coverage contribution percentage
        CoverageMetrics metrics;                   // Coverage metrics for this test
        std::unordered_map<std::string, std::string> details;  // Additional test details
        
        TestInfo() = default;
        TestInfo(const std::string& num, const std::string& loc, const std::string& name,
                 const std::string& stat, const std::string& start, const std::string& finish, 
                 const std::string& simTime)
            : testNumber(num), testLocation(loc), testName(name), name(name), status(stat), 
              startTime(start), finishTime(finish), simulationTime(simTime) {}
    };

    // Test summary and location information
    struct TestSummary {
        CoverageMetrics overallCoverage;                           // Total coverage summary
        int totalTestsInReport = 0;                                // Number of tests contributing to coverage
        int totalTestRecords = 0;                                  // Total test execution records
        std::vector<std::string> testLocations;                    // List of test directories used
        
        // Fast lookup maps using unordered_map for O(1) access
        std::unordered_map<std::string, TestInfo> testsByNumber;   // Key: test number (T4, T5, etc.)
        std::unordered_map<std::string, TestInfo> testsByName;     // Key: test name (extracted from path)
        std::unordered_map<std::string, std::vector<std::string>> testsByLocation; // Key: location, Value: test numbers
        
        TestSummary() = default;
    };

    // Coverage section entry structure
    struct CoverageSectionEntry {
        double score = 0.0;
        double line = 0.0;
        double condition = 0.0;
        double toggle = 0.0;
        double fsm = 0.0;
        std::string name = "";
        
        CoverageSectionEntry() = default;
        CoverageSectionEntry(double s, double l, double c, double t, double f, const std::string& n = "")
            : score(s), line(l), condition(c), toggle(t), fsm(f), name(n) {}
        
        // Convert from CoverageMetrics
        CoverageSectionEntry(const CoverageMetrics& metrics, const std::string& n = "")
            : score(metrics.score), line(metrics.line), condition(metrics.condition), 
              toggle(metrics.toggle), fsm(metrics.fsm), name(n) {}
    };

    // Dashboard report data
    struct DashboardData {
        // Section 1: Metadata (stored as-is)
        std::string date;
        std::string user;
        std::string version;
        std::string commandLine;
        int numberOfTests = 0;
        
        // Sections organized as maps: section_name -> {entry_name -> coverage_data}
        // Keys: "Total Coverage Summary", "Hierarchical Coverage Data", "Module Definition Coverage"
        std::unordered_map<std::string, std::unordered_map<std::string, CoverageSectionEntry>> sections;
        
        // Legacy fields (maintained for backward compatibility)
        CoverageMetrics totalCoverage;
        std::vector<std::pair<std::string, CoverageMetrics>> hierarchicalData;
        CoverageMetrics totalModuleCoverage;
    };

    // Hierarchy node structure
    struct HierarchyNode {
        std::string name;                                              // Node name (e.g., "tb", "dut_inst")
        std::string hierarchicalName;                                  // Full hierarchical path (e.g., "tb.dut_inst.pwrseq_inst")
        CoverageMetrics metrics;
        int indentLevel = 0;
        std::unordered_map<std::string, HierarchyNode> children;       // Key: hierarchical name, Value: child node
        
        HierarchyNode() = default;
        HierarchyNode(const std::string& n, const CoverageMetrics& m, int level, const std::string& hierName = "")
            : name(n), metrics(m), indentLevel(level), hierarchicalName(hierName) {}
    };

    // Module information structure
    struct ModuleInfo {
        std::string name;
        std::string fileName;
        CoverageMetrics metrics;
        std::unordered_map<std::string, std::string> attributes;
    };

    // Modlist module information structure with hierarchical support
    struct ModlistModuleInfo {
        std::string name;                           // Base module name (without parameters)
        std::string fullName;                       // Full name including parameters
        double totalScore = 0.0;                    // Overall coverage score (0.0-100.0)
        double lineScore = 0.0;                     // Line coverage percentage (0.0-100.0)
        double conditionScore = 0.0;                // Condition coverage percentage (0.0-100.0)
        double toggleScore = 0.0;                   // Toggle coverage percentage (0.0-100.0)
        double fsmScore = 0.0;                      // FSM coverage percentage (0.0-100.0)
        int indentLevel = 0;                        // Hierarchy level based on indentation
        bool isParent = false;                      // Whether this is a parent module (indentLevel == 0)
        std::string parameters;                     // Parameter string if present (e.g., "TAG_WIDTH=13")
        
        // Analysis helper methods
        bool isFullyCovered() const { return totalScore >= 100.0; }
        bool hasGoodCoverage() const { return totalScore >= 80.0; }
        bool needsAttention() const { return totalScore < 50.0; }
        
        std::string getCoverageLevel() const {
            if (totalScore >= 95.0) return "Excellent";
            if (totalScore >= 80.0) return "Good";
            if (totalScore >= 60.0) return "Fair";
            if (totalScore >= 40.0) return "Poor";
            return "Critical";
        }
        
        std::string getHierarchyType() const {
            if (indentLevel == 0) return "Root/Parent";
            return "Child (level " + std::to_string(indentLevel) + ")";
        }
        
        // Check if this module is a child of another module
        bool isChildOf(const std::string& parentName) const {
            return name == parentName && indentLevel > 0;
        }
        
        // Convert to CoverageMetrics for compatibility
        CoverageMetrics toCoverageMetrics() const {
            return CoverageMetrics(totalScore, lineScore, conditionScore, toggleScore, fsmScore);
        }
        
        ModlistModuleInfo() = default;
        ModlistModuleInfo(const std::string& n, double total, double line, double cond, double toggle, double fsm, int indent = 0)
            : name(n), fullName(n), totalScore(total), lineScore(line), conditionScore(cond), 
              toggleScore(toggle), fsmScore(fsm), indentLevel(indent), isParent(indent == 0) {}
    };

    // Main coverage database
    class CoverageDatabase {
    public:
        DashboardData dashboard;
        std::vector<HierarchyNode> hierarchy;
        std::vector<ModuleInfo> modules;
        std::vector<TestInfo> tests;
        
        // Dictionary-style access maps (built automatically after parsing)
        std::unordered_map<std::string, CoverageMetrics> moduleMetricsMap;
        std::unordered_map<std::string, CoverageMetrics> testMetricsMap;
        std::unordered_map<std::string, HierarchyNode*> hierarchyNodeMap;
        std::unordered_map<std::string, std::string> moduleToFileMap;
        
        void clear();
        void printSummary() const;
        
        // Build dictionary maps for fast lookup
        void buildDictionaries();
        
        // Dictionary-style access methods
        const CoverageMetrics* getModuleMetrics(const std::string& moduleName) const;
        const CoverageMetrics* getTestMetrics(const std::string& testName) const;
        const HierarchyNode* getHierarchyNode(const std::string& nodeName) const;
        const std::string* getModuleFile(const std::string& moduleName) const;
        
        // Query methods
        std::vector<std::string> getModulesWithLowCoverage(double threshold = 50.0) const;
        std::vector<std::string> getFailedTests() const;
        std::vector<std::string> findModulesByPattern(const std::string& pattern) const;
        
        // Section access methods for dashboard data
        std::vector<std::string> getSectionNames() const;
        const std::unordered_map<std::string, CoverageSectionEntry>* getSection(const std::string& sectionName) const;
        const CoverageSectionEntry* getSectionEntry(const std::string& sectionName, const std::string& entryName) const;
        void printSectionSummary() const;
    };

    // ====================================================================
    // ModInfo Data Structures (for detailed module/instance information)
    // ====================================================================

    /**
     * @brief Port/Signal details for toggle coverage
     */
    struct PortSignalDetail {
        std::string name;           ///< Port/signal name (e.g., "A1", "Z", "clk[31:0]")
        bool hasToggle = false;     ///< Whether any toggle occurred
        bool hasToggle1to0 = false; ///< Whether 1->0 toggle occurred
        bool hasToggle0to1 = false; ///< Whether 0->1 toggle occurred
        std::vector<std::string> tests1to0; ///< Tests that caused 1->0 toggle
        std::vector<std::string> tests0to1; ///< Tests that caused 0->1 toggle
        std::string direction;      ///< "INPUT", "OUTPUT", "INOUT" (for ports only)
        
        PortSignalDetail() = default;
        PortSignalDetail(const std::string& n) : name(n) {}
    };

    /**
     * @brief Toggle coverage section data with unordered_map access
     */
    struct ToggleCoverageData {
        // Meta statistics
        std::unordered_map<std::string, int> stats;       ///< "totalSignals", "coveredSignals", etc.
        std::unordered_map<std::string, double> percentages; ///< "percentSignals", "percentBits", etc.
        
        // Port and signal maps for O(1) access
        std::unordered_map<std::string, PortSignalDetail> ports;    ///< Port name -> details
        std::unordered_map<std::string, PortSignalDetail> signals;  ///< Signal name -> details
        
        ToggleCoverageData() = default;
        
        // Helper methods
        int getTotalSignals() const { 
            auto it = stats.find("totalSignals"); 
            return it != stats.end() ? it->second : 0; 
        }
        double getSignalPercent() const { 
            auto it = percentages.find("percentSignals"); 
            return it != percentages.end() ? it->second : 0.0; 
        }
    };

    /**
     * @brief Condition coverage expression details
     */
    struct ConditionExpression {
        int lineNumber = 0;
        int conditionId = 0;
        std::string expression;     ///< E.g., "(A1 | A2)"
        std::string variables;      ///< E.g., "-1   -2"
        
        struct ConditionCase {
            int id = 0;
            std::vector<int> values;    ///< Variable values for this case
            std::string status;         ///< "Covered" or "Not Covered"
            std::vector<std::string> tests; ///< Tests that hit this case
        };
        
        std::unordered_map<int, ConditionCase> cases; ///< Case ID -> case details
        
        ConditionExpression() = default;
    };

    /**
     * @brief Condition coverage section data with unordered_map access
     */
    struct ConditionCoverageData {
        // Meta statistics
        std::unordered_map<std::string, int> stats;       ///< "totalConditions", "coveredConditions", etc.
        std::unordered_map<std::string, double> percentages; ///< Coverage percentages
        
        // Expression maps for O(1) access
        std::unordered_map<int, ConditionExpression> expressions; ///< Line number -> expression
        
        ConditionCoverageData() = default;
    };

    /**
     * @brief Line coverage details with unordered_map access
     */
    struct LineCoverageData {
        // Meta statistics
        std::unordered_map<std::string, int> stats;       ///< "totalLines", "coveredLines"
        std::unordered_map<std::string, double> percentages; ///< Coverage percentages
        
        struct LineDetail {
            int lineNumber = 0;
            bool isCovered = false;
            int hitCount = 0;
            std::vector<std::string> tests; ///< Tests that hit this line
        };
        
        std::unordered_map<int, LineDetail> lines; ///< Line number -> line details
        
        LineCoverageData() = default;
    };

    /**
     * @brief FSM (Finite State Machine) coverage data with unordered_map access
     */
    struct FSMCoverageData {
        // Meta statistics
        std::unordered_map<std::string, int> stats;       ///< "totalStates", "coveredStates", etc.
        std::unordered_map<std::string, double> percentages; ///< Coverage percentages
        
        struct StateDetail {
            std::string stateName;
            bool isCovered = false;
            int hitCount = 0;
            std::vector<std::string> tests;
        };
        
        struct TransitionDetail {
            std::string fromState;
            std::string toState;
            std::string condition;
            bool isCovered = false;
            int hitCount = 0;
            std::vector<std::string> tests;
        };
        
        struct SequenceDetail {
            std::vector<std::string> states;
            bool isCovered = false;
            int hitCount = 0;
            std::vector<std::string> tests;
        };
        
        std::unordered_map<std::string, StateDetail> states;      ///< State name -> details
        std::unordered_map<std::string, TransitionDetail> transitions; ///< Transition ID -> details
        std::unordered_map<std::string, SequenceDetail> sequences;     ///< Sequence ID -> details
        
        FSMCoverageData() = default;
    };

    /**
     * @brief Complete module/instance information from modinfo.txt
     * 
     * This structure contains all parsed data for a specific module or instance from
     * the modinfo.txt file. It follows the same pattern as other parsers in the project,
     * using unordered_map containers for O(1) access to nested data.
     * 
     * Structure Overview:
     * - Module: Definition of a reusable design block (e.g., "hdcp_sha")
     * - Instance: Specific instantiation of a module in design hierarchy (e.g., "tb.gpu0.hdcp_sha_inst")
     * 
     * Memory Efficiency:
     * - Only basic metrics loaded by default (~1KB per module/instance)
     * - Detailed coverage data loaded on-demand using loadDetailedCoverage()
     * - Uses unordered_map for O(1) access to source files, instances, and coverage data
     * 
     * Performance Characteristics:
     * - Fast construction from file sections (5-10ms typical)
     * - Minimal memory footprint until detailed coverage requested
     * - Thread-safe read access after construction
     * 
     * Usage Example:
     * @code
     * auto moduleData = ModInfoParser::getModuleInfo("hdcp_sha");
     * if (moduleData) {
     *     std::cout << "Coverage: " << moduleData->metrics.score << "%" << std::endl;
     *     std::cout << "Source files: " << moduleData->sourceFiles.size() << std::endl;
     *     
     *     // Access source files (O(1) lookup)
     *     auto it = moduleData->sourceFiles.find("hdcp_sha.v");
     *     if (it != moduleData->sourceFiles.end()) {
     *         std::cout << "Path: " << it->second << std::endl;
     *     }
     * }
     * @endcode
     */
    struct ModInfoData {
        // ===== BASIC IDENTIFICATION =====
        std::string name;                    ///< Module or instance name (exact string from file)
        std::string type;                    ///< "Module" or "Instance" (for display purposes)
        bool isModule = true;                ///< true for Module, false for Instance
        
        // ===== COVERAGE SUMMARY =====
        /**
         * @brief Overall coverage metrics for this module/instance
         * Contains percentages for score, line, condition, toggle, and FSM coverage
         */
        CoverageMetrics metrics;
        
        // ===== MODULE-SPECIFIC DATA =====
        /**
         * @brief Source files associated with this module
         * Key: filename (e.g., "hdcp_sha.v")
         * Value: full file path (e.g., "/proj/displayip_reg3/dcn6_0/hdcp/design/rtl/hdcp_sha.v")
         * @note Only populated for modules, empty for instances
         * @note Uses unordered_map for O(1) filename lookups
         */
        std::unordered_map<std::string, std::string> sourceFiles;
        
        /**
         * @brief Instances of this module within the design hierarchy
         * @note Only populated for modules, empty for instances
         */
        struct ModuleInstance {
            std::string instancePath;       ///< Full hierarchical path (e.g., "tb.gpu0.chip0.hdcp_sha")
            CoverageMetrics metrics;        ///< Coverage metrics for this specific instance
        };
        std::unordered_map<std::string, ModuleInstance> instances; ///< Instance path -> details
        
        // ===== INSTANCE-SPECIFIC DATA =====
        /**
         * @brief Additional data available only for instances
         * This provides hierarchy context and parent/child relationships
         */
        struct InstanceData {
            CoverageMetrics instanceMetrics;    ///< Coverage for this specific instance
            CoverageMetrics subtreeMetrics;     ///< Coverage for entire subtree rooted at this instance
            std::string moduleName;             ///< Name of the base module this instantiates
            CoverageMetrics moduleMetrics;      ///< Coverage for the base module definition
            std::string parentName;             ///< Name of parent instance in hierarchy
            CoverageMetrics parentMetrics;      ///< Coverage for parent instance
            
            /**
             * @brief Child instances within this instance's subtree
             */
            struct SubtreeChild {
                std::string name;               ///< Child instance name
                CoverageMetrics metrics;        ///< Child coverage metrics
            };
            std::unordered_map<std::string, SubtreeChild> subtreeChildren; ///< Child name -> details
        };
        std::unique_ptr<InstanceData> instanceData;
        
        // ===== DETAILED COVERAGE DATA (LOADED ON DEMAND) =====
        /**
         * @brief Toggle coverage data - signal transition information
         * Key: signal name or identifier
         * Value: Toggle coverage details with 0->1 and 1->0 transition counts
         * @note Loaded on-demand by loadDetailedCoverage() to save memory
         * @note Can be large for modules with many signals (MBs of data)
         */
        std::unordered_map<std::string, ToggleCoverageData> toggleCoverage;
        
        /**
         * @brief Condition coverage data - boolean expression evaluation
         * Key: condition identifier or line reference
         * Value: Condition coverage details with true/false evaluation counts
         * @note Loaded on-demand by loadDetailedCoverage() to save memory
         */
        std::unordered_map<std::string, ConditionCoverageData> conditionCoverage;
        
        /**
         * @brief Line coverage data - source code line execution
         * Key: source file line identifier
         * Value: Line coverage details with execution counts
         * @note Loaded on-demand by loadDetailedCoverage() to save memory
         */
        std::unordered_map<std::string, LineCoverageData> lineCoverage;
        
        /**
         * @brief FSM coverage data - finite state machine coverage
         * Key: FSM identifier or state machine name
         * Value: FSM coverage details with state and transition coverage
         * @note Loaded on-demand by loadDetailedCoverage() to save memory
         */
        std::unordered_map<std::string, FSMCoverageData> fsmCoverage;
        
        // ===== FILE POSITION INFORMATION =====
        /**
         * @brief File position metadata for efficient re-reading
         * Used internally by ModInfoParser for on-demand loading and re-parsing
         */
        struct FilePosition {
            std::streampos startPos = 0;    ///< Byte position where section starts in modinfo.txt
            std::streampos endPos = 0;      ///< Byte position where section ends in modinfo.txt
            size_t sectionLength = 0;       ///< Total size of section in bytes
        };
        FilePosition filePosition;
        
        // ===== CONSTRUCTORS =====
        ModInfoData() = default;
        ModInfoData(const std::string& n, bool isModuleFlag) 
            : name(n), isModule(isModuleFlag), type(isModuleFlag ? "Module" : "Instance") {}
        
        // ===== UTILITY METHODS =====
        /**
         * @brief Check if detailed toggle coverage data has been loaded
         * @return true if toggleCoverage map contains data
         */
        bool hasToggleCoverage() const { return !toggleCoverage.empty(); }
        
        /**
         * @brief Check if detailed condition coverage data has been loaded
         * @return true if conditionCoverage map contains data
         */
        bool hasConditionCoverage() const { return !conditionCoverage.empty(); }
        bool hasLineCoverage() const { return !lineCoverage.empty(); }
        bool hasFSMCoverage() const { return !fsmCoverage.empty(); }
        
        // Coverage type checking
        bool isModuleDefinition() const { return isModule; }
        bool isInstanceDefinition() const { return !isModule; }
        
        // Memory management helpers
        void clearDetailedCoverage() {
            toggleCoverage.clear();
            conditionCoverage.clear();
            lineCoverage.clear();
            fsmCoverage.clear();
        }
        
        size_t getDetailedDataMemoryUsage() const {
            return toggleCoverage.size() * sizeof(ToggleCoverageData) +
                   conditionCoverage.size() * sizeof(ConditionCoverageData) +
                   lineCoverage.size() * sizeof(LineCoverageData) +
                   fsmCoverage.size() * sizeof(FSMCoverageData);
        }
    };

} // namespace CodeCoverageHierarchyParser
