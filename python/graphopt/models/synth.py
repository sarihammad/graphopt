"""
Synthetic Graph Generators

Generate synthetic ML-style DAGs for testing and benchmarking.
"""

import random
import math
from typing import Tuple, Dict, List, Optional, Any
import numpy as np

try:
    from ..api import (
        Graph, CostModel, GraphBuilder,
        make_linear, make_conv, make_gelu, make_relu, make_add,
        make_copy, make_batch_norm, make_dropout, make_attention, make_layer_norm
    )
    HAS_CORE = True
except ImportError:
    HAS_CORE = False


def create_mlp_graph(num_layers: int = 5, hidden_size: int = 512, 
                    input_size: int = 1024, output_size: int = 128,
                    device: int = 0, add_residuals: bool = False) -> Tuple[Graph, CostModel]:
    """
    Create a synthetic MLP (Multi-Layer Perceptron) graph
    
    Args:
        num_layers: Number of linear layers
        hidden_size: Size of hidden layers
        input_size: Size of input layer
        output_size: Size of output layer
        device: Device to place operations on
        add_residuals: Whether to add residual connections
    
    Returns:
        Tuple of (Graph, CostModel)
    """
    if not HAS_CORE:
        return None, None
    
    builder = GraphBuilder()
    
    # Input layer
    prev_node = make_linear(builder.graph, "input", 
                           cost=0.1, bytes_in=input_size*4, bytes_out=hidden_size*4, device=device)
    prev_activation = make_relu(builder.graph, "input_relu",
                               cost=0.05, bytes_in=hidden_size*4, bytes_out=hidden_size*4, device=device)
    builder.connect(prev_node, prev_activation)
    prev_node = prev_activation
    
    # Hidden layers
    for i in range(num_layers - 2):
        linear_node = make_linear(builder.graph, f"hidden_{i}",
                                 cost=2.0, bytes_in=hidden_size*4, bytes_out=hidden_size*4, device=device)
        activation_node = make_relu(builder.graph, f"relu_{i}",
                                   cost=0.1, bytes_in=hidden_size*4, bytes_out=hidden_size*4, device=device)
        
        builder.connect(prev_node, linear_node)
        builder.connect(linear_node, activation_node)
        
        # Add residual connection if requested
        if add_residuals and i > 0:
            add_node = make_add(builder.graph, f"residual_{i}",
                               cost=0.05, bytes_in=hidden_size*8, bytes_out=hidden_size*4, device=device)
            builder.connect(prev_node, add_node)
            builder.connect(activation_node, add_node)
            prev_node = add_node
        else:
            prev_node = activation_node
    
    # Output layer
    output_node = make_linear(builder.graph, "output",
                             cost=1.0, bytes_in=hidden_size*4, bytes_out=output_size*4, device=device)
    builder.connect(prev_node, output_node)
    
    return builder.build()


def create_conv_graph(num_blocks: int = 4, channels: List[int] = None,
                     kernel_sizes: List[int] = None, device: int = 1,
                     add_batch_norm: bool = True, add_dropout: bool = False) -> Tuple[Graph, CostModel]:
    """
    Create a synthetic convolutional neural network graph
    
    Args:
        num_blocks: Number of conv blocks
        channels: Channel sizes for each block
        kernel_sizes: Kernel sizes for each block
        device: Device to place operations on
        add_batch_norm: Whether to add batch normalization
        add_dropout: Whether to add dropout layers
    
    Returns:
        Tuple of (Graph, CostModel)
    """
    if not HAS_CORE:
        return None, None
    
    if channels is None:
        channels = [64, 128, 256, 512][:num_blocks]
    if kernel_sizes is None:
        kernel_sizes = [3] * num_blocks
    
    builder = GraphBuilder()
    prev_node = None
    prev_channels = 3  # RGB input
    
    for i in range(num_blocks):
        curr_channels = channels[i] if i < len(channels) else channels[-1]
        kernel_size = kernel_sizes[i] if i < len(kernel_sizes) else kernel_sizes[-1]
        
        # Estimate data sizes (simplified)
        input_size = prev_channels * 224 * 224  # Assuming 224x224 input
        output_size = curr_channels * 224 * 224  # Simplified, ignoring padding/stride
        
        # Convolution
        conv_node = make_conv(builder.graph, f"conv_{i}",
                             cost=3.0 * kernel_size * kernel_size,
                             bytes_in=input_size*4, bytes_out=output_size*4, device=device)
        
        if prev_node is not None:
            builder.connect(prev_node, conv_node)
        
        # Batch normalization
        if add_batch_norm:
            bn_node = make_batch_norm(builder.graph, f"bn_{i}",
                                     cost=0.5, bytes_in=output_size*4, bytes_out=output_size*4, device=device)
            builder.connect(conv_node, bn_node)
            prev_node = bn_node
        else:
            prev_node = conv_node
        
        # Activation
        relu_node = make_relu(builder.graph, f"relu_{i}",
                             cost=0.1, bytes_in=output_size*4, bytes_out=output_size*4, device=device)
        builder.connect(prev_node, relu_node)
        prev_node = relu_node
        
        # Dropout
        if add_dropout:
            dropout_node = make_dropout(builder.graph, f"dropout_{i}",
                                       cost=0.05, bytes_in=output_size*4, bytes_out=output_size*4, device=device)
            builder.connect(prev_node, dropout_node)
            prev_node = dropout_node
        
        prev_channels = curr_channels
    
    return builder.build()


def create_transformer_block(builder: GraphBuilder, block_id: int, hidden_size: int = 768,
                           num_heads: int = 12, device: int = 0) -> Tuple[int, int]:
    """
    Create a transformer block subgraph
    
    Args:
        builder: GraphBuilder instance
        block_id: Block identifier for naming
        hidden_size: Hidden dimension size
        num_heads: Number of attention heads
        device: Device to place operations on
    
    Returns:
        Tuple of (input_node, output_node) for the block
    """
    if not HAS_CORE:
        return 0, 0
    
    # Multi-head attention
    attention_node = make_attention(builder.graph, f"attention_{block_id}",
                                   cost=5.0, bytes_in=hidden_size*3*4, bytes_out=hidden_size*4, device=device)
    
    # Add & Norm
    add1_node = make_add(builder.graph, f"add1_{block_id}",
                        cost=0.1, bytes_in=hidden_size*8, bytes_out=hidden_size*4, device=device)
    norm1_node = make_layer_norm(builder.graph, f"norm1_{block_id}",
                                cost=0.3, bytes_in=hidden_size*4, bytes_out=hidden_size*4, device=device)
    
    # Feed-forward network
    ff1_node = make_linear(builder.graph, f"ff1_{block_id}",
                          cost=3.0, bytes_in=hidden_size*4, bytes_out=hidden_size*16, device=device)
    gelu_node = make_gelu(builder.graph, f"gelu_{block_id}",
                         cost=0.2, bytes_in=hidden_size*16, bytes_out=hidden_size*16, device=device)
    ff2_node = make_linear(builder.graph, f"ff2_{block_id}",
                          cost=3.0, bytes_in=hidden_size*16, bytes_out=hidden_size*4, device=device)
    
    # Add & Norm
    add2_node = make_add(builder.graph, f"add2_{block_id}",
                        cost=0.1, bytes_in=hidden_size*8, bytes_out=hidden_size*4, device=device)
    norm2_node = make_layer_norm(builder.graph, f"norm2_{block_id}",
                                cost=0.3, bytes_in=hidden_size*4, bytes_out=hidden_size*4, device=device)
    
    # Connect the block
    builder.connect(attention_node, add1_node)
    builder.connect(add1_node, norm1_node)
    builder.connect(norm1_node, ff1_node)
    builder.connect(ff1_node, gelu_node)
    builder.connect(gelu_node, ff2_node)
    builder.connect(ff2_node, add2_node)
    builder.connect(add2_node, norm2_node)
    
    # Residual connections (simplified)
    builder.connect(attention_node, add1_node)  # This would be the residual input
    builder.connect(norm1_node, add2_node)      # This would be the residual input
    
    return attention_node, norm2_node


def create_transformer_graph(num_layers: int = 12, hidden_size: int = 768,
                           num_heads: int = 12, device: int = 0) -> Tuple[Graph, CostModel]:
    """
    Create a synthetic transformer model graph
    
    Args:
        num_layers: Number of transformer layers
        hidden_size: Hidden dimension size
        num_heads: Number of attention heads
        device: Device to place operations on
    
    Returns:
        Tuple of (Graph, CostModel)
    """
    if not HAS_CORE:
        return None, None
    
    builder = GraphBuilder()
    
    # Input embedding
    embed_node = make_linear(builder.graph, "embedding",
                            cost=1.0, bytes_in=512*4, bytes_out=hidden_size*4, device=device)
    prev_node = embed_node
    
    # Transformer blocks
    for i in range(num_layers):
        input_node, output_node = create_transformer_block(builder, i, hidden_size, num_heads, device)
        builder.connect(prev_node, input_node)
        prev_node = output_node
    
    # Output head
    output_node = make_linear(builder.graph, "output_head",
                             cost=2.0, bytes_in=hidden_size*4, bytes_out=50257*4, device=device)  # GPT vocab size
    builder.connect(prev_node, output_node)
    
    return builder.build()


def create_mixed_device_graph(num_cpu_ops: int = 5, num_gpu_ops: int = 5,
                             transfer_frequency: float = 0.3) -> Tuple[Graph, CostModel]:
    """
    Create a synthetic graph with mixed CPU/GPU operations
    
    Args:
        num_cpu_ops: Number of CPU operations
        num_gpu_ops: Number of GPU operations
        transfer_frequency: Frequency of device transfers (0-1)
    
    Returns:
        Tuple of (Graph, CostModel)
    """
    if not HAS_CORE:
        return None, None
    
    builder = GraphBuilder()
    
    # Create operations on different devices
    cpu_nodes = []
    gpu_nodes = []
    
    # CPU operations (typically cheaper but slower)
    for i in range(num_cpu_ops):
        node = make_linear(builder.graph, f"cpu_op_{i}",
                          cost=1.0, bytes_in=1024*4, bytes_out=1024*4, device=0)
        cpu_nodes.append(node)
    
    # GPU operations (typically more expensive but faster)
    for i in range(num_gpu_ops):
        node = make_conv(builder.graph, f"gpu_op_{i}",
                        cost=0.5, bytes_in=2048*4, bytes_out=2048*4, device=1)
        gpu_nodes.append(node)
    
    all_nodes = cpu_nodes + gpu_nodes
    random.shuffle(all_nodes)
    
    # Create connections with occasional device transfers
    for i in range(len(all_nodes) - 1):
        current_node = all_nodes[i]
        next_node = all_nodes[i + 1]
        
        # Check if we need a device transfer
        current_device = 0 if current_node in cpu_nodes else 1
        next_device = 0 if next_node in cpu_nodes else 1
        
        if current_device != next_device and random.random() < transfer_frequency:
            # Add transfer operation
            transfer_node = make_copy(builder.graph, f"transfer_{i}",
                                     current_device, next_device, 1024*4)
            builder.connect(current_node, transfer_node)
            builder.connect(transfer_node, next_node)
        else:
            builder.connect(current_node, next_node)
    
    return builder.build()


def create_pipeline_graph(stages: List[Dict[str, Any]]) -> Tuple[Graph, CostModel]:
    """
    Create a pipeline graph from stage specifications
    
    Args:
        stages: List of stage specifications, each containing:
               - 'type': operation type
               - 'name': operation name
               - 'device': device ID
               - 'cost': execution cost
               - 'bytes_in': input bytes
               - 'bytes_out': output bytes
    
    Returns:
        Tuple of (Graph, CostModel)
    """
    if not HAS_CORE:
        return None, None
    
    builder = GraphBuilder()
    prev_node = None
    
    for i, stage in enumerate(stages):
        op_type = stage.get('type', 'linear')
        name = stage.get('name', f'stage_{i}')
        device = stage.get('device', 0)
        cost = stage.get('cost', 1.0)
        bytes_in = stage.get('bytes_in', 1024*4)
        bytes_out = stage.get('bytes_out', 1024*4)
        
        # Create operation based on type
        if op_type == 'linear':
            node = make_linear(builder.graph, name, cost, bytes_in, bytes_out, device)
        elif op_type == 'conv':
            node = make_conv(builder.graph, name, cost, bytes_in, bytes_out, device)
        elif op_type == 'relu':
            node = make_relu(builder.graph, name, cost, bytes_in, bytes_out, device)
        elif op_type == 'gelu':
            node = make_gelu(builder.graph, name, cost, bytes_in, bytes_out, device)
        else:
            node = make_linear(builder.graph, name, cost, bytes_in, bytes_out, device)
        
        if prev_node is not None:
            # Check if we need device transfer
            prev_stage = stages[i-1]
            if prev_stage.get('device', 0) != device:
                transfer_node = make_copy(builder.graph, f'transfer_{i}',
                                         prev_stage.get('device', 0), device, bytes_in)
                builder.connect(prev_node, transfer_node)
                builder.connect(transfer_node, node)
            else:
                builder.connect(prev_node, node)
        
        prev_node = node
    
    return builder.build()


def generate_random_dag(num_nodes: int = 50, connectivity: float = 0.3,
                       device_distribution: List[float] = None) -> Tuple[Graph, CostModel]:
    """
    Generate a random DAG with specified properties
    
    Args:
        num_nodes: Number of nodes in the graph
        connectivity: Probability of edge between nodes (0-1)
        device_distribution: Distribution of nodes across devices
    
    Returns:
        Tuple of (Graph, CostModel)
    """
    if not HAS_CORE:
        return None, None
    
    if device_distribution is None:
        device_distribution = [0.6, 0.4]  # 60% CPU, 40% GPU
    
    builder = GraphBuilder()
    nodes = []
    
    # Create nodes
    for i in range(num_nodes):
        # Choose device based on distribution
        device = np.random.choice(len(device_distribution), p=device_distribution)
        
        # Choose operation type randomly
        op_types = ['linear', 'conv', 'relu', 'gelu', 'add']
        op_type = random.choice(op_types)
        
        # Random cost and data sizes
        cost = random.uniform(0.1, 5.0)
        bytes_in = random.randint(512, 4096) * 4
        bytes_out = random.randint(512, 4096) * 4
        
        if op_type == 'linear':
            node = make_linear(builder.graph, f'node_{i}', cost, bytes_in, bytes_out, device)
        elif op_type == 'conv':
            node = make_conv(builder.graph, f'node_{i}', cost, bytes_in, bytes_out, device)
        elif op_type == 'relu':
            node = make_relu(builder.graph, f'node_{i}', cost, bytes_in, bytes_out, device)
        elif op_type == 'gelu':
            node = make_gelu(builder.graph, f'node_{i}', cost, bytes_in, bytes_out, device)
        else:  # add
            node = make_add(builder.graph, f'node_{i}', cost, bytes_in, bytes_out, device)
        
        nodes.append(node)
    
    # Create edges (ensuring DAG property)
    for i in range(num_nodes):
        for j in range(i + 1, num_nodes):
            if random.random() < connectivity:
                builder.connect(nodes[i], nodes[j])
    
    return builder.build()


# Predefined graph templates
GRAPH_TEMPLATES = {
    'small_mlp': lambda: create_mlp_graph(3, 256, 512, 64),
    'medium_mlp': lambda: create_mlp_graph(5, 512, 1024, 128),
    'large_mlp': lambda: create_mlp_graph(8, 1024, 2048, 256),
    'small_conv': lambda: create_conv_graph(3, [64, 128, 256]),
    'medium_conv': lambda: create_conv_graph(5, [64, 128, 256, 512, 512]),
    'large_conv': lambda: create_conv_graph(8, [64, 128, 256, 512, 512, 1024, 1024, 1024]),
    'small_transformer': lambda: create_transformer_graph(6, 512, 8),
    'medium_transformer': lambda: create_transformer_graph(12, 768, 12),
    'large_transformer': lambda: create_transformer_graph(24, 1024, 16),
    'mixed_small': lambda: create_mixed_device_graph(5, 5, 0.2),
    'mixed_medium': lambda: create_mixed_device_graph(10, 10, 0.3),
    'mixed_large': lambda: create_mixed_device_graph(20, 20, 0.4),
}


def create_template_graph(template_name: str) -> Tuple[Graph, CostModel]:
    """
    Create a graph from a predefined template
    
    Args:
        template_name: Name of the template to use
    
    Returns:
        Tuple of (Graph, CostModel)
    """
    if template_name not in GRAPH_TEMPLATES:
        raise ValueError(f"Unknown template: {template_name}. Available templates: {list(GRAPH_TEMPLATES.keys())}")
    
    return GRAPH_TEMPLATES[template_name]()
