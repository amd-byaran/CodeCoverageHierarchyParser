@echo off
echo === Building Coverage Hierarchy Parser ===
echo.

REM Set up Visual Studio environment
call "C:\Program Files\Microsoft Visual Studio\18\Insiders\VC\Auxiliary\Build\vcvarsall.bat" x64

REM Create build directory if it doesn't exist
if not exist build mkdir build

REM Compile the project
echo Compiling source files...
cl /EHsc /std:c++17 /O2 /I. ^
   HierarchyParser.cpp Utils.cpp test_main.cpp ^
   /Fe:build\test_parser.exe ^
   /Fo:build\

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ✓ Build successful!
    echo Executable: build\test_parser.exe
    echo.
    echo Running basic test...
    echo.
    build\test_parser.exe
) else (
    echo.
    echo ✗ Build failed with error code %ERRORLEVEL%
)

pause