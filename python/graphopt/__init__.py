"""
GraphOpt: Compute Graph Optimizer for ML DAGs

A production-quality library for optimizing execution order and resource use
of DAGs representing compute graphs (e.g., neural-network subgraphs or ETL DAGs).
"""

__version__ = "1.0.0"
__author__ = "GraphOpt Team"
__email__ = "team@graphopt.dev"

# Import core modules
try:
    from . import graphopt_core as core
except ImportError:
    # Fallback for development or when C++ bindings aren't available
    core = None

# Import Python API modules
from . import api
from . import io
from . import visualize
from . import models

# Re-export commonly used classes and functions
if core is not None:
    from .api import (
        Graph,
        CostModel,
        ListScheduler,
        HEFTScheduler,
        Timeline,
        GraphExporter,
        GraphImporter,
        ScheduleExporter,
        TimelineExporter,
    )
    
    from .api import (
        make_linear,
        make_conv,
        make_gelu,
        make_relu,
        make_add,
        make_copy,
        make_batch_norm,
        make_dropout,
        make_attention,
        make_layer_norm,
    )

# Module-level exports
__all__ = [
    "__version__",
    "__author__",
    "__email__",
    "core",
    "api",
    "io", 
    "visualize",
    "models",
]

# Add core exports if available
if core is not None:
    __all__.extend([
        "Graph",
        "CostModel", 
        "ListScheduler",
        "HEFTScheduler",
        "Timeline",
        "GraphExporter",
        "GraphImporter",
        "ScheduleExporter",
        "TimelineExporter",
        "make_linear",
        "make_conv",
        "make_gelu",
        "make_relu",
        "make_add",
        "make_copy",
        "make_batch_norm",
        "make_dropout",
        "make_attention",
        "make_layer_norm",
    ])
