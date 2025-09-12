#pragma once

#include "graph.hpp"
#include <vector>
#include <unordered_map>

namespace graphopt {

struct ScheduledTask {
    NodeId id;
    double start_time;    // Start time in milliseconds
    double finish_time;   // Finish time in milliseconds
    int device;           // Device where task is scheduled
    
    ScheduledTask() = default;
    ScheduledTask(NodeId i, double start, double finish, int d)
        : id(i), start_time(start), finish_time(finish), device(d) {}
    
    double duration() const { return finish_time - start_time; }
};

struct Schedule {
    std::vector<ScheduledTask> tasks;
    double makespan = 0.0;  // Total execution time
    
    // Find task by node ID
    const ScheduledTask* find_task(NodeId id) const;
    ScheduledTask* find_task(NodeId id);
    
    // Compute statistics
    double compute_makespan() const;
    std::unordered_map<int, double> device_utilization() const;
    std::vector<NodeId> critical_path() const;
    
    // Validation
    bool is_valid(const Graph& graph) const;
    bool respects_precedence(const Graph& graph) const;
    
    // Clear
    void clear();
};

class ScheduleAnalyzer {
public:
    ScheduleAnalyzer() = default;
    
    // Compute critical path through scheduled tasks
    std::vector<NodeId> compute_critical_path(const Schedule& schedule, 
                                              const Graph& graph) const;
    
    // Compute slack for each task
    std::unordered_map<NodeId, double> compute_slack(const Schedule& schedule,
                                                     const Graph& graph) const;
    
    // Compute device utilization
    std::unordered_map<int, double> compute_device_utilization(const Schedule& schedule) const;
    
    // Compute total idle time
    double compute_total_idle_time(const Schedule& schedule) const;
    
    // Validate schedule
    bool validate_schedule(const Schedule& schedule, const Graph& graph) const;
    
private:
    double compute_earliest_start(NodeId node_id, const Schedule& schedule,
                                 const Graph& graph) const;
    double compute_latest_finish(NodeId node_id, const Schedule& schedule,
                                const Graph& graph) const;
};

} // namespace graphopt
