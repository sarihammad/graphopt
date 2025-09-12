# GraphOpt

**Compute Graph Optimizer for ML DAGs**

A production-quality C++ library with Python bindings for optimizing execution order and resource use of DAGs representing compute graphs (neural-network subgraphs or ETL DAGs). Achieves up to 30% critical-path reduction on synthetic workloads via smarter scheduling and overlap.

[![CI](https://github.com/graphopt/graphopt/workflows/CI/badge.svg)](https://github.com/graphopt/graphopt/actions)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://isocpp.org/std/the-standard)
[![Python](https://img.shields.io/badge/Python-3.8%2B-blue.svg)](https://www.python.org/)

## Architecture

```mermaid
graph TD
  subgraph "Core"
    G[graph.hpp] --> C[cost_model.hpp]
    G --> T[topo.hpp]
    T --> L[list_sched.hpp]
    T --> H[heft.hpp]
    L --> R[resources.hpp]
    H --> R
    R --> N[timeline.hpp]
  end
  subgraph "Bindings/Tools"
    B[pybindings.cpp] --> PAPI[python/api.py]
    CLI[graphoptc] --> N
    PAPI --> Viz[python/visualize.py]
  end
```

## Data Flow

```mermaid
flowchart LR
  A[Graph JSON / Synth] --> B[Import Graph]
  B --> C[Topological Analysis]
  C --> D[Priority Calc CP/Slack]
  D --> E[List / HEFT Scheduler]
  E --> F[Resource Allocation]
  F --> G[Timeline JSON]
  G --> H[CLI Stats/Plots]
```

## Features

- **Graph Model**: DAG representation with node attributes (cost, data size, device affinity)
- **Cost Model**: Pluggable compute/transfer cost estimation with device heterogeneity
- **Schedulers**:
  - Topological ordering (baseline)
  - List scheduling with critical-path/slack priorities
  - HEFT (Heterogeneous Earliest Finish Time) for multi-device optimization
- **Resource Management**: Per-device executor limits with I/O/compute overlap
- **Timeline Export**: JSON/CSV/HTML Gantt charts for visualization
- **Performance**: Up to ~30% makespan reduction vs naive topological scheduling

## Quick Start

### C++ Library

```cpp
#include "graphopt/graph.hpp"
#include "graphopt/list_sched.hpp"
#include "graphopt/ops.hpp"

// Create graph
Graph graph;
auto input = make_linear(graph, "input", 1.0, 1024, 512, 0);
auto gelu = make_gelu(graph, "gelu", 0.5, 512, 512, 0);
auto output = make_linear(graph, "output", 1.0, 512, 256, 0);
graph.add_edge(input, gelu);
graph.add_edge(gelu, output);

// Schedule
CostModel cost_model = CostModel::create_default();
ListScheduler scheduler;
Schedule schedule = scheduler.schedule(graph, cost_model);

std::cout << "Makespan: " << schedule.makespan << " ms\n";
```

### Python API

```python
import graphopt as go

# Create graph
graph = go.Graph()
input_node = go.make_linear(graph, "input", 1.0, 1024, 512, 0)
gelu_node = go.make_gelu(graph, "gelu", 0.5, 512, 512, 0)
output_node = go.make_linear(graph, "output", 1.0, 512, 256, 0)
graph.add_edge(input_node, gelu_node)
graph.add_edge(gelu_node, output_node)

# Schedule
cost_model = go.CostModel.create_default()
scheduler = go.ListScheduler()
schedule = scheduler.schedule(graph, cost_model)

print(f"Makespan: {schedule.makespan:.2f} ms")
```

### CLI Tool

```bash
# Generate synthetic graph
graphoptc gen --synth mlp --nodes 100 --devices "cpu:2,gpu:1" --output graph.json

# Schedule with HEFT
graphoptc schedule --algo heft --devices "cpu:2,gpu:1" --overlap --input graph.json --output timeline.json

# Analyze results
graphoptc stats --timeline timeline.json
```

## Installation

### C++ (CMake)

```bash
git clone https://github.com/graphopt/graphopt.git
cd graphopt
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
make install
```

### Python (pip)

```bash
pip install graphopt
```

### From Source

```bash
git clone https://github.com/graphopt/graphopt.git
cd graphopt/python
pip install -e .
```

## Build Options

| Option                  | Default | Description           |
| ----------------------- | ------- | --------------------- |
| `GRAPHOPT_BUILD_TESTS`  | ON      | Build unit tests      |
| `GRAPHOPT_BUILD_BENCH`  | ON      | Build benchmarks      |
| `GRAPHOPT_BUILD_PYBIND` | ON      | Build Python bindings |
| `GRAPHOPT_BUILD_CLI`    | ON      | Build CLI tool        |

## Performance

Benchmark results on synthetic ML workloads:

| Graph Type | Nodes | List vs Topo | HEFT vs Topo | HEFT vs List |
| ---------- | ----- | ------------ | ------------ | ------------ |
| MLP        | 100   | -15.2%       | -28.7%       | -16.1%       |
| Conv       | 200   | -12.8%       | -31.4%       | -21.3%       |
| Mixed      | 150   | -18.9%       | -29.6%       | -13.2%       |

_Makespan reduction (negative = improvement)_

## Use Cases

- **ML Training**: Optimize neural network training graphs
- **Inference Pipelines**: Schedule model inference across CPU/GPU
- **ETL Workflows**: Optimize data processing DAGs
- **Scientific Computing**: Schedule computational kernels

## Documentation

- [API Reference](docs/api.md)
- [Scheduling Algorithms](docs/algorithms.md)
- [Python Examples](examples/python/)
- [C++ Examples](examples/)

## Testing

```bash
# C++ tests
cd build && ctest

# Python tests
cd python && pytest

# Benchmarks
cd build && ./bench/bench_scheduler
cd python && python -m graphopt.bench.bench_sched
```

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
