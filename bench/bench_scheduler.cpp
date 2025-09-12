#include <benchmark/benchmark.h>
#include "graphopt/graph.hpp"
#include "graphopt/cost_model.hpp"
#include "graphopt/list_sched.hpp"
#include "graphopt/heft.hpp"
#include "graphopt/ops.hpp"
#include <random>

using namespace graphopt;

// Helper function to create synthetic graphs
Graph create_synthetic_mlp(int num_layers, int hidden_size) {
    Graph graph;
    
    // Input layer
    NodeId prev_node = make_linear(graph, "input", 0.1, 1024*4, hidden_size*4, 0);
    
    // Hidden layers
    for (int i = 0; i < num_layers - 2; ++i) {
        NodeId linear = make_linear(graph, "hidden_" + std::to_string(i), 
                                   2.0, hidden_size*4, hidden_size*4, 0);
        NodeId relu = make_relu(graph, "relu_" + std::to_string(i), 
                               0.1, hidden_size*4, hidden_size*4, 0);
        
        graph.add_edge(prev_node, linear);
        graph.add_edge(linear, relu);
        prev_node = relu;
    }
    
    // Output layer
    NodeId output = make_linear(graph, "output", 1.0, hidden_size*4, 128*4, 0);
    graph.add_edge(prev_node, output);
    
    return graph;
}

Graph create_synthetic_conv(int num_blocks) {
    Graph graph;
    
    NodeId prev_node = 0;
    bool first = true;
    
    for (int i = 0; i < num_blocks; ++i) {
        NodeId conv = make_conv(graph, "conv_" + std::to_string(i), 
                               3.0, 2048*4, 1024*4, 1);
        NodeId relu = make_relu(graph, "relu_" + std::to_string(i), 
                               0.5, 1024*4, 1024*4, 1);
        
        if (!first) {
            graph.add_edge(prev_node, conv);
        }
        graph.add_edge(conv, relu);
        prev_node = relu;
        first = false;
    }
    
    return graph;
}

Graph create_mixed_graph(int num_ops) {
    Graph graph;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0.0, 1.0);
    
    std::vector<NodeId> nodes;
    
    // Create nodes on different devices
    for (int i = 0; i < num_ops; ++i) {
        int device = (dis(gen) < 0.6) ? 0 : 1;  // 60% CPU, 40% GPU
        
        NodeId node;
        if (device == 0) {
            node = make_linear(graph, "node_" + std::to_string(i), 
                              1.0 + dis(gen), 1024*4, 1024*4, device);
        } else {
            node = make_conv(graph, "node_" + std::to_string(i), 
                            0.8 + dis(gen), 2048*4, 1024*4, device);
        }
        nodes.push_back(node);
    }
    
    // Create dependencies
    for (int i = 0; i < num_ops - 1; ++i) {
        if (dis(gen) < 0.3) {  // 30% connectivity
            for (int j = i + 1; j < num_ops; ++j) {
                if (dis(gen) < 0.2) {  // Sparse connections
                    graph.add_edge(nodes[i], nodes[j]);
                }
            }
        }
    }
    
    return graph;
}

// Benchmark topological scheduling
static void BM_TopologicalScheduling(benchmark::State& state) {
    int num_nodes = state.range(0);
    Graph graph = create_synthetic_mlp(num_nodes, 512);
    CostModel cost_model = CostModel::create_default();
    
    for (auto _ : state) {
        auto topo_order = graph.topological_order();
        benchmark::DoNotOptimize(topo_order);
    }
    
    state.SetItemsProcessed(state.iterations() * num_nodes);
}

// Benchmark list scheduling
static void BM_ListScheduling(benchmark::State& state) {
    int num_nodes = state.range(0);
    Graph graph = create_synthetic_mlp(num_nodes, 512);
    CostModel cost_model = CostModel::create_default();
    ListScheduler scheduler;
    
    for (auto _ : state) {
        Schedule schedule = scheduler.schedule(graph, cost_model);
        benchmark::DoNotOptimize(schedule);
    }
    
    state.SetItemsProcessed(state.iterations() * num_nodes);
}

// Benchmark HEFT scheduling
static void BM_HEFTScheduling(benchmark::State& state) {
    int num_nodes = state.range(0);
    Graph graph = create_synthetic_mlp(num_nodes, 512);
    CostModel cost_model = CostModel::create_heterogeneous();
    HEFTScheduler scheduler;
    
    for (auto _ : state) {
        Schedule schedule = scheduler.schedule(graph, cost_model);
        benchmark::DoNotOptimize(schedule);
    }
    
    state.SetItemsProcessed(state.iterations() * num_nodes);
}

// Benchmark mixed device scheduling
static void BM_MixedDeviceScheduling(benchmark::State& state) {
    int num_nodes = state.range(0);
    Graph graph = create_mixed_graph(num_nodes);
    CostModel cost_model = CostModel::create_heterogeneous();
    HEFTScheduler scheduler;
    
    for (auto _ : state) {
        Schedule schedule = scheduler.schedule(graph, cost_model);
        benchmark::DoNotOptimize(schedule);
    }
    
    state.SetItemsProcessed(state.iterations() * num_nodes);
}

// Benchmark convolutional graphs
static void BM_ConvScheduling(benchmark::State& state) {
    int num_blocks = state.range(0);
    Graph graph = create_synthetic_conv(num_blocks);
    CostModel cost_model = CostModel::create_heterogeneous();
    HEFTScheduler scheduler;
    
    for (auto _ : state) {
        Schedule schedule = scheduler.schedule(graph, cost_model);
        benchmark::DoNotOptimize(schedule);
    }
    
    state.SetItemsProcessed(state.iterations() * num_blocks);
}

// Benchmark graph construction
static void BM_GraphConstruction(benchmark::State& state) {
    int num_nodes = state.range(0);
    
    for (auto _ : state) {
        Graph graph = create_synthetic_mlp(num_nodes, 512);
        benchmark::DoNotOptimize(graph);
    }
    
    state.SetItemsProcessed(state.iterations() * num_nodes);
}

// Benchmark cost model evaluation
static void BM_CostModelEvaluation(benchmark::State& state) {
    int num_nodes = state.range(0);
    Graph graph = create_synthetic_mlp(num_nodes, 512);
    CostModel cost_model = CostModel::create_heterogeneous();
    
    for (auto _ : state) {
        double total_cost = 0.0;
        for (const auto& node : graph.nodes()) {
            total_cost += cost_model.estimate_compute_time(node);
        }
        benchmark::DoNotOptimize(total_cost);
    }
    
    state.SetItemsProcessed(state.iterations() * num_nodes);
}

// Register benchmarks with different graph sizes
BENCHMARK(BM_TopologicalScheduling)->Range(10, 1000)->Unit(benchmark::kMicrosecond);
BENCHMARK(BM_ListScheduling)->Range(10, 1000)->Unit(benchmark::kMicrosecond);
BENCHMARK(BM_HEFTScheduling)->Range(10, 1000)->Unit(benchmark::kMicrosecond);
BENCHMARK(BM_MixedDeviceScheduling)->Range(10, 500)->Unit(benchmark::kMicrosecond);
BENCHMARK(BM_ConvScheduling)->Range(5, 50)->Unit(benchmark::kMicrosecond);
BENCHMARK(BM_GraphConstruction)->Range(10, 1000)->Unit(benchmark::kMicrosecond);
BENCHMARK(BM_CostModelEvaluation)->Range(10, 1000)->Unit(benchmark::kNanosecond);

// Custom main function to add summary
int main(int argc, char** argv) {
    benchmark::Initialize(&argc, argv);
    
    if (benchmark::ReportUnrecognizedArguments(argc, argv)) {
        return 1;
    }
    
    std::cout << "GraphOpt Scheduler Benchmarks\n";
    std::cout << "==============================\n\n";
    
    benchmark::RunSpecifiedBenchmarks();
    
    std::cout << "\nBenchmark Summary:\n";
    std::cout << "- Topological: Baseline O(V+E) scheduling\n";
    std::cout << "- List: Priority-based scheduling with critical path\n";
    std::cout << "- HEFT: Heterogeneous scheduling for multiple devices\n";
    std::cout << "- Mixed: CPU/GPU workloads with transfers\n";
    std::cout << "- Conv: Convolutional neural network patterns\n\n";
    
    return 0;
}
