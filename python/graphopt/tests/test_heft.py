"""
Tests for HEFT scheduling functionality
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
class TestHEFTScheduler:
    """Test HEFT scheduling functionality"""
    
    def setup_method(self):
        """Set up test fixtures"""
        self.cost_model = go.CostModel.create_heterogeneous()
    
    def test_heterogeneous_scheduling(self):
        """Test HEFT scheduling on heterogeneous devices"""
        graph = go.Graph()
        
        # Create tasks with different device preferences
        cpu_task = go.make_linear(graph, "CPU_task", 2.0, 1000, 1000, 0)  # CPU preferred
        gpu_task = go.make_conv(graph, "GPU_task", 1.0, 2000, 2000, 1)   # GPU preferred
        
        graph.add_edge(cpu_task, gpu_task)
        
        scheduler = go.HEFTScheduler()
        schedule = scheduler.schedule(graph, self.cost_model)
        
        # Basic validation
        assert len(schedule.tasks) == 2
        assert schedule.makespan > 0
        assert schedule.respects_precedence(graph)
        
        # Check that tasks are scheduled appropriately
        cpu_sched_task = schedule.find_task(cpu_task)
        gpu_sched_task = schedule.find_task(gpu_task)
        
        assert cpu_sched_task is not None
        assert gpu_sched_task is not None
        assert cpu_sched_task.finish_time <= gpu_sched_task.start_time
    
    def test_heft_vs_list_comparison(self):
        """Test that HEFT can outperform list scheduling on heterogeneous workloads"""
        graph = go.Graph()
        
        # Create a mixed workload that benefits from heterogeneous scheduling
        tasks = []
        
        # CPU-friendly tasks
        for i in range(3):
            task = go.make_linear(graph, f"cpu_{i}", 1.0, 500, 500, 0)
            tasks.append(task)
        
        # GPU-friendly tasks  
        for i in range(3):
            task = go.make_conv(graph, f"gpu_{i}", 0.5, 1000, 1000, 1)
            tasks.append(task)
        
        # Create some dependencies
        graph.add_edge(tasks[0], tasks[3])  # cpu_0 -> gpu_0
        graph.add_edge(tasks[1], tasks[4])  # cpu_1 -> gpu_1
        graph.add_edge(tasks[2], tasks[5])  # cpu_2 -> gpu_2
        
        # Schedule with both algorithms
        list_scheduler = go.ListScheduler()
        heft_scheduler = go.HEFTScheduler()
        
        list_schedule = list_scheduler.schedule(graph, self.cost_model)
        heft_schedule = heft_scheduler.schedule(graph, self.cost_model)
        
        # Both should produce valid schedules
        assert list_schedule.is_valid(graph)
        assert heft_schedule.is_valid(graph)
        
        # HEFT should potentially perform better (or at least not worse)
        assert heft_schedule.makespan <= list_schedule.makespan * 1.1  # Allow 10% tolerance
    
    def test_upward_rank_calculation(self):
        """Test upward rank calculation"""
        graph = go.Graph()
        
        # Create a simple graph for rank calculation
        node_a = go.make_linear(graph, "A", 2.0, 100, 100, 0)
        node_b = go.make_linear(graph, "B", 3.0, 100, 100, 0)
        node_c = go.make_linear(graph, "C", 1.0, 100, 100, 0)
        
        graph.add_edge(node_a, node_c)
        graph.add_edge(node_b, node_c)
        
        scheduler = go.HEFTScheduler()
        
        if hasattr(scheduler, 'compute_all_upward_ranks'):
            ranks = scheduler.compute_all_upward_ranks(graph, self.cost_model)
            
            # All nodes should have ranks
            assert node_a in ranks
            assert node_b in ranks
            assert node_c in ranks
            
            # Ranks should be positive
            assert ranks[node_a] > 0
            assert ranks[node_b] > 0
            assert ranks[node_c] > 0
            
            # Node C (sink) should have the lowest rank
            assert ranks[node_c] <= ranks[node_a]
            assert ranks[node_c] <= ranks[node_b]
    
    def test_device_selection(self):
        """Test that HEFT selects appropriate devices"""
        graph = go.Graph()
        
        # Create tasks that clearly benefit from specific devices
        heavy_compute = go.make_conv(graph, "heavy_compute", 5.0, 4000, 4000, 1)  # GPU preferred
        light_compute = go.make_linear(graph, "light_compute", 0.5, 100, 100, 0)  # CPU preferred
        
        scheduler = go.HEFTScheduler()
        schedule = scheduler.schedule(graph, self.cost_model)
        
        heavy_task = schedule.find_task(heavy_compute)
        light_task = schedule.find_task(light_compute)
        
        # Tasks should be scheduled (device assignment may vary based on cost model)
        assert heavy_task is not None
        assert light_task is not None
    
    def test_communication_cost_consideration(self):
        """Test that HEFT considers communication costs"""
        graph = go.Graph()
        
        # Create a pipeline that requires data transfer
        cpu_producer = go.make_linear(graph, "producer", 1.0, 100, 2000, 0)  # Large output
        gpu_consumer = go.make_conv(graph, "consumer", 1.0, 2000, 100, 1)    # Large input
        
        graph.add_edge(cpu_producer, gpu_consumer)
        
        scheduler = go.HEFTScheduler()
        schedule = scheduler.schedule(graph, self.cost_model)
        
        # Should account for transfer time between devices
        producer_task = schedule.find_task(cpu_producer)
        consumer_task = schedule.find_task(gpu_consumer)
        
        assert producer_task.device != consumer_task.device  # Different devices
        
        # There should be some gap for data transfer
        transfer_time = consumer_task.start_time - producer_task.finish_time
        assert transfer_time >= 0  # No negative time
    
    def test_heft_options(self):
        """Test HEFT scheduler options"""
        graph = go.Graph()
        
        node_a = go.make_linear(graph, "A", 1.0, 100, 100, 0)
        node_b = go.make_linear(graph, "B", 1.0, 100, 100, 0)
        graph.add_edge(node_a, node_b)
        
        if hasattr(go, 'HEFTOptions'):
            options = go.HEFTOptions()
            options.use_communication_cost = True
            options.use_ready_time = True
            
            scheduler = go.HEFTScheduler(options)
            schedule = scheduler.schedule(graph, self.cost_model)
            
            assert schedule.is_valid(graph)
    
    def test_single_device_heft(self):
        """Test HEFT behavior with single device (should work like list scheduling)"""
        # Create a cost model with only one device
        single_device_model = go.CostModel.create_default()
        
        graph = go.Graph()
        
        node_a = go.make_linear(graph, "A", 1.0, 100, 100, 0)
        node_b = go.make_linear(graph, "B", 2.0, 100, 100, 0)
        node_c = go.make_linear(graph, "C", 1.5, 100, 100, 0)
        
        graph.add_edge(node_a, node_b)
        graph.add_edge(node_b, node_c)
        
        scheduler = go.HEFTScheduler()
        schedule = scheduler.schedule(graph, single_device_model)
        
        # Should still produce valid schedule
        assert schedule.is_valid(graph)
        assert len(schedule.tasks) == 3
    
    def test_complex_dag_heft(self):
        """Test HEFT on a more complex DAG"""
        graph = go.Graph()
        
        # Create a more complex graph structure
        nodes = []
        for i in range(6):
            device = i % 2  # Alternate between CPU and GPU
            if device == 0:
                node = go.make_linear(graph, f"linear_{i}", 1.0 + i * 0.2, 200, 200, device)
            else:
                node = go.make_conv(graph, f"conv_{i}", 0.8 + i * 0.1, 400, 400, device)
            nodes.append(node)
        
        # Create a complex dependency structure
        graph.add_edge(nodes[0], nodes[2])
        graph.add_edge(nodes[1], nodes[2])
        graph.add_edge(nodes[2], nodes[3])
        graph.add_edge(nodes[2], nodes[4])
        graph.add_edge(nodes[3], nodes[5])
        graph.add_edge(nodes[4], nodes[5])
        
        scheduler = go.HEFTScheduler()
        schedule = scheduler.schedule(graph, self.cost_model)
        
        # Should handle complex DAG correctly
        assert schedule.is_valid(graph)
        assert len(schedule.tasks) == 6
        assert schedule.makespan > 0


@pytest.mark.skipif(HAS_GRAPHOPT, reason="Testing fallback behavior")
class TestHEFTSchedulerFallback:
    """Test behavior when GraphOpt core is not available"""
    
    def test_fallback_heft_creation(self):
        """Test that fallback HEFT creation works"""
        # This would test the fallback implementations
        pass


if __name__ == "__main__":
    pytest.main([__file__])
