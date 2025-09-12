#include "graphopt/heft.hpp"
#include "graphopt/topo.hpp"
#include <queue>
#include <algorithm>
#include <functional>

namespace graphopt {

Schedule HEFTScheduler::schedule(const Graph& graph, const CostModel& cost_model) const {
    HEFTState state(graph, cost_model, options_.executors_per_device);
    initialize_state(state, graph, cost_model);
    
    Schedule schedule;
    
    while (!state.ready_queue.empty()) {
        schedule_next_task(state, graph, cost_model, schedule);
        update_ready_queue(state, graph, cost_model);
    }
    
    schedule.makespan = schedule.compute_makespan();
    return schedule;
}

double HEFTScheduler::compute_upward_rank(NodeId node_id, const Graph& graph,
                                         const CostModel& cost_model) const {
    const Node& node = graph.get_node(node_id);
    double compute_cost = cost_model.estimate_compute_time(node);
    
    if (node.out.empty()) {
        return compute_cost; // Leaf node
    }
    
    // Compute average communication cost
    double avg_comm_cost = compute_avg_communication_cost(node_id, graph, cost_model);
    
    // Find maximum upward rank among successors
    double max_successor_rank = 0.0;
    for (NodeId succ_id : node.out) {
        double succ_rank = compute_upward_rank(succ_id, graph, cost_model);
        max_successor_rank = std::max(max_successor_rank, succ_rank);
    }
    
    return compute_cost + avg_comm_cost + max_successor_rank;
}

std::unordered_map<NodeId, double> HEFTScheduler::compute_all_upward_ranks(
    const Graph& graph, const CostModel& cost_model) const {
    
    std::unordered_map<NodeId, double> ranks;
    std::unordered_map<NodeId, double> memo;
    
    // Compute ranks for all nodes
    for (const auto& node : graph.nodes()) {
        ranks[node.id] = compute_upward_rank(node.id, graph, cost_model);
    }
    
    return ranks;
}

HEFTScheduler::HEFTState::HEFTState(const Graph& graph, const CostModel& cost_model,
                                   const std::vector<int>& executors_per_device)
    : resource_manager(executors_per_device) {
    
    // Initialize remaining predecessors
    for (const auto& node : graph.nodes()) {
        remaining_predecessors[node.id] = static_cast<int>(node.in.size());
    }
}

void HEFTScheduler::initialize_state(HEFTState& state, const Graph& graph,
                                    const CostModel& cost_model) const {
    // Compute upward ranks
    state.upward_ranks = compute_all_upward_ranks(graph, cost_model);
    
    // Initialize ready times
    for (const auto& node : graph.nodes()) {
        state.ready_times[node.id] = 0.0;
    }
    
    // Find initial ready nodes
    for (const auto& node : graph.nodes()) {
        if (node.in.empty()) {
            state.ready.insert(node.id);
            double rank = state.upward_ranks[node.id];
            state.ready_queue.push({rank, node.id});
        }
    }
}

void HEFTScheduler::update_ready_queue(HEFTState& state, const Graph& graph,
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
            double rank = state.upward_ranks[node.id];
            state.ready_queue.push({rank, node.id});
        }
    }
}

void HEFTScheduler::schedule_next_task(HEFTState& state, const Graph& graph,
                                      const CostModel& cost_model, Schedule& schedule) const {
    if (state.ready_queue.empty()) {
        return;
    }
    
    // Get highest priority task (highest upward rank)
    auto top = state.ready_queue.top();
    state.ready_queue.pop();
    
    NodeId node_id = top.second;
    state.ready.erase(node_id);
    state.scheduled.insert(node_id);
    
    const Node& node = graph.get_node(node_id);
    
    // Compute ready time
    double ready_time = compute_ready_time(node_id, state, graph, cost_model);
    
    // Find best device using HEFT heuristic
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

double HEFTScheduler::compute_ready_time(NodeId node_id, const HEFTState& state,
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

int HEFTScheduler::find_best_device(NodeId node_id, double ready_time,
                                   const HEFTState& state,
                                   const Graph& graph, const CostModel& cost_model) const {
    const Node& node = graph.get_node(node_id);
    double execution_time = cost_model.estimate_compute_time(node);
    
    int best_device = node.attrs.device; // Start with preferred device
    double best_finish_time = std::numeric_limits<double>::infinity();
    
    // Try all available devices
    for (const auto& pair : state.resource_manager.device_schedules_) {
        int device_id = pair.first;
        double earliest_finish = compute_earliest_finish_time(
            node_id, device_id, ready_time, state, graph, cost_model);
        
        if (earliest_finish < best_finish_time) {
            best_finish_time = earliest_finish;
            best_device = device_id;
        }
    }
    
    return best_device;
}

double HEFTScheduler::compute_earliest_finish_time(NodeId node_id, int device_id,
                                                  double ready_time, const HEFTState& state,
                                                  const Graph& graph, const CostModel& cost_model) const {
    const Node& node = graph.get_node(node_id);
    double execution_time = cost_model.estimate_compute_time(node);
    
    // Find earliest start time on this device
    double start_time = state.resource_manager.find_earliest_start_time(
        device_id, execution_time, ready_time);
    
    return start_time + execution_time;
}

double HEFTScheduler::compute_avg_communication_cost(NodeId node_id, const Graph& graph,
                                                    const CostModel& cost_model) const {
    const Node& node = graph.get_node(node_id);
    
    if (node.out.empty()) {
        return 0.0;
    }
    
    double total_comm_cost = 0.0;
    int num_successors = 0;
    
    for (NodeId succ_id : node.out) {
        double comm_cost = cost_model.estimate_transfer_time(node_id, succ_id, graph);
        total_comm_cost += comm_cost;
        num_successors++;
    }
    
    return (num_successors > 0) ? (total_comm_cost / num_successors) : 0.0;
}

} // namespace graphopt
