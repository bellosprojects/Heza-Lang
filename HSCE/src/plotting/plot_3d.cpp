#include "plot_common.hpp"
#include <heza/plotting/plot_controls.hpp>

#include <heza/core/core.hpp>
#include <heza/core/extract.hpp>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "implot3d.h"

namespace py = pybind11;

namespace {

void plot_3d_line_impl(py::handle xs_h, py::handle ys_h, py::handle zs_h,
                       const std::string& label)
{
    auto xs = heza::extract::doubles(xs_h);
    auto ys = heza::extract::doubles(ys_h);
    auto zs = heza::extract::doubles(zs_h);
    const int n = (int)xs.size();
    if ((int)ys.size() != n || (int)zs.size() != n)
        throw std::invalid_argument("plot_3d_line: xs/ys/zs deben coincidir");
    if (n < 2) throw std::invalid_argument("plot_3d_line: al menos 2 puntos");

    std::vector<float> fx(n), fy(n), fz(n);
    for (int i = 0; i < n; ++i) {
        fx[i] = (float)xs[i]; fy[i] = (float)ys[i]; fz[i] = (float)zs[i];
    }

    heza::plotting::run_plot3d_window("HSCE 3D Line", [&]() {
        ImPlot3D::SetupAxes("x", "y", "z");
        ImPlot3D::PlotLine(label.c_str(), fx.data(), fy.data(), fz.data(), n);
    });
}

void plot_3d_scatter_impl(py::handle xs_h, py::handle ys_h, py::handle zs_h,
                          const std::string& label)
{
    auto xs = heza::extract::doubles(xs_h);
    auto ys = heza::extract::doubles(ys_h);
    auto zs = heza::extract::doubles(zs_h);
    const int n = (int)xs.size();
    if ((int)ys.size() != n || (int)zs.size() != n)
        throw std::invalid_argument("plot_3d_scatter: xs/ys/zs deben coincidir");
    if (n == 0) throw std::invalid_argument("plot_3d_scatter: sin puntos");

    std::vector<float> fx(n), fy(n), fz(n);
    for (int i = 0; i < n; ++i) {
        fx[i] = (float)xs[i]; fy[i] = (float)ys[i]; fz[i] = (float)zs[i];
    }

    heza::plotting::run_plot3d_window("HSCE 3D Scatter", [&]() {
        ImPlot3D::SetupAxes("x", "y", "z");
        ImPlot3D::PlotScatter(label.c_str(), fx.data(), fy.data(), fz.data(), n);
    });
}

void plot_3d_surface_impl(py::handle xs_h, py::handle ys_h, py::handle zs_h,
                          int x_count, int y_count, const std::string& label)
{
    auto xs = heza::extract::doubles(xs_h);
    auto ys = heza::extract::doubles(ys_h);
    auto zs = heza::extract::doubles(zs_h);
    const int expected = x_count * y_count;
    if ((int)xs.size() != expected || (int)ys.size() != expected || (int)zs.size() != expected)
        throw std::invalid_argument(
            "plot_3d_surface: se esperaba x_count*y_count = " +
            std::to_string(expected) + " elementos");
    if (x_count < 2 || y_count < 2)
        throw std::invalid_argument("plot_3d_surface: x_count y y_count deben ser >= 2");

    std::vector<float> fx(expected), fy(expected), fz(expected);
    for (int i = 0; i < expected; ++i) {
        fx[i] = (float)xs[i]; fy[i] = (float)ys[i]; fz[i] = (float)zs[i];
    }

    heza::plotting::run_plot3d_window("HSCE 3D Surface", [&]() {
        ImPlot3D::SetupAxes("x", "y", "z");
        ImPlot3D::PlotSurface(label.c_str(), fx.data(), fy.data(), fz.data(),
                              x_count, y_count);
    });
}

void plot_3d_parametric_with_controls_impl(
    const heza::core::ArithmeticExprPtr& fx,
    const heza::core::ArithmeticExprPtr& fy,
    const heza::core::ArithmeticExprPtr& fz,
    const std::string& var_name,
    double lim_i, double lim_s,
    const std::string& label,
    heza::plotting::ControlListPtr controls)
{
    if (!fx || !fy || !fz) throw std::invalid_argument("plot_3d: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_3d: lim_i debe ser < lim_s");

    const size_t n = 1000;
    const double real_step = (lim_s - lim_i) / (double)(n - 1);
    std::vector<float> xs(n), ys(n), zs(n);

    auto eval_all = [&]() {
        auto rfx = heza::plotting::reduce_with_controls(fx, controls->items());
        auto rfy = heza::plotting::reduce_with_controls(fy, controls->items());
        auto rfz = heza::plotting::reduce_with_controls(fz, controls->items());
        for (size_t k = 0; k < n; ++k) {
            const double t = lim_i + k * real_step;
            heza::core::Substitution sub;
            sub[var_name] = std::make_shared<heza::atomic::NumberExpr>(t);
            try {
                auto rx = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfx->subs(sub));
                auto ry = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfy->subs(sub));
                auto rz = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfz->subs(sub));
                xs[k] = rx ? (float)rx->to_double() : std::nanf("");
                ys[k] = ry ? (float)ry->to_double() : std::nanf("");
                zs[k] = rz ? (float)rz->to_double() : std::nanf("");
            } catch (...) { xs[k] = ys[k] = zs[k] = std::nanf(""); }
        }
    };
    eval_all();

    const float panel_h = 20.0f + 28.0f * (float)controls->size();

    heza::plotting::run_plot3d_window_free("HSCE 3D Parametric (interactive)", [&]() {
        ImGui::BeginChild("##ctrl", ImVec2(0, panel_h), false);
        bool any_changed = heza::plotting::draw_controls_panel(controls->items());
        ImGui::EndChild();
        ImGui::Separator();
        if (any_changed) eval_all();

        if (ImPlot3D::BeginPlot("##main", ImVec2(-1, -1))) {
            ImPlot3D::SetupAxes("x", "y", "z");
            ImPlot3D::PlotLine(label.c_str(), xs.data(), ys.data(), zs.data(), (int)n);
            ImPlot3D::EndPlot();
        }
    });
}

void plot_3d_surface_fn_with_controls_impl(
    const heza::core::ArithmeticExprPtr& f,
    const std::string& var1_name, const std::string& var2_name,
    double lim1_i, double lim1_s,
    double lim2_i, double lim2_s,
    int n, const std::string& label,
    heza::plotting::ControlListPtr controls)
{
    if (!f) throw std::invalid_argument("plot_3d_surface_fn: expresion nula");
    if (lim1_i >= lim1_s || lim2_i >= lim2_s) throw std::invalid_argument("limites invalidos");
    if (n < 2) n = 2; if (n > 5000) n = 5000;

    const int total = n * n;
    std::vector<float> xs(total), ys(total), zs(total);
    const double step1 = (lim1_s - lim1_i) / (n - 1);
    const double step2 = (lim2_s - lim2_i) / (n - 1);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            const int idx = j + i * n;
            xs[idx] = (float)(lim1_i + j * step1);
            ys[idx] = (float)(lim2_i + i * step2);
        }
    }

    auto eval_z = [&]() {
        auto reduced = heza::plotting::reduce_with_controls(f, controls->items());
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                const int idx = j + i * n;
                heza::core::Substitution sub;
                sub[var1_name] = std::make_shared<heza::atomic::NumberExpr>((double)xs[idx]);
                sub[var2_name] = std::make_shared<heza::atomic::NumberExpr>((double)ys[idx]);
                try {
                    auto rz = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(reduced->subs(sub));
                    zs[idx] = rz ? (float)rz->to_double() : std::nanf("");
                } catch (...) { zs[idx] = std::nanf(""); }
            }
        }
    };
    eval_z();

    const float panel_h = 20.0f + 28.0f * (float)controls->size();

    heza::plotting::run_plot3d_window_free("HSCE 3D Surface (interactive)", [&]() {
        ImGui::BeginChild("##ctrl", ImVec2(0, panel_h), false);
        bool any_changed = heza::plotting::draw_controls_panel(controls->items());
        ImGui::EndChild();
        ImGui::Separator();
        if (any_changed) eval_z();

        if (ImPlot3D::BeginPlot("##main", ImVec2(-1, -1))) {
            ImPlot3D::SetupAxes(var1_name.c_str(), var2_name.c_str(), "f");
            ImPlot3D::PlotSurface(label.c_str(), xs.data(), ys.data(), zs.data(), n, n);
            ImPlot3D::EndPlot();
        }
    });
}

void plot_3d_parametric_impl(
    const heza::core::ArithmeticExprPtr& fx,
    const heza::core::ArithmeticExprPtr& fy,
    const heza::core::ArithmeticExprPtr& fz,
    const std::string& var_name,
    double lim_i, double lim_s, double step,
    const std::string& label,
    heza::plotting::ControlListPtr controls)
{
    if (controls && !controls->empty()) {
        plot_3d_parametric_with_controls_impl(fx, fy, fz, var_name, lim_i, lim_s, label, controls);
        return;
    }
    if (!fx || !fy || !fz) throw std::invalid_argument("plot_3d: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_3d: lim_i debe ser < lim_s");

    size_t n = step > 0.0 ? (size_t)((lim_s - lim_i) / step) + 1 : 1000;
    if (n < 2) n = 2;
    if (n > 5'000'000) throw std::invalid_argument("plot_3d: demasiados puntos");

    const double real_step = (lim_s - lim_i) / (double)(n - 1);
    std::vector<float> xs(n), ys(n), zs(n);

    for (size_t k = 0; k < n; ++k) {
        const double t = lim_i + k * real_step;
        heza::core::Substitution sub;
        sub[var_name] = std::make_shared<heza::atomic::NumberExpr>(t);
        try {
            auto rx = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(fx->subs(sub));
            auto ry = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(fy->subs(sub));
            auto rz = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(fz->subs(sub));
            xs[k] = rx ? (float)rx->to_double() : std::nanf("");
            ys[k] = ry ? (float)ry->to_double() : std::nanf("");
            zs[k] = rz ? (float)rz->to_double() : std::nanf("");
        } catch (...) {
            xs[k] = ys[k] = zs[k] = std::nanf("");
        }
    }

    heza::plotting::run_plot3d_window("HSCE 3D Parametric", [&]() {
        ImPlot3D::SetupAxes("x", "y", "z");
        ImPlot3D::PlotLine(label.c_str(), xs.data(), ys.data(), zs.data(), (int)n);
    });
}

void plot_3d_surface_fn_impl(
    const heza::core::ArithmeticExprPtr& f,
    const std::string& var1_name, const std::string& var2_name,
    double lim1_i, double lim1_s,
    double lim2_i, double lim2_s,
    int n, const std::string& label,
    heza::plotting::ControlListPtr controls)
{
    if (controls && !controls->empty()) {
        plot_3d_surface_fn_with_controls_impl(f, var1_name, var2_name,
            lim1_i, lim1_s, lim2_i, lim2_s, n, label, controls);
        return;
    }
    if (!f) throw std::invalid_argument("plot_3d_surface_fn: expresion nula");
    if (lim1_i >= lim1_s || lim2_i >= lim2_s)
        throw std::invalid_argument("plot_3d_surface_fn: limites invalidos");
    if (n < 2) n = 2;
    if (n > 5000) throw std::invalid_argument("plot_3d_surface_fn: n demasiado grande");

    const int total = n * n;
    std::vector<float> xs(total), ys(total), zs(total);
    const double step1 = (lim1_s - lim1_i) / (n - 1);
    const double step2 = (lim2_s - lim2_i) / (n - 1);

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            const int idx = j + i * n;
            const double v1 = lim1_i + j * step1;
            const double v2 = lim2_i + i * step2;
            heza::core::Substitution sub;
            sub[var1_name] = std::make_shared<heza::atomic::NumberExpr>(v1);
            sub[var2_name] = std::make_shared<heza::atomic::NumberExpr>(v2);
            try {
                auto rz = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(f->subs(sub));
                zs[idx] = rz ? (float)rz->to_double() : std::nanf("");
            } catch (...) {
                zs[idx] = std::nanf("");
            }
            xs[idx] = (float)v1;
            ys[idx] = (float)v2;
        }
    }

    heza::plotting::run_plot3d_window("HSCE 3D Surface", [&]() {
        ImPlot3D::SetupAxes(var1_name.c_str(), var2_name.c_str(), "f");
        ImPlot3D::PlotSurface(label.c_str(), xs.data(), ys.data(), zs.data(), n, n);
    });
}

}  // namespace

void bind_plotting_3d(py::module_& m) {
    m.def("_plot3d_version", []() { return std::string("implot3d ok"); });

    m.def("plot_3d_line", &plot_3d_line_impl,
          py::arg("xs"), py::arg("ys"), py::arg("zs"),
          py::arg("label") = "line",
          "Curva (xs[i], ys[i], zs[i]) en 3D");

    m.def("plot_3d_scatter", &plot_3d_scatter_impl,
          py::arg("xs"), py::arg("ys"), py::arg("zs"),
          py::arg("label") = "points",
          "Nube de puntos en 3D");

    m.def("plot_3d_surface", &plot_3d_surface_impl,
          py::arg("xs"), py::arg("ys"), py::arg("zs"),
          py::arg("x_count"), py::arg("y_count"),
          py::arg("label") = "surface",
          "Superficie z = f(x, y) sobre grilla aplanada (row-major, x fastest)");

    m.def("plot_3d_parametric", &plot_3d_parametric_impl,
      py::arg("fx"), py::arg("fy"), py::arg("fz"),
      py::arg("var"), py::arg("lim_i"), py::arg("lim_s"),
      py::arg("step") = 0.0, py::arg("label") = "line",
      py::arg("controls") = nullptr,
      "Curva parametrica 3D con controles opcionales");

    m.def("plot_3d_surface_fn", &plot_3d_surface_fn_impl,
      py::arg("f"), py::arg("var1"), py::arg("var2"),
      py::arg("lim1_i"), py::arg("lim1_s"),
      py::arg("lim2_i"), py::arg("lim2_s"),
      py::arg("n") = 40, py::arg("label") = "surface",
      py::arg("controls") = nullptr,
      "Superficie 3D con controles opcionales");
}