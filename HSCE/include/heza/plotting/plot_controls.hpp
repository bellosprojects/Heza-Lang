#pragma once

#include <heza/core/core.hpp>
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
    double min_val = 0.0;
    double max_val = 1.0;
    double current_val = 0.0;
    int current_int = 0;
    bool current_bool = false;
    std::vector<std::string> options;
    int current_combo = 0;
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

// Declaraciones de las factories
ControlSpec make_slider(const std::string& var_name, double min_val, double max_val,
                        double current_val, const std::string& label);
ControlSpec make_slider_int(const std::string& var_name, int min_val, int max_val,
                            int current_val, const std::string& label);
ControlSpec make_check(const std::string& var_name, bool current_val,
                       const std::string& label);
ControlSpec make_combo(const std::string& var_name, std::vector<std::string> options,
                       int current_combo, const std::string& label);
std::shared_ptr<ControlList> make_control_list(pybind11::list items);

// reduce_with_controls, draw_controls_panel
heza::core::ArithmeticExprPtr reduce_with_controls(
    const heza::core::ArithmeticExprPtr& expr,
    const std::vector<ControlSpec>& controls);

void bind_plotting_controls(pybind11::module_& m);

}  // namespace heza::plotting