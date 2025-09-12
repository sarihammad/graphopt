#include "graphopt/list_sched.hpp"
#include "graphopt/topo.hpp"
#include <queue>
#include <algorithm>
#include <functional>

namespace graphopt {

Schedule ListScheduler::schedule(const Graph& graph, const CostModel& cost_model) const {
    SchedulingState state(graph, cost_model, options_.executors_per_device);
    initialize_state(state, graph, cost_model);
    
    Schedule schedule;
    
    while (!state.ready_queue.empty()) {
        schedule_next_task(state, graph, cost_model, schedule);
        update_ready_queue(state, graph, cost_model);
    }
    
    schedule.makespan = schedule.compute_makespan();
    return schedule;
}

double ListScheduler::compute_priority(NodeId node_id, const Graph& graph,
                                      const CostModel& cost_model,
                                      const std::unordered_map<NodeId, double>& critical_paths) const {
    switch (options_.priority_mode) {
        case PriorityMode::CRITICAL_PATH: {
            auto it = critical_paths.find(node_id);
            return (it != critical_paths.end()) ? it->second : 0.0;
        }
        case PriorityMode::SLACK: {
            // For now, use a simple heuristic based on critical path
            // In a full implementation, this would compute actual ALAP slack
            auto it = critical_paths.find(node_id);
            return (it != critical_paths.end()) ? -it->second : 0.0; // Negative for min-heap
        }
        case PriorityMode::LEVEL: {
            // Use topological level as priority
            TopologicalAnalyzer analyzer;
            auto levels = analyzer.compute_levels(graph);
            auto level_it = levels.find(node_id);
            return (level_it != levels.end()) ? static_cast<double>(level_it->second) : 0.0;
        }
        default:
            return 0.0;
    }
}

ListScheduler::SchedulingState::SchedulingState(const Graph& graph, const CostModel& cost_model,
                                               const std::vector<int>& executors_per_device)
    : resource_manager(executors_per_device) {
    
    // Initialize remaining predecessors
    for (const auto& node : graph.nodes()) {
        remaining_predecessors[node.id] = static_cast<int>(node.in.size());
    }
}

void ListScheduler::initialize_state(SchedulingState& state, const Graph& graph,
                                    const CostModel& cost_model) const {
    // Compute critical paths
    TopologicalAnalyzer analyzer;
    state.critical_paths = analyzer.compute_critical_paths(graph, cost_model);
    
    // Initialize ready times
    for (const auto& node : graph.nodes()) {
        state.ready_times[node.id] = 0.0;
    }
    
    // Find initial ready nodes
    for (const auto& node : graph.nodes()) {
        if (node.in.empty()) {
            state.ready.insert(node.id);
            double priority = compute_priority(node.id, graph, cost_model, state.critical_paths);
            state.ready_queue.push({priority, node.id});
        }
    }
}

void ListScheduler::update_ready_queue(SchedulingState& state, const Graph& graph,
                                      const CostModel& cost_model) const {
    // Check if any new nodes are ready
    for (const auto& node : graph.nodes()) {
        if (state.scheduled.find(node.id) != state.scheduled.end() ||
            state.ready.find(node.id) != state.ready.end()) {
            continue;
        }
        
        // Check if all predecessors are scheduled
        bool all_predecessors_scheduled = true;
        for (NodeId pred_id : node.in) {
            if (state.scheduled.find(pred_id) == state.scheduled.end()) {
                all_predecessors_scheduled = false;
                break;
            }
        }
        
        if (all_predecessors_scheduled) {
            state.ready.insert(node.id);
            double priority = compute_priority(node.id, graph, cost_model, state.critical_paths);
            state.ready_queue.push({priority, node.id});
        }
    }
}

void ListScheduler::schedule_next_task(SchedulingState& state, const Graph& graph,
                                      const CostModel& cost_model, Schedule& schedule) const {
    if (state.ready_queue.empty()) {
        return;
    }
    
    // Get highest priority task
    auto top = state.ready_queue.top();
    state.ready_queue.pop();
    
    NodeId node_id = top.second;
    state.ready.erase(node_id);
    state.scheduled.insert(node_id);
    
    const Node& node = graph.get_node(node_id);
    
    // Compute ready time
    double ready_time = compute_ready_time(node_id, state, graph, cost_model);
    
    // Find best device
    int best_device = find_best_device(node_id, ready_time, state, graph, cost_model);
    
    // Compute execution time
    double execution_time = cost_model.estimate_compute_time(node);
    
    // Find earliest start time on the device
    double start_time = state.resource_manager.find_earliest_start_time(
        best_device, execution_time, ready_time);
    
    double finish_time = start_time + execution_time;
    
    // Reserve the slot
    state.resource_manager.reserve_slot(best_device, start_time, finish_time);
    
    // Add to schedule
    schedule.tasks.emplace_back(node_id, start_time, finish_time, best_device);
    
    // Update ready times of successors
    for (NodeId succ_id : node.out) {
        double transfer_time = cost_model.estimate_transfer_time(node_id, succ_id, graph);
        state.ready_times[succ_id] = std::max(state.ready_times[succ_id], finish_time + transfer_time);
    }
}

double ListScheduler::compute_ready_time(NodeId node_id, const SchedulingState& state,
                                        const Graph& graph, const CostModel& cost_model) const {
    if (!options_.use_ready_time) {
        return 0.0;
    }
    
    auto it = state.ready_times.find(node_id);
    if (it != state.ready_times.end()) {
        return it->second;
    }
    
    const Node& node = graph.get_node(node_id);
    double max_predecessor_finish = 0.0;
    
    for (NodeId pred_id : node.in) {
        auto pred_it = state.scheduled.find(pred_id);
        if (pred_it != state.scheduled.end()) {
            // Find the scheduled task
            for (const auto& task : state.resource_manager.get_device_schedule(0)) {
                // This is a simplified version - in practice, we'd track tasks properly
                max_predecessor_finish = std::max(max_predecessor_finish, task.end_time);
            }
        }
    }
    
    return max_predecessor_finish;
}

int ListScheduler::find_best_device(NodeId node_id, double ready_time,
                                   const SchedulingState& state,
                                   const Graph& graph, const CostModel& cost_model) const {
    const Node& node = graph.get_node(node_id);
    double execution_time = cost_model.estimate_compute_time(node);
    
    int best_device = node.attrs.device; // Start with preferred device
    double best_finish_time = std::numeric_limits<double>::infinity();
    
    // Try all available devices
    for (const auto& pair : state.resource_manager.device_schedules_) {
        int device_id = pair.first;
        double start_time = state.resource_manager.find_earliest_start_time(
            device_id, execution_time, ready_time);
        double finish_time = start_time + execution_time;
        
        if (finish_time < best_finish_time) {
            best_finish_time = finish_time;
            best_device = device_id;
        }
    }
    
    return best_device;
}

} // namespace graphopt
