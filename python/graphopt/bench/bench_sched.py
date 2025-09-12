"""
Python benchmarks for GraphOpt schedulers

Quick Python entry point to run scheduling benchmarks and compare performance.
"""

import time
import sys
from typing import Dict, List, Any, Tuple
from pathlib import Path

# Add the parent directory to sys.path so we can import graphopt
sys.path.insert(0, str(Path(__file__).parent.parent.parent.parent))

try:
    import graphopt as go
    HAS_GRAPHOPT = True
except ImportError:
    HAS_GRAPHOPT = False

import numpy as np
import pandas as pd


def benchmark_scheduler(scheduler, graph, cost_model, num_runs: int = 5) -> Dict[str, float]:
    """Benchmark a scheduler with timing and validation"""
    times = []
    makespans = []
    valid_schedules = 0
    
    for _ in range(num_runs):
        start_time = time.perf_counter()
        schedule = scheduler.schedule(graph, cost_model)
        end_time = time.perf_counter()
        
        times.append((end_time - start_time) * 1000)  # Convert to milliseconds
        makespans.append(schedule.makespan)
        
        if schedule.is_valid(graph):
            valid_schedules += 1
    
    return {
        'mean_time_ms': np.mean(times),
        'std_time_ms': np.std(times),
        'min_time_ms': np.min(times),
        'max_time_ms': np.max(times),
        'mean_makespan': np.mean(makespans),
        'std_makespan': np.std(makespans),
        'min_makespan': np.min(makespans),
        'max_makespan': np.max(makespans),
        'valid_schedules': valid_schedules,
        'total_runs': num_runs
    }


def create_benchmark_graphs() -> List[Tuple[str, Any, Any]]:
    """Create a set of benchmark graphs"""
    if not HAS_GRAPHOPT:
        return []
    
    graphs = []
    
    try:
        # Small MLP
        graph, cost_model = go.create_mlp_graph(num_layers=5, hidden_size=256)
        graphs.append(("Small MLP (5 layers)", graph, cost_model))
        
        # Medium MLP
        graph, cost_model = go.create_mlp_graph(num_layers=8, hidden_size=512)
        graphs.append(("Medium MLP (8 layers)", graph, cost_model))
        
        # Large MLP
        graph, cost_model = go.create_mlp_graph(num_layers=12, hidden_size=768)
        graphs.append(("Large MLP (12 layers)", graph, cost_model))
        
        # Small Conv
        graph, cost_model = go.create_conv_graph(num_blocks=4)
        graphs.append(("Small Conv (4 blocks)", graph, cost_model))
        
        # Medium Conv
        graph, cost_model = go.create_conv_graph(num_blocks=8)
        graphs.append(("Medium Conv (8 blocks)", graph, cost_model))
        
        # Mixed CPU/GPU
        graph, cost_model = go.create_mixed_graph()
        graphs.append(("Mixed CPU/GPU", graph, cost_model))
        
        # Random DAGs of different sizes
        for size in [50, 100, 200]:
            graph, cost_model = go.models.synth.generate_random_dag(
                num_nodes=size, connectivity=0.2
            )
            graphs.append((f"Random DAG ({size} nodes)", graph, cost_model))
            
    except Exception as e:
        print(f"Warning: Could not create some benchmark graphs: {e}")
    
    return graphs


def run_scheduler_comparison(graphs: List[Tuple[str, Any, Any]], num_runs: int = 3) -> pd.DataFrame:
    """Run scheduler comparison across multiple graphs"""
    if not HAS_GRAPHOPT:
        print("GraphOpt not available - cannot run benchmarks")
        return pd.DataFrame()
    
    results = []
    
    schedulers = [
        ("List", go.ListScheduler()),
        ("HEFT", go.HEFTScheduler())
    ]
    
    for graph_name, graph, cost_model in graphs:
        print(f"\nBenchmarking: {graph_name}")
        print(f"Nodes: {graph.num_nodes()}, Edges: {graph.num_edges()}")
        
        graph_results = {
            'graph_name': graph_name,
            'num_nodes': graph.num_nodes(),
            'num_edges': graph.num_edges()
        }
        
        for scheduler_name, scheduler in schedulers:
            print(f"  Running {scheduler_name} scheduler...")
            
            try:
                bench_results = benchmark_scheduler(scheduler, graph, cost_model, num_runs)
                
                # Add scheduler-specific results
                for key, value in bench_results.items():
                    graph_results[f"{scheduler_name.lower()}_{key}"] = value
                    
            except Exception as e:
                print(f"    Error with {scheduler_name}: {e}")
                # Add default values for failed runs
                for key in ['mean_time_ms', 'mean_makespan', 'valid_schedules']:
                    graph_results[f"{scheduler_name.lower()}_{key}"] = None
        
        results.append(graph_results)
    
    return pd.DataFrame(results)


def calculate_improvements(df: pd.DataFrame) -> pd.DataFrame:
    """Calculate performance improvements"""
    if df.empty:
        return df
    
    # Calculate HEFT improvements over List scheduling
    df['makespan_improvement_pct'] = (
        (df['list_mean_makespan'] - df['heft_mean_makespan']) / 
        df['list_mean_makespan'] * 100
    )
    
    df['time_overhead_pct'] = (
        (df['heft_mean_time_ms'] - df['list_mean_time_ms']) / 
        df['list_mean_time_ms'] * 100
    )
    
    return df


def print_benchmark_summary(df: pd.DataFrame):
    """Print a nice summary of benchmark results"""
    if df.empty:
        print("No benchmark results to display")
        return
    
    print("\n" + "="*80)
    print("GRAPHOPT SCHEDULER BENCHMARK RESULTS")
    print("="*80)
    
    # Summary statistics
    print(f"\nBenchmarked {len(df)} graph types")
    print(f"Total nodes across all graphs: {df['num_nodes'].sum()}")
    print(f"Total edges across all graphs: {df['num_edges'].sum()}")
    
    # Performance comparison
    print("\nSCHEDULER PERFORMANCE COMPARISON")
    print("-" * 50)
    
    for _, row in df.iterrows():
        print(f"\n{row['graph_name']}:")
        print(f"  Nodes: {row['num_nodes']}, Edges: {row['num_edges']}")
        
        if pd.notna(row['list_mean_makespan']) and pd.notna(row['heft_mean_makespan']):
            print(f"  List Scheduler:")
            print(f"    Makespan: {row['list_mean_makespan']:.2f} ms")
            print(f"    Scheduling time: {row['list_mean_time_ms']:.2f} ms")
            
            print(f"  HEFT Scheduler:")
            print(f"    Makespan: {row['heft_mean_makespan']:.2f} ms")
            print(f"    Scheduling time: {row['heft_mean_time_ms']:.2f} ms")
            
            if pd.notna(row['makespan_improvement_pct']):
                improvement = row['makespan_improvement_pct']
                if improvement > 0:
                    print(f"  ✓ HEFT improves makespan by {improvement:.1f}%")
                elif improvement < -5:  # Only show if significantly worse
                    print(f"  ⚠ HEFT makespan {abs(improvement):.1f}% worse")
                else:
                    print(f"  ≈ Similar makespan performance")
        else:
            print("  ⚠ Benchmark failed for this graph")
    
    # Overall statistics
    valid_improvements = df['makespan_improvement_pct'].dropna()
    if not valid_improvements.empty:
        print(f"\nOVERALL PERFORMANCE SUMMARY")
        print("-" * 30)
        print(f"Average makespan improvement: {valid_improvements.mean():.1f}%")
        print(f"Best improvement: {valid_improvements.max():.1f}%")
        print(f"Worst result: {valid_improvements.min():.1f}%")
        print(f"Graphs with improvement: {(valid_improvements > 0).sum()}/{len(valid_improvements)}")
        
        if valid_improvements.mean() > 0:
            print(f"\n✓ HEFT shows overall performance benefits")
        else:
            print(f"\n⚠ Mixed results - may depend on graph characteristics")


def run_scaling_benchmark(max_nodes: int = 500, step: int = 50) -> pd.DataFrame:
    """Run scaling benchmark with increasing graph sizes"""
    if not HAS_GRAPHOPT:
        return pd.DataFrame()
    
    print(f"\nRunning scaling benchmark up to {max_nodes} nodes...")
    
    results = []
    
    for num_nodes in range(step, max_nodes + 1, step):
        print(f"  Testing {num_nodes} nodes...")
        
        try:
            # Create random DAG
            graph, cost_model = go.models.synth.generate_random_dag(
                num_nodes=num_nodes, connectivity=0.15
            )
            
            if graph is None:
                continue
            
            # Benchmark both schedulers
            list_scheduler = go.ListScheduler()
            heft_scheduler = go.HEFTScheduler()
            
            list_results = benchmark_scheduler(list_scheduler, graph, cost_model, num_runs=3)
            heft_results = benchmark_scheduler(heft_scheduler, graph, cost_model, num_runs=3)
            
            results.append({
                'num_nodes': num_nodes,
                'num_edges': graph.num_edges(),
                'list_time_ms': list_results['mean_time_ms'],
                'list_makespan': list_results['mean_makespan'],
                'heft_time_ms': heft_results['mean_time_ms'],
                'heft_makespan': heft_results['mean_makespan'],
                'improvement_pct': (
                    (list_results['mean_makespan'] - heft_results['mean_makespan']) /
                    list_results['mean_makespan'] * 100
                )
            })
            
        except Exception as e:
            print(f"    Error with {num_nodes} nodes: {e}")
    
    return pd.DataFrame(results)


def main():
    """Main benchmark runner"""
    print("GraphOpt Scheduler Benchmarks")
    print("=" * 40)
    
    if not HAS_GRAPHOPT:
        print("ERROR: GraphOpt not available. Please install GraphOpt to run benchmarks.")
        return
    
    print("Creating benchmark graphs...")
    graphs = create_benchmark_graphs()
    
    if not graphs:
        print("No benchmark graphs available")
        return
    
    print(f"Created {len(graphs)} benchmark graphs")
    
    # Run main benchmark
    print("\nRunning scheduler comparison benchmark...")
    results_df = run_scheduler_comparison(graphs, num_runs=5)
    
    if not results_df.empty:
        results_df = calculate_improvements(results_df)
        print_benchmark_summary(results_df)
        
        # Save results
        results_file = Path("benchmark_results.csv")
        results_df.to_csv(results_file, index=False)
        print(f"\nResults saved to {results_file}")
    
    # Run scaling benchmark
    print("\nRunning scaling benchmark...")
    scaling_df = run_scaling_benchmark(max_nodes=300, step=50)
    
    if not scaling_df.empty:
        print("\nSCALING BENCHMARK RESULTS")
        print("-" * 30)
        for _, row in scaling_df.iterrows():
            print(f"  {row['num_nodes']:3d} nodes: "
                  f"List={row['list_makespan']:6.1f}ms, "
                  f"HEFT={row['heft_makespan']:6.1f}ms, "
                  f"Improvement={row['improvement_pct']:5.1f}%")
        
        scaling_file = Path("scaling_results.csv")
        scaling_df.to_csv(scaling_file, index=False)
        print(f"\nScaling results saved to {scaling_file}")
    
    print("\nBenchmark complete!")


if __name__ == "__main__":
    main()
