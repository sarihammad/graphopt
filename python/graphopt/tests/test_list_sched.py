"""
Tests for list scheduling functionality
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
class TestListScheduler:
    """Test list scheduling functionality"""
    
    def setup_method(self):
        """Set up test fixtures"""
        self.cost_model = go.CostModel.create_default()
    
    def test_simple_chain_scheduling(self):
        """Test scheduling of a simple chain graph"""
        graph = go.Graph()
        
        # Create a simple chain with different costs
        node_a = go.make_linear(graph, "A", 1.0, 100, 100, 0)
        node_b = go.make_linear(graph, "B", 2.0, 100, 100, 0) 
        node_c = go.make_linear(graph, "C", 1.5, 100, 100, 0)
        
        graph.add_edge(node_a, node_b)
        graph.add_edge(node_b, node_c)
        
        scheduler = go.ListScheduler()
        schedule = scheduler.schedule(graph, self.cost_model)
        
        # Basic validation
        assert len(schedule.tasks) == 3
        assert schedule.makespan > 0
        
        # Check precedence constraints
        assert schedule.respects_precedence(graph)
        
        # Find tasks by node ID
        task_a = schedule.find_task(node_a)
        task_b = schedule.find_task(node_b)
        task_c = schedule.find_task(node_c)
        
        assert task_a is not None
        assert task_b is not None
        assert task_c is not None
        
        # Check ordering
        assert task_a.finish_time <= task_b.start_time
        assert task_b.finish_time <= task_c.start_time
    
    def test_parallel_scheduling(self):
        """Test scheduling of a graph with parallelizable tasks"""
        graph = go.Graph()
        
        # Create diamond graph: A -> B, A -> C, B -> D, C -> D
        node_a = go.make_linear(graph, "A", 1.0, 100, 100, 0)
        node_b = go.make_linear(graph, "B", 1.0, 100, 100, 0)
        node_c = go.make_linear(graph, "C", 1.0, 100, 100, 0)
        node_d = go.make_linear(graph, "D", 1.0, 100, 100, 0)
        
        graph.add_edge(node_a, node_b)
        graph.add_edge(node_a, node_c)
        graph.add_edge(node_b, node_d)
        graph.add_edge(node_c, node_d)
        
        scheduler = go.ListScheduler()
        schedule = scheduler.schedule(graph, self.cost_model)
        
        # B and C should be able to run in parallel after A
        task_a = schedule.find_task(node_a)
        task_b = schedule.find_task(node_b)
        task_c = schedule.find_task(node_c)
        task_d = schedule.find_task(node_d)
        
        assert task_a.finish_time <= task_b.start_time
        assert task_a.finish_time <= task_c.start_time
        assert task_b.finish_time <= task_d.start_time
        assert task_c.finish_time <= task_d.start_time
        
        # Makespan should be less than sequential execution
        sequential_time = sum(task.duration() for task in schedule.tasks)
        assert schedule.makespan < sequential_time
    
    def test_device_utilization(self):
        """Test device utilization calculation"""
        graph = go.Graph()
        
        # Create tasks on different devices
        node_cpu = go.make_linear(graph, "CPU", 2.0, 100, 100, 0)
        node_gpu = go.make_conv(graph, "GPU", 1.0, 100, 100, 1)
        
        graph.add_edge(node_cpu, node_gpu)
        
        scheduler = go.ListScheduler()
        schedule = scheduler.schedule(graph, self.cost_model)
        
        utilization = schedule.device_utilization()
        
        # Should have utilization for both devices
        assert 0 in utilization
        assert 1 in utilization
        assert 0 <= utilization[0] <= 1
        assert 0 <= utilization[1] <= 1
    
    def test_schedule_validation(self):
        """Test schedule validation"""
        graph = go.Graph()
        
        node_a = go.make_linear(graph, "A", 1.0, 100, 100, 0)
        node_b = go.make_linear(graph, "B", 1.0, 100, 100, 0)
        graph.add_edge(node_a, node_b)
        
        scheduler = go.ListScheduler()
        schedule = scheduler.schedule(graph, self.cost_model)
        
        # Schedule should be valid
        assert schedule.is_valid(graph)
        assert schedule.respects_precedence(graph)
    
    def test_different_priority_modes(self):
        """Test different priority modes"""
        graph = go.Graph()
        
        # Create a more complex graph
        nodes = []
        for i in range(5):
            node = go.make_linear(graph, f"node_{i}", 1.0 + i * 0.5, 100, 100, 0)
            nodes.append(node)
        
        # Create some dependencies
        graph.add_edge(nodes[0], nodes[2])
        graph.add_edge(nodes[1], nodes[2])
        graph.add_edge(nodes[2], nodes[3])
        graph.add_edge(nodes[2], nodes[4])
        
        # Test with different priority modes
        if hasattr(go, 'ListSchedulerOptions') and hasattr(go, 'PriorityMode'):
            options = go.ListSchedulerOptions()
            
            # Critical path priority
            options.priority_mode = go.PriorityMode.CRITICAL_PATH
            scheduler_cp = go.ListScheduler(options)
            schedule_cp = scheduler_cp.schedule(graph, self.cost_model)
            
            # Level priority
            options.priority_mode = go.PriorityMode.LEVEL
            scheduler_level = go.ListScheduler(options)
            schedule_level = scheduler_level.schedule(graph, self.cost_model)
            
            # Both schedules should be valid
            assert schedule_cp.is_valid(graph)
            assert schedule_level.is_valid(graph)
    
    def test_empty_graph_scheduling(self):
        """Test scheduling of empty graph"""
        graph = go.Graph()
        
        scheduler = go.ListScheduler()
        schedule = scheduler.schedule(graph, self.cost_model)
        
        assert len(schedule.tasks) == 0
        assert schedule.makespan == 0
    
    def test_single_node_scheduling(self):
        """Test scheduling of single node"""
        graph = go.Graph()
        
        node = go.make_linear(graph, "single", 2.0, 100, 100, 0)
        
        scheduler = go.ListScheduler()
        schedule = scheduler.schedule(graph, self.cost_model)
        
        assert len(schedule.tasks) == 1
        assert schedule.makespan > 0
        
        task = schedule.find_task(node)
        assert task is not None
        assert task.start_time == 0  # Should start immediately
        assert task.duration() > 0


@pytest.mark.skipif(HAS_GRAPHOPT, reason="Testing fallback behavior")
class TestListSchedulerFallback:
    """Test behavior when GraphOpt core is not available"""
    
    def test_fallback_scheduler_creation(self):
        """Test that fallback scheduler creation works"""
        # This would test the fallback implementations
        pass


if __name__ == "__main__":
    pytest.main([__file__])
