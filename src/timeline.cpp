#include "graphopt/timeline.hpp"
#include "graphopt/graph.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace graphopt {

Timeline::Timeline(const Schedule& schedule, const Graph& graph) {
    makespan = schedule.compute_makespan();
    
    // Convert scheduled tasks to timeline entries
    for (const auto& task : schedule.tasks) {
        const Node& node = graph.get_node(task.id);
        
        TimelineEntry entry(
            task.id,
            node.name,
            task.device,
            task.start_time,
            task.finish_time,
            get_device_color(task.device)
        );
        
        entries.push_back(entry);
        device_timelines[task.device].push_back(entry);
    }
    
    // Sort entries by start time
    std::sort(entries.begin(), entries.end(),
        [](const TimelineEntry& a, const TimelineEntry& b) {
            return a.start_time < b.start_time;
        });
}

std::vector<TimelineEntry> Timeline::get_device_timeline(int device_id) const {
    auto it = device_timelines.find(device_id);
    if (it == device_timelines.end()) {
        return {};
    }
    
    std::vector<TimelineEntry> result = it->second;
    std::sort(result.begin(), result.end(),
        [](const TimelineEntry& a, const TimelineEntry& b) {
            return a.start_time < b.start_time;
        });
    return result;
}

std::vector<TimelineEntry> Timeline::get_node_timeline(NodeId node_id) const {
    std::vector<TimelineEntry> result;
    for (const auto& entry : entries) {
        if (entry.node_id == node_id) {
            result.push_back(entry);
        }
    }
    return result;
}

double Timeline::get_device_utilization(int device_id) const {
    auto it = device_timelines.find(device_id);
    if (it == device_timelines.end()) {
        return 0.0;
    }
    
    const std::vector<TimelineEntry>& device_entries = it->second;
    if (device_entries.empty()) {
        return 0.0;
    }
    
    // Find time range
    double start_time = device_entries[0].start_time;
    double end_time = device_entries[0].end_time;
    
    for (const auto& entry : device_entries) {
        start_time = std::min(start_time, entry.start_time);
        end_time = std::max(end_time, entry.end_time);
    }
    
    double total_time = end_time - start_time;
    if (total_time <= 0.0) {
        return 0.0;
    }
    
    // Calculate busy time
    double busy_time = 0.0;
    for (const auto& entry : device_entries) {
        busy_time += entry.duration;
    }
    
    return busy_time / total_time;
}

std::unordered_map<int, double> Timeline::get_all_device_utilizations() const {
    std::unordered_map<int, double> utilizations;
    for (const auto& pair : device_timelines) {
        utilizations[pair.first] = get_device_utilization(pair.first);
    }
    return utilizations;
}

double Timeline::get_total_utilization() const {
    auto utilizations = get_all_device_utilizations();
    if (utilizations.empty()) {
        return 0.0;
    }
    
    double total = 0.0;
    for (const auto& pair : utilizations) {
        total += pair.second;
    }
    
    return total / utilizations.size();
}

std::vector<NodeId> Timeline::get_critical_path(const Graph& graph) const {
    if (entries.empty()) {
        return {};
    }
    
    // Find the task with the latest finish time
    auto latest_entry = std::max_element(entries.begin(), entries.end(),
        [](const TimelineEntry& a, const TimelineEntry& b) {
            return a.end_time < b.end_time;
        });
    
    // For now, return just the latest finishing task
    // In a full implementation, this would trace back through dependencies
    return {latest_entry->node_id};
}

std::string Timeline::to_json() const {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"makespan\": " << std::fixed << std::setprecision(2) << makespan << ",\n";
    oss << "  \"entries\": [\n";
    
    for (size_t i = 0; i < entries.size(); ++i) {
        const auto& entry = entries[i];
        oss << "    {\n";
        oss << "      \"node_id\": " << entry.node_id << ",\n";
        oss << "      \"node_name\": \"" << entry.node_name << "\",\n";
        oss << "      \"device\": " << entry.device << ",\n";
        oss << "      \"start_time\": " << std::fixed << std::setprecision(2) << entry.start_time << ",\n";
        oss << "      \"end_time\": " << std::fixed << std::setprecision(2) << entry.end_time << ",\n";
        oss << "      \"duration\": " << std::fixed << std::setprecision(2) << entry.duration << ",\n";
        oss << "      \"color\": \"" << entry.color << "\"\n";
        oss << "    }";
        if (i < entries.size() - 1) {
            oss << ",";
        }
        oss << "\n";
    }
    
    oss << "  ]\n";
    oss << "}";
    
    return oss.str();
}

std::string Timeline::to_csv() const {
    std::ostringstream oss;
    oss << "node_id,node_name,device,start_time,end_time,duration,color\n";
    
    for (const auto& entry : entries) {
        oss << entry.node_id << ","
            << entry.node_name << ","
            << entry.device << ","
            << std::fixed << std::setprecision(2) << entry.start_time << ","
            << std::fixed << std::setprecision(2) << entry.end_time << ","
            << std::fixed << std::setprecision(2) << entry.duration << ","
            << entry.color << "\n";
    }
    
    return oss.str();
}

// TimelineBuilder implementation

Timeline TimelineBuilder::build_timeline(const Schedule& schedule, const Graph& graph) const {
    return Timeline(schedule, graph);
}

void TimelineBuilder::set_node_color(NodeId node_id, const std::string& color) {
    node_colors_[node_id] = color;
}

void TimelineBuilder::set_device_color(int device_id, const std::string& color) {
    device_colors_[device_id] = color;
}

std::string TimelineBuilder::export_json(const Timeline& timeline) const {
    return timeline.to_json();
}

std::string TimelineBuilder::export_csv(const Timeline& timeline) const {
    return timeline.to_csv();
}

std::string TimelineBuilder::export_mermaid_gantt(const Timeline& timeline) const {
    std::ostringstream oss;
    oss << "gantt\n";
    oss << "    title GraphOpt Timeline\n";
    oss << "    dateFormat X\n";
    oss << "    axisFormat %L\n\n";
    
    // Group by device
    for (const auto& pair : timeline.device_timelines) {
        int device_id = pair.first;
        const std::vector<TimelineEntry>& entries = pair.second;
        
        oss << "    section Device " << device_id << "\n";
        for (const auto& entry : entries) {
            oss << "    " << entry.node_name << " : " << entry.node_id
                << ", " << static_cast<int>(entry.start_time) 
                << ", " << static_cast<int>(entry.end_time) << "\n";
        }
        oss << "\n";
    }
    
    return oss.str();
}

std::string TimelineBuilder::get_node_color(NodeId node_id, int device_id) const {
    auto node_it = node_colors_.find(node_id);
    if (node_it != node_colors_.end()) {
        return node_it->second;
    }
    return get_device_color(device_id);
}

std::string TimelineBuilder::get_device_color(int device_id) const {
    auto it = device_colors_.find(device_id);
    if (it != device_colors_.end()) {
        return it->second;
    }
    
    // Default colors
    static const std::vector<std::string> default_colors = {
        "#FF6B6B", "#4ECDC4", "#45B7D1", "#96CEB4", "#FFEAA7",
        "#DDA0DD", "#98D8C8", "#F7DC6F", "#BB8FCE", "#85C1E9"
    };
    
    return default_colors[device_id % default_colors.size()];
}

// TimelineAnalyzer implementation

TimelineAnalyzer::BottleneckAnalysis TimelineAnalyzer::analyze_bottlenecks(
    const Timeline& timeline, const Graph& graph) const {
    
    BottleneckAnalysis analysis;
    
    // Find critical path
    analysis.critical_path = timeline.get_critical_path(graph);
    
    // Find underutilized and overutilized devices
    auto utilizations = timeline.get_all_device_utilizations();
    double avg_utilization = timeline.get_total_utilization();
    
    for (const auto& pair : utilizations) {
        int device_id = pair.first;
        double utilization = pair.second;
        
        if (utilization < avg_utilization * 0.7) {
            analysis.underutilized_devices.push_back(device_id);
        } else if (utilization > avg_utilization * 1.3) {
            analysis.overutilized_devices.push_back(device_id);
        }
    }
    
    // Calculate total idle time
    analysis.total_idle_time = 0.0;
    for (const auto& pair : timeline.device_timelines) {
        int device_id = pair.first;
        double device_idle = compute_device_idle_time(device_id, timeline);
        analysis.total_idle_time += device_idle;
    }
    
    // Calculate efficiency
    analysis.efficiency = compute_efficiency(timeline);
    
    return analysis;
}

double TimelineAnalyzer::compute_efficiency(const Timeline& timeline) const {
    if (timeline.entries.empty()) {
        return 0.0;
    }
    
    double total_work = 0.0;
    for (const auto& entry : timeline.entries) {
        total_work += entry.duration;
    }
    
    double total_time = timeline.makespan * timeline.device_timelines.size();
    return (total_time > 0.0) ? (total_work / total_time) : 0.0;
}

std::vector<std::pair<double, double>> TimelineAnalyzer::find_idle_periods(
    int device_id, const Timeline& timeline) const {
    
    auto it = timeline.device_timelines.find(device_id);
    if (it == timeline.device_timelines.end()) {
        return {};
    }
    
    const std::vector<TimelineEntry>& entries = it->second;
    if (entries.empty()) {
        return {};
    }
    
    // Sort entries by start time
    std::vector<TimelineEntry> sorted_entries = entries;
    std::sort(sorted_entries.begin(), sorted_entries.end(),
        [](const TimelineEntry& a, const TimelineEntry& b) {
            return a.start_time < b.start_time;
        });
    
    // Find gaps between entries
    std::vector<std::pair<double, double>> idle_periods;
    
    double current_time = 0.0;
    for (const auto& entry : sorted_entries) {
        if (entry.start_time > current_time) {
            idle_periods.emplace_back(current_time, entry.start_time);
        }
        current_time = std::max(current_time, entry.end_time);
    }
    
    return idle_periods;
}

double TimelineAnalyzer::compute_load_balance(const Timeline& timeline) const {
    auto utilizations = timeline.get_all_device_utilizations();
    if (utilizations.empty()) {
        return 1.0; // Perfect balance if no devices
    }
    
    double min_util = utilizations.begin()->second;
    double max_util = utilizations.begin()->second;
    
    for (const auto& pair : utilizations) {
        min_util = std::min(min_util, pair.second);
        max_util = std::max(max_util, pair.second);
    }
    
    return (max_util > 0.0) ? (min_util / max_util) : 1.0;
}

double TimelineAnalyzer::compute_device_idle_time(int device_id, const Timeline& timeline) const {
    auto it = timeline.device_timelines.find(device_id);
    if (it == timeline.device_timelines.end()) {
        return 0.0;
    }
    
    const std::vector<TimelineEntry>& entries = it->second;
    if (entries.empty()) {
        return 0.0;
    }
    
    // Find time range
    double start_time = entries[0].start_time;
    double end_time = entries[0].end_time;
    
    for (const auto& entry : entries) {
        start_time = std::min(start_time, entry.start_time);
        end_time = std::max(end_time, entry.end_time);
    }
    
    double total_time = end_time - start_time;
    double busy_time = 0.0;
    
    for (const auto& entry : entries) {
        busy_time += entry.duration;
    }
    
    return total_time - busy_time;
}

std::vector<std::pair<double, double>> TimelineAnalyzer::find_gaps(
    const std::vector<TimelineEntry>& entries) const {
    
    if (entries.empty()) {
        return {};
    }
    
    std::vector<TimelineEntry> sorted_entries = entries;
    std::sort(sorted_entries.begin(), sorted_entries.end(),
        [](const TimelineEntry& a, const TimelineEntry& b) {
            return a.start_time < b.start_time;
        });
    
    std::vector<std::pair<double, double>> gaps;
    double current_time = 0.0;
    
    for (const auto& entry : sorted_entries) {
        if (entry.start_time > current_time) {
            gaps.emplace_back(current_time, entry.start_time);
        }
        current_time = std::max(current_time, entry.end_time);
    }
    
    return gaps;
}

} // namespace graphopt
