#pragma once

#include <functional>
#include <string>
#include <vector>
#include <heza/core/core.hpp>

namespace heza::plotting {

void run_plot_window(
    const char* title,
    const std::function<void()>& draw_plot,
    int width = 1280, int height = 800);

void run_plot3d_window(
    const char* title,
    const std::function<void()>& draw_plot,
    int width = 1280, int height = 800);

std::vector<double> evaluate_series(
    const heza::core::ArithmeticExprPtr& expr,
    const std::string& var_name,
    const std::string& dep_var_name,
    double lim_i, double lim_s, size_t n);

void run_plot_window_free(
    const char* title,
    const std::function<void()>& draw_inside_window,
    int width = 1280, int height = 800);

void run_plot3d_window_free(
    const char* title,
    const std::function<void()>& draw_inside_window,
    int width = 1280, int height = 800);

}  // namespace heza::plotting