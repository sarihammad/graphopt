cmake_minimum_required(VERSION 3.20)
project(graphopt VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Options
option(GRAPHOPT_BUILD_TESTS "Build tests" ON)
option(GRAPHOPT_BUILD_BENCH "Build benchmarks" ON)
option(GRAPHOPT_BUILD_PYBIND "Build Python bindings" ON)
option(GRAPHOPT_BUILD_CLI "Build CLI tool" ON)

# Include CPM
include(cmake/CPM.cmake)

# Dependencies
CPMAddPackage("gh:fmtlib/fmt#10.2.1")
CPMAddPackage("gh:gabime/spdlog#1.12.0")
CPMAddPackage("gh:nlohmann/json#3.11.3")

if(GRAPHOPT_BUILD_TESTS)
    CPMAddPackage("gh:google/googletest#1.14.0")
endif()

if(GRAPHOPT_BUILD_BENCH)
    CPMAddPackage("gh:google/benchmark#1.8.3")
endif()

if(GRAPHOPT_BUILD_PYBIND)
    CPMAddPackage("gh:pybind/pybind11#2.11.1")
endif()

# Include directories
include_directories(include)

# Core library
add_library(graphopt_core
    src/graph.cpp
    src/cost_model.cpp
    src/topo.cpp
    src/schedule.cpp
    src/list_sched.cpp
    src/heft.cpp
    src/resources.cpp
    src/timeline.cpp
    src/export.cpp
)

target_link_libraries(graphopt_core
    fmt::fmt
    spdlog::spdlog
    nlohmann_json::nlohmann_json
)

target_include_directories(graphopt_core PUBLIC include)

# CLI tool
if(GRAPHOPT_BUILD_CLI)
    add_executable(graphoptc tools/graphoptc.cpp)
    target_link_libraries(graphoptc graphopt_core)
endif()

# Examples
add_executable(example_basic examples/example_basic.cpp)
target_link_libraries(example_basic graphopt_core)

add_executable(example_pipeline examples/example_pipeline.cpp)
target_link_libraries(example_pipeline graphopt_core)

# Tests
if(GRAPHOPT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Benchmarks
if(GRAPHOPT_BUILD_BENCH)
    add_subdirectory(bench)
endif()

# Python bindings
if(GRAPHOPT_BUILD_PYBIND)
    add_subdirectory(bindings)
endif()

# Install
install(TARGETS graphopt_core
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

if(GRAPHOPT_BUILD_CLI)
    install(TARGETS graphoptc
        RUNTIME DESTINATION bin
    )
endif()

install(DIRECTORY include/ DESTINATION include)
