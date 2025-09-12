#!/bin/bash
# Format all C++ and Python code

set -e

echo "Formatting GraphOpt codebase..."

# Check if we're in the right directory
if [ ! -f "CMakeLists.txt" ]; then
    echo "Error: Please run this script from the project root directory"
    exit 1
fi

# Format C++ code
echo "Formatting C++ code..."
find include src tools examples bindings -name "*.hpp" -o -name "*.cpp" | \
    xargs clang-format -i -style=file

echo "Formatted C++ files"

# Format Python code
echo "Formatting Python code..."
if command -v black &> /dev/null; then
    black python/graphopt/ --line-length 88
    echo "Formatted Python files with black"
else
    echo "Warning: black not found, skipping Python formatting"
fi

# Sort Python imports
if command -v isort &> /dev/null; then
    isort python/graphopt/ --profile black
    echo "Sorted Python imports with isort"
else
    echo "Warning: isort not found, skipping import sorting"
fi

# Format CMake files
if command -v cmake-format &> /dev/null; then
    find . -name "CMakeLists.txt" -o -name "*.cmake" | \
        xargs cmake-format -i
    echo "Formatted CMake files"
else
    echo "Warning: cmake-format not found, skipping CMake formatting"
fi

echo "Code formatting complete!"
