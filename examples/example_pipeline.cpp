#include "graphopt/graph.hpp"
#include "graphopt/cost_model.hpp"
#include "graphopt/list_sched.hpp"
#include "graphopt/heft.hpp"
#include "graphopt/export.hpp"
#include "graphopt/ops.hpp"
#include <iostream>

int main() {
    std::cout << "GraphOpt Pipeline Example\n";
    std::cout << "=========================\n\n";
    
    // Create a pipeline graph with device transfers
    Graph graph;
    
    // CPU operations
    NodeId input = make_linear(graph, "input", 1.0, 1024, 512, 0);
    NodeId copy1 = make_copy(graph, "copy1", 0, 1, 512);
    
    // GPU operations
    NodeId conv1 = make_conv(graph, "conv1", 3.0, 512, 256, 1);
    NodeId relu1 = make_relu(graph, "relu1", 0.5, 256, 256, 1);
    NodeId conv2 = make_conv(graph, "conv2", 2.5, 256, 128, 1);
    NodeId copy2 = make_copy(graph, "copy2", 1, 0, 128);
    
    // CPU operations
    NodeId output = make_linear(graph, "output", 1.0, 128, 64, 0);
    
    // Add edges
    graph.add_edge(input, copy1);
    graph.add_edge(copy1, conv1);
    graph.add_edge(conv1, relu1);
    graph.add_edge(relu1, conv2);
    graph.add_edge(conv2, copy2);
    graph.add_edge(copy2, output);
    
    std::cout << "Created pipeline graph with " << graph.num_nodes() << " nodes and " 
              << graph.num_edges() << " edges\n";
    
    // Create heterogeneous cost model
    CostModel cost_model = CostModel::create_heterogeneous();
    
    // Schedule using list scheduler
    std::cout << "\n=== List Scheduler ===\n";
    ListScheduler list_scheduler;
    Schedule list_schedule = list_scheduler.schedule(graph, cost_model);
    
    std::cout << "Makespan: " << std::fixed << std::setprecision(2) 
              << list_schedule.makespan << " ms\n";
    
    // Schedule using HEFT scheduler
    std::cout << "\n=== HEFT Scheduler ===\n";
    HEFTScheduler heft_scheduler;
    Schedule heft_schedule = heft_scheduler.schedule(graph, cost_model);
    
    std::cout << "Makespan: " << std::fixed << std::setprecision(2) 
              << heft_schedule.makespan << " ms\n";
    
    // Compare results
    double improvement = ((list_schedule.makespan - heft_schedule.makespan) / 
                         list_schedule.makespan) * 100.0;
    
    std::cout << "\n=== Comparison ===\n";
    std::cout << "HEFT improvement: " << std::fixed << std::setprecision(1) 
              << improvement << "%\n";
    
    // Show detailed schedule
    std::cout << "\n=== HEFT Schedule Details ===\n";
    for (const auto& task : heft_schedule.tasks) {
        const Node& node = graph.get_node(task.id);
        std::cout << "  " << node.name << " (ID: " << task.id << "): "
                  << "Device " << task.device << ", "
                  << "Start: " << std::fixed << std::setprecision(2) << task.start_time 
                  << " ms, "
                  << "Finish: " << std::fixed << std::setprecision(2) << task.finish_time 
                  << " ms\n";
    }
    
    // Export timeline
    Timeline timeline(heft_schedule, graph);
    std::cout << "\n=== Timeline Export ===\n";
    std::cout << "Timeline JSON exported (first 500 chars):\n";
    std::string json = timeline.to_json();
    if (json.length() > 500) {
        std::cout << json.substr(0, 500) << "...\n";
    } else {
        std::cout << json << "\n";
    }
    
    return 0;
}
