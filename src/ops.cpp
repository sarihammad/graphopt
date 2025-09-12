#include "graphopt/ops.hpp"
#include "graphopt/graph.hpp"

namespace graphopt {

NodeId make_linear(Graph& g, const std::string& name, 
                   double cost, size_t bytes_in, 
                   size_t bytes_out, int device) {
    Attrs attrs(cost, bytes_in, bytes_out, device);
    return g.add_node(name, attrs);
}

NodeId make_conv(Graph& g, const std::string& name,
                 double cost, size_t bytes_in,
                 size_t bytes_out, int device) {
    Attrs attrs(cost, bytes_in, bytes_out, device);
    return g.add_node(name, attrs);
}

NodeId make_gelu(Graph& g, const std::string& name,
                 double cost, size_t bytes_in,
                 size_t bytes_out, int device) {
    Attrs attrs(cost, bytes_in, bytes_out, device);
    return g.add_node(name, attrs);
}

NodeId make_relu(Graph& g, const std::string& name,
                 double cost, size_t bytes_in,
                 size_t bytes_out, int device) {
    Attrs attrs(cost, bytes_in, bytes_out, device);
    return g.add_node(name, attrs);
}

NodeId make_add(Graph& g, const std::string& name,
                double cost, size_t bytes_in,
                size_t bytes_out, int device) {
    Attrs attrs(cost, bytes_in, bytes_out, device);
    return g.add_node(name, attrs);
}

NodeId make_copy(Graph& g, const std::string& name,
                 int device_from, int device_to,
                 size_t bytes) {
    // Copy operation has zero compute cost but transfer cost
    Attrs attrs(0.0, bytes, bytes, device_to);
    return g.add_node(name, attrs);
}

NodeId make_batch_norm(Graph& g, const std::string& name,
                       double cost, size_t bytes_in,
                       size_t bytes_out, int device) {
    Attrs attrs(cost, bytes_in, bytes_out, device);
    return g.add_node(name, attrs);
}

NodeId make_dropout(Graph& g, const std::string& name,
                    double cost, size_t bytes_in,
                    size_t bytes_out, int device) {
    Attrs attrs(cost, bytes_in, bytes_out, device);
    return g.add_node(name, attrs);
}

NodeId make_attention(Graph& g, const std::string& name,
                      double cost, size_t bytes_in,
                      size_t bytes_out, int device) {
    Attrs attrs(cost, bytes_in, bytes_out, device);
    return g.add_node(name, attrs);
}

NodeId make_layer_norm(Graph& g, const std::string& name,
                       double cost, size_t bytes_in,
                       size_t bytes_out, int device) {
    Attrs attrs(cost, bytes_in, bytes_out, device);
    return g.add_node(name, attrs);
}

} // namespace graphopt
