#pragma once

#include "graph.hpp"
#include <vector>
#include <unordered_map>
#include <memory>

namespace graphopt {

struct DeviceSpec {
    double flops_per_ms = 1000.0;  // FLOPS per millisecond
    double memory_bandwidth = 100.0; // MB/s
    int num_executors = 1;         // Number of parallel executors
    
    DeviceSpec() = default;
    DeviceSpec(double flops, double bandwidth, int executors = 1)
        : flops_per_ms(flops), memory_bandwidth(bandwidth), num_executors(executors) {}
};

class CostModel {
public:
    CostModel() = default;
    
    // Device configuration
    void add_device(int device_id, const DeviceSpec& spec);
    void set_device_spec(int device_id, const DeviceSpec& spec);
    const DeviceSpec& get_device_spec(int device_id) const;
    
    // Transfer bandwidth between devices
    void set_transfer_bandwidth(int from_device, int to_device, double bandwidth_mbps);
    double get_transfer_bandwidth(int from_device, int to_device) const;
    
    // Cost estimation
    double estimate_compute_time(const Node& node) const;
    double estimate_transfer_time(const Node& from, const Node& to) const;
    double estimate_transfer_time(NodeId from_id, NodeId to_id, const Graph& graph) const;
    
    // Total cost for a node including transfers
    double estimate_total_cost(const Node& node, const Graph& graph) const;
    
    // Default device configurations
    static CostModel create_default();
    static CostModel create_heterogeneous();
    
private:
    std::unordered_map<int, DeviceSpec> device_specs_;
    std::unordered_map<std::pair<int, int>, double> transfer_bandwidths_;
    
    double default_transfer_bandwidth_ = 50.0; // MB/s
};

} // namespace graphopt
