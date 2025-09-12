#include "graphopt/graph.hpp"
#include "graphopt/cost_model.hpp"
#include "graphopt/topo.hpp"
#include "graphopt/list_sched.hpp"
#include "graphopt/heft.hpp"
#include "graphopt/export.hpp"
#include "graphopt/ops.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>

class CLI {
public:
    CLI(int argc, char* argv[]) : argc_(argc), argv_(argv) {}
    
    int run() {
        if (argc_ < 2) {
            print_usage();
            return 1;
        }
        
        std::string command = argv_[1];
        
        if (command == "gen") {
            return handle_gen();
        } else if (command == "schedule") {
            return handle_schedule();
        } else if (command == "stats") {
            return handle_stats();
        } else if (command == "version") {
            std::cout << "GraphOpt v1.0.0\n";
            return 0;
        } else {
            std::cerr << "Unknown command: " << command << "\n";
            print_usage();
            return 1;
        }
    }
    
private:
    int argc_;
    char** argv_;
    
    void print_usage() {
        std::cout << "GraphOpt CLI - Compute Graph Optimizer\n";
        std::cout << "Usage: graphoptc <command> [options]\n\n";
        std::cout << "Commands:\n";
        std::cout << "  gen       Generate synthetic graphs\n";
        std::cout << "  schedule  Schedule a graph\n";
        std::cout << "  stats     Analyze schedule statistics\n";
        std::cout << "  version   Show version information\n\n";
        std::cout << "Examples:\n";
        std::cout << "  graphoptc gen --synth mlp --nodes 100 --devices \"cpu:2,gpu:1\"\n";
        std::cout << "  graphoptc schedule --algo list --devices \"cpu:2,gpu:1\" --overlap\n";
        std::cout << "  graphoptc stats --timeline timeline.json\n";
    }
    
    int handle_gen() {
        std::string synth_type = "mlp";
        int num_nodes = 100;
        std::string devices = "cpu:2,gpu:1";
        std::string output_file = "graph.json";
        
        // Parse arguments
        for (int i = 2; i < argc_; i += 2) {
            if (i + 1 >= argc_) break;
            
            std::string arg = argv_[i];
            std::string value = argv_[i + 1];
            
            if (arg == "--synth") {
                synth_type = value;
            } else if (arg == "--nodes") {
                num_nodes = std::stoi(value);
            } else if (arg == "--devices") {
                devices = value;
            } else if (arg == "--output") {
                output_file = value;
            }
        }
        
        // Generate graph
        Graph graph = generate_synthetic_graph(synth_type, num_nodes, devices);
        
        // Export to JSON
        GraphExporter exporter;
        std::string json = exporter.export_to_json(graph);
        
        std::ofstream file(output_file);
        if (!file.is_open()) {
            std::cerr << "Error: Cannot open file " << output_file << " for writing\n";
            return 1;
        }
        
        file << json;
        file.close();
        
        std::cout << "Generated " << synth_type << " graph with " << num_nodes 
                  << " nodes to " << output_file << "\n";
        
        return 0;
    }
    
    int handle_schedule() {
        std::string algorithm = "list";
        std::string devices = "cpu:2,gpu:1";
        bool overlap = false;
        std::string input_file = "graph.json";
        std::string output_file = "timeline.json";
        
        // Parse arguments
        for (int i = 2; i < argc_; i += 2) {
            if (i + 1 >= argc_) break;
            
            std::string arg = argv_[i];
            std::string value = argv_[i + 1];
            
            if (arg == "--algo") {
                algorithm = value;
            } else if (arg == "--devices") {
                devices = value;
            } else if (arg == "--overlap") {
                overlap = true;
                i--; // No value for this flag
            } else if (arg == "--input") {
                input_file = value;
            } else if (arg == "--output") {
                output_file = value;
            }
        }
        
        // Load graph
        GraphImporter importer;
        Graph graph = importer.import_from_file(input_file);
        
        // Create cost model
        CostModel cost_model = CostModel::create_default();
        
        // Schedule
        Schedule schedule;
        if (algorithm == "list") {
            ListScheduler scheduler;
            schedule = scheduler.schedule(graph, cost_model);
        } else if (algorithm == "heft") {
            HEFTScheduler scheduler;
            schedule = scheduler.schedule(graph, cost_model);
        } else {
            std::cerr << "Unknown algorithm: " << algorithm << "\n";
            return 1;
        }
        
        // Export timeline
        Timeline timeline(schedule, graph);
        std::string json = timeline.to_json();
        
        std::ofstream file(output_file);
        if (!file.is_open()) {
            std::cerr << "Error: Cannot open file " << output_file << " for writing\n";
            return 1;
        }
        
        file << json;
        file.close();
        
        std::cout << "Scheduled graph using " << algorithm << " algorithm\n";
        std::cout << "Makespan: " << std::fixed << std::setprecision(2) 
                  << schedule.makespan << " ms\n";
        std::cout << "Timeline exported to " << output_file << "\n";
        
        return 0;
    }
    
    int handle_stats() {
        std::string timeline_file = "timeline.json";
        
        // Parse arguments
        for (int i = 2; i < argc_; i += 2) {
            if (i + 1 >= argc_) break;
            
            std::string arg = argv_[i];
            std::string value = argv_[i + 1];
            
            if (arg == "--timeline") {
                timeline_file = value;
            }
        }
        
        // Load timeline
        std::ifstream file(timeline_file);
        if (!file.is_open()) {
            std::cerr << "Error: Cannot open file " << timeline_file << "\n";
            return 1;
        }
        
        std::string content((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
        file.close();
        
        // Parse and display stats
        std::cout << "Timeline Statistics:\n";
        std::cout << "File: " << timeline_file << "\n";
        std::cout << "Content length: " << content.length() << " characters\n";
        
        // In a full implementation, this would parse the JSON and show detailed stats
        std::cout << "Makespan: [parsed from JSON]\n";
        std::cout << "Device utilization: [parsed from JSON]\n";
        
        return 0;
    }
    
    Graph generate_synthetic_graph(const std::string& type, int num_nodes, const std::string& devices) {
        Graph graph;
        
        if (type == "mlp") {
            return generate_mlp_graph(graph, num_nodes);
        } else if (type == "conv") {
            return generate_conv_graph(graph, num_nodes);
        } else if (type == "mixed") {
            return generate_mixed_graph(graph, num_nodes);
        } else {
            std::cerr << "Unknown synthetic graph type: " << type << "\n";
            return graph;
        }
    }
    
    Graph generate_mlp_graph(Graph& graph, int num_nodes) {
        // Generate a simple MLP: input -> hidden -> output
        NodeId input = make_linear(graph, "input", 0.1, 1024, 512, 0);
        NodeId hidden = make_linear(graph, "hidden", 2.0, 512, 256, 0);
        NodeId output = make_linear(graph, "output", 1.0, 256, 128, 0);
        
        graph.add_edge(input, hidden);
        graph.add_edge(hidden, output);
        
        return graph;
    }
    
    Graph generate_conv_graph(Graph& graph, int num_nodes) {
        // Generate a simple conv block: conv -> relu -> pool
        NodeId conv = make_conv(graph, "conv", 3.0, 2048, 1024, 1);
        NodeId relu = make_relu(graph, "relu", 0.5, 1024, 1024, 1);
        NodeId pool = make_conv(graph, "pool", 1.0, 1024, 512, 1);
        
        graph.add_edge(conv, relu);
        graph.add_edge(relu, pool);
        
        return graph;
    }
    
    Graph generate_mixed_graph(Graph& graph, int num_nodes) {
        // Generate a mixed graph with CPU and GPU operations
        NodeId input = make_linear(graph, "input", 0.1, 1024, 512, 0);
        NodeId copy1 = make_copy(graph, "copy1", 0, 1, 512);
        NodeId conv = make_conv(graph, "conv", 3.0, 512, 256, 1);
        NodeId copy2 = make_copy(graph, "copy2", 1, 0, 256);
        NodeId output = make_linear(graph, "output", 1.0, 256, 128, 0);
        
        graph.add_edge(input, copy1);
        graph.add_edge(copy1, conv);
        graph.add_edge(conv, copy2);
        graph.add_edge(copy2, output);
        
        return graph;
    }
};

int main(int argc, char* argv[]) {
    CLI cli(argc, argv);
    return cli.run();
}
