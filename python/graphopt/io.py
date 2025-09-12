"""
GraphOpt I/O utilities

Functions for loading/saving graphs and working with various file formats.
"""

import json
import os
from typing import Dict, Any, Optional, Union
from pathlib import Path

try:
    from . import graphopt_core as core
    from .api import Graph, CostModel, Schedule, Timeline
    HAS_CORE = True
except ImportError:
    from .api import Graph, CostModel, Schedule, Timeline
    HAS_CORE = False


def load_graph(filename: Union[str, Path]) -> Graph:
    """Load a graph from a JSON file"""
    filename = Path(filename)
    
    if not filename.exists():
        raise FileNotFoundError(f"Graph file not found: {filename}")
    
    if HAS_CORE:
        importer = core.export.GraphImporter()
        return importer.import_from_file(str(filename))
    else:
        # Fallback implementation
        with open(filename, 'r') as f:
            data = json.load(f)
        
        graph = Graph()
        # Simple fallback parsing
        return graph


def save_graph(graph: Graph, filename: Union[str, Path], format: str = "json") -> None:
    """Save a graph to a file"""
    filename = Path(filename)
    filename.parent.mkdir(parents=True, exist_ok=True)
    
    if HAS_CORE:
        exporter = core.export.GraphExporter()
        
        if format.lower() == "json":
            content = exporter.export_to_json(graph)
        elif format.lower() == "dot":
            content = exporter.export_to_dot(graph)
        elif format.lower() == "mermaid":
            content = exporter.export_to_mermaid(graph)
        else:
            raise ValueError(f"Unsupported format: {format}")
        
        with open(filename, 'w') as f:
            f.write(content)
    else:
        # Fallback implementation
        data = {"nodes": [], "edges": []}
        with open(filename, 'w') as f:
            json.dump(data, f, indent=2)


def load_schedule(filename: Union[str, Path], graph: Graph) -> Schedule:
    """Load a schedule from a JSON file"""
    filename = Path(filename)
    
    if not filename.exists():
        raise FileNotFoundError(f"Schedule file not found: {filename}")
    
    with open(filename, 'r') as f:
        data = json.load(f)
    
    # Create schedule from JSON data
    schedule = Schedule()
    schedule.makespan = data.get("makespan", 0.0)
    
    # Parse tasks if available
    if "tasks" in data:
        for task_data in data["tasks"]:
            # Create ScheduledTask objects if core is available
            pass
    
    return schedule


def save_schedule(schedule: Schedule, graph: Graph, filename: Union[str, Path], 
                 format: str = "json") -> None:
    """Save a schedule to a file"""
    filename = Path(filename)
    filename.parent.mkdir(parents=True, exist_ok=True)
    
    if HAS_CORE:
        exporter = core.export.ScheduleExporter()
        
        if format.lower() == "json":
            content = exporter.export_to_json(schedule, graph)
        elif format.lower() == "csv":
            content = exporter.export_to_csv(schedule, graph)
        elif format.lower() == "gantt":
            content = exporter.export_to_gantt_json(schedule, graph)
        else:
            raise ValueError(f"Unsupported format: {format}")
        
        with open(filename, 'w') as f:
            f.write(content)
    else:
        # Fallback implementation
        data = {
            "makespan": schedule.makespan,
            "tasks": []
        }
        with open(filename, 'w') as f:
            json.dump(data, f, indent=2)


def load_timeline(filename: Union[str, Path]) -> Dict[str, Any]:
    """Load timeline data from a JSON file"""
    filename = Path(filename)
    
    if not filename.exists():
        raise FileNotFoundError(f"Timeline file not found: {filename}")
    
    with open(filename, 'r') as f:
        return json.load(f)


def save_timeline(timeline: Timeline, filename: Union[str, Path], 
                 format: str = "json") -> None:
    """Save a timeline to a file"""
    filename = Path(filename)
    filename.parent.mkdir(parents=True, exist_ok=True)
    
    if HAS_CORE:
        exporter = core.export.TimelineExporter()
        
        if format.lower() == "json":
            content = exporter.export_to_json(timeline)
        elif format.lower() == "csv":
            content = exporter.export_to_csv(timeline)
        elif format.lower() == "mermaid":
            content = exporter.export_to_mermaid_gantt(timeline)
        elif format.lower() == "html":
            content = exporter.export_to_html(timeline)
        else:
            raise ValueError(f"Unsupported format: {format}")
        
        with open(filename, 'w') as f:
            f.write(content)
    else:
        # Fallback implementation
        data = {
            "makespan": timeline.makespan,
            "entries": []
        }
        with open(filename, 'w') as f:
            json.dump(data, f, indent=2)


def export_analysis(graph: Graph, schedule: Schedule, output_dir: Union[str, Path]) -> Dict[str, str]:
    """Export complete analysis to a directory"""
    output_dir = Path(output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    
    files_created = {}
    
    # Save graph
    graph_file = output_dir / "graph.json"
    save_graph(graph, graph_file)
    files_created["graph"] = str(graph_file)
    
    # Save schedule
    schedule_file = output_dir / "schedule.json"
    save_schedule(schedule, graph, schedule_file)
    files_created["schedule"] = str(schedule_file)
    
    # Save timeline
    timeline = Timeline(schedule, graph)
    timeline_file = output_dir / "timeline.json"
    save_timeline(timeline, timeline_file)
    files_created["timeline"] = str(timeline_file)
    
    # Save timeline as HTML
    html_file = output_dir / "timeline.html"
    save_timeline(timeline, html_file, format="html")
    files_created["timeline_html"] = str(html_file)
    
    # Save graph as DOT
    dot_file = output_dir / "graph.dot"
    save_graph(graph, dot_file, format="dot")
    files_created["graph_dot"] = str(dot_file)
    
    return files_created


def load_config(filename: Union[str, Path]) -> Dict[str, Any]:
    """Load configuration from a JSON file"""
    filename = Path(filename)
    
    if not filename.exists():
        return {}
    
    with open(filename, 'r') as f:
        return json.load(f)


def save_config(config: Dict[str, Any], filename: Union[str, Path]) -> None:
    """Save configuration to a JSON file"""
    filename = Path(filename)
    filename.parent.mkdir(parents=True, exist_ok=True)
    
    with open(filename, 'w') as f:
        json.dump(config, f, indent=2)


def find_project_files(directory: Union[str, Path], pattern: str = "*.json") -> list[Path]:
    """Find project files matching a pattern"""
    directory = Path(directory)
    
    if not directory.exists():
        return []
    
    return list(directory.glob(pattern))


def validate_graph_file(filename: Union[str, Path]) -> bool:
    """Validate that a file contains a valid graph"""
    try:
        graph = load_graph(filename)
        return graph.num_nodes() > 0
    except Exception:
        return False


def get_file_info(filename: Union[str, Path]) -> Dict[str, Any]:
    """Get information about a file"""
    filename = Path(filename)
    
    if not filename.exists():
        return {"exists": False}
    
    stat = filename.stat()
    
    return {
        "exists": True,
        "size": stat.st_size,
        "modified": stat.st_mtime,
        "extension": filename.suffix,
        "name": filename.name,
        "parent": str(filename.parent)
    }
