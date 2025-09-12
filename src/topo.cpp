#include "graphopt/topo.hpp"
#include "graphopt/cost_model.hpp"
#include <queue>
#include <unordered_set>
#include <algorithm>

namespace graphopt {

std::vector<NodeId> TopologicalAnalyzer::topological_order(const Graph& graph) const {
    return kahn_sort(graph);
}

std::unordered_map<NodeId, int> TopologicalAnalyzer::compute_levels(const Graph& graph) const {
    std::unordered_map<NodeId, int> levels;
    std::queue<NodeId> queue;
    
    // Initialize levels
    for (const auto& node : graph.nodes()) {
        levels[node.id] = 0;
    }
    
    // Find sources and set their level to 0
    std::vector<NodeId> sources = graph.sources();
    for (NodeId source : sources) {
        levels[source] = 0;
        queue.push(source);
    }
    
    // BFS to compute levels
    while (!queue.empty()) {
        NodeId current = queue.front();
        queue.pop();
        
        for (NodeId successor : graph.successors(current)) {
            levels[successor] = std::max(levels[successor], levels[current] + 1);
            queue.push(successor);
        }
    }
    
    return levels;
}

std::unordered_map<NodeId, double> TopologicalAnalyzer::compute_critical_paths(
    const Graph& graph, const CostModel& cost_model) const {
    
    std::unordered_map<NodeId, double> critical_paths;
    
    // Get topological order (reverse for critical path computation)
    std::vector<NodeId> topo_order = topological_order(graph);
    std::reverse(topo_order.begin(), topo_order.end());
    
    // Compute critical path lengths
    for (NodeId node_id : topo_order) {
        critical_paths[node_id] = compute_node_critical_path(node_id, graph, cost_model, critical_paths);
    }
    
    return critical_paths;
}

TopoInfo TopologicalAnalyzer::analyze(const Graph& graph, const CostModel& cost_model) const {
    TopoInfo info;
    
    info.order = topological_order(graph);
    info.levels = compute_levels(graph);
    info.critical_paths = compute_critical_paths(graph, cost_model);
    
    // Find maximum critical path length
    info.total_critical_path = 0.0;
    for (const auto& pair : info.critical_paths) {
        info.total_critical_path = std::max(info.total_critical_path, pair.second);
    }
    
    return info;
}

bool TopologicalAnalyzer::is_acyclic(const Graph& graph) const {
    return graph.is_acyclic();
}

std::vector<NodeId> TopologicalAnalyzer::sources(const Graph& graph) const {
    return graph.sources();
}

std::vector<NodeId> TopologicalAnalyzer::sinks(const Graph& graph) const {
    return graph.sinks();
}

std::vector<NodeId> TopologicalAnalyzer::kahn_sort(const Graph& graph) const {
    std::vector<NodeId> result;
    std::unordered_map<NodeId, int> in_degree;
    
    // Initialize in-degrees
    for (const auto& node : graph.nodes()) {
        in_degree[node.id] = static_cast<int>(node.in.size());
    }
    
    // Find sources (nodes with in-degree 0)
    std::queue<NodeId> queue;
    for (const auto& node : graph.nodes()) {
        if (in_degree[node.id] == 0) {
            queue.push(node.id);
        }
    }
    
    // Process nodes
    while (!queue.empty()) {
        NodeId current = queue.front();
        queue.pop();
        result.push_back(current);
        
        // Update in-degrees of successors
        for (NodeId successor : graph.successors(current)) {
            in_degree[successor]--;
            if (in_degree[successor] == 0) {
                queue.push(successor);
            }
        }
    }
    
    return result;
}

double TopologicalAnalyzer::compute_node_critical_path(NodeId node_id, const Graph& graph,
                                                      const CostModel& cost_model,
                                                      std::unordered_map<NodeId, double>& memo) const {
    // Check if already computed
    auto it = memo.find(node_id);
    if (it != memo.end()) {
        return it->second;
    }
    
    const Node& node = graph.get_node(node_id);
    double compute_time = cost_model.estimate_compute_time(node);
    
    // If no successors, critical path is just compute time
    if (node.out.empty()) {
        memo[node_id] = compute_time;
        return compute_time;
    }
    
    // Find maximum critical path through successors
    double max_successor_cp = 0.0;
    for (NodeId successor : node.out) {
        double transfer_time = cost_model.estimate_transfer_time(node_id, successor, graph);
        double successor_cp = compute_node_critical_path(successor, graph, cost_model, memo);
        max_successor_cp = std::max(max_successor_cp, transfer_time + successor_cp);
    }
    
    double total_cp = compute_time + max_successor_cp;
    memo[node_id] = total_cp;
    return total_cp;
}

} // namespace graphopt
