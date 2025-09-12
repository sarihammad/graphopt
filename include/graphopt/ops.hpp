#pragma once

#include "graph.hpp"
#include <string>

namespace graphopt {

// Convenience functions for creating common ML operations

// Linear layer: input -> linear -> output
NodeId make_linear(Graph& g, const std::string& name, 
                   double cost = 1.0, size_t bytes_in = 1024, 
                   size_t bytes_out = 1024, int device = 0);

// Convolution layer
NodeId make_conv(Graph& g, const std::string& name,
                 double cost = 2.0, size_t bytes_in = 2048,
                 size_t bytes_out = 2048, int device = 0);

// GELU activation
NodeId make_gelu(Graph& g, const std::string& name,
                 double cost = 0.5, size_t bytes_in = 1024,
                 size_t bytes_out = 1024, int device = 0);

// ReLU activation
NodeId make_relu(Graph& g, const std::string& name,
                 double cost = 0.1, size_t bytes_in = 1024,
                 size_t bytes_out = 1024, int device = 0);

// Element-wise addition
NodeId make_add(Graph& g, const std::string& name,
                double cost = 0.2, size_t bytes_in = 2048,
                size_t bytes_out = 1024, int device = 0);

// Data copy between devices
NodeId make_copy(Graph& g, const std::string& name,
                 int device_from, int device_to,
                 size_t bytes = 1024);

// Batch normalization
NodeId make_batch_norm(Graph& g, const std::string& name,
                       double cost = 0.8, size_t bytes_in = 1024,
                       size_t bytes_out = 1024, int device = 0);

// Dropout
NodeId make_dropout(Graph& g, const std::string& name,
                    double cost = 0.1, size_t bytes_in = 1024,
                    size_t bytes_out = 1024, int device = 0);

// Multi-head attention (simplified)
NodeId make_attention(Graph& g, const std::string& name,
                      double cost = 3.0, size_t bytes_in = 3072,
                      size_t bytes_out = 1024, int device = 0);

// Layer normalization
NodeId make_layer_norm(Graph& g, const std::string& name,
                       double cost = 0.3, size_t bytes_in = 1024,
                       size_t bytes_out = 1024, int device = 0);

} // namespace graphopt
