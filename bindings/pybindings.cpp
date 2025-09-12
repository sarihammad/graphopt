#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/numpy.h>
#include "graphopt/graph.hpp"
#include "graphopt/cost_model.hpp"
#include "graphopt/topo.hpp"
#include "graphopt/schedule.hpp"
#include "graphopt/list_sched.hpp"
#include "graphopt/heft.hpp"
#include "graphopt/timeline.hpp"
#include "graphopt/export.hpp"
#include "graphopt/ops.hpp"

namespace py = pybind11;

PYBIND11_MODULE(graphopt_core, m) {
    m.doc() = "GraphOpt: Compute Graph Optimizer for ML DAGs";
    
    // Version info
    m.attr("__version__") = "1.0.0";
    
    // Graph module
    py::module_ graph_module = m.def_submodule("graph", "Graph data structures");
    
    // Attrs class
    py::class_<Attrs>(graph_module, "Attrs")
        .def(py::init<>())
        .def(py::init<double, size_t, size_t, int>())
        .def_readwrite("cost", &Attrs::cost)
        .def_readwrite("bytes_in", &Attrs::bytes_in)
        .def_readwrite("bytes_out", &Attrs::bytes_out)
        .def_readwrite("device", &Attrs::device);
    
    // Node class
    py::class_<Node>(graph_module, "Node")
        .def(py::init<>())
        .def(py::init<NodeId, const std::string&, const Attrs&>())
        .def_readwrite("id", &Node::id)
        .def_readwrite("name", &Node::name)
        .def_readwrite("attrs", &Node::attrs)
        .def_readwrite("in", &Node::in)
        .def_readwrite("out", &Node::out);
    
    // Graph class
    py::class_<Graph>(graph_module, "Graph")
        .def(py::init<>())
        .def("add_node", py::overload_cast<const std::string&, const Attrs&>(&Graph::add_node))
        .def("add_node", py::overload_cast<NodeId, const std::string&, const Attrs&>(&Graph::add_node))
        .def("remove_node", &Graph::remove_node)
        .def("get_node", py::overload_cast<NodeId>(&Graph::get_node))
        .def("add_edge", &Graph::add_edge)
        .def("remove_edge", py::overload_cast<EdgeId>(&Graph::remove_edge))
        .def("remove_edge", py::overload_cast<NodeId, NodeId>(&Graph::remove_edge))
        .def("num_nodes", &Graph::num_nodes)
        .def("num_edges", &Graph::num_edges)
        .def("nodes", &Graph::nodes)
        .def("edges", &Graph::edges)
        .def("indegree", &Graph::indegree)
        .def("outdegree", &Graph::outdegree)
        .def("predecessors", &Graph::predecessors)
        .def("successors", &Graph::successors)
        .def("is_acyclic", &Graph::is_acyclic)
        .def("topological_order", &Graph::topological_order)
        .def("sources", &Graph::sources)
        .def("sinks", &Graph::sinks)
        .def("clear", &Graph::clear);
    
    // Cost model module
    py::module_ cost_module = m.def_submodule("cost_model", "Cost modeling");
    
    py::class_<DeviceSpec>(cost_module, "DeviceSpec")
        .def(py::init<>())
        .def(py::init<double, double, int>())
        .def_readwrite("flops_per_ms", &DeviceSpec::flops_per_ms)
        .def_readwrite("memory_bandwidth", &DeviceSpec::memory_bandwidth)
        .def_readwrite("num_executors", &DeviceSpec::num_executors);
    
    py::class_<CostModel>(cost_module, "CostModel")
        .def(py::init<>())
        .def("add_device", &CostModel::add_device)
        .def("set_device_spec", &CostModel::set_device_spec)
        .def("get_device_spec", &CostModel::get_device_spec)
        .def("set_transfer_bandwidth", &CostModel::set_transfer_bandwidth)
        .def("get_transfer_bandwidth", &CostModel::get_transfer_bandwidth)
        .def("estimate_compute_time", &CostModel::estimate_compute_time)
        .def("estimate_transfer_time", py::overload_cast<const Node&, const Node&>(&CostModel::estimate_transfer_time, py::const_))
        .def("estimate_transfer_time", py::overload_cast<NodeId, NodeId, const Graph&>(&CostModel::estimate_transfer_time, py::const_))
        .def("estimate_total_cost", &CostModel::estimate_total_cost)
        .def_static("create_default", &CostModel::create_default)
        .def_static("create_heterogeneous", &CostModel::create_heterogeneous);
    
    // Schedule module
    py::module_ schedule_module = m.def_submodule("schedule", "Scheduling algorithms");
    
    py::class_<ScheduledTask>(schedule_module, "ScheduledTask")
        .def(py::init<>())
        .def(py::init<NodeId, double, double, int>())
        .def_readwrite("id", &ScheduledTask::id)
        .def_readwrite("start_time", &ScheduledTask::start_time)
        .def_readwrite("finish_time", &ScheduledTask::finish_time)
        .def_readwrite("device", &ScheduledTask::device)
        .def("duration", &ScheduledTask::duration);
    
    py::class_<Schedule>(schedule_module, "Schedule")
        .def(py::init<>())
        .def_readwrite("tasks", &Schedule::tasks)
        .def_readwrite("makespan", &Schedule::makespan)
        .def("find_task", py::overload_cast<NodeId>(&Schedule::find_task, py::const_))
        .def("compute_makespan", &Schedule::compute_makespan)
        .def("device_utilization", &Schedule::device_utilization)
        .def("critical_path", &Schedule::critical_path)
        .def("is_valid", &Schedule::is_valid)
        .def("respects_precedence", &Schedule::respects_precedence)
        .def("clear", &Schedule::clear);
    
    // List scheduler
    py::enum_<PriorityMode>(schedule_module, "PriorityMode")
        .value("CRITICAL_PATH", PriorityMode::CRITICAL_PATH)
        .value("SLACK", PriorityMode::SLACK)
        .value("LEVEL", PriorityMode::LEVEL);
    
    py::class_<ListSchedulerOptions>(schedule_module, "ListSchedulerOptions")
        .def(py::init<>())
        .def_readwrite("priority_mode", &ListSchedulerOptions::priority_mode)
        .def_readwrite("use_slack_priority", &ListSchedulerOptions::use_slack_priority)
        .def_readwrite("executors_per_device", &ListSchedulerOptions::executors_per_device)
        .def_readwrite("allow_overlap", &ListSchedulerOptions::allow_overlap)
        .def_readwrite("use_ready_time", &ListSchedulerOptions::use_ready_time)
        .def_readwrite("time_quantum", &ListSchedulerOptions::time_quantum);
    
    py::class_<ListScheduler>(schedule_module, "ListScheduler")
        .def(py::init<>())
        .def(py::init<const ListSchedulerOptions&>())
        .def("schedule", &ListScheduler::schedule)
        .def("set_options", &ListScheduler::set_options)
        .def("get_options", &ListScheduler::get_options)
        .def("compute_priority", &ListScheduler::compute_priority);
    
    // HEFT scheduler
    py::class_<HEFTOptions>(schedule_module, "HEFTOptions")
        .def(py::init<>())
        .def_readwrite("use_communication_cost", &HEFTOptions::use_communication_cost)
        .def_readwrite("use_ready_time", &HEFTOptions::use_ready_time)
        .def_readwrite("executors_per_device", &HEFTOptions::executors_per_device)
        .def_readwrite("allow_overlap", &HEFTOptions::allow_overlap)
        .def_readwrite("time_quantum", &HEFTOptions::time_quantum);
    
    py::class_<HEFTScheduler>(schedule_module, "HEFTScheduler")
        .def(py::init<>())
        .def(py::init<const HEFTOptions&>())
        .def("schedule", &HEFTScheduler::schedule)
        .def("set_options", &HEFTScheduler::set_options)
        .def("get_options", &HEFTScheduler::get_options)
        .def("compute_upward_rank", &HEFTScheduler::compute_upward_rank)
        .def("compute_all_upward_ranks", &HEFTScheduler::compute_all_upward_ranks);
    
    // Timeline module
    py::module_ timeline_module = m.def_submodule("timeline", "Timeline visualization");
    
    py::class_<TimelineEntry>(timeline_module, "TimelineEntry")
        .def(py::init<>())
        .def(py::init<NodeId, const std::string&, int, double, double, const std::string&>())
        .def_readwrite("node_id", &TimelineEntry::node_id)
        .def_readwrite("node_name", &TimelineEntry::node_name)
        .def_readwrite("device", &TimelineEntry::device)
        .def_readwrite("start_time", &TimelineEntry::start_time)
        .def_readwrite("end_time", &TimelineEntry::end_time)
        .def_readwrite("duration", &TimelineEntry::duration)
        .def_readwrite("color", &TimelineEntry::color);
    
    py::class_<Timeline>(timeline_module, "Timeline")
        .def(py::init<const Schedule&, const Graph&>())
        .def_readwrite("entries", &Timeline::entries)
        .def_readwrite("makespan", &Timeline::makespan)
        .def("get_device_timeline", &Timeline::get_device_timeline)
        .def("get_node_timeline", &Timeline::get_node_timeline)
        .def("get_device_utilization", &Timeline::get_device_utilization)
        .def("get_all_device_utilizations", &Timeline::get_all_device_utilizations)
        .def("get_total_utilization", &Timeline::get_total_utilization)
        .def("get_critical_path", &Timeline::get_critical_path)
        .def("to_json", &Timeline::to_json)
        .def("to_csv", &Timeline::to_csv);
    
    // Export module
    py::module_ export_module = m.def_submodule("export", "Import/export utilities");
    
    py::class_<GraphExporter>(export_module, "GraphExporter")
        .def(py::init<>())
        .def("export_to_json", &GraphExporter::export_to_json)
        .def("export_to_dot", &GraphExporter::export_to_dot)
        .def("export_to_mermaid", &GraphExporter::export_to_mermaid)
        .def("set_node_style", &GraphExporter::set_node_style)
        .def("set_edge_style", &GraphExporter::set_edge_style);
    
    py::class_<GraphImporter>(export_module, "GraphImporter")
        .def(py::init<>())
        .def("import_from_json", &GraphImporter::import_from_json)
        .def("import_from_file", &GraphImporter::import_from_file)
        .def("validate_json", &GraphImporter::validate_json);
    
    py::class_<ScheduleExporter>(export_module, "ScheduleExporter")
        .def(py::init<>())
        .def("export_to_json", &ScheduleExporter::export_to_json)
        .def("export_to_csv", &ScheduleExporter::export_to_csv)
        .def("export_to_gantt_json", &ScheduleExporter::export_to_gantt_json);
    
    py::class_<TimelineExporter>(export_module, "TimelineExporter")
        .def(py::init<>())
        .def("export_to_json", &TimelineExporter::export_to_json)
        .def("export_to_csv", &TimelineExporter::export_to_csv)
        .def("export_to_mermaid_gantt", &TimelineExporter::export_to_mermaid_gantt)
        .def("export_to_html", &TimelineExporter::export_to_html);
    
    py::class_<ExportManager>(export_module, "ExportManager")
        .def(py::init<>())
        .def("export_analysis", &ExportManager::export_analysis)
        .def("export_to_file", &ExportManager::export_to_file)
        .def("export_visualization_data", &ExportManager::export_visualization_data);
    
    // Ops module
    py::module_ ops_module = m.def_submodule("ops", "Convenience operation builders");
    
    ops_module.def("make_linear", py::overload_cast<Graph&, const std::string&, double, size_t, size_t, int>(&make_linear));
    ops_module.def("make_conv", py::overload_cast<Graph&, const std::string&, double, size_t, size_t, int>(&make_conv));
    ops_module.def("make_gelu", py::overload_cast<Graph&, const std::string&, double, size_t, size_t, int>(&make_gelu));
    ops_module.def("make_relu", py::overload_cast<Graph&, const std::string&, double, size_t, size_t, int>(&make_relu));
    ops_module.def("make_add", py::overload_cast<Graph&, const std::string&, double, size_t, size_t, int>(&make_add));
    ops_module.def("make_copy", py::overload_cast<Graph&, const std::string&, int, int, size_t>(&make_copy));
    ops_module.def("make_batch_norm", py::overload_cast<Graph&, const std::string&, double, size_t, size_t, int>(&make_batch_norm));
    ops_module.def("make_dropout", py::overload_cast<Graph&, const std::string&, double, size_t, size_t, int>(&make_dropout));
    ops_module.def("make_attention", py::overload_cast<Graph&, const std::string&, double, size_t, size_t, int>(&make_attention));
    ops_module.def("make_layer_norm", py::overload_cast<Graph&, const std::string&, double, size_t, size_t, int>(&make_layer_norm));
}
