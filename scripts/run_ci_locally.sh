#!/bin/bash
# Run CI checks locally

set -e

echo "Running GraphOpt CI checks locally..."

# Check if we're in the right directory
if [ ! -f "CMakeLists.txt" ]; then
    echo "Error: Please run this script from the project root directory"
    exit 1
fi

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

print_status() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARN]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Function to run a command and capture its exit code
run_check() {
    local name="$1"
    local command="$2"
    
    print_status "Running $name..."
    if eval "$command"; then
        print_status "$name: PASSED"
        return 0
    else
        print_error "$name: FAILED"
        return 1
    fi
}

# Track overall status
OVERALL_STATUS=0

# 1. Format check
print_status "Checking code formatting..."
if command -v clang-format &> /dev/null; then
    if ! find include src tools examples bindings -name "*.hpp" -o -name "*.cpp" | \
         xargs clang-format --dry-run --Werror > /dev/null 2>&1; then
        print_error "Code formatting check failed. Run ./scripts/format.sh to fix."
        OVERALL_STATUS=1
    else
        print_status "Code formatting: PASSED"
    fi
else
    print_warning "clang-format not found, skipping format check"
fi

# 2. Build C++ library
print_status "Building C++ library..."
if [ ! -d "build" ]; then
    mkdir build
fi

cd build

if ! cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DGRAPHOPT_BUILD_TESTS=ON \
    -DGRAPHOPT_BUILD_BENCH=ON \
    -DGRAPHOPT_BUILD_PYBIND=ON \
    -DGRAPHOPT_BUILD_CLI=ON > cmake_output.log 2>&1; then
    print_error "CMake configuration failed"
    cat cmake_output.log
    OVERALL_STATUS=1
else
    print_status "CMake configuration: PASSED"
fi

if ! cmake --build . --parallel > build_output.log 2>&1; then
    print_error "C++ build failed"
    tail -50 build_output.log
    OVERALL_STATUS=1
else
    print_status "C++ build: PASSED"
fi

# 3. Run C++ tests
if ! run_check "C++ tests" "ctest --output-on-failure --parallel"; then
    OVERALL_STATUS=1
fi

# 4. Run quick benchmark
if ! run_check "Quick benchmark" "./bench/bench_scheduler --benchmark_min_time=0.1s --benchmark_filter='BM_.*Scheduling/10' > /dev/null"; then
    print_warning "Benchmark failed or not available"
fi

cd ..

# 5. Static analysis
if command -v clang-tidy &> /dev/null; then
    print_status "Running clang-tidy..."
    if ! find src include -name "*.cpp" -o -name "*.hpp" | \
         head -5 | \
         xargs clang-tidy -p build --config-file=.clang-tidy > clang_tidy_output.log 2>&1; then
        print_warning "clang-tidy found issues (see clang_tidy_output.log)"
    else
        print_status "clang-tidy: PASSED"
    fi
else
    print_warning "clang-tidy not found, skipping static analysis"
fi

# 6. Python package build and test
print_status "Building Python package..."
cd python

if ! pip install -e . > pip_output.log 2>&1; then
    print_error "Python package build failed"
    tail -20 pip_output.log
    OVERALL_STATUS=1
    cd ..
else
    print_status "Python package build: PASSED"
    
    # 7. Python tests
    if command -v pytest &> /dev/null; then
        if ! run_check "Python tests" "pytest graphopt/tests/ -v --tb=short"; then
            OVERALL_STATUS=1
        fi
    else
        print_warning "pytest not found, skipping Python tests"
    fi
    
    cd ..
fi

# 8. Integration test
print_status "Running integration test..."
if python -c "
import sys
try:
    import graphopt as go
    print('✓ GraphOpt imported successfully')
    
    # Basic functionality test
    graph = go.Graph()
    node1 = go.make_linear(graph, 'test1', 1.0, 100, 100, 0)
    node2 = go.make_linear(graph, 'test2', 1.0, 100, 100, 0)
    graph.add_edge(node1, node2)
    
    cost_model = go.CostModel.create_default()
    scheduler = go.ListScheduler()
    schedule = scheduler.schedule(graph, cost_model)
    
    print(f'✓ Basic scheduling test passed - makespan: {schedule.makespan}')
    
except Exception as e:
    print(f'✗ Integration test failed: {e}')
    sys.exit(1)
" > integration_output.log 2>&1; then
    print_status "Integration test: PASSED"
else
    print_error "Integration test: FAILED"
    cat integration_output.log
    OVERALL_STATUS=1
fi

# 9. Documentation check
print_status "Checking documentation..."
if grep -q "## Features" README.md && \
   grep -q "## Installation" README.md && \
   grep -q "## Quick Start" README.md && \
   grep -q "```mermaid" README.md; then
    print_status "Documentation check: PASSED"
else
    print_error "Documentation check: FAILED (missing required sections)"
    OVERALL_STATUS=1
fi

# Summary
echo ""
echo "======================================"
if [ $OVERALL_STATUS -eq 0 ]; then
    print_status "ALL CHECKS PASSED! ✅"
    echo "Your changes are ready for submission."
else
    print_error "SOME CHECKS FAILED! ❌"
    echo "Please fix the issues above before submitting."
fi
echo "======================================"

exit $OVERALL_STATUS
