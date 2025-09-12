cmake_minimum_required(VERSION 3.20)

find_package(pybind11 REQUIRED)

pybind11_add_module(graphopt_core
    pybindings.cpp
)

target_link_libraries(graphopt_core
    PRIVATE
    graphopt_core
    pybind11::module
)

# Set module properties
set_target_properties(graphopt_core PROPERTIES
    CXX_VISIBILITY_PRESET "hidden"
    VISIBILITY_INLINES_HIDDEN ON
)

# Install the module
install(TARGETS graphopt_core
    DESTINATION .
)
