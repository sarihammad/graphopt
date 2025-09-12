#include "graphopt/graph.hpp"
#include "graphopt/cost_model.hpp"
#include "graphopt/list_sched.hpp"
#include "graphopt/export.hpp"
#include "graphopt/ops.hpp"
#include <iostream>

int main() {
    std::cout << "GraphOpt Basic Example\n";
    std::cout << "======================\n\n";
    
    // Create a simple graph: Linear -> GELU -> Linear
    Graph graph;
    
    // Add nodes
    NodeId input = make_linear(graph, "input", 1.0, 1024, 512, 0);
    NodeId gelu = make_gelu(graph, "gelu", 0.5, 512, 512, 0);
    NodeId output = make_linear(graph, "output", 1.0, 512, 256, 0);
    
    // Add edges
    graph.add_edge(input, gelu);
    graph.add_edge(gelu, output);
    
    std::cout << "Created graph with " << graph.num_nodes() << " nodes and " 
              << graph.num_edges() << " edges\n";
    
    // Create cost model
    CostModel cost_model = CostModel::create_default();
    
    // Schedule using list scheduler
    ListScheduler scheduler;
    Schedule schedule = scheduler.schedule(graph, cost_model);
    
    std::cout << "\nSchedule Results:\n";
    std::cout << "Makespan: " << std::fixed << std::setprecision(2) 
              << schedule.makespan << " ms\n";
    
    std::cout << "\nTask Schedule:\n";
    for (const auto& task : schedule.tasks) {
        const Node& node = graph.get_node(task.id);
        std::cout << "  " << node.name << " (ID: " << task.id << "): "
                  << "Device " << task.device << ", "
                  << "Start: " << std::fixed << std::setprecision(2) << task.start_time 
                  << " ms, "
                  << "Finish: " << std::fixed << std::setprecision(2) << task.finish_time 
                  << " ms\n";
    }
    
    // Export timeline
    Timeline timeline(schedule, graph);
    std::cout << "\nTimeline JSON:\n";
    std::cout << timeline.to_json() << "\n";
    
    return 0;
}
