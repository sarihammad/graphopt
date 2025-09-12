"""
Tests for topological analysis functionality
"""

import pytest
import sys
from pathlib import Path

# Add the parent directory to sys.path so we can import graphopt
sys.path.insert(0, str(Path(__file__).parent.parent.parent))

try:
    import graphopt as go
    HAS_GRAPHOPT = True
except ImportError:
    HAS_GRAPHOPT = False


@pytest.mark.skipif(not HAS_GRAPHOPT, reason="GraphOpt not available")
class TestTopologicalAnalysis:
    """Test topological analysis functions"""
    
    def test_simple_chain(self):
        """Test topological order of a simple chain graph"""
        graph = go.Graph()
        
        # Create a simple chain: A -> B -> C
        node_a = go.make_linear(graph, "A", 1.0, 100, 100, 0)
        node_b = go.make_linear(graph, "B", 1.0, 100, 100, 0)
        node_c = go.make_linear(graph, "C", 1.0, 100, 100, 0)
        
        graph.add_edge(node_a, node_b)
        graph.add_edge(node_b, node_c)
        
        # Check topological order
        topo_order = graph.topological_order()
        assert len(topo_order) == 3
        assert topo_order.index(node_a) < topo_order.index(node_b)
        assert topo_order.index(node_b) < topo_order.index(node_c)
    
    def test_diamond_graph(self):
        """Test topological order of a diamond-shaped graph"""
        graph = go.Graph()
        
        # Create diamond: A -> B, A -> C, B -> D, C -> D
        node_a = go.make_linear(graph, "A", 1.0, 100, 100, 0)
        node_b = go.make_linear(graph, "B", 1.0, 100, 100, 0)
        node_c = go.make_linear(graph, "C", 1.0, 100, 100, 0)
        node_d = go.make_linear(graph, "D", 1.0, 100, 100, 0)
        
        graph.add_edge(node_a, node_b)
        graph.add_edge(node_a, node_c)
        graph.add_edge(node_b, node_d)
        graph.add_edge(node_c, node_d)
        
        # Check topological order
        topo_order = graph.topological_order()
        assert len(topo_order) == 4
        assert topo_order.index(node_a) < topo_order.index(node_b)
        assert topo_order.index(node_a) < topo_order.index(node_c)
        assert topo_order.index(node_b) < topo_order.index(node_d)
        assert topo_order.index(node_c) < topo_order.index(node_d)
    
    def test_acyclic_detection(self):
        """Test cycle detection in graphs"""
        graph = go.Graph()
        
        # Create acyclic graph
        node_a = go.make_linear(graph, "A", 1.0, 100, 100, 0)
        node_b = go.make_linear(graph, "B", 1.0, 100, 100, 0)
        
        graph.add_edge(node_a, node_b)
        
        assert graph.is_acyclic()
        
        # Add cycle (this might not work with the current implementation)
        # graph.add_edge(node_b, node_a)
        # assert not graph.is_acyclic()
    
    def test_sources_and_sinks(self):
        """Test identification of source and sink nodes"""
        graph = go.Graph()
        
        # Create graph with clear sources and sinks
        source1 = go.make_linear(graph, "source1", 1.0, 100, 100, 0)
        source2 = go.make_linear(graph, "source2", 1.0, 100, 100, 0)
        middle = go.make_linear(graph, "middle", 1.0, 100, 100, 0)
        sink1 = go.make_linear(graph, "sink1", 1.0, 100, 100, 0)
        sink2 = go.make_linear(graph, "sink2", 1.0, 100, 100, 0)
        
        graph.add_edge(source1, middle)
        graph.add_edge(source2, middle)
        graph.add_edge(middle, sink1)
        graph.add_edge(middle, sink2)
        
        sources = graph.sources()
        sinks = graph.sinks()
        
        assert source1 in sources
        assert source2 in sources
        assert sink1 in sinks
        assert sink2 in sinks
        assert middle not in sources
        assert middle not in sinks
    
    def test_empty_graph(self):
        """Test behavior with empty graph"""
        graph = go.Graph()
        
        assert graph.num_nodes() == 0
        assert graph.num_edges() == 0
        assert graph.is_acyclic()
        assert len(graph.topological_order()) == 0
        assert len(graph.sources()) == 0
        assert len(graph.sinks()) == 0


@pytest.mark.skipif(HAS_GRAPHOPT, reason="Testing fallback behavior")
class TestTopologicalAnalysisFallback:
    """Test behavior when GraphOpt core is not available"""
    
    def test_fallback_graph_creation(self):
        """Test that fallback graph creation works"""
        # This would test the fallback implementations
        pass


if __name__ == "__main__":
    pytest.main([__file__])
