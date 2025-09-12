#pragma once

#include "graph.hpp"
#include "cost_model.hpp"
#include "schedule.hpp"
#include "resources.hpp"
#include <vector>
#include <unordered_map>
#include <queue>

namespace graphopt {

struct HEFTOptions {
    bool use_communication_cost = true;  // Include communication in rank calculation
    bool use_ready_time = true;          // Consider ready time constraints
    std::vector<int> executors_per_device = {1, 1}; // Executors per device
    bool allow_overlap = true;           // Allow I/O and compute overlap
    double time_quantum = 0.1;           // Time quantum for scheduling
    
    HEFTOptions() = default;
};

class HEFTScheduler {
public:
    HEFTScheduler() = default;
    explicit HEFTScheduler(const HEFTOptions& options) : options_(options) {}
    
    // Main HEFT scheduling function
    Schedule schedule(const Graph& graph, const CostModel& cost_model) const;
    
    // Set options
    void set_options(const HEFTOptions& options) { options_ = options; }
    const HEFTOptions& get_options() const { return options_; }
    
    // Compute upward rank for a node
    double compute_upward_rank(NodeId node_id, const Graph& graph,
                              const CostModel& cost_model) const;
    
    // Compute all upward ranks
    std::unordered_map<NodeId, double> compute_all_upward_ranks(
        const Graph& graph, const CostModel& cost_model) const;
    
private:
    HEFTOptions options_;
    
    // Internal scheduling state
    struct HEFTState {
        std::priority_queue<std::pair<double, NodeId>> ready_queue;
        std::unordered_set<NodeId> scheduled;
        std::unordered_set<NodeId> ready;
        std::unordered_map<NodeId, int> remaining_predecessors;
        ResourceManager resource_manager;
        std::unordered_map<NodeId, double> ready_times;
        std::unordered_map<NodeId, double> upward_ranks;
        
        HEFTState(const Graph& graph, const CostModel& cost_model,
                 const std::vector<int>& executors_per_device);
    };
    
    // Initialize HEFT state
    void initialize_state(HEFTState& state, const Graph& graph,
                         const CostModel& cost_model) const;
    
    // Update ready queue
    void update_ready_queue(HEFTState& state, const Graph& graph,
                           const CostModel& cost_model) const;
    
    // Schedule next task
    void schedule_next_task(HEFTState& state, const Graph& graph,
                           const CostModel& cost_model, Schedule& schedule) const;
    
    // Compute ready time for a node
    double compute_ready_time(NodeId node_id, const HEFTState& state,
                             const Graph& graph, const CostModel& cost_model) const;
    
    // Find best device for a task using HEFT heuristic
    int find_best_device(NodeId node_id, double ready_time,
                        const HEFTState& state,
                        const Graph& graph, const CostModel& cost_model) const;
    
    // Compute earliest finish time on a device
    double compute_earliest_finish_time(NodeId node_id, int device_id,
                                       double ready_time, const HEFTState& state,
                                       const Graph& graph, const CostModel& cost_model) const;
    
    // Compute average communication cost
    double compute_avg_communication_cost(NodeId node_id, const Graph& graph,
                                         const CostModel& cost_model) const;
};

} // namespace graphopt
