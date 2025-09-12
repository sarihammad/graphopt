#include "graphopt/export.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>

namespace graphopt {

// GraphExporter implementation

std::string GraphExporter::export_to_json(const Graph& graph) const {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"nodes\": [\n";
    
    for (size_t i = 0; i < graph.nodes().size(); ++i) {
        const auto& node = graph.nodes()[i];
        oss << "    {\n";
        oss << "      \"id\": " << node.id << ",\n";
        oss << "      \"name\": \"" << node.name << "\",\n";
        oss << "      \"attrs\": {\n";
        oss << "        \"cost\": " << std::fixed << std::setprecision(2) << node.attrs.cost << ",\n";
        oss << "        \"bytes_in\": " << node.attrs.bytes_in << ",\n";
        oss << "        \"bytes_out\": " << node.attrs.bytes_out << ",\n";
        oss << "        \"device\": " << node.attrs.device << "\n";
        oss << "      },\n";
        oss << "      \"in\": [";
        for (size_t j = 0; j < node.in.size(); ++j) {
            oss << node.in[j];
            if (j < node.in.size() - 1) oss << ", ";
        }
        oss << "],\n";
        oss << "      \"out\": [";
        for (size_t j = 0; j < node.out.size(); ++j) {
            oss << node.out[j];
            if (j < node.out.size() - 1) oss << ", ";
        }
        oss << "]\n";
        oss << "    }";
        if (i < graph.nodes().size() - 1) {
            oss << ",";
        }
        oss << "\n";
    }
    
    oss << "  ],\n";
    oss << "  \"edges\": [\n";
    
    for (size_t i = 0; i < graph.edges().size(); ++i) {
        const auto& edge = graph.edges()[i];
        oss << "    {\n";
        oss << "      \"from\": " << edge.first << ",\n";
        oss << "      \"to\": " << edge.second << "\n";
        oss << "    }";
        if (i < graph.edges().size() - 1) {
            oss << ",";
        }
        oss << "\n";
    }
    
    oss << "  ]\n";
    oss << "}";
    
    return oss.str();
}

std::string GraphExporter::export_to_dot(const Graph& graph) const {
    std::ostringstream oss;
    oss << "digraph G {\n";
    oss << "  rankdir=TB;\n";
    oss << "  node [shape=box, style=filled];\n\n";
    
    // Add nodes
    for (const auto& node : graph.nodes()) {
        oss << "  " << node.id << " [label=\"" << node.name << "\\n";
        oss << "Cost: " << std::fixed << std::setprecision(2) << node.attrs.cost << "\\n";
        oss << "Device: " << node.attrs.device << "\"];\n";
    }
    
    oss << "\n";
    
    // Add edges
    for (const auto& edge : graph.edges()) {
        oss << "  " << edge.first << " -> " << edge.second << ";\n";
    }
    
    oss << "}\n";
    return oss.str();
}

std::string GraphExporter::export_to_mermaid(const Graph& graph) const {
    std::ostringstream oss;
    oss << "graph TD\n";
    
    // Add nodes
    for (const auto& node : graph.nodes()) {
        oss << "  " << node.id << "[\"" << node.name << "\\n";
        oss << "Cost: " << std::fixed << std::setprecision(2) << node.attrs.cost << "\\n";
        oss << "Device: " << node.attrs.device << "\"]\n";
    }
    
    oss << "\n";
    
    // Add edges
    for (const auto& edge : graph.edges()) {
        oss << "  " << edge.first << " --> " << edge.second << "\n";
    }
    
    return oss.str();
}

void GraphExporter::set_node_style(NodeId node_id, const std::string& style) {
    node_styles_[node_id] = style;
}

void GraphExporter::set_edge_style(EdgeId edge_id, const std::string& style) {
    edge_styles_[edge_id] = style;
}

std::string GraphExporter::serialize_node(const Node& node) const {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"id\": " << node.id << ",\n";
    oss << "  \"name\": \"" << node.name << "\",\n";
    oss << "  \"attrs\": {\n";
    oss << "    \"cost\": " << std::fixed << std::setprecision(2) << node.attrs.cost << ",\n";
    oss << "    \"bytes_in\": " << node.attrs.bytes_in << ",\n";
    oss << "    \"bytes_out\": " << node.attrs.bytes_out << ",\n";
    oss << "    \"device\": " << node.attrs.device << "\n";
    oss << "  }\n";
    oss << "}";
    return oss.str();
}

std::string GraphExporter::serialize_edge(const std::pair<NodeId, NodeId>& edge) const {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"from\": " << edge.first << ",\n";
    oss << "  \"to\": " << edge.second << "\n";
    oss << "}";
    return oss.str();
}

// GraphImporter implementation

Graph GraphImporter::import_from_json(const std::string& json_str) const {
    // For now, return an empty graph
    // In a full implementation, this would parse the JSON
    return Graph();
}

Graph GraphImporter::import_from_file(const std::string& filename) const {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }
    
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    file.close();
    
    return import_from_json(content);
}

bool GraphImporter::validate_json(const std::string& json_str) const {
    // For now, just check if it's not empty
    return !json_str.empty();
}

Node GraphImporter::parse_node(const nlohmann::json& node_json) const {
    NodeId id = node_json["id"];
    std::string name = node_json["name"];
    Attrs attrs = parse_attrs(node_json["attrs"]);
    
    return Node(id, name, attrs);
}

Attrs GraphImporter::parse_attrs(const nlohmann::json& attrs_json) const {
    Attrs attrs;
    attrs.cost = attrs_json["cost"];
    attrs.bytes_in = attrs_json["bytes_in"];
    attrs.bytes_out = attrs_json["bytes_out"];
    attrs.device = attrs_json["device"];
    return attrs;
}

// ScheduleExporter implementation

std::string ScheduleExporter::export_to_json(const Schedule& schedule, const Graph& graph) const {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"makespan\": " << std::fixed << std::setprecision(2) << schedule.makespan << ",\n";
    oss << "  \"tasks\": [\n";
    
    for (size_t i = 0; i < schedule.tasks.size(); ++i) {
        const auto& task = schedule.tasks[i];
        oss << "    " << serialize_task(task, graph);
        if (i < schedule.tasks.size() - 1) {
            oss << ",";
        }
        oss << "\n";
    }
    
    oss << "  ]\n";
    oss << "}";
    
    return oss.str();
}

std::string ScheduleExporter::export_to_csv(const Schedule& schedule, const Graph& graph) const {
    std::ostringstream oss;
    oss << "task_id,node_name,device,start_time,end_time,duration\n";
    
    for (const auto& task : schedule.tasks) {
        const Node& node = graph.get_node(task.id);
        oss << task.id << "," << node.name << "," << task.device << ","
            << std::fixed << std::setprecision(2) << task.start_time << ","
            << std::fixed << std::setprecision(2) << task.finish_time << ","
            << std::fixed << std::setprecision(2) << task.duration() << "\n";
    }
    
    return oss.str();
}

std::string ScheduleExporter::export_to_gantt_json(const Schedule& schedule, const Graph& graph) const {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"title\": \"GraphOpt Schedule\",\n";
    oss << "  \"tasks\": [\n";
    
    for (size_t i = 0; i < schedule.tasks.size(); ++i) {
        const auto& task = schedule.tasks[i];
        const Node& node = graph.get_node(task.id);
        
        oss << "    {\n";
        oss << "      \"id\": " << task.id << ",\n";
        oss << "      \"name\": \"" << node.name << "\",\n";
        oss << "      \"device\": " << task.device << ",\n";
        oss << "      \"start\": " << std::fixed << std::setprecision(2) << task.start_time << ",\n";
        oss << "      \"end\": " << std::fixed << std::setprecision(2) << task.finish_time << ",\n";
        oss << "      \"duration\": " << std::fixed << std::setprecision(2) << task.duration() << "\n";
        oss << "    }";
        if (i < schedule.tasks.size() - 1) {
            oss << ",";
        }
        oss << "\n";
    }
    
    oss << "  ]\n";
    oss << "}";
    
    return oss.str();
}

std::string ScheduleExporter::serialize_task(const ScheduledTask& task, const Graph& graph) const {
    const Node& node = graph.get_node(task.id);
    
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"id\": " << task.id << ",\n";
    oss << "  \"name\": \"" << node.name << "\",\n";
    oss << "  \"device\": " << task.device << ",\n";
    oss << "  \"start_time\": " << std::fixed << std::setprecision(2) << task.start_time << ",\n";
    oss << "  \"finish_time\": " << std::fixed << std::setprecision(2) << task.finish_time << ",\n";
    oss << "  \"duration\": " << std::fixed << std::setprecision(2) << task.duration() << "\n";
    oss << "}";
    return oss.str();
}

// TimelineExporter implementation

std::string TimelineExporter::export_to_json(const Timeline& timeline) const {
    return timeline.to_json();
}

std::string TimelineExporter::export_to_csv(const Timeline& timeline) const {
    return timeline.to_csv();
}

std::string TimelineExporter::export_to_mermaid_gantt(const Timeline& timeline) const {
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

std::string TimelineExporter::export_to_html(const Timeline& timeline) const {
    std::ostringstream oss;
    oss << "<!DOCTYPE html>\n";
    oss << "<html>\n";
    oss << "<head>\n";
    oss << "  <title>GraphOpt Timeline</title>\n";
    oss << "  <style>\n";
    oss << "    .timeline { margin: 20px; }\n";
    oss << "    .device { margin-bottom: 20px; }\n";
    oss << "    .task { display: inline-block; margin: 2px; padding: 5px; background: #4CAF50; color: white; border-radius: 3px; }\n";
    oss << "  </style>\n";
    oss << "</head>\n";
    oss << "<body>\n";
    oss << "  <h1>GraphOpt Timeline</h1>\n";
    oss << "  <div class=\"timeline\">\n";
    
    for (const auto& pair : timeline.device_timelines) {
        int device_id = pair.first;
        const std::vector<TimelineEntry>& entries = pair.second;
        
        oss << "    <div class=\"device\">\n";
        oss << "      <h3>Device " << device_id << "</h3>\n";
        for (const auto& entry : entries) {
            oss << "      <div class=\"task\" style=\"width: " 
                << (entry.duration * 10) << "px;\">\n";
            oss << "        " << entry.node_name << " (" << entry.node_id << ")\n";
            oss << "      </div>\n";
        }
        oss << "    </div>\n";
    }
    
    oss << "  </div>\n";
    oss << "</body>\n";
    oss << "</html>\n";
    
    return oss.str();
}

std::string TimelineExporter::serialize_entry(const TimelineEntry& entry) const {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"node_id\": " << entry.node_id << ",\n";
    oss << "  \"node_name\": \"" << entry.node_name << "\",\n";
    oss << "  \"device\": " << entry.device << ",\n";
    oss << "  \"start_time\": " << std::fixed << std::setprecision(2) << entry.start_time << ",\n";
    oss << "  \"end_time\": " << std::fixed << std::setprecision(2) << entry.end_time << ",\n";
    oss << "  \"duration\": " << std::fixed << std::setprecision(2) << entry.duration << ",\n";
    oss << "  \"color\": \"" << entry.color << "\"\n";
    oss << "}";
    return oss.str();
}

// ExportManager implementation

ExportManager::AnalysisExport ExportManager::export_analysis(const Graph& graph, const Schedule& schedule) const {
    AnalysisExport export_data;
    export_data.graph_json = graph_exporter_.export_to_json(graph);
    export_data.schedule_json = schedule_exporter_.export_to_json(schedule, graph);
    
    Timeline timeline(schedule, graph);
    export_data.timeline_json = timeline_exporter_.export_to_json(timeline);
    export_data.statistics_json = compute_statistics(graph, schedule);
    
    return export_data;
}

void ExportManager::export_to_file(const std::string& filename, const Graph& graph, const Schedule& schedule) const {
    AnalysisExport export_data = export_analysis(graph, schedule);
    
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file for writing: " + filename);
    }
    
    file << "{\n";
    file << "  \"graph\": " << export_data.graph_json << ",\n";
    file << "  \"schedule\": " << export_data.schedule_json << ",\n";
    file << "  \"timeline\": " << export_data.timeline_json << ",\n";
    file << "  \"statistics\": " << export_data.statistics_json << "\n";
    file << "}\n";
    
    file.close();
}

std::string ExportManager::export_visualization_data(const Graph& graph, const Schedule& schedule) const {
    Timeline timeline(schedule, graph);
    return timeline_exporter_.export_to_html(timeline);
}

std::string ExportManager::compute_statistics(const Graph& graph, const Schedule& schedule) const {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"makespan\": " << std::fixed << std::setprecision(2) << schedule.makespan << ",\n";
    oss << "  \"num_tasks\": " << schedule.tasks.size() << ",\n";
    oss << "  \"num_nodes\": " << graph.num_nodes() << ",\n";
    oss << "  \"num_edges\": " << graph.num_edges() << ",\n";
    
    auto utilization = schedule.device_utilization();
    oss << "  \"device_utilization\": {\n";
    size_t i = 0;
    for (const auto& pair : utilization) {
        oss << "    \"" << pair.first << "\": " << std::fixed << std::setprecision(2) << pair.second;
        if (i < utilization.size() - 1) oss << ",";
        oss << "\n";
        i++;
    }
    oss << "  }\n";
    oss << "}";
    
    return oss.str();
}

} // namespace graphopt
