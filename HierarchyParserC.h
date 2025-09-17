#pragma once

// C interface for the hierarchy parser
extern "C" {
    // Opaque handle for hierarchy parser
    typedef void* HierarchyParserHandle;
    
    // Create/destroy parser
    __declspec(dllexport) HierarchyParserHandle CreateHierarchyParser();
    __declspec(dllexport) void DestroyHierarchyParser(HierarchyParserHandle handle);
    
    // Parse file
    __declspec(dllexport) bool ParseHierarchyFile(HierarchyParserHandle handle, const char* filePath);
    
    // Get node count
    __declspec(dllexport) int GetNodeCount(HierarchyParserHandle handle);
    
    // Find instances - returns count, fills pathBuffer with null-terminated strings
    __declspec(dllexport) int FindInstancesByName(HierarchyParserHandle handle, const char* pattern, char* pathBuffer, int bufferSize);
    
    // Get coverage for instance
    __declspec(dllexport) bool GetInstanceCoverage(HierarchyParserHandle handle, const char* instancePath, 
                                                  double* score, double* line, double* condition, double* toggle, double* fsm);
}