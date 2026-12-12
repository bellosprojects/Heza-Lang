#pragma once
#include <pybind11/pybind11.h>

void bind_plotting_2d     (pybind11::module_&);
void bind_plotting_scatter(pybind11::module_&);
void bind_plotting_matrix (pybind11::module_&);
void bind_plotting_vector (pybind11::module_&);
void bind_plotting_network(pybind11::module_&);
void bind_plotting_3d     (pybind11::module_&);
void bind_plotting_controls(pybind11::module_&);