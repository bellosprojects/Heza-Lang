#include <heza/plotting/plot_controls.hpp>

#include <heza/atomic/atomic.hpp>
#include "imgui.h"

namespace py = pybind11;

namespace heza::plotting {

heza::core::ArithmeticExprPtr reduce_with_controls(
    const heza::core::ArithmeticExprPtr& expr,
    const std::vector<ControlSpec>& controls)
{
    heza::core::Substitution sub;
    for (const auto& c : controls) {
        heza::core::ExprPtr value;
        switch (c.type) {
        case ControlType::Slider:
            value = std::make_shared<heza::atomic::NumberExpr>(c.current_val);
            break;
        case ControlType::SliderInt:
            value = std::make_shared<heza::atomic::NumberExpr>((double)c.current_int);
            break;
        case ControlType::Check:
            value = std::make_shared<heza::atomic::NumberExpr>(c.current_bool ? 1.0 : 0.0);
            break;
        case ControlType::Combo:
            value = std::make_shared<heza::atomic::NumberExpr>((double)c.current_combo);
            break;
        }
        sub[c.var_name] = value;
    }
    auto reduced = expr->subs(sub);
    return std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(reduced);
}

// ─── Factories expuestas a Python ───────────────────────────────

ControlListPtr make_control_list(py::list items) {
    std::vector<ControlSpec> specs;
    specs.reserve(items.size());
    for (auto item : items) specs.push_back(item.cast<ControlSpec>());
    return std::make_shared<ControlList>(std::move(specs));
}

ControlSpec make_slider(const std::string& v, double lo, double hi,
                        double def, const std::string& lbl) {
    ControlSpec c;
    c.type = ControlType::Slider;
    c.var_name = v;
    c.min_val = lo; c.max_val = hi; c.current_val = def;
    c.label = lbl;
    return c;
}

ControlSpec make_slider_int(const std::string& v, int lo, int hi,
                             int def, const std::string& lbl) {
    ControlSpec c;
    c.type = ControlType::SliderInt;
    c.var_name = v;
    c.min_val = (double)lo; c.max_val = (double)hi; c.current_int = def;
    c.label = lbl;
    return c;
}

ControlSpec make_check(const std::string& v, bool def, const std::string& lbl) {
    ControlSpec c;
    c.type = ControlType::Check;
    c.var_name = v;
    c.current_bool = def;
    c.label = lbl;
    return c;
}

ControlSpec make_combo(const std::string& v, std::vector<std::string> opts,
                       int def, const std::string& lbl) {
    ControlSpec c;
    c.type = ControlType::Combo;
    c.var_name = v;
    c.options = std::move(opts);
    c.current_combo = def;
    c.label = lbl;
    return c;
}


void bind_plotting_controls(py::module_& m) {
    using namespace heza::plotting;

    py::enum_<ControlType>(m, "ControlType")
        .value("Slider",    ControlType::Slider)
        .value("SliderInt", ControlType::SliderInt)
        .value("Check",     ControlType::Check)
        .value("Combo",     ControlType::Combo);

    py::class_<ControlSpec>(m, "ControlSpec",
        "Especificacion de un control (uso interno, creado por factories)")
        .def_readonly("type",          &ControlSpec::type)
        .def_readonly("var_name",      &ControlSpec::var_name)
        .def_readonly("label",         &ControlSpec::label)
        .def_readonly("min_val",       &ControlSpec::min_val)
        .def_readonly("max_val",       &ControlSpec::max_val)
        .def_readonly("current_val",   &ControlSpec::current_val)
        .def_readonly("current_int",   &ControlSpec::current_int)
        .def_readonly("current_bool",  &ControlSpec::current_bool)
        .def_readonly("options",       &ControlSpec::options)
        .def_readonly("current_combo", &ControlSpec::current_combo);

    py::class_<ControlList, ControlListPtr>(m, "ControlList",
        "Lista de controles interactivos para un plot")
        .def("__len__",  &ControlList::size)
        .def("__bool__", [](const ControlList& l) { return !l.empty(); });

    m.def("make_slider", &make_slider,
          py::arg("var_name"), py::arg("min"), py::arg("max"),
          py::arg("default"), py::arg("label") = "");
    m.def("make_slider_int", &make_slider_int,
          py::arg("var_name"), py::arg("min"), py::arg("max"),
          py::arg("default"), py::arg("label") = "");
    m.def("make_check", &make_check,
          py::arg("var_name"), py::arg("default"), py::arg("label") = "");
    m.def("make_combo", &make_combo,
          py::arg("var_name"), py::arg("options"),
          py::arg("default") = 0, py::arg("label") = "");
    m.def("make_control_list", &make_control_list, py::arg("items"));
}

    }  // namespace heza::plotting