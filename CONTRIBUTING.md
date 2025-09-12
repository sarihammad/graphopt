# Contributing to GraphOpt

We welcome contributions to GraphOpt! This document provides guidelines for contributing to the project.

## 🚀 Getting Started

### Prerequisites

- **C++20** compatible compiler (GCC 10+, Clang 12+, MSVC 2019+)
- **CMake** 3.20 or higher
- **Python** 3.8 or higher
- **Git** for version control

### Development Setup

1. **Fork and clone the repository:**

   ```bash
   git clone https://github.com/YOUR_USERNAME/graphopt.git
   cd graphopt
   ```

2. **Set up development environment:**

   ```bash
   # Install pre-commit hooks
   pip install pre-commit
   pre-commit install

   # Create build directory
   mkdir build && cd build

   # Configure with all options enabled
   cmake .. -DCMAKE_BUILD_TYPE=Debug \
            -DGRAPHOPT_BUILD_TESTS=ON \
            -DGRAPHOPT_BUILD_BENCH=ON \
            -DGRAPHOPT_BUILD_PYBIND=ON \
            -DGRAPHOPT_BUILD_CLI=ON

   # Build
   make -j$(nproc)
   ```

3. **Install Python package in development mode:**

   ```bash
   cd python
   pip install -e .[dev]
   ```

4. **Run tests to verify setup:**

   ```bash
   # C++ tests
   cd build && ctest

   # Python tests
   cd python && pytest
   ```

## 📝 Code Style

### C++ Style

- Follow **Google C++ Style Guide** with modifications in `.clang-format`
- Use **120 character** line limit
- Prefer `snake_case` for functions and variables
- Use `CamelCase` for classes and types
- Private member variables end with `_`

**Format code before committing:**

```bash
./scripts/format.sh
```

### Python Style

- Follow **PEP 8** with **88 character** line limit (Black formatter)
- Use type hints where possible
- Follow **Google Python docstring** format

**Format Python code:**

```bash
cd python
black graphopt/
isort graphopt/
```

## 🏗️ Architecture Overview

```
graphopt/
├── include/graphopt/     # C++ headers
├── src/                  # C++ implementation
├── python/graphopt/      # Python package
├── bindings/             # Python C++ bindings
├── tools/                # CLI tools
├── examples/             # Usage examples
├── bench/                # Performance benchmarks
└── tests/                # C++ tests
```

### Core Components

1. **Graph Model** (`graph.hpp/cpp`): DAG representation with attributes
2. **Cost Model** (`cost_model.hpp/cpp`): Device performance and transfer costs
3. **Schedulers** (`*_sched.hpp/cpp`): Topological, List, and HEFT algorithms
4. **Resources** (`resources.hpp/cpp`): Device resource management
5. **Timeline** (`timeline.hpp/cpp`): Execution timeline and visualization

## 🐛 Issue Guidelines

### Bug Reports

Use the bug report template and include:

- **Environment**: OS, compiler, Python version
- **Reproduction**: Minimal code example
- **Expected vs Actual**: Clear description of the issue
- **Logs**: Relevant error messages or output

### Feature Requests

Use the feature request template and include:

- **Use Case**: Why is this feature needed?
- **Proposal**: How should it work?
- **Alternatives**: Other approaches considered
- **Implementation**: Rough implementation plan (if known)

## 🔧 Development Workflow

### 1. Create a Branch

```bash
git checkout -b feature/your-feature-name
# or
git checkout -b fix/issue-description
```

### 2. Make Changes

- **Write tests first** (TDD encouraged)
- Keep changes **focused and atomic**
- Update documentation as needed
- Add benchmarks for performance-critical changes

### 3. Test Your Changes

```bash
# Run all tests
./scripts/run_ci_locally.sh

# Or run specific test suites
cd build && ctest
cd python && pytest
```

### 4. Commit Changes

Use **Conventional Commits** format:

```
type(scope): description

[optional body]

[optional footer]
```

**Types:**

- `feat`: New feature
- `fix`: Bug fix
- `docs`: Documentation changes
- `style`: Code style changes
- `refactor`: Code refactoring
- `perf`: Performance improvements
- `test`: Adding tests
- `chore`: Maintenance tasks

**Examples:**

```
feat(scheduler): add HEFT algorithm implementation

Implements the Heterogeneous Earliest Finish Time (HEFT) scheduling
algorithm for multi-device optimization.

Closes #123
```

```
fix(graph): handle empty graphs in topological sort

Previously crashed with empty input, now returns empty vector.
```

### 5. Submit Pull Request

- **Target the `develop` branch** for new features
- **Target the `main` branch** for hotfixes
- Use the PR template
- Link related issues
- Add reviewers if known

## 🧪 Testing Guidelines

### C++ Tests

- Use **Google Test** framework
- Place tests in appropriate subdirectories
- Test both success and failure cases
- Include edge cases (empty graphs, single nodes, etc.)

**Example:**

```cpp
TEST(GraphTest, AddNodeIncreasesSize) {
    Graph graph;
    EXPECT_EQ(graph.num_nodes(), 0);

    graph.add_node("test", Attrs{});
    EXPECT_EQ(graph.num_nodes(), 1);
}
```

### Python Tests

- Use **pytest** framework
- Test both C++ bindings and Python-only code
- Include integration tests
- Test error conditions and edge cases

**Example:**

```python
def test_graph_creation():
    graph = go.Graph()
    assert graph.num_nodes() == 0

    node_id = go.make_linear(graph, "test", 1.0, 100, 100, 0)
    assert graph.num_nodes() == 1
```

### Benchmarks

- Add benchmarks for performance-critical code
- Use **Google Benchmark** for C++
- Use **pytest-benchmark** for Python
- Include regression tests for performance

## 📊 Performance Guidelines

- **Profile before optimizing**: Use tools like `perf`, `valgrind`, or `gprof`
- **Benchmark changes**: Ensure improvements are measurable
- **Consider algorithmic complexity**: O(n) vs O(n²) matters more than micro-optimizations
- **Memory usage**: Be mindful of allocations in hot paths

## 📚 Documentation

### Code Documentation

- **Document public APIs** with clear examples
- Use **Doxygen** for C++ headers
- Use **docstrings** for Python functions
- Include **parameter types and return values**

### User Documentation

- Update **README.md** for user-visible changes
- Add **examples** for new features
- Update **API documentation** as needed
- Include **migration guides** for breaking changes

## 🚦 CI/CD Pipeline

Our CI runs on every PR and includes:

1. **Build Tests**: Multiple OS and compiler combinations
2. **Unit Tests**: C++ and Python test suites
3. **Integration Tests**: End-to-end functionality
4. **Static Analysis**: clang-tidy, cppcheck
5. **Format Check**: Code style validation
6. **Benchmarks**: Performance regression detection

## 🏷️ Release Process

1. **Version Bump**: Update version in all relevant files
2. **Changelog**: Update CHANGELOG.md with release notes
3. **Tag Release**: Create annotated git tag
4. **GitHub Release**: Create release with binaries
5. **PyPI Release**: Publish Python package

## 🤝 Code Review Guidelines

### For Authors

- **Self-review** your code before submitting
- **Write clear PR descriptions** with context
- **Respond promptly** to review feedback
- **Keep PRs small** and focused

### For Reviewers

- **Be constructive** and specific in feedback
- **Focus on**: correctness, design, performance, maintainability
- **Approve when**: code meets standards and requirements
- **Request changes for**: bugs, style violations, design issues

## 📞 Getting Help

- **GitHub Issues**: For bugs and feature requests
- **Discussions**: For questions and general discussion
- **Discord/Slack**: Real-time chat (link in README)
- **Email**: maintainers@graphopt.dev for private matters

## 🙏 Recognition

Contributors are recognized in:

- **CONTRIBUTORS.md**: All contributors listed
- **Release Notes**: Major contributions highlighted
- **GitHub**: Contributor graphs and statistics

## 📄 License

By contributing to GraphOpt, you agree that your contributions will be licensed under the MIT License.

---

Thank you for contributing to GraphOpt! 🚀
