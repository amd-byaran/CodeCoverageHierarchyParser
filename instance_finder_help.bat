@echo off
echo Instance Finder Quick Reference
echo ==============================
echo.
echo Usage: instance_finder.exe [search_pattern]
echo.
echo Examples:
echo   instance_finder.exe uapg_glue_logic
echo   instance_finder.exe stream_enc  
echo   instance_finder.exe core
echo   instance_finder.exe gpu
echo.
echo This utility searches through the parsed hierarchy and provides:
echo - List of all matching instance paths
echo - Individual coverage metrics for each instance
echo - Average coverage statistics across all matching instances
echo.
echo The tool supports partial string matching, so "stream" will find
echo instances containing "stream_enc", "ustream", etc.