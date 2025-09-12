#pragma once

#include "schedule.hpp"
#include "graph.hpp"
#include <vector>
#include <unordered_map>
#include <string>

namespace graphopt {

struct TimelineEntry {
    NodeId node_id;
    std::string node_name;
    int device;
    double start_time;
    double end_time;
    double duration;
    std::string color;  // For visualization
    
    TimelineEntry() = default;
    TimelineEntry(NodeId id, const std::string& name, int dev, 
                 double start, double end, const std::string& col = "")
        : node_id(id), node_name(name), device(dev), 
          start_time(start), end_time(end), duration(end - start), color(col) {}
};

struct Timeline {
    std::vector<TimelineEntry> entries;
    double makespan;
    std::unordered_map<int, std::vector<TimelineEntry>> device_timelines;
    
    // Construct from schedule
    Timeline(const Schedule& schedule, const Graph& graph);
    
    // Query operations
    std::vector<TimelineEntry> get_device_timeline(int device_id) const;
    std::vector<TimelineEntry> get_node_timeline(NodeId node_id) const;
    
    // Statistics
    double get_device_utilization(int device_id) const;
    std::unordered_map<int, double> get_all_device_utilizations() const;
    double get_total_utilization() const;
    
    // Critical path
    std::vector<NodeId> get_critical_path(const Graph& graph) const;
    
    // Export
    std::string to_json() const;
    std::string to_csv() const;
};

class TimelineBuilder {
public:
    TimelineBuilder() = default;
    
    // Build timeline from schedule
    Timeline build_timeline(const Schedule& schedule, const Graph& graph) const;
    
    // Add custom styling
    void set_node_color(NodeId node_id, const std::string& color);
    void set_device_color(int device_id, const std::string& color);
    
    // Export formats
    std::string export_json(const Timeline& timeline) const;
    std::string export_csv(const Timeline& timeline) const;
    std::string export_mermaid_gantt(const Timeline& timeline) const;
    
private:
    std::unordered_map<NodeId, std::string> node_colors_;
    std::unordered_map<int, std::string> device_colors_;
    
    std::string get_node_color(NodeId node_id, int device_id) const;
    std::string get_device_color(int device_id) const;
};

class TimelineAnalyzer {
public:
    TimelineAnalyzer() = default;
    
    // Analyze timeline for bottlenecks
    struct BottleneckAnalysis {
        std::vector<NodeId> critical_path;
        std::vector<int> underutilized_devices;
        std::vector<int> overutilized_devices;
        double total_idle_time;
        double efficiency;
    };
    
    BottleneckAnalysis analyze_bottlenecks(const Timeline& timeline, 
                                          const Graph& graph) const;
    
    // Compute scheduling efficiency
    double compute_efficiency(const Timeline& timeline) const;
    
    // Find idle periods
    std::vector<std::pair<double, double>> find_idle_periods(
        int device_id, const Timeline& timeline) const;
    
    // Compute load balance
    double compute_load_balance(const Timeline& timeline) const;
    
private:
    double compute_device_idle_time(int device_id, const Timeline& timeline) const;
    std::vector<std::pair<double, double>> find_gaps(
        const std::vector<TimelineEntry>& entries) const;
};

} // namespace graphopt
