#include "graphopt/cost_model.hpp"
#include <stdexcept>
#include <algorithm>

namespace graphopt {

void CostModel::add_device(int device_id, const DeviceSpec& spec) {
    device_specs_[device_id] = spec;
}

void CostModel::set_device_spec(int device_id, const DeviceSpec& spec) {
    device_specs_[device_id] = spec;
}

const DeviceSpec& CostModel::get_device_spec(int device_id) const {
    auto it = device_specs_.find(device_id);
    if (it == device_specs_.end()) {
        throw std::invalid_argument("Device " + std::to_string(device_id) + " not found");
    }
    return it->second;
}

void CostModel::set_transfer_bandwidth(int from_device, int to_device, double bandwidth_mbps) {
    transfer_bandwidths_[{from_device, to_device}] = bandwidth_mbps;
}

double CostModel::get_transfer_bandwidth(int from_device, int to_device) const {
    if (from_device == to_device) {
        return std::numeric_limits<double>::infinity(); // No transfer needed
    }
    
    auto it = transfer_bandwidths_.find({from_device, to_device});
    if (it != transfer_bandwidths_.end()) {
        return it->second;
    }
    return default_transfer_bandwidth_;
}

double CostModel::estimate_compute_time(const Node& node) const {
    const DeviceSpec& spec = get_device_spec(node.attrs.device);
    
    // Simple model: cost / device_flops
    // In practice, this could be more sophisticated
    double base_time = node.attrs.cost;
    double flops_factor = 1000.0 / spec.flops_per_ms; // Normalize to 1000 FLOPS baseline
    
    return base_time * flops_factor;
}

double CostModel::estimate_transfer_time(const Node& from, const Node& to) const {
    if (from.attrs.device == to.attrs.device) {
        return 0.0; // No transfer needed
    }
    
    double bandwidth = get_transfer_bandwidth(from.attrs.device, to.attrs.device);
    double transfer_size = from.attrs.bytes_out; // Use output size of source node
    
    // Convert bytes to MB and bandwidth to MB/s
    double transfer_size_mb = transfer_size / (1024.0 * 1024.0);
    return transfer_size_mb / bandwidth * 1000.0; // Convert to milliseconds
}

double CostModel::estimate_transfer_time(NodeId from_id, NodeId to_id, const Graph& graph) const {
    const Node& from = graph.get_node(from_id);
    const Node& to = graph.get_node(to_id);
    return estimate_transfer_time(from, to);
}

double CostModel::estimate_total_cost(const Node& node, const Graph& graph) const {
    double compute_time = estimate_compute_time(node);
    
    // Add transfer time from predecessors
    double max_transfer_time = 0.0;
    for (NodeId pred_id : node.in) {
        const Node& pred = graph.get_node(pred_id);
        double transfer_time = estimate_transfer_time(pred, node);
        max_transfer_time = std::max(max_transfer_time, transfer_time);
    }
    
    return compute_time + max_transfer_time;
}

CostModel CostModel::create_default() {
    CostModel model;
    
    // Default CPU device
    model.add_device(0, DeviceSpec(1000.0, 100.0, 4)); // 1000 FLOPS/ms, 100 MB/s, 4 executors
    
    // Default GPU device
    model.add_device(1, DeviceSpec(10000.0, 500.0, 2)); // 10000 FLOPS/ms, 500 MB/s, 2 executors
    
    // Default transfer bandwidths
    model.set_transfer_bandwidth(0, 1, 50.0);  // CPU to GPU: 50 MB/s
    model.set_transfer_bandwidth(1, 0, 50.0);  // GPU to CPU: 50 MB/s
    
    return model;
}

CostModel CostModel::create_heterogeneous() {
    CostModel model;
    
    // Multiple CPU cores
    model.add_device(0, DeviceSpec(800.0, 80.0, 8));   // CPU core 0
    model.add_device(1, DeviceSpec(800.0, 80.0, 8));   // CPU core 1
    
    // Multiple GPU devices
    model.add_device(2, DeviceSpec(15000.0, 800.0, 1)); // GPU 0
    model.add_device(3, DeviceSpec(15000.0, 800.0, 1)); // GPU 1
    
    // High-bandwidth interconnects
    model.set_transfer_bandwidth(0, 1, 100.0);  // CPU to CPU
    model.set_transfer_bandwidth(1, 0, 100.0);
    model.set_transfer_bandwidth(0, 2, 60.0);   // CPU to GPU
    model.set_transfer_bandwidth(2, 0, 60.0);
    model.set_transfer_bandwidth(1, 3, 60.0);
    model.set_transfer_bandwidth(3, 1, 60.0);
    model.set_transfer_bandwidth(2, 3, 200.0);  // GPU to GPU (NVLink)
    model.set_transfer_bandwidth(3, 2, 200.0);
    
    return model;
}

} // namespace graphopt
