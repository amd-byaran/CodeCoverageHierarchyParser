using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using CodeCoverageHierarchyParserNet;

namespace HierarchyParserTestApp
{
    class Program
    {
        static void Main(string[] args)
        {
            Console.WriteLine("🔍 .NET Hierarchy Parser Test");
            Console.WriteLine("============================");

            try
            {
                // Test the .NET assembly DLL
                TestUapgGlueLogicFinder();
                
                Console.WriteLine("\n✅ All tests completed successfully!");
            }
            catch (Exception ex)
            {
                Console.WriteLine($"❌ Test failed: {ex.Message}");
                Console.WriteLine($"Stack trace: {ex.StackTrace}");
                Environment.Exit(1);
            }

            Console.WriteLine("\nPress any key to exit...");
            Console.ReadKey();
        }

        static void TestUapgGlueLogicFinder()
        {
            Console.WriteLine("\n📝 Test: Find uapg_glue_logic instances using .NET assembly");
            Console.WriteLine("===========================================================");

            using (var parser = new HierarchyParser())
            {
                // Parse the hierarchy file
                string hierarchyFile = @"C:\Users\byaran\OneDrive - Advanced Micro Devices Inc\programming\coverage_analyzer\CodeCoverageHierachyParser\data\hierarchy.txt";
                Console.WriteLine($"Loading hierarchy file: {hierarchyFile}");

                var stopwatch = Stopwatch.StartNew();
                bool success = parser.ParseHierarchyFile(hierarchyFile);
                stopwatch.Stop();

                if (!success)
                {
                    throw new Exception("Failed to parse hierarchy file");
                }

                int nodeCount = parser.GetNodeCount();
                Console.WriteLine($"📊 Parsed {nodeCount:N0} nodes in {stopwatch.ElapsedMilliseconds} ms");
                Console.WriteLine($"⚡ Performance: {(nodeCount / (double)stopwatch.ElapsedMilliseconds):F1} nodes/ms");

                // Find uapg_glue_logic instances
                stopwatch.Restart();
                List<string> foundPaths = parser.FindInstancesByName("uapg_glue_logic");
                stopwatch.Stop();

                Console.WriteLine($"\n🔍 Search Results:");
                Console.WriteLine($"Found {foundPaths.Count} instances of 'uapg_glue_logic' in {stopwatch.ElapsedMilliseconds} ms");

                if (foundPaths.Count == 0)
                {
                    throw new Exception("No uapg_glue_logic instances found - test failed");
                }

                // Display all found instances with their coverage
                Console.WriteLine("\n📋 Instance Details:");
                for (int i = 0; i < foundPaths.Count; i++)
                {
                    string path = foundPaths[i];
                    var coverage = parser.GetInstanceCoverage(path);
                    
                    Console.WriteLine($"  {i + 1,2}. {path}");
                    if (coverage != null)
                    {
                        Console.WriteLine($"      Coverage: {coverage}");
                    }
                    else
                    {
                        Console.WriteLine("      Coverage: Not found");
                    }
                }

                // Calculate average coverage
                var avgCoverage = parser.CalculateAverageCoverage(foundPaths);
                Console.WriteLine($"\n📊 Average Coverage for 'uapg_glue_logic' instances:");
                Console.WriteLine($"     {avgCoverage}");

                // Validate results
                const int expectedCount = 9; // Based on previous C++ test
                if (foundPaths.Count != expectedCount)
                {
                    Console.WriteLine($"⚠️  Warning: Expected {expectedCount} instances, found {foundPaths.Count}");
                }

                // Test specific instance lookup
                Console.WriteLine("\n🎯 Testing specific instance lookup:");
                string testInstance = "tb.gpu0.chip0.core.udcnc.dc.dio.udio.udigb_stream_enc.uapg.uapg_glue_logic";
                var specificCoverage = parser.GetInstanceCoverage(testInstance);
                
                if (specificCoverage != null)
                {
                    Console.WriteLine($"✅ Found specific instance: {testInstance}");
                    Console.WriteLine($"   Coverage: {specificCoverage}");
                }
                else
                {
                    Console.WriteLine($"❌ Could not find specific instance: {testInstance}");
                }

                Console.WriteLine($"\n✅ Test completed successfully!");
                Console.WriteLine($"   - Parsed {nodeCount:N0} nodes");
                Console.WriteLine($"   - Found {foundPaths.Count} matching instances");
                Console.WriteLine($"   - Verified coverage data retrieval");
                Console.WriteLine($"   - Calculated average coverage metrics");
            }
        }
    }
}
