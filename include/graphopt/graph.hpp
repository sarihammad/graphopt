#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <stdexcept>

namespace graphopt {

using NodeId = uint32_t;
using EdgeId = uint32_t;

struct Attrs {
    double cost = 0.0;           // Execution time in milliseconds
    size_t bytes_in = 0;         // Input data size in bytes
    size_t bytes_out = 0;        // Output data size in bytes
    int device = 0;              // Device ID (0=CPU, 1=GPU, etc.)
    
    Attrs() = default;
    Attrs(double c, size_t bin, size_t bout, int d) 
        : cost(c), bytes_in(bin), bytes_out(bout), device(d) {}
};

struct Node {
    NodeId id;
    std::string name;
    Attrs attrs;
    std::vector<NodeId> in;      // Predecessor nodes
    std::vector<NodeId> out;     // Successor nodes
    
    Node() = default;
    Node(NodeId i, const std::string& n, const Attrs& a) 
        : id(i), name(n), attrs(a) {}
};

class Graph {
public:
    Graph() = default;
    
    // Node operations
    NodeId add_node(const std::string& name, const Attrs& attrs);
    NodeId add_node(NodeId id, const std::string& name, const Attrs& attrs);
    void remove_node(NodeId id);
    Node& get_node(NodeId id);
    const Node& get_node(NodeId id) const;
    
    // Edge operations
    EdgeId add_edge(NodeId from, NodeId to);
    void remove_edge(EdgeId id);
    void remove_edge(NodeId from, NodeId to);
    
    // Graph queries
    size_t num_nodes() const { return nodes_.size(); }
    size_t num_edges() const { return edges_.size(); }
    const std::vector<Node>& nodes() const { return nodes_; }
    const std::vector<std::pair<NodeId, NodeId>>& edges() const { return edges_; }
    
    // Topological queries
    int indegree(NodeId id) const;
    int outdegree(NodeId id) const;
    std::vector<NodeId> predecessors(NodeId id) const;
    std::vector<NodeId> successors(NodeId id) const;
    
    // Validation
    bool is_acyclic() const;
    std::vector<NodeId> topological_order() const;
    std::vector<NodeId> find_cycle() const;
    
    // Sources and sinks
    std::vector<NodeId> sources() const;
    std::vector<NodeId> sinks() const;
    
    // Clear
    void clear();

private:
    std::vector<Node> nodes_;
    std::vector<std::pair<NodeId, NodeId>> edges_;
    std::unordered_map<NodeId, size_t> node_index_;
    std::unordered_map<EdgeId, size_t> edge_index_;
    NodeId next_node_id_ = 0;
    EdgeId next_edge_id_ = 0;
    
    void update_node_connections();
    bool has_path(NodeId from, NodeId to) const;
};

} // namespace graphopt
