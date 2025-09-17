# CodeCoverageHierarchyParser .NET Assembly

## Overview

This project provides a high-performance hierarchy parser for Synopsys coverage data, originally written in C++ and now available as a .NET assembly. The parser can efficiently process large hierarchy files (8+ MB, 380K+ nodes) and provides comprehensive coverage analysis capabilities.

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                    .NET Application Layer                   │
├─────────────────────────────────────────────────────────────┤
│  CodeCoverageHierarchyParserNet.dll (C# .NET Assembly)     │
├─────────────────────────────────────────────────────────────┤
│  HierarchyParserC.dll (Native C++ with C Interface)        │
├─────────────────────────────────────────────────────────────┤
│  Core C++ Parser Engine (HierarchyParser.cpp)             │
└─────────────────────────────────────────────────────────────┘
```

### Components

1. **Core C++ Engine** - Ultra-fast parsing with custom optimizations
2. **C Interface Layer** - Bridge between C++ and managed code
3. **.NET Wrapper** - Clean C# API using P/Invoke
4. **Test Application** - Comprehensive example and validation

## .NET Assembly API Reference

### Namespace: `CodeCoverageHierarchyParserNet`

#### CoverageMetrics Class

Represents coverage statistics for a hierarchy node.

```csharp
public class CoverageMetrics
{
    public double Score { get; set; }      // Overall coverage score (0-100%)
    public double Line { get; set; }       // Line coverage (0-100%)
    public double Condition { get; set; }  // Condition coverage (0-100%)
    public double Toggle { get; set; }     // Toggle coverage (0-100%)
    public double Fsm { get; set; }        // FSM coverage (0-100%)
    
    public override string ToString()      // Formatted output
}
```

#### HierarchyParser Class

Main parser class implementing `IDisposable` for proper resource management.

```csharp
public class HierarchyParser : IDisposable
{
    // Constructor
    public HierarchyParser()
    
    // Core functionality
    public bool ParseHierarchyFile(string filePath)
    public int GetNodeCount()
    public List<string> FindInstancesByName(string pattern)
    public CoverageMetrics GetInstanceCoverage(string instancePath)
    public CoverageMetrics CalculateAverageCoverage(List<string> instancePaths)
    
    // Resource management
    public void Dispose()
}
```

## Method Documentation

### ParseHierarchyFile(string filePath)

Parses a Synopsys hierarchy file and builds the internal data structure.

**Parameters:**
- `filePath` - Absolute or relative path to the hierarchy.txt file

**Returns:**
- `bool` - True if parsing succeeded, false otherwise

**Example:**
```csharp
using var parser = new HierarchyParser();
bool success = parser.ParseHierarchyFile(@"C:\data\hierarchy.txt");
if (!success)
{
    throw new Exception("Failed to parse hierarchy file");
}
```

### GetNodeCount()

Returns the total number of nodes in the parsed hierarchy.

**Returns:**
- `int` - Total count of all hierarchy nodes

**Example:**
```csharp
int totalNodes = parser.GetNodeCount();
Console.WriteLine($"Parsed {totalNodes:N0} nodes");
```

### FindInstancesByName(string pattern)

Searches for all instances containing the specified pattern in their name.

**Parameters:**
- `pattern` - Search string (partial matching supported)

**Returns:**
- `List<string>` - List of full hierarchical paths for matching instances

**Example:**
```csharp
List<string> glueLogicInstances = parser.FindInstancesByName("uapg_glue_logic");
foreach (string path in glueLogicInstances)
{
    Console.WriteLine($"Found: {path}");
}
```

### GetInstanceCoverage(string instancePath)

Retrieves coverage metrics for a specific instance by its full hierarchical path.

**Parameters:**
- `instancePath` - Full hierarchical path (e.g., "tb.gpu0.chip0.core.module")

**Returns:**
- `CoverageMetrics` - Coverage data, or null if instance not found

**Example:**
```csharp
string targetInstance = "tb.gpu0.chip0.core.udcnc.dc.dio.udio.udigb_stream_enc.uapg.uapg_glue_logic";
CoverageMetrics metrics = parser.GetInstanceCoverage(targetInstance);
if (metrics != null)
{
    Console.WriteLine($"Coverage: {metrics}");
}
```

### CalculateAverageCoverage(List<string> instancePaths)

Computes average coverage statistics across multiple instances.

**Parameters:**
- `instancePaths` - List of hierarchical paths to analyze

**Returns:**
- `CoverageMetrics` - Average coverage across all valid instances

**Example:**
```csharp
List<string> instances = parser.FindInstancesByName("stream_enc");
CoverageMetrics avgCoverage = parser.CalculateAverageCoverage(instances);
Console.WriteLine($"Average coverage: {avgCoverage}");
```

## Complete Usage Examples

### Basic Usage Pattern

```csharp
using System;
using CodeCoverageHierarchyParserNet;

class Program
{
    static void Main()
    {
        using var parser = new HierarchyParser();
        
        // Parse hierarchy file
        if (!parser.ParseHierarchyFile("hierarchy.txt"))
        {
            Console.WriteLine("Failed to parse file");
            return;
        }
        
        // Get basic statistics
        int nodeCount = parser.GetNodeCount();
        Console.WriteLine($"Loaded {nodeCount:N0} nodes");
        
        // Find specific instances
        var instances = parser.FindInstancesByName("uapg");
        Console.WriteLine($"Found {instances.Count} UAPG instances");
        
        // Analyze coverage
        foreach (string instance in instances)
        {
            var coverage = parser.GetInstanceCoverage(instance);
            if (coverage != null)
            {
                Console.WriteLine($"{instance}: {coverage.Score:F1}%");
            }
        }
    }
}
```

### Advanced Analysis Example

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using CodeCoverageHierarchyParserNet;

class CoverageAnalyzer
{
    public static void AnalyzeHierarchy(string filePath)
    {
        using var parser = new HierarchyParser();
        
        // Measure parsing performance
        var stopwatch = Stopwatch.StartNew();
        bool success = parser.ParseHierarchyFile(filePath);
        stopwatch.Stop();
        
        if (!success)
        {
            throw new Exception($"Failed to parse {filePath}");
        }
        
        int nodeCount = parser.GetNodeCount();
        double nodesPerMs = nodeCount / (double)stopwatch.ElapsedMilliseconds;
        
        Console.WriteLine($"📊 Performance Metrics:");
        Console.WriteLine($"   Nodes: {nodeCount:N0}");
        Console.WriteLine($"   Time: {stopwatch.ElapsedMilliseconds:N0} ms");
        Console.WriteLine($"   Throughput: {nodesPerMs:F1} nodes/ms");
        
        // Analyze different module types
        var moduleTypes = new[] { "stream_enc", "uapg", "glue_logic", "core" };
        
        foreach (string moduleType in moduleTypes)
        {
            var instances = parser.FindInstancesByName(moduleType);
            if (instances.Count > 0)
            {
                var avgCoverage = parser.CalculateAverageCoverage(instances);
                Console.WriteLine($"\n📈 {moduleType.ToUpper()} Analysis:");
                Console.WriteLine($"   Instances: {instances.Count}");
                Console.WriteLine($"   Avg Coverage: {avgCoverage.Score:F2}%");
                Console.WriteLine($"   Avg Line: {avgCoverage.Line:F2}%");
                Console.WriteLine($"   Avg Toggle: {avgCoverage.Toggle:F2}%");
                
                // Find best and worst performers
                var coverageData = instances
                    .Select(path => new { Path = path, Coverage = parser.GetInstanceCoverage(path) })
                    .Where(x => x.Coverage != null)
                    .OrderByDescending(x => x.Coverage.Score)
                    .ToList();
                
                if (coverageData.Any())
                {
                    var best = coverageData.First();
                    var worst = coverageData.Last();
                    
                    Console.WriteLine($"   🥇 Best: {best.Coverage.Score:F1}% - {best.Path}");
                    Console.WriteLine($"   🔻 Worst: {worst.Coverage.Score:F1}% - {worst.Path}");
                }
            }
        }
    }
}
```

### Coverage Report Generation

```csharp
using System;
using System.IO;
using System.Text;
using CodeCoverageHierarchyParserNet;

class ReportGenerator
{
    public static void GenerateCoverageReport(string hierarchyFile, string outputFile)
    {
        using var parser = new HierarchyParser();
        
        if (!parser.ParseHierarchyFile(hierarchyFile))
        {
            throw new Exception("Failed to parse hierarchy file");
        }
        
        var report = new StringBuilder();
        report.AppendLine("# Coverage Analysis Report");
        report.AppendLine($"Generated: {DateTime.Now}");
        report.AppendLine($"Source: {hierarchyFile}");
        report.AppendLine($"Total Nodes: {parser.GetNodeCount():N0}");
        report.AppendLine();
        
        // Analyze different patterns
        var patterns = new[] { "uapg_glue_logic", "stream_enc", "core", "dio" };
        
        foreach (string pattern in patterns)
        {
            var instances = parser.FindInstancesByName(pattern);
            if (instances.Count > 0)
            {
                report.AppendLine($"## {pattern.ToUpper()} Instances ({instances.Count} found)");
                report.AppendLine();
                
                foreach (string instance in instances.Take(10)) // Limit for readability
                {
                    var coverage = parser.GetInstanceCoverage(instance);
                    if (coverage != null)
                    {
                        report.AppendLine($"- **{instance}**");
                        report.AppendLine($"  - Score: {coverage.Score:F2}%");
                        report.AppendLine($"  - Line: {coverage.Line:F2}%");
                        report.AppendLine($"  - Condition: {coverage.Condition:F2}%");
                        report.AppendLine($"  - Toggle: {coverage.Toggle:F2}%");
                        report.AppendLine();
                    }
                }
                
                var avgCoverage = parser.CalculateAverageCoverage(instances);
                report.AppendLine($"**Average Coverage:** {avgCoverage.Score:F2}%");
                report.AppendLine();
            }
        }
        
        File.WriteAllText(outputFile, report.ToString());
        Console.WriteLine($"Report generated: {outputFile}");
    }
}
```

## Performance Characteristics

### Benchmarks (8.6MB hierarchy file, 383K nodes)

| Metric | C++ Native | .NET Assembly |
|--------|------------|---------------|
| Parse Time | 263 ms | 679 ms |
| Throughput | 1,459 nodes/ms | 113 nodes/ms |
| Memory Usage | ~50MB | ~55MB |
| Search Time | <1 ms | 6-7 seconds* |

*Note: Search performance difference due to string marshaling overhead in P/Invoke calls. For frequent searches, consider caching results.

### Optimization Tips

1. **Reuse Parser Instance** - Create once, use multiple times
2. **Batch Operations** - Collect multiple search patterns before processing
3. **Cache Results** - Store frequently accessed coverage data
4. **Use `using` Statement** - Ensure proper resource disposal

## Error Handling

The .NET assembly uses standard C# exception patterns:

```csharp
try
{
    using var parser = new HierarchyParser();
    
    if (!parser.ParseHierarchyFile("invalid_file.txt"))
    {
        Console.WriteLine("File parsing failed");
    }
    
    var coverage = parser.GetInstanceCoverage("nonexistent.path");
    if (coverage == null)
    {
        Console.WriteLine("Instance not found");
    }
}
catch (InvalidOperationException ex)
{
    Console.WriteLine($"Parser initialization failed: {ex.Message}");
}
catch (ObjectDisposedException ex)
{
    Console.WriteLine($"Parser already disposed: {ex.Message}");
}
```

## Deployment Requirements

### Files Required for Deployment

1. **CodeCoverageHierarchyParserNet.dll** - Managed .NET assembly
2. **HierarchyParserC.dll** - Native C++ runtime
3. **Your application** - References the .NET assembly

### Runtime Dependencies

- **.NET 8.0** or later
- **Visual C++ 2022 Redistributable** (for native DLL)
- **Windows x64** (current compilation target)

### Deployment Structure
```
YourApplication/
├── YourApp.exe
├── CodeCoverageHierarchyParserNet.dll
├── HierarchyParserC.dll
└── data/
    └── hierarchy.txt
```

## Building from Source

### Prerequisites
- Visual Studio 2022 or later
- .NET 8.0 SDK
- C++17 compatible compiler

### Build Steps
```bash
# 1. Build native C++ DLL
cl.exe /LD /EHsc /std:c++17 HierarchyParserC.cpp HierarchyParser.cpp Utils.cpp /I. /FeHierarchyParserC.dll

# 2. Build .NET assembly
dotnet build CodeCoverageHierarchyParserNet\CodeCoverageHierarchyParserNet.csproj

# 3. Build test application
dotnet build HierarchyParserTestApp\HierarchyParserTestApp.csproj

# 4. Run tests
dotnet run --project HierarchyParserTestApp\HierarchyParserTestApp.csproj
```

## License and Support

This is a proprietary coverage analysis tool developed for internal use at Advanced Micro Devices Inc. 

For questions or support, contact the development team.

---

**Version:** 1.0  
**Last Updated:** September 16, 2025  
**Compatible with:** .NET 8.0+, Windows x64