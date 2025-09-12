#pragma once

#include "graph.hpp"
#include <vector>
#include <unordered_map>

namespace graphopt {

struct TopoInfo {
    std::vector<NodeId> order;           // Topological ordering
    std::unordered_map<NodeId, int> levels; // Level of each node (distance from sources)
    std::unordered_map<NodeId, double> critical_paths; // Critical path length from each node
    double total_critical_path;          // Overall critical path length
};

class TopologicalAnalyzer {
public:
    TopologicalAnalyzer() = default;
    
    // Basic topological sort using Kahn's algorithm
    std::vector<NodeId> topological_order(const Graph& graph) const;
    
    // Compute levels (distance from sources)
    std::unordered_map<NodeId, int> compute_levels(const Graph& graph) const;
    
    // Compute critical path lengths from each node to sinks
    std::unordered_map<NodeId, double> compute_critical_paths(
        const Graph& graph, const CostModel& cost_model) const;
    
    // Get comprehensive topological analysis
    TopoInfo analyze(const Graph& graph, const CostModel& cost_model) const;
    
    // Check if graph is acyclic
    bool is_acyclic(const Graph& graph) const;
    
    // Find sources and sinks
    std::vector<NodeId> sources(const Graph& graph) const;
    std::vector<NodeId> sinks(const Graph& graph) const;
    
private:
    std::vector<NodeId> kahn_sort(const Graph& graph) const;
    double compute_node_critical_path(NodeId node_id, const Graph& graph, 
                                     const CostModel& cost_model,
                                     std::unordered_map<NodeId, double>& memo) const;
};

} // namespace graphopt
