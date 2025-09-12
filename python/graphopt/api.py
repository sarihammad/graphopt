"""
GraphOpt Python API

High-level Python interface to the GraphOpt C++ library.
"""

import numpy as np
import pandas as pd
from typing import Dict, List, Optional, Union, Any
import json

# Import C++ bindings if available
try:
    from . import graphopt_core as core
    HAS_CORE = True
except ImportError:
    core = None
    HAS_CORE = False

if HAS_CORE:
    # Re-export C++ classes
    Graph = core.graph.Graph
    Attrs = core.graph.Attrs
    Node = core.graph.Node
    CostModel = core.cost_model.CostModel
    DeviceSpec = core.cost_model.DeviceSpec
    ListScheduler = core.schedule.ListScheduler
    HEFTScheduler = core.schedule.HEFTScheduler
    ListSchedulerOptions = core.schedule.ListSchedulerOptions
    HEFTOptions = core.schedule.HEFTOptions
    PriorityMode = core.schedule.PriorityMode
    ScheduledTask = core.schedule.ScheduledTask
    Schedule = core.schedule.Schedule
    Timeline = core.timeline.Timeline
    TimelineEntry = core.timeline.TimelineEntry
    GraphExporter = core.export.GraphExporter
    GraphImporter = core.export.GraphImporter
    ScheduleExporter = core.export.ScheduleExporter
    TimelineExporter = core.export.TimelineExporter
    ExportManager = core.export.ExportManager
    
    # Re-export ops functions
    make_linear = core.ops.make_linear
    make_conv = core.ops.make_conv
    make_gelu = core.ops.make_gelu
    make_relu = core.ops.make_relu
    make_add = core.ops.make_add
    make_copy = core.ops.make_copy
    make_batch_norm = core.ops.make_batch_norm
    make_dropout = core.ops.make_dropout
    make_attention = core.ops.make_attention
    make_layer_norm = core.ops.make_layer_norm

else:
    # Fallback implementations for development
    class Graph:
        """Fallback Graph implementation"""
        def __init__(self):
            self._nodes = []
            self._edges = []
            self._next_id = 0
        
        def add_node(self, name: str, attrs: 'Attrs') -> int:
            node_id = self._next_id
            self._next_id += 1
            self._nodes.append({'id': node_id, 'name': name, 'attrs': attrs})
            return node_id
        
        def num_nodes(self) -> int:
            return len(self._nodes)
        
        def num_edges(self) -> int:
            return len(self._edges)
    
    class Attrs:
        """Fallback Attrs implementation"""
        def __init__(self, cost: float = 0.0, bytes_in: int = 0, 
                     bytes_out: int = 0, device: int = 0):
            self.cost = cost
            self.bytes_in = bytes_in
            self.bytes_out = bytes_out
            self.device = device
    
    class CostModel:
        """Fallback CostModel implementation"""
        @staticmethod
        def create_default():
            return CostModel()
    
    class ListScheduler:
        """Fallback ListScheduler implementation"""
        def schedule(self, graph: Graph, cost_model: CostModel) -> 'Schedule':
            return Schedule()
    
    class HEFTScheduler:
        """Fallback HEFTScheduler implementation"""
        def schedule(self, graph: Graph, cost_model: CostModel) -> 'Schedule':
            return Schedule()
    
    class Schedule:
        """Fallback Schedule implementation"""
        def __init__(self):
            self.tasks = []
            self.makespan = 0.0
    
    class Timeline:
        """Fallback Timeline implementation"""
        def __init__(self, schedule: Schedule, graph: Graph):
            self.entries = []
            self.makespan = schedule.makespan
    
    class GraphExporter:
        """Fallback GraphExporter implementation"""
        def export_to_json(self, graph: Graph) -> str:
            return "{}"
    
    class GraphImporter:
        """Fallback GraphImporter implementation"""
        def import_from_file(self, filename: str) -> Graph:
            return Graph()
    
    class ScheduleExporter:
        """Fallback ScheduleExporter implementation"""
        def export_to_json(self, schedule: Schedule, graph: Graph) -> str:
            return "{}"
    
    class TimelineExporter:
        """Fallback TimelineExporter implementation"""
        def export_to_json(self, timeline: Timeline) -> str:
            return "{}"
    
    class ExportManager:
        """Fallback ExportManager implementation"""
        def export_analysis(self, graph: Graph, schedule: Schedule) -> Dict[str, str]:
            return {"graph": "{}", "schedule": "{}", "timeline": "{}", "statistics": "{}"}
    
    # Fallback ops functions
    def make_linear(graph: Graph, name: str, cost: float = 1.0, 
                   bytes_in: int = 1024, bytes_out: int = 1024, device: int = 0) -> int:
        attrs = Attrs(cost, bytes_in, bytes_out, device)
        return graph.add_node(name, attrs)
    
    def make_conv(graph: Graph, name: str, cost: float = 2.0,
                 bytes_in: int = 2048, bytes_out: int = 2048, device: int = 0) -> int:
        attrs = Attrs(cost, bytes_in, bytes_out, device)
        return graph.add_node(name, attrs)
    
    def make_gelu(graph: Graph, name: str, cost: float = 0.5,
                 bytes_in: int = 1024, bytes_out: int = 1024, device: int = 0) -> int:
        attrs = Attrs(cost, bytes_in, bytes_out, device)
        return graph.add_node(name, attrs)
    
    def make_relu(graph: Graph, name: str, cost: float = 0.1,
                 bytes_in: int = 1024, bytes_out: int = 1024, device: int = 0) -> int:
        attrs = Attrs(cost, bytes_in, bytes_out, device)
        return graph.add_node(name, attrs)
    
    def make_add(graph: Graph, name: str, cost: float = 0.2,
                bytes_in: int = 2048, bytes_out: int = 1024, device: int = 0) -> int:
        attrs = Attrs(cost, bytes_in, bytes_out, device)
        return graph.add_node(name, attrs)
    
    def make_copy(graph: Graph, name: str, device_from: int, device_to: int, 
                 bytes: int = 1024) -> int:
        attrs = Attrs(0.0, bytes, bytes, device_to)
        return graph.add_node(name, attrs)
    
    def make_batch_norm(graph: Graph, name: str, cost: float = 0.8,
                       bytes_in: int = 1024, bytes_out: int = 1024, device: int = 0) -> int:
        attrs = Attrs(cost, bytes_in, bytes_out, device)
        return graph.add_node(name, attrs)
    
    def make_dropout(graph: Graph, name: str, cost: float = 0.1,
                    bytes_in: int = 1024, bytes_out: int = 1024, device: int = 0) -> int:
        attrs = Attrs(cost, bytes_in, bytes_out, device)
        return graph.add_node(name, attrs)
    
    def make_attention(graph: Graph, name: str, cost: float = 3.0,
                      bytes_in: int = 3072, bytes_out: int = 1024, device: int = 0) -> int:
        attrs = Attrs(cost, bytes_in, bytes_out, device)
        return graph.add_node(name, attrs)
    
    def make_layer_norm(graph: Graph, name: str, cost: float = 0.3,
                       bytes_in: int = 1024, bytes_out: int = 1024, device: int = 0) -> int:
        attrs = Attrs(cost, bytes_in, bytes_out, device)
        return graph.add_node(name, attrs)


class GraphBuilder:
    """High-level graph builder with convenient methods"""
    
    def __init__(self):
        self.graph = Graph()
        self.cost_model = CostModel.create_default()
    
    def add_linear(self, name: str, cost: float = 1.0, 
                  bytes_in: int = 1024, bytes_out: int = 1024, device: int = 0) -> int:
        """Add a linear layer to the graph"""
        return make_linear(self.graph, name, cost, bytes_in, bytes_out, device)
    
    def add_conv(self, name: str, cost: float = 2.0,
                bytes_in: int = 2048, bytes_out: int = 2048, device: int = 0) -> int:
        """Add a convolution layer to the graph"""
        return make_conv(self.graph, name, cost, bytes_in, bytes_out, device)
    
    def add_activation(self, name: str, activation_type: str = "relu", 
                      cost: float = 0.1, bytes_in: int = 1024, bytes_out: int = 1024, 
                      device: int = 0) -> int:
        """Add an activation function to the graph"""
        if activation_type.lower() == "relu":
            return make_relu(self.graph, name, cost, bytes_in, bytes_out, device)
        elif activation_type.lower() == "gelu":
            return make_gelu(self.graph, name, cost, bytes_in, bytes_out, device)
        else:
            raise ValueError(f"Unknown activation type: {activation_type}")
    
    def add_copy(self, name: str, device_from: int, device_to: int, 
                bytes: int = 1024) -> int:
        """Add a data copy operation between devices"""
        return make_copy(self.graph, name, device_from, device_to, bytes)
    
    def connect(self, from_node: int, to_node: int) -> None:
        """Connect two nodes with an edge"""
        self.graph.add_edge(from_node, to_node)
    
    def build(self) -> tuple[Graph, CostModel]:
        """Build and return the graph and cost model"""
        return self.graph, self.cost_model


class SchedulerManager:
    """High-level scheduler manager"""
    
    def __init__(self, graph: Graph, cost_model: CostModel):
        self.graph = graph
        self.cost_model = cost_model
    
    def schedule_with_list(self, options: Optional[Dict[str, Any]] = None) -> Schedule:
        """Schedule using list scheduler"""
        scheduler = ListScheduler()
        if options:
            # Apply options if available
            pass
        return scheduler.schedule(self.graph, self.cost_model)
    
    def schedule_with_heft(self, options: Optional[Dict[str, Any]] = None) -> Schedule:
        """Schedule using HEFT scheduler"""
        scheduler = HEFTScheduler()
        if options:
            # Apply options if available
            pass
        return scheduler.schedule(self.graph, self.cost_model)
    
    def compare_schedulers(self) -> Dict[str, Any]:
        """Compare different schedulers and return results"""
        list_schedule = self.schedule_with_list()
        heft_schedule = self.schedule_with_heft()
        
        return {
            "list_scheduler": {
                "makespan": list_schedule.makespan,
                "num_tasks": len(list_schedule.tasks)
            },
            "heft_scheduler": {
                "makespan": heft_schedule.makespan,
                "num_tasks": len(heft_schedule.tasks)
            },
            "improvement": {
                "makespan_reduction": ((list_schedule.makespan - heft_schedule.makespan) / 
                                     list_schedule.makespan * 100) if list_schedule.makespan > 0 else 0
            }
        }


def create_mlp_graph(num_layers: int = 3, hidden_size: int = 512, 
                    device: int = 0) -> tuple[Graph, CostModel]:
    """Create a simple MLP graph"""
    builder = GraphBuilder()
    
    # Input layer
    input_node = builder.add_linear("input", 0.1, 1024, hidden_size, device)
    prev_node = input_node
    
    # Hidden layers
    for i in range(num_layers - 2):
        linear_node = builder.add_linear(f"hidden_{i}", 2.0, hidden_size, hidden_size, device)
        activation_node = builder.add_activation(f"activation_{i}", "relu", 0.1, hidden_size, hidden_size, device)
        builder.connect(prev_node, linear_node)
        builder.connect(linear_node, activation_node)
        prev_node = activation_node
    
    # Output layer
    output_node = builder.add_linear("output", 1.0, hidden_size, 128, device)
    builder.connect(prev_node, output_node)
    
    return builder.build()


def create_conv_graph(num_blocks: int = 3, device: int = 1) -> tuple[Graph, CostModel]:
    """Create a simple convolutional graph"""
    builder = GraphBuilder()
    
    prev_node = None
    
    for i in range(num_blocks):
        conv_node = builder.add_conv(f"conv_{i}", 3.0, 2048, 1024, device)
        relu_node = builder.add_activation(f"relu_{i}", "relu", 0.5, 1024, 1024, device)
        
        if prev_node is not None:
            builder.connect(prev_node, conv_node)
        builder.connect(conv_node, relu_node)
        prev_node = relu_node
    
    return builder.build()


def create_mixed_graph() -> tuple[Graph, CostModel]:
    """Create a mixed CPU/GPU graph"""
    builder = GraphBuilder()
    
    # CPU operations
    input_node = builder.add_linear("input", 0.1, 1024, 512, 0)
    copy1 = builder.add_copy("copy1", 0, 1, 512)
    
    # GPU operations
    conv_node = builder.add_conv("conv", 3.0, 512, 256, 1)
    relu_node = builder.add_activation("relu", "relu", 0.5, 256, 256, 1)
    copy2 = builder.add_copy("copy2", 1, 0, 256)
    
    # CPU operations
    output_node = builder.add_linear("output", 1.0, 256, 128, 0)
    
    # Connect
    builder.connect(input_node, copy1)
    builder.connect(copy1, conv_node)
    builder.connect(conv_node, relu_node)
    builder.connect(relu_node, copy2)
    builder.connect(copy2, output_node)
    
    return builder.build()


def schedule_and_analyze(graph: Graph, cost_model: CostModel) -> Dict[str, Any]:
    """Schedule a graph and return comprehensive analysis"""
    manager = SchedulerManager(graph, cost_model)
    results = manager.compare_schedulers()
    
    # Add timeline analysis
    list_schedule = manager.schedule_with_list()
    heft_schedule = manager.schedule_with_heft()
    
    list_timeline = Timeline(list_schedule, graph)
    heft_timeline = Timeline(heft_schedule, graph)
    
    results["timeline_analysis"] = {
        "list_timeline": {
            "makespan": list_timeline.makespan,
            "total_utilization": list_timeline.get_total_utilization()
        },
        "heft_timeline": {
            "makespan": heft_timeline.makespan,
            "total_utilization": heft_timeline.get_total_utilization()
        }
    }
    
    return results
