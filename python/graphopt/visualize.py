"""
GraphOpt Visualization

Matplotlib-based plotting utilities for graphs, schedules, and timelines.
"""

import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
from matplotlib.patches import Rectangle
import seaborn as sns
from typing import Dict, List, Optional, Any, Tuple, Union
from pathlib import Path

try:
    from .api import Graph, Schedule, Timeline
    from . import io
    HAS_CORE = True
except ImportError:
    HAS_CORE = False


# Color palettes for visualization
DEVICE_COLORS = [
    '#FF6B6B',  # Red
    '#4ECDC4',  # Teal
    '#45B7D1',  # Blue
    '#96CEB4',  # Green
    '#FFEAA7',  # Yellow
    '#DDA0DD',  # Plum
    '#98D8C8',  # Mint
    '#F7DC6F',  # Light Yellow
    '#BB8FCE',  # Light Purple
    '#85C1E9'   # Light Blue
]

NODE_TYPE_COLORS = {
    'linear': '#FF6B6B',
    'conv': '#4ECDC4',
    'relu': '#45B7D1',
    'gelu': '#96CEB4',
    'add': '#FFEAA7',
    'copy': '#DDA0DD',
    'batch_norm': '#98D8C8',
    'dropout': '#F7DC6F',
    'attention': '#BB8FCE',
    'layer_norm': '#85C1E9'
}


def plot_gantt_chart(timeline: Timeline, figsize: Tuple[int, int] = (12, 8), 
                    save_path: Optional[Union[str, Path]] = None) -> plt.Figure:
    """Plot a Gantt chart of the timeline"""
    fig, ax = plt.subplots(figsize=figsize)
    
    if not HAS_CORE or not hasattr(timeline, 'device_timelines'):
        ax.text(0.5, 0.5, 'Timeline data not available', 
                ha='center', va='center', transform=ax.transAxes)
        return fig
    
    # Get device timelines
    device_timelines = timeline.device_timelines
    devices = sorted(device_timelines.keys())
    
    y_pos = 0
    device_positions = {}
    
    for device_id in devices:
        device_positions[device_id] = y_pos
        entries = device_timelines[device_id]
        
        for entry in entries:
            # Choose color based on device
            color = DEVICE_COLORS[device_id % len(DEVICE_COLORS)]
            
            # Draw rectangle for task
            rect = Rectangle(
                (entry.start_time, y_pos - 0.4),
                entry.duration,
                0.8,
                facecolor=color,
                edgecolor='black',
                alpha=0.7
            )
            ax.add_patch(rect)
            
            # Add task label
            ax.text(
                entry.start_time + entry.duration / 2,
                y_pos,
                entry.node_name,
                ha='center',
                va='center',
                fontsize=8,
                weight='bold'
            )
        
        y_pos += 1
    
    # Set labels and title
    ax.set_xlabel('Time (ms)', fontsize=12)
    ax.set_ylabel('Device', fontsize=12)
    ax.set_title('Task Schedule Gantt Chart', fontsize=14, weight='bold')
    
    # Set y-axis ticks
    ax.set_yticks(list(device_positions.values()))
    ax.set_yticklabels([f'Device {d}' for d in devices])
    
    # Set x-axis limits
    ax.set_xlim(0, timeline.makespan * 1.1)
    ax.set_ylim(-0.5, len(devices) - 0.5)
    
    # Add grid
    ax.grid(True, alpha=0.3)
    
    # Add legend
    legend_elements = [
        mpatches.Patch(color=DEVICE_COLORS[i % len(DEVICE_COLORS)], 
                      label=f'Device {i}')
        for i in devices
    ]
    ax.legend(handles=legend_elements, loc='upper right')
    
    plt.tight_layout()
    
    if save_path:
        plt.savefig(save_path, dpi=300, bbox_inches='tight')
    
    return fig


def plot_device_utilization(timeline: Timeline, figsize: Tuple[int, int] = (10, 6),
                           save_path: Optional[Union[str, Path]] = None) -> plt.Figure:
    """Plot device utilization bar chart"""
    fig, ax = plt.subplots(figsize=figsize)
    
    if not HAS_CORE or not hasattr(timeline, 'get_all_device_utilizations'):
        ax.text(0.5, 0.5, 'Utilization data not available', 
                ha='center', va='center', transform=ax.transAxes)
        return fig
    
    utilizations = timeline.get_all_device_utilizations()
    devices = sorted(utilizations.keys())
    utils = [utilizations[d] * 100 for d in devices]  # Convert to percentage
    
    colors = [DEVICE_COLORS[d % len(DEVICE_COLORS)] for d in devices]
    
    bars = ax.bar([f'Device {d}' for d in devices], utils, color=colors, alpha=0.7)
    
    # Add value labels on bars
    for bar, util in zip(bars, utils):
        height = bar.get_height()
        ax.text(bar.get_x() + bar.get_width()/2., height + 1,
                f'{util:.1f}%', ha='center', va='bottom', fontweight='bold')
    
    ax.set_ylabel('Utilization (%)', fontsize=12)
    ax.set_title('Device Utilization', fontsize=14, weight='bold')
    ax.set_ylim(0, 100)
    
    # Add horizontal line for average
    avg_util = np.mean(utils)
    ax.axhline(y=avg_util, color='red', linestyle='--', alpha=0.7, 
               label=f'Average: {avg_util:.1f}%')
    ax.legend()
    
    plt.tight_layout()
    
    if save_path:
        plt.savefig(save_path, dpi=300, bbox_inches='tight')
    
    return fig


def plot_critical_path(graph: Graph, schedule: Schedule, figsize: Tuple[int, int] = (12, 8),
                      save_path: Optional[Union[str, Path]] = None) -> plt.Figure:
    """Plot graph with critical path highlighted"""
    fig, ax = plt.subplots(figsize=figsize)
    
    if not HAS_CORE:
        ax.text(0.5, 0.5, 'Graph visualization not available', 
                ha='center', va='center', transform=ax.transAxes)
        return fig
    
    # This is a simplified visualization
    # In a full implementation, this would use networkx or similar for graph layout
    ax.text(0.5, 0.5, 'Critical Path Visualization\n(Requires networkx)', 
            ha='center', va='center', transform=ax.transAxes, fontsize=14)
    
    ax.set_title('Critical Path Analysis', fontsize=14, weight='bold')
    
    plt.tight_layout()
    
    if save_path:
        plt.savefig(save_path, dpi=300, bbox_inches='tight')
    
    return fig


def plot_schedule_comparison(schedules: Dict[str, Schedule], 
                           figsize: Tuple[int, int] = (10, 6),
                           save_path: Optional[Union[str, Path]] = None) -> plt.Figure:
    """Compare makespan of different schedulers"""
    fig, ax = plt.subplots(figsize=figsize)
    
    names = list(schedules.keys())
    makespans = [schedule.makespan for schedule in schedules.values()]
    
    colors = plt.cm.Set3(np.linspace(0, 1, len(names)))
    bars = ax.bar(names, makespans, color=colors, alpha=0.7)
    
    # Add value labels on bars
    for bar, makespan in zip(bars, makespans):
        height = bar.get_height()
        ax.text(bar.get_x() + bar.get_width()/2., height + height*0.01,
                f'{makespan:.2f}', ha='center', va='bottom', fontweight='bold')
    
    ax.set_ylabel('Makespan (ms)', fontsize=12)
    ax.set_title('Scheduler Comparison', fontsize=14, weight='bold')
    
    # Add improvement annotations
    if len(makespans) > 1:
        baseline = max(makespans)
        for i, (name, makespan) in enumerate(zip(names, makespans)):
            if makespan < baseline:
                improvement = ((baseline - makespan) / baseline) * 100
                ax.annotate(f'-{improvement:.1f}%', 
                           xy=(i, makespan), xytext=(i, makespan + baseline*0.1),
                           ha='center', va='center', fontweight='bold', color='green',
                           arrowprops=dict(arrowstyle='->', color='green'))
    
    plt.tight_layout()
    
    if save_path:
        plt.savefig(save_path, dpi=300, bbox_inches='tight')
    
    return fig


def plot_performance_profile(results: List[Dict[str, Any]], 
                           figsize: Tuple[int, int] = (12, 8),
                           save_path: Optional[Union[str, Path]] = None) -> plt.Figure:
    """Plot performance profile across different graph sizes"""
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=figsize)
    
    if not results:
        ax1.text(0.5, 0.5, 'No performance data available', 
                ha='center', va='center', transform=ax1.transAxes)
        ax2.text(0.5, 0.5, 'No performance data available', 
                ha='center', va='center', transform=ax2.transAxes)
        return fig
    
    # Extract data
    sizes = [r.get('num_nodes', 0) for r in results]
    schedulers = set()
    for r in results:
        schedulers.update(r.get('schedulers', {}).keys())
    
    schedulers = sorted(list(schedulers))
    
    # Plot makespan vs graph size
    for scheduler in schedulers:
        makespans = [r.get('schedulers', {}).get(scheduler, {}).get('makespan', 0) 
                    for r in results]
        ax1.plot(sizes, makespans, marker='o', label=scheduler, linewidth=2)
    
    ax1.set_xlabel('Number of Nodes')
    ax1.set_ylabel('Makespan (ms)')
    ax1.set_title('Makespan vs Graph Size')
    ax1.legend()
    ax1.grid(True, alpha=0.3)
    
    # Plot improvement over baseline
    if 'topological' in schedulers:
        for scheduler in schedulers:
            if scheduler != 'topological':
                improvements = []
                for r in results:
                    topo_makespan = r.get('schedulers', {}).get('topological', {}).get('makespan', 1)
                    sched_makespan = r.get('schedulers', {}).get(scheduler, {}).get('makespan', 1)
                    improvement = ((topo_makespan - sched_makespan) / topo_makespan) * 100
                    improvements.append(improvement)
                
                ax2.plot(sizes, improvements, marker='o', label=scheduler, linewidth=2)
        
        ax2.axhline(y=0, color='black', linestyle='--', alpha=0.5)
        ax2.set_xlabel('Number of Nodes')
        ax2.set_ylabel('Improvement over Topological (%)')
        ax2.set_title('Scheduler Improvement')
        ax2.legend()
        ax2.grid(True, alpha=0.3)
    
    plt.tight_layout()
    
    if save_path:
        plt.savefig(save_path, dpi=300, bbox_inches='tight')
    
    return fig


def create_visualization_report(graph: Graph, schedule: Schedule, 
                              output_dir: Union[str, Path]) -> Dict[str, str]:
    """Create a comprehensive visualization report"""
    output_dir = Path(output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    
    files_created = {}
    
    try:
        timeline = Timeline(schedule, graph)
        
        # Gantt chart
        gantt_fig = plot_gantt_chart(timeline)
        gantt_path = output_dir / 'gantt_chart.png'
        gantt_fig.savefig(gantt_path, dpi=300, bbox_inches='tight')
        plt.close(gantt_fig)
        files_created['gantt'] = str(gantt_path)
        
        # Device utilization
        util_fig = plot_device_utilization(timeline)
        util_path = output_dir / 'device_utilization.png'
        util_fig.savefig(util_path, dpi=300, bbox_inches='tight')
        plt.close(util_fig)
        files_created['utilization'] = str(util_path)
        
        # Critical path (placeholder)
        cp_fig = plot_critical_path(graph, schedule)
        cp_path = output_dir / 'critical_path.png'
        cp_fig.savefig(cp_path, dpi=300, bbox_inches='tight')
        plt.close(cp_fig)
        files_created['critical_path'] = str(cp_path)
        
    except Exception as e:
        print(f"Warning: Could not create some visualizations: {e}")
    
    return files_created


def set_style(style: str = 'seaborn-v0_8') -> None:
    """Set matplotlib style for consistent visualizations"""
    try:
        plt.style.use(style)
    except OSError:
        # Fallback to default if style not available
        plt.style.use('default')
    
    # Set some nice defaults
    plt.rcParams['figure.facecolor'] = 'white'
    plt.rcParams['axes.facecolor'] = 'white'
    plt.rcParams['font.size'] = 10
    plt.rcParams['axes.labelsize'] = 12
    plt.rcParams['axes.titlesize'] = 14
    plt.rcParams['legend.fontsize'] = 10


# Set default style on import
set_style()
