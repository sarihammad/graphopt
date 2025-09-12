cmake_minimum_required(VERSION 3.20)

find_package(benchmark REQUIRED)

add_executable(bench_scheduler
    bench_scheduler.cpp
)

target_link_libraries(bench_scheduler
    PRIVATE
    graphopt_core
    benchmark::benchmark
    benchmark::benchmark_main
)

# Set compiler flags for benchmarks
target_compile_options(bench_scheduler PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-O3 -DNDEBUG>
    $<$<CXX_COMPILER_ID:MSVC>:/O2 /DNDEBUG>
)

# Install benchmarks
install(TARGETS bench_scheduler
    RUNTIME DESTINATION bin
)
