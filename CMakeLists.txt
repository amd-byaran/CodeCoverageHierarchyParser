cmake_minimum_required(VERSION 3.16)
project(CodeCoverageHierarchyParser VERSION 1.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set compiler flags for optimization and warnings
if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4 /O2")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /Od /Zi")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2 /DNDEBUG")
else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")
endif()

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# Source files for the parser library
set(PARSER_SOURCES
    HierarchyParser.cpp
    Utils.cpp
)

set(PARSER_HEADERS
    HierarchyParser.h
    CoverageData.h
    Utils.h
)

# Create a static library for the parser
add_library(CodeCoverageHierarchyParser STATIC ${PARSER_SOURCES} ${PARSER_HEADERS})

# Create a simple test executable
add_executable(test_parser 
    test_main.cpp
    ${PARSER_SOURCES}
)

# Link the test executable with the parser library
target_link_libraries(test_parser CodeCoverageHierarchyParser)

# Create unit test executable
add_executable(unit_tests
    unit_tests.cpp
    ${PARSER_SOURCES}
)

target_link_libraries(unit_tests CodeCoverageHierarchyParser)

# Create performance test executable
add_executable(performance_tests
    performance_tests.cpp
    ${PARSER_SOURCES}
)

target_link_libraries(performance_tests CodeCoverageHierarchyParser)

# Set output directories
set_target_properties(CodeCoverageHierarchyParser test_parser unit_tests performance_tests
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
)

# Add custom target to run tests
add_custom_target(run_tests
    COMMAND ${CMAKE_BINARY_DIR}/bin/unit_tests
    DEPENDS unit_tests
    COMMENT "Running unit tests"
)

add_custom_target(run_performance_tests
    COMMAND ${CMAKE_BINARY_DIR}/bin/performance_tests
    DEPENDS performance_tests
    COMMENT "Running performance tests"
)

# Print configuration summary
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID}")