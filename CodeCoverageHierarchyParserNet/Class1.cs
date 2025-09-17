using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;

namespace CodeCoverageHierarchyParserNet
{
    public class CoverageMetrics
    {
        public double Score { get; set; }
        public double Line { get; set; }
        public double Condition { get; set; }
        public double Toggle { get; set; }
        public double Fsm { get; set; }

        public override string ToString()
        {
            return $"Score={Score:F2}%, Line={Line:F2}%, Condition={Condition:F2}%, Toggle={Toggle:F2}%, FSM={Fsm:F2}%";
        }
    }

    public class HierarchyParser : IDisposable
    {
        private IntPtr _handle;
        private bool _disposed = false;

        // P/Invoke declarations
        [DllImport("HierarchyParserC.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr CreateHierarchyParser();

        [DllImport("HierarchyParserC.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern void DestroyHierarchyParser(IntPtr handle);

        [DllImport("HierarchyParserC.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern bool ParseHierarchyFile(IntPtr handle, [MarshalAs(UnmanagedType.LPStr)] string filePath);

        [DllImport("HierarchyParserC.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern int GetNodeCount(IntPtr handle);

        [DllImport("HierarchyParserC.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern int FindInstancesByName(IntPtr handle, [MarshalAs(UnmanagedType.LPStr)] string pattern, 
                                                     [MarshalAs(UnmanagedType.LPStr)] StringBuilder pathBuffer, int bufferSize);

        [DllImport("HierarchyParserC.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern bool GetInstanceCoverage(IntPtr handle, [MarshalAs(UnmanagedType.LPStr)] string instancePath,
                                                      out double score, out double line, out double condition, 
                                                      out double toggle, out double fsm);

        public HierarchyParser()
        {
            _handle = CreateHierarchyParser();
            if (_handle == IntPtr.Zero)
            {
                throw new InvalidOperationException("Failed to create hierarchy parser");
            }
        }

        public bool ParseHierarchyFile(string filePath)
        {
            CheckDisposed();
            return ParseHierarchyFile(_handle, filePath);
        }

        public int GetNodeCount()
        {
            CheckDisposed();
            return GetNodeCount(_handle);
        }

        public List<string> FindInstancesByName(string pattern)
        {
            CheckDisposed();
            
            // First call to get the count
            int count = FindInstancesByName(_handle, pattern, null, 0);
            if (count == 0)
            {
                return new List<string>();
            }

            // Allocate buffer and get the paths
            var buffer = new StringBuilder(count * 256); // Estimate 256 chars per path
            FindInstancesByName(_handle, pattern, buffer, buffer.Capacity);

            // Split the results
            var results = new List<string>();
            if (buffer.Length > 0)
            {
                var paths = buffer.ToString().Split('\n');
                foreach (var path in paths)
                {
                    if (!string.IsNullOrEmpty(path.Trim()))
                    {
                        results.Add(path.Trim());
                    }
                }
            }

            return results;
        }

        public CoverageMetrics GetInstanceCoverage(string instancePath)
        {
            CheckDisposed();
            
            if (GetInstanceCoverage(_handle, instancePath, out double score, out double line, 
                                   out double condition, out double toggle, out double fsm))
            {
                return new CoverageMetrics
                {
                    Score = score,
                    Line = line,
                    Condition = condition,
                    Toggle = toggle,
                    Fsm = fsm
                };
            }

            return null;
        }

        public CoverageMetrics CalculateAverageCoverage(List<string> instancePaths)
        {
            if (instancePaths == null || instancePaths.Count == 0)
                return new CoverageMetrics();

            double totalScore = 0, totalLine = 0, totalCondition = 0, totalToggle = 0, totalFsm = 0;
            int validCount = 0;

            foreach (var path in instancePaths)
            {
                var metrics = GetInstanceCoverage(path);
                if (metrics != null)
                {
                    totalScore += metrics.Score;
                    totalLine += metrics.Line;
                    totalCondition += metrics.Condition;
                    totalToggle += metrics.Toggle;
                    totalFsm += metrics.Fsm;
                    validCount++;
                }
            }

            if (validCount == 0)
                return new CoverageMetrics();

            return new CoverageMetrics
            {
                Score = totalScore / validCount,
                Line = totalLine / validCount,
                Condition = totalCondition / validCount,
                Toggle = totalToggle / validCount,
                Fsm = totalFsm / validCount
            };
        }

        private void CheckDisposed()
        {
            if (_disposed)
            {
                throw new ObjectDisposedException(nameof(HierarchyParser));
            }
        }

        public void Dispose()
        {
            Dispose(true);
            GC.SuppressFinalize(this);
        }

        protected virtual void Dispose(bool disposing)
        {
            if (!_disposed)
            {
                if (_handle != IntPtr.Zero)
                {
                    DestroyHierarchyParser(_handle);
                    _handle = IntPtr.Zero;
                }
                _disposed = true;
            }
        }

        ~HierarchyParser()
        {
            Dispose(false);
        }
    }
}
