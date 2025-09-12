#include "graphopt/graph.hpp"
#include <algorithm>
#include <stdexcept>
#include <sstream>

namespace graphopt {

NodeId Graph::add_node(const std::string& name, const Attrs& attrs) {
    NodeId id = next_node_id_++;
    return add_node(id, name, attrs);
}

NodeId Graph::add_node(NodeId id, const std::string& name, const Attrs& attrs) {
    if (node_index_.find(id) != node_index_.end()) {
        throw std::invalid_argument("Node with ID " + std::to_string(id) + " already exists");
    }
    
    nodes_.emplace_back(id, name, attrs);
    node_index_[id] = nodes_.size() - 1;
    return id;
}

void Graph::remove_node(NodeId id) {
    auto it = node_index_.find(id);
    if (it == node_index_.end()) {
        throw std::invalid_argument("Node with ID " + std::to_string(id) + " does not exist");
    }
    
    size_t index = it->second;
    
    // Remove all edges connected to this node
    auto edge_it = edges_.begin();
    while (edge_it != edges_.end()) {
        if (edge_it->first == id || edge_it->second == id) {
            edge_it = edges_.erase(edge_it);
        } else {
            ++edge_it;
        }
    }
    
    // Remove node
    nodes_.erase(nodes_.begin() + index);
    node_index_.erase(it);
    
    // Update indices
    for (auto& pair : node_index_) {
        if (pair.second > index) {
            pair.second--;
        }
    }
    
    update_node_connections();
}

Node& Graph::get_node(NodeId id) {
    auto it = node_index_.find(id);
    if (it == node_index_.end()) {
        throw std::invalid_argument("Node with ID " + std::to_string(id) + " does not exist");
    }
    return nodes_[it->second];
}

const Node& Graph::get_node(NodeId id) const {
    auto it = node_index_.find(id);
    if (it == node_index_.end()) {
        throw std::invalid_argument("Node with ID " + std::to_string(id) + " does not exist");
    }
    return nodes_[it->second];
}

EdgeId Graph::add_edge(NodeId from, NodeId to) {
    if (node_index_.find(from) == node_index_.end()) {
        throw std::invalid_argument("Source node " + std::to_string(from) + " does not exist");
    }
    if (node_index_.find(to) == node_index_.end()) {
        throw std::invalid_argument("Target node " + std::to_string(to) + " does not exist");
    }
    if (from == to) {
        throw std::invalid_argument("Cannot add self-loop edge");
    }
    
    EdgeId id = next_edge_id_++;
    edges_.emplace_back(from, to);
    edge_index_[id] = edges_.size() - 1;
    
    update_node_connections();
    return id;
}

void Graph::remove_edge(EdgeId id) {
    auto it = edge_index_.find(id);
    if (it == edge_index_.end()) {
        throw std::invalid_argument("Edge with ID " + std::to_string(id) + " does not exist");
    }
    
    size_t index = it->second;
    edges_.erase(edges_.begin() + index);
    edge_index_.erase(it);
    
    // Update indices
    for (auto& pair : edge_index_) {
        if (pair.second > index) {
            pair.second--;
        }
    }
    
    update_node_connections();
}

void Graph::remove_edge(NodeId from, NodeId to) {
    auto it = std::find_if(edges_.begin(), edges_.end(),
        [from, to](const std::pair<NodeId, NodeId>& edge) {
            return edge.first == from && edge.second == to;
        });
    
    if (it == edges_.end()) {
        throw std::invalid_argument("Edge from " + std::to_string(from) + 
                                  " to " + std::to_string(to) + " does not exist");
    }
    
    size_t index = it - edges_.begin();
    edges_.erase(it);
    
    // Update edge indices
    for (auto& pair : edge_index_) {
        if (pair.second > index) {
            pair.second--;
        }
    }
    
    update_node_connections();
}

int Graph::indegree(NodeId id) const {
    const Node& node = get_node(id);
    return static_cast<int>(node.in.size());
}

int Graph::outdegree(NodeId id) const {
    const Node& node = get_node(id);
    return static_cast<int>(node.out.size());
}

std::vector<NodeId> Graph::predecessors(NodeId id) const {
    const Node& node = get_node(id);
    return node.in;
}

std::vector<NodeId> Graph::successors(NodeId id) const {
    const Node& node = get_node(id);
    return node.out;
}

bool Graph::is_acyclic() const {
    return find_cycle().empty();
}

std::vector<NodeId> Graph::topological_order() const {
    std::vector<NodeId> result;
    std::unordered_map<NodeId, int> in_degree;
    
    // Initialize in-degrees
    for (const auto& node : nodes_) {
        in_degree[node.id] = static_cast<int>(node.in.size());
    }
    
    // Find sources (nodes with in-degree 0)
    std::queue<NodeId> queue;
    for (const auto& node : nodes_) {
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
        for (NodeId successor : successors(current)) {
            in_degree[successor]--;
            if (in_degree[successor] == 0) {
                queue.push(successor);
            }
        }
    }
    
    return result;
}

std::vector<NodeId> Graph::find_cycle() const {
    std::unordered_map<NodeId, int> color; // 0=white, 1=gray, 2=black
    std::vector<NodeId> cycle;
    
    // Initialize all nodes as white
    for (const auto& node : nodes_) {
        color[node.id] = 0;
    }
    
    // DFS to find cycle
    std::function<bool(NodeId, std::vector<NodeId>&)> dfs = 
        [&](NodeId node, std::vector<NodeId>& path) -> bool {
        color[node] = 1; // Gray
        path.push_back(node);
        
        for (NodeId successor : successors(node)) {
            if (color[successor] == 1) { // Back edge found
                // Extract cycle
                auto it = std::find(path.begin(), path.end(), successor);
                cycle.assign(it, path.end());
                cycle.push_back(successor);
                return true;
            } else if (color[successor] == 0 && dfs(successor, path)) {
                return true;
            }
        }
        
        color[node] = 2; // Black
        path.pop_back();
        return false;
    };
    
    for (const auto& node : nodes_) {
        if (color[node.id] == 0) {
            std::vector<NodeId> path;
            if (dfs(node.id, path)) {
                return cycle;
            }
        }
    }
    
    return cycle;
}

std::vector<NodeId> Graph::sources() const {
    std::vector<NodeId> result;
    for (const auto& node : nodes_) {
        if (node.in.empty()) {
            result.push_back(node.id);
        }
    }
    return result;
}

std::vector<NodeId> Graph::sinks() const {
    std::vector<NodeId> result;
    for (const auto& node : nodes_) {
        if (node.out.empty()) {
            result.push_back(node.id);
        }
    }
    return result;
}

void Graph::clear() {
    nodes_.clear();
    edges_.clear();
    node_index_.clear();
    edge_index_.clear();
    next_node_id_ = 0;
    next_edge_id_ = 0;
}

void Graph::update_node_connections() {
    // Clear all connections
    for (auto& node : nodes_) {
        node.in.clear();
        node.out.clear();
    }
    
    // Rebuild connections from edges
    for (const auto& edge : edges_) {
        NodeId from = edge.first;
        NodeId to = edge.second;
        
        auto from_it = node_index_.find(from);
        auto to_it = node_index_.find(to);
        
        if (from_it != node_index_.end() && to_it != node_index_.end()) {
            nodes_[from_it->second].out.push_back(to);
            nodes_[to_it->second].in.push_back(from);
        }
    }
}

bool Graph::has_path(NodeId from, NodeId to) const {
    if (from == to) return true;
    
    std::unordered_set<NodeId> visited;
    std::queue<NodeId> queue;
    queue.push(from);
    visited.insert(from);
    
    while (!queue.empty()) {
        NodeId current = queue.front();
        queue.pop();
        
        for (NodeId successor : successors(current)) {
            if (successor == to) return true;
            if (visited.find(successor) == visited.end()) {
                visited.insert(successor);
                queue.push(successor);
            }
        }
    }
    
    return false;
}

} // namespace graphopt
