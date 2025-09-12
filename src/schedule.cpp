#include "graphopt/schedule.hpp"
#include "graphopt/graph.hpp"
#include <algorithm>
#include <stdexcept>

namespace graphopt {

const ScheduledTask* Schedule::find_task(NodeId id) const {
    auto it = std::find_if(tasks.begin(), tasks.end(),
        [id](const ScheduledTask& task) { return task.id == id; });
    return (it != tasks.end()) ? &(*it) : nullptr;
}

ScheduledTask* Schedule::find_task(NodeId id) {
    auto it = std::find_if(tasks.begin(), tasks.end(),
        [id](const ScheduledTask& task) { return task.id == id; });
    return (it != tasks.end()) ? &(*it) : nullptr;
}

double Schedule::compute_makespan() const {
    if (tasks.empty()) return 0.0;
    
    double max_finish = 0.0;
    for (const auto& task : tasks) {
        max_finish = std::max(max_finish, task.finish_time);
    }
    return max_finish;
}

std::unordered_map<int, double> Schedule::device_utilization() const {
    std::unordered_map<int, double> utilization;
    std::unordered_map<int, double> total_time;
    std::unordered_map<int, double> busy_time;
    
    // Calculate total time and busy time per device
    for (const auto& task : tasks) {
        int device = task.device;
        double duration = task.duration();
        
        total_time[device] = std::max(total_time[device], task.finish_time);
        busy_time[device] += duration;
    }
    
    // Calculate utilization
    for (const auto& pair : total_time) {
        int device = pair.first;
        double total = pair.second;
        double busy = busy_time[device];
        utilization[device] = (total > 0.0) ? (busy / total) : 0.0;
    }
    
    return utilization;
}

std::vector<NodeId> Schedule::critical_path() const {
    if (tasks.empty()) return {};
    
    // Find the task with the latest finish time
    auto latest_task = std::max_element(tasks.begin(), tasks.end(),
        [](const ScheduledTask& a, const ScheduledTask& b) {
            return a.finish_time < b.finish_time;
        });
    
    // For now, return just the latest finishing task
    // In a full implementation, this would trace back through dependencies
    return {latest_task->id};
}

bool Schedule::is_valid(const Graph& graph) const {
    // Check that all tasks have valid times
    for (const auto& task : tasks) {
        if (task.start_time < 0.0 || task.finish_time < task.start_time) {
            return false;
        }
    }
    
    // Check precedence constraints
    return respects_precedence(graph);
}

bool Schedule::respects_precedence(const Graph& graph) const {
    for (const auto& task : tasks) {
        const Node& node = graph.get_node(task.id);
        
        // Check that all predecessors finish before this task starts
        for (NodeId pred_id : node.in) {
            const ScheduledTask* pred_task = find_task(pred_id);
            if (pred_task && pred_task->finish_time > task.start_time) {
                return false;
            }
        }
    }
    return true;
}

void Schedule::clear() {
    tasks.clear();
    makespan = 0.0;
}

// ScheduleAnalyzer implementation

std::vector<NodeId> ScheduleAnalyzer::compute_critical_path(const Schedule& schedule,
                                                           const Graph& graph) const {
    if (schedule.tasks.empty()) return {};
    
    // Find the task with the latest finish time
    auto latest_task = std::max_element(schedule.tasks.begin(), schedule.tasks.end(),
        [](const ScheduledTask& a, const ScheduledTask& b) {
            return a.finish_time < b.finish_time;
        });
    
    // For now, return just the latest finishing task
    // In a full implementation, this would trace back through dependencies
    return {latest_task->id};
}

std::unordered_map<NodeId, double> ScheduleAnalyzer::compute_slack(const Schedule& schedule,
                                                                  const Graph& graph) const {
    std::unordered_map<NodeId, double> slack;
    
    for (const auto& task : schedule.tasks) {
        double earliest_start = compute_earliest_start(task.id, schedule, graph);
        double latest_finish = compute_latest_finish(task.id, schedule, graph);
        double actual_duration = task.duration();
        
        slack[task.id] = latest_finish - earliest_start - actual_duration;
    }
    
    return slack;
}

std::unordered_map<int, double> ScheduleAnalyzer::compute_device_utilization(const Schedule& schedule) const {
    return schedule.device_utilization();
}

double ScheduleAnalyzer::compute_total_idle_time(const Schedule& schedule) const {
    double total_idle = 0.0;
    auto utilization = schedule.device_utilization();
    
    for (const auto& task : schedule.tasks) {
        int device = task.device;
        double device_makespan = 0.0;
        
        // Find the latest finish time on this device
        for (const auto& other_task : schedule.tasks) {
            if (other_task.device == device) {
                device_makespan = std::max(device_makespan, other_task.finish_time);
            }
        }
        
        // Calculate idle time
        double busy_time = 0.0;
        for (const auto& other_task : schedule.tasks) {
            if (other_task.device == device) {
                busy_time += other_task.duration();
            }
        }
        
        total_idle += device_makespan - busy_time;
    }
    
    return total_idle;
}

bool ScheduleAnalyzer::validate_schedule(const Schedule& schedule, const Graph& graph) const {
    return schedule.is_valid(graph);
}

double ScheduleAnalyzer::compute_earliest_start(NodeId node_id, const Schedule& schedule,
                                               const Graph& graph) const {
    const Node& node = graph.get_node(node_id);
    
    if (node.in.empty()) {
        return 0.0; // Source node
    }
    
    double max_predecessor_finish = 0.0;
    for (NodeId pred_id : node.in) {
        const ScheduledTask* pred_task = schedule.find_task(pred_id);
        if (pred_task) {
            max_predecessor_finish = std::max(max_predecessor_finish, pred_task->finish_time);
        }
    }
    
    return max_predecessor_finish;
}

double ScheduleAnalyzer::compute_latest_finish(NodeId node_id, const Schedule& schedule,
                                              const Graph& graph) const {
    const Node& node = graph.get_node(node_id);
    
    if (node.out.empty()) {
        // Sink node - latest finish is the makespan
        return schedule.compute_makespan();
    }
    
    double min_successor_start = std::numeric_limits<double>::infinity();
    for (NodeId succ_id : node.out) {
        const ScheduledTask* succ_task = schedule.find_task(succ_id);
        if (succ_task) {
            min_successor_start = std::min(min_successor_start, succ_task->start_time);
        }
    }
    
    return min_successor_start;
}

} // namespace graphopt
