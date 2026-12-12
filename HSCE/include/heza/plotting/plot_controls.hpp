#pragma once

#include <heza/core/core.hpp>
#include <heza/plotting/graph.hpp>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <memory>
#include <string>
#include <vector>

namespace heza::plotting {

enum class ControlType { Slider, SliderInt, Check, Combo };

struct ControlSpec {
    ControlType type;
    std::string var_name;
    std::string label;

    // Slider
    double min_val = 0.0;
    double max_val = 1.0;
    double current_val = 0.0;

    // SliderInt
    int current_int = 0;

    // Check
    bool current_bool = false;

    // Combo
    std::vector<std::string> options;
    int current_combo = 0;

    // Estado transitorio (por frame)
    bool changed = false;
};

class ControlList {
    std::vector<ControlSpec> items_;
public:
    ControlList() = default;
    explicit ControlList(std::vector<ControlSpec> items) : items_(std::move(items)) {}
    std::vector<ControlSpec>& items() { return items_; }
    const std::vector<ControlSpec>& items() const { return items_; }
    size_t size() const { return items_.size(); }
    bool empty() const { return items_.empty(); }
};

using ControlListPtr = std::shared_ptr<ControlList>;

heza::core::ArithmeticExprPtr reduce_with_controls(
    const heza::core::ArithmeticExprPtr& expr,
    const std::vector<ControlSpec>& controls);

bool draw_controls_panel(std::vector<ControlSpec>& controls);


void bind_plotting_controls(pybind11::module_& m);
}  // namespace heza::plotting
