#pragma once

#include "graph.hpp"
#include "cost_model.hpp"
#include "schedule.hpp"
#include "topo.hpp"
#include "resources.hpp"
#include <vector>
#include <queue>
#include <unordered_set>

namespace graphopt {

enum class PriorityMode {
    CRITICAL_PATH,  // Use critical path length as priority
    SLACK,          // Use ALAP slack as priority
    LEVEL           // Use topological level as priority
};

struct ListSchedulerOptions {
    PriorityMode priority_mode = PriorityMode::CRITICAL_PATH;
    bool use_slack_priority = false;
    std::vector<int> executors_per_device = {1, 1}; // Default: 1 executor per device
    bool allow_overlap = true;                       // Allow I/O and compute overlap
    bool use_ready_time = true;                      // Consider ready time constraints
    double time_quantum = 0.1;                       // Time quantum for scheduling
    
    ListSchedulerOptions() = default;
};

class ListScheduler {
public:
    ListScheduler() = default;
    explicit ListScheduler(const ListSchedulerOptions& options) : options_(options) {}
    
    // Main scheduling function
    Schedule schedule(const Graph& graph, const CostModel& cost_model) const;
    
    // Set options
    void set_options(const ListSchedulerOptions& options) { options_ = options; }
    const ListSchedulerOptions& get_options() const { return options_; }
    
    // Priority computation
    double compute_priority(NodeId node_id, const Graph& graph, 
                           const CostModel& cost_model,
                           const std::unordered_map<NodeId, double>& critical_paths) const;
    
private:
    ListSchedulerOptions options_;
    
    // Internal scheduling state
    struct SchedulingState {
        std::priority_queue<std::pair<double, NodeId>> ready_queue;
        std::unordered_set<NodeId> scheduled;
        std::unordered_set<NodeId> ready;
        std::unordered_map<NodeId, int> remaining_predecessors;
        ResourceManager resource_manager;
        std::unordered_map<NodeId, double> ready_times;
        std::unordered_map<NodeId, double> critical_paths;
        
        SchedulingState(const Graph& graph, const CostModel& cost_model,
                       const std::vector<int>& executors_per_device);
    };
    
    // Initialize scheduling state
    void initialize_state(SchedulingState& state, const Graph& graph, 
                         const CostModel& cost_model) const;
    
    // Update ready queue
    void update_ready_queue(SchedulingState& state, const Graph& graph,
                           const CostModel& cost_model) const;
    
    // Schedule next task
    void schedule_next_task(SchedulingState& state, const Graph& graph,
                           const CostModel& cost_model, Schedule& schedule) const;
    
    // Compute ready time for a node
    double compute_ready_time(NodeId node_id, const SchedulingState& state,
                             const Graph& graph, const CostModel& cost_model) const;
    
    // Find best device for a task
    int find_best_device(NodeId node_id, double ready_time, 
                        const SchedulingState& state,
                        const Graph& graph, const CostModel& cost_model) const;
};

} // namespace graphopt
