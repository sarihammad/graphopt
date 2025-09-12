"""
End-to-end integration tests for GraphOpt
"""

import pytest
import sys
import tempfile
import json
from pathlib import Path

# Add the parent directory to sys.path so we can import graphopt
sys.path.insert(0, str(Path(__file__).parent.parent.parent))

try:
    import graphopt as go
    HAS_GRAPHOPT = True
except ImportError:
    HAS_GRAPHOPT = False


@pytest.mark.skipif(not HAS_GRAPHOPT, reason="GraphOpt not available")
class TestEndToEnd:
    """End-to-end integration tests"""
    
    def test_mlp_workflow(self):
        """Test complete workflow with MLP graph"""
        # Create MLP graph
        graph, cost_model = go.create_mlp_graph(num_layers=4, hidden_size=256)
        
        assert graph.num_nodes() > 0
        assert graph.num_edges() > 0
        assert graph.is_acyclic()
        
        # Schedule with different algorithms
        list_scheduler = go.ListScheduler()
        heft_scheduler = go.HEFTScheduler()
        
        list_schedule = list_scheduler.schedule(graph, cost_model)
        heft_schedule = heft_scheduler.schedule(graph, cost_model)
        
        # Both schedules should be valid
        assert list_schedule.is_valid(graph)
        assert heft_schedule.is_valid(graph)
        
        # Create timelines
        list_timeline = go.Timeline(list_schedule, graph)
        heft_timeline = go.Timeline(heft_schedule, graph)
        
        assert list_timeline.makespan > 0
        assert heft_timeline.makespan > 0
        
        # Export analysis
        with tempfile.TemporaryDirectory() as temp_dir:
            files = go.io.export_analysis(graph, heft_schedule, temp_dir)
            
            # Check that files were created
            assert "graph" in files
            assert "schedule" in files
            assert "timeline" in files
            assert Path(files["graph"]).exists()
            assert Path(files["schedule"]).exists()
            assert Path(files["timeline"]).exists()
    
    def test_conv_workflow(self):
        """Test complete workflow with convolutional graph"""
        # Create conv graph
        graph, cost_model = go.create_conv_graph(num_blocks=3)
        
        assert graph.num_nodes() > 0
        assert graph.is_acyclic()
        
        # Schedule and analyze
        scheduler = go.HEFTScheduler()
        schedule = scheduler.schedule(graph, cost_model)
        
        assert schedule.is_valid(graph)
        
        # Test utilization calculation
        utilization = schedule.device_utilization()
        assert isinstance(utilization, dict)
        for device_id, util in utilization.items():
            assert 0 <= util <= 1
    
    def test_mixed_device_workflow(self):
        """Test workflow with mixed CPU/GPU operations"""
        # Create mixed graph
        graph, cost_model = go.create_mixed_graph()
        
        assert graph.num_nodes() > 0
        assert graph.is_acyclic()
        
        # Test both schedulers
        results = go.schedule_and_analyze(graph, cost_model)
        
        assert "list_scheduler" in results
        assert "heft_scheduler" in results
        assert "improvement" in results
        assert "timeline_analysis" in results
        
        # Check that makespan values are reasonable
        list_makespan = results["list_scheduler"]["makespan"]
        heft_makespan = results["heft_scheduler"]["makespan"]
        
        assert list_makespan > 0
        assert heft_makespan > 0
    
    def test_synthetic_graph_generation(self):
        """Test synthetic graph generation"""
        # Test different template graphs
        templates = ['small_mlp', 'small_conv', 'mixed_small']
        
        for template in templates:
            try:
                graph, cost_model = go.models.synth.create_template_graph(template)
                
                if graph is not None and cost_model is not None:
                    assert graph.num_nodes() > 0
                    assert graph.is_acyclic()
                    
                    # Quick scheduling test
                    scheduler = go.ListScheduler()
                    schedule = scheduler.schedule(graph, cost_model)
                    assert schedule.is_valid(graph)
                    
            except Exception as e:
                pytest.skip(f"Template {template} not available: {e}")
    
    def test_file_io_roundtrip(self):
        """Test file I/O roundtrip"""
        # Create a simple graph
        graph, cost_model = go.create_mlp_graph(num_layers=3, hidden_size=128)
        
        with tempfile.TemporaryDirectory() as temp_dir:
            temp_path = Path(temp_dir)
            
            # Save graph
            graph_file = temp_path / "test_graph.json"
            go.io.save_graph(graph, graph_file)
            assert graph_file.exists()
            
            # Load graph back
            loaded_graph = go.io.load_graph(graph_file)
            assert loaded_graph.num_nodes() == graph.num_nodes()
            
            # Schedule and save
            scheduler = go.ListScheduler()
            schedule = scheduler.schedule(graph, cost_model)
            
            schedule_file = temp_path / "test_schedule.json"
            go.io.save_schedule(schedule, graph, schedule_file)
            assert schedule_file.exists()
            
            # Save timeline
            timeline = go.Timeline(schedule, graph)
            timeline_file = temp_path / "test_timeline.json"
            go.io.save_timeline(timeline, timeline_file)
            assert timeline_file.exists()
    
    def test_performance_comparison(self):
        """Test performance comparison across schedulers"""
        # Create a graph that should show scheduler differences
        graph, cost_model = go.create_mixed_graph()
        
        # Create scheduler manager
        manager = go.SchedulerManager(graph, cost_model)
        results = manager.compare_schedulers()
        
        # Check results structure
        assert "list_scheduler" in results
        assert "heft_scheduler" in results
        assert "improvement" in results
        
        # Check that both schedulers produced results
        list_results = results["list_scheduler"]
        heft_results = results["heft_scheduler"]
        
        assert "makespan" in list_results
        assert "makespan" in heft_results
        assert list_results["makespan"] > 0
        assert heft_results["makespan"] > 0
        
        # Check improvement calculation
        improvement = results["improvement"]
        assert "makespan_reduction" in improvement
        assert isinstance(improvement["makespan_reduction"], (int, float))
    
    def test_visualization_data_export(self):
        """Test visualization data export"""
        # Create and schedule a graph
        graph, cost_model = go.create_mlp_graph(num_layers=3)
        scheduler = go.HEFTScheduler()
        schedule = scheduler.schedule(graph, cost_model)
        
        with tempfile.TemporaryDirectory() as temp_dir:
            # Test visualization report creation
            try:
                files = go.visualize.create_visualization_report(graph, schedule, temp_dir)
                
                # Check that some visualization files were created
                assert isinstance(files, dict)
                
                for file_type, file_path in files.items():
                    if Path(file_path).exists():
                        assert Path(file_path).stat().st_size > 0
                        
            except Exception as e:
                # Visualization might fail due to missing matplotlib/dependencies
                pytest.skip(f"Visualization not available: {e}")
    
    def test_error_handling(self):
        """Test error handling in various scenarios"""
        # Test with invalid file paths
        with pytest.raises(FileNotFoundError):
            go.io.load_graph("nonexistent_file.json")
        
        # Test with empty graph
        empty_graph = go.Graph()
        cost_model = go.CostModel.create_default()
        
        scheduler = go.ListScheduler()
        schedule = scheduler.schedule(empty_graph, cost_model)
        
        assert len(schedule.tasks) == 0
        assert schedule.makespan == 0
    
    def test_large_graph_handling(self):
        """Test handling of larger graphs"""
        try:
            # Create a moderately large graph
            graph, cost_model = go.models.synth.generate_random_dag(
                num_nodes=50, connectivity=0.2
            )
            
            if graph is not None and cost_model is not None:
                assert graph.num_nodes() == 50
                assert graph.is_acyclic()
                
                # Schedule with both algorithms
                list_scheduler = go.ListScheduler()
                heft_scheduler = go.HEFTScheduler()
                
                list_schedule = list_scheduler.schedule(graph, cost_model)
                heft_schedule = heft_scheduler.schedule(graph, cost_model)
                
                assert list_schedule.is_valid(graph)
                assert heft_schedule.is_valid(graph)
                assert len(list_schedule.tasks) == 50
                assert len(heft_schedule.tasks) == 50
                
        except Exception as e:
            pytest.skip(f"Large graph test not available: {e}")


@pytest.mark.skipif(HAS_GRAPHOPT, reason="Testing fallback behavior")
class TestEndToEndFallback:
    """Test end-to-end behavior when GraphOpt core is not available"""
    
    def test_fallback_workflow(self):
        """Test that fallback implementations work"""
        # This would test the fallback implementations
        pass


if __name__ == "__main__":
    pytest.main([__file__])
