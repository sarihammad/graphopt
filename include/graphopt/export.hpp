#pragma once

#include "graph.hpp"
#include "schedule.hpp"
#include "timeline.hpp"
#include <string>
#include <vector>

namespace graphopt {

// JSON export/import for graphs
class GraphExporter {
public:
    GraphExporter() = default;
    
    // Export graph to JSON
    std::string export_to_json(const Graph& graph) const;
    
    // Export graph to DOT format (for Graphviz)
    std::string export_to_dot(const Graph& graph) const;
    
    // Export graph to Mermaid format
    std::string export_to_mermaid(const Graph& graph) const;
    
    // Export with custom styling
    void set_node_style(NodeId node_id, const std::string& style);
    void set_edge_style(EdgeId edge_id, const std::string& style);
    
private:
    std::unordered_map<NodeId, std::string> node_styles_;
    std::unordered_map<EdgeId, std::string> edge_styles_;
    
    std::string serialize_node(const Node& node) const;
    std::string serialize_edge(const std::pair<NodeId, NodeId>& edge) const;
};

class GraphImporter {
public:
    GraphImporter() = default;
    
    // Import graph from JSON
    Graph import_from_json(const std::string& json_str) const;
    
    // Import from file
    Graph import_from_file(const std::string& filename) const;
    
    // Validate JSON format
    bool validate_json(const std::string& json_str) const;
    
private:
    Node parse_node(const nlohmann::json& node_json) const;
    Attrs parse_attrs(const nlohmann::json& attrs_json) const;
};

// Schedule export
class ScheduleExporter {
public:
    ScheduleExporter() = default;
    
    // Export schedule to JSON
    std::string export_to_json(const Schedule& schedule, const Graph& graph) const;
    
    // Export schedule to CSV
    std::string export_to_csv(const Schedule& schedule, const Graph& graph) const;
    
    // Export to Gantt chart JSON (for visualization)
    std::string export_to_gantt_json(const Schedule& schedule, const Graph& graph) const;
    
private:
    std::string serialize_task(const ScheduledTask& task, const Graph& graph) const;
};

// Timeline export
class TimelineExporter {
public:
    TimelineExporter() = default;
    
    // Export timeline to JSON
    std::string export_to_json(const Timeline& timeline) const;
    
    // Export to CSV
    std::string export_to_csv(const Timeline& timeline) const;
    
    // Export to Mermaid Gantt
    std::string export_to_mermaid_gantt(const Timeline& timeline) const;
    
    // Export to HTML (with embedded visualization)
    std::string export_to_html(const Timeline& timeline) const;
    
private:
    std::string serialize_entry(const TimelineEntry& entry) const;
};

// Combined export utilities
class ExportManager {
public:
    ExportManager() = default;
    
    // Export complete analysis
    struct AnalysisExport {
        std::string graph_json;
        std::string schedule_json;
        std::string timeline_json;
        std::string statistics_json;
    };
    
    AnalysisExport export_analysis(const Graph& graph, const Schedule& schedule) const;
    
    // Export to file
    void export_to_file(const std::string& filename, const Graph& graph, 
                       const Schedule& schedule) const;
    
    // Export visualization data
    std::string export_visualization_data(const Graph& graph, 
                                         const Schedule& schedule) const;
    
private:
    GraphExporter graph_exporter_;
    ScheduleExporter schedule_exporter_;
    TimelineExporter timeline_exporter_;
    
    std::string compute_statistics(const Graph& graph, const Schedule& schedule) const;
};

} // namespace graphopt
