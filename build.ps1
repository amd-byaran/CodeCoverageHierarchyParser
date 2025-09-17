#!/usr/bin/env pwsh

Write-Host "=== Coverage Hierarchy Parser Build Script ===" -ForegroundColor Green
Write-Host ""

# First, set up the Visual Studio environment
. .\setup_vs_env.ps1

# Try to find available compilers
$compilers = @()

# Check for cl.exe (MSVC) after environment setup
try {
    $clPath = (Get-Command cl -ErrorAction Stop).Source
    $compilers += @{ Name = "MSVC"; Path = $clPath; Type = "cl" }
    Write-Host "Found MSVC compiler: $clPath" -ForegroundColor Yellow
} catch {
    Write-Host "MSVC compiler not found" -ForegroundColor Gray
}

# Check for g++
try {
    $gccPath = (Get-Command g++ -ErrorAction Stop).Source
    $compilers += @{ Name = "GCC"; Path = $gccPath; Type = "gcc" }
    Write-Host "Found GCC compiler: $gccPath" -ForegroundColor Yellow
} catch {
    Write-Host "GCC compiler not found" -ForegroundColor Gray
}

# Check for clang++
try {
    $clangPath = (Get-Command clang++ -ErrorAction Stop).Source
    $compilers += @{ Name = "Clang"; Path = $clangPath; Type = "clang" }
    Write-Host "Found Clang compiler: $clangPath" -ForegroundColor Yellow
} catch {
    Write-Host "Clang compiler not found" -ForegroundColor Gray
}

if ($compilers.Count -eq 0) {
    Write-Host "No C++ compilers found. Please install one of the following:" -ForegroundColor Red
    Write-Host "  - Visual Studio Build Tools" -ForegroundColor Red
    Write-Host "  - MinGW-w64 (for GCC)" -ForegroundColor Red
    Write-Host "  - LLVM/Clang" -ForegroundColor Red
    exit 1
}

# Create build directory
if (!(Test-Path "build")) {
    New-Item -ItemType Directory -Name "build" | Out-Null
    Write-Host "Created build directory" -ForegroundColor Green
}

# Use the first available compiler
$compiler = $compilers[0]
Write-Host "Using $($compiler.Name) compiler" -ForegroundColor Green
Write-Host ""

# Source files
$sources = @("HierarchyParser.cpp", "Utils.cpp", "test_main.cpp")
$output = "build/test_parser"

try {
    switch ($compiler.Type) {
        "cl" {
            # MSVC flags with proper include/lib paths
            $flags = @("/EHsc", "/std:c++17", "/O2", "/I.", "/Fe:$output.exe")
            $cmd = "cl"
            $args = $flags + $sources + @("/Fo:build/")
        }
        "gcc" {
            # GCC flags  
            $flags = @("-std=c++17", "-O2", "-I.", "-o", "$output.exe")
            $cmd = "g++"
            $args = $flags + $sources
        }
        "clang" {
            # Clang flags
            $flags = @("-std=c++17", "-O2", "-I.", "-o", "$output.exe")
            $cmd = "clang++"
            $args = $flags + $sources
        }
    }
    
    Write-Host "Compiling with command: $cmd $($args -join ' ')" -ForegroundColor Cyan
    Write-Host ""
    
    & $cmd $args
    
    if ($LASTEXITCODE -eq 0) {
        Write-Host ""
        Write-Host "✓ Build successful!" -ForegroundColor Green
        Write-Host "Executable created: build/test_parser.exe" -ForegroundColor Green
        Write-Host ""
        Write-Host "Running basic test..." -ForegroundColor Yellow
        Write-Host ""
        
        if (Test-Path "build/test_parser.exe") {
            & "./build/test_parser.exe"
        } else {
            Write-Host "Executable not found at expected location" -ForegroundColor Red
        }
    } else {
        Write-Host ""
        Write-Host "✗ Build failed with error code $LASTEXITCODE" -ForegroundColor Red
    }
    
} catch {
    Write-Host "Error during compilation: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}