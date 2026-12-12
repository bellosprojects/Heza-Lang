#include "plot_common.hpp"
#include <heza/plotting/plot_controls.hpp>

#include <heza/atomic/atomic.hpp>
#include <heza/core/extract.hpp>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "imgui.h"
#include "implot.h"

namespace py = pybind11;

namespace {

struct DepAxisFormatterData { std::string var_name; };

int dep_axis_formatter(double value, char* buff, int size, void* user_data) {
    auto* data = static_cast<DepAxisFormatterData*>(user_data);
    const std::string& var = data->var_name;
    const double eps = 1e-9;
    if (std::abs(value) < eps) return std::snprintf(buff, size, "0");
    if (std::abs(value - 1.0) < eps) return std::snprintf(buff, size, "%s", var.c_str());
    if (std::abs(value + 1.0) < eps) return std::snprintf(buff, size, "-%s", var.c_str());
    if (std::abs(value - std::round(value)) < eps && std::abs(value) < 1e6) {
        long n = (long)std::round(value);
        return std::snprintf(buff, size, "%ld%s", n, var.c_str());
    }
    for (int den = 2; den <= 16; ++den) {
        double num_d = value * den;
        if (std::abs(num_d - std::round(num_d)) < eps && std::abs(num_d) <= 100) {
            long num = (long)std::round(num_d);
            if (num ==  1) return std::snprintf(buff, size, "%s/%d",  var.c_str(), den);
            if (num == -1) return std::snprintf(buff, size, "-%s/%d", var.c_str(), den);
            return std::snprintf(buff, size, "%ld%s/%d", num, var.c_str(), den);
        }
    }
    return 0;
}

// ─── utilidades ────────────────────────────────────────────────

static void compute_ylimits(
    const std::vector<std::vector<double>>& series, double baseline,
    double& y_min, double& y_max)
{
    y_min = baseline; y_max = baseline;
    for (const auto& s : series) {
        for (double y : s) {
            if (!std::isfinite(y)) continue;
            y_min = std::min(y_min, y);
            y_max = std::max(y_max, y);
        }
    }
    if (y_min == y_max) {
        y_min -= 1.0; y_max += 1.0;
    } else {
        double m = 0.05 * (y_max - y_min);
        y_min -= m; y_max += m;
    }
}

static size_t resolve_point_count(double step, double lim_i, double lim_s, size_t def) {
    if (step <= 0.0) return def;
    size_t n = (size_t)((lim_s - lim_i) / step) + 1;
    if (n < 2) n = 2;
    if (n > 5'000'000) throw std::invalid_argument("demasiados puntos");
    return n;
}

// ─── graph2d / graphSeries / graph2dLines ─────────────────────

void plot_2d_with_controls_impl(
    const heza::core::ArithmeticExprPtr& expr,
    const std::string& var_name,
    double lim_i, double lim_s,
    const std::string& dependent_var,
    heza::plotting::ControlListPtr controls)
{
    if (!expr) throw std::invalid_argument("plot_2d: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_2d: lim_i debe ser < lim_s");

    const size_t n = 2000;
    std::vector<double> xs(n);
    const double real_step = (lim_s - lim_i) / (double)(n - 1);
    for (size_t k = 0; k < n; ++k) xs[k] = lim_i + k * real_step;

    auto reduced = heza::plotting::reduce_with_controls(expr, controls->items());
    auto ys = heza::plotting::evaluate_series(reduced, var_name, dependent_var, lim_i, lim_s, n);

    double y_min, y_max;
    compute_ylimits({ys}, 0.0, y_min, y_max);

    DepAxisFormatterData yfd{ dependent_var };
    const float panel_h = 20.0f + 28.0f * (float)controls->size();

    heza::plotting::run_plot_window_free("HSCE Plot (interactive)", [&]() {
        ImGui::BeginChild("##ctrl", ImVec2(0, panel_h), false);
        bool any_changed = heza::plotting::draw_controls_panel(controls->items());
        ImGui::EndChild();
        ImGui::Separator();

        if (any_changed) {
            reduced = heza::plotting::reduce_with_controls(expr, controls->items());
            ys = heza::plotting::evaluate_series(reduced, var_name, dependent_var, lim_i, lim_s, n);
            compute_ylimits({ys}, 0.0, y_min, y_max);
        }

        ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2(0, 0));
        if (ImPlot::BeginPlot("##plot", ImVec2(-1, -1))) {
            const std::string ylabel = "f(" + var_name + ")";
            ImPlot::SetupAxes(var_name.c_str(), ylabel.c_str());
            ImPlot::SetupAxesLimits(lim_i, lim_s, y_min, y_max, ImPlotCond_Once);
            if (!dependent_var.empty())
                ImPlot::SetupAxisFormat(ImAxis_Y1, dep_axis_formatter, &yfd);
            ImPlot::PlotLine(var_name.c_str(), xs.data(), ys.data(), (int)n);
            ImPlot::EndPlot();
        }
        ImPlot::PopStyleVar();
    });
}

void plot_2d_impl(
    const heza::core::ArithmeticExprPtr& expr,
    const std::string& var_name,
    double lim_i, double lim_s, double step,
    const std::string& dependent_var,
    heza::plotting::ControlListPtr controls)
{
    if (controls && !controls->empty()) {
        plot_2d_with_controls_impl(expr, var_name, lim_i, lim_s, dependent_var, controls);
        return;
    }
    // ── resto es el cuerpo actual (sin controles) ──
    if (!expr) throw std::invalid_argument("plot_2d: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_2d: lim_i debe ser < lim_s");

    size_t n = resolve_point_count(step, lim_i, lim_s, 2000);
    auto ys = heza::plotting::evaluate_series(expr, var_name, dependent_var, lim_i, lim_s, n);

    std::vector<double> xs(n);
    const double real_step = (lim_s - lim_i) / (double)(n - 1);
    for (size_t k = 0; k < n; ++k) xs[k] = lim_i + k * real_step;

    double y_min, y_max;
    compute_ylimits({ys}, 0.0, y_min, y_max);

    DepAxisFormatterData yfd{ dependent_var };

    heza::plotting::run_plot_window("HSCE Plot", [&]() {
        const std::string ylabel = "f(" + var_name + ")";
        ImPlot::SetupAxes(var_name.c_str(), ylabel.c_str());
        ImPlot::SetupAxesLimits(lim_i, lim_s, y_min, y_max, ImPlotCond_Once);
        if (!dependent_var.empty())
            ImPlot::SetupAxisFormat(ImAxis_Y1, dep_axis_formatter, &yfd);
        ImPlot::PlotLine(var_name.c_str(), xs.data(), ys.data(), (int)n);
    });
}

void plot_2d_lines_impl(py::handle xs_h, py::handle ys_h, const std::string& label) {
    auto xs = heza::extract::doubles(xs_h);
    auto ys = heza::extract::doubles(ys_h);
    const int n = (int)xs.size();
    if ((int)ys.size() != n) throw std::invalid_argument("plot_2d_lines: xs y ys deben coincidir");
    if (n < 2) throw std::invalid_argument("plot_2d_lines: al menos 2 puntos");

    double x_min = std::numeric_limits<double>::infinity();
    double x_max = -std::numeric_limits<double>::infinity();
    double y_min = std::numeric_limits<double>::infinity();
    double y_max = -std::numeric_limits<double>::infinity();
    for (int i = 0; i < n; ++i) {
        if (!std::isfinite(xs[i]) || !std::isfinite(ys[i])) continue;
        x_min = std::min(x_min, xs[i]); x_max = std::max(x_max, xs[i]);
        y_min = std::min(y_min, ys[i]); y_max = std::max(y_max, ys[i]);
    }
    double xm = 0.05 * (x_max - x_min + 1e-9);
    double ym = 0.05 * (y_max - y_min + 1e-9);

    heza::plotting::run_plot_window("HSCE Lines", [&]() {
        ImPlot::SetupAxes("x", "y");
        ImPlot::SetupAxesLimits(x_min - xm, x_max + xm, y_min - ym, y_max + ym, ImPlotCond_Once);
        ImPlot::SetupLegend(ImPlotLocation_NorthWest, ImPlotLegendFlags_None);
        ImPlot::PlotLine(label.c_str(), xs.data(), ys.data(), n);
    });
}

void plot_series_with_controls_impl(
    const heza::core::TupleExpr& exprs,
    const std::string& var_name,
    double lim_i, double lim_s,
    heza::plotting::ControlListPtr controls)
{
    const int n_exprs = (int)exprs.cardinality()->to_double();
    if (n_exprs == 0) throw std::invalid_argument("plot_series: no hay expresiones");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_series: lim_i debe ser < lim_s");

    const size_t n = 2000;
    std::vector<double> xs(n);
    const double real_step = (lim_s - lim_i) / (double)(n - 1);
    for (size_t k = 0; k < n; ++k) xs[k] = lim_i + k * real_step;

    std::vector<heza::core::ArithmeticExprPtr> raw_exprs(n_exprs);
    std::vector<std::string> labels(n_exprs);
    for (int s = 0; s < n_exprs; ++s) {
        raw_exprs[s] = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(exprs.extract(s));
        if (!raw_exprs[s]) throw std::invalid_argument("plot_series: elemento no aritmetico");
        labels[s] = raw_exprs[s]->to_str();
    }

    auto eval_all = [&](std::vector<std::vector<double>>& series) {
        for (int s = 0; s < n_exprs; ++s) {
            auto reduced = heza::plotting::reduce_with_controls(raw_exprs[s], controls->items());
            series[s] = heza::plotting::evaluate_series(reduced, var_name, "", lim_i, lim_s, n);
        }
    };

    std::vector<std::vector<double>> series(n_exprs);
    eval_all(series);
    double y_min, y_max;
    compute_ylimits(series, 0.0, y_min, y_max);

    const float panel_h = 20.0f + 28.0f * (float)controls->size();

    heza::plotting::run_plot_window_free("HSCE Series (interactive)", [&]() {
        ImGui::BeginChild("##ctrl", ImVec2(0, panel_h), false);
        bool any_changed = heza::plotting::draw_controls_panel(controls->items());
        ImGui::EndChild();
        ImGui::Separator();

        if (any_changed) {
            eval_all(series);
            compute_ylimits(series, 0.0, y_min, y_max);
        }

        ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2(0, 0));
        if (ImPlot::BeginPlot("##plot", ImVec2(-1, -1))) {
            ImPlot::SetupAxes(var_name.c_str(), "y");
            ImPlot::SetupAxesLimits(lim_i, lim_s, y_min, y_max, ImPlotCond_Once);
            ImPlot::SetupLegend(ImPlotLocation_NorthWest, ImPlotLegendFlags_None);
            for (int s = 0; s < n_exprs; ++s)
                ImPlot::PlotLine(labels[s].c_str(), xs.data(), series[s].data(), (int)n);
            ImPlot::EndPlot();
        }
        ImPlot::PopStyleVar();
    });
}

void plot_series_impl(
    const heza::core::TupleExpr& exprs,
    const std::string& var_name,
    double lim_i, double lim_s, double step,
    heza::plotting::ControlListPtr controls)
{
    if (controls && !controls->empty()) {
        plot_series_with_controls_impl(exprs, var_name, lim_i, lim_s, controls);
        return;
    }
    const int n_exprs = (int)exprs.cardinality()->to_double();
    if (n_exprs == 0) throw std::invalid_argument("plot_series: no hay expresiones");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_series: lim_i debe ser < lim_s");

    size_t n = resolve_point_count(step, lim_i, lim_s, 2000);
    std::vector<double> xs(n);
    const double real_step = (lim_s - lim_i) / (double)(n - 1);
    for (size_t k = 0; k < n; ++k) xs[k] = lim_i + k * real_step;

    std::vector<std::vector<double>> series(n_exprs);
    std::vector<std::string>         labels(n_exprs);
    for (int s = 0; s < n_exprs; ++s) {
        auto expr = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(exprs.extract(s));
        if (!expr) throw std::invalid_argument("plot_series: elemento no aritmetico");
        series[s] = heza::plotting::evaluate_series(expr, var_name, "", lim_i, lim_s, n);
        labels[s] = expr->to_str();
    }
    double y_min, y_max;
    compute_ylimits(series, 0.0, y_min, y_max);

    heza::plotting::run_plot_window("HSCE Series", [&]() {
        ImPlot::SetupAxes(var_name.c_str(), "y");
        ImPlot::SetupAxesLimits(lim_i, lim_s, y_min, y_max, ImPlotCond_Once);
        ImPlot::SetupLegend(ImPlotLocation_NorthWest, ImPlotLegendFlags_None);
        for (int s = 0; s < n_exprs; ++s)
            ImPlot::PlotLine(labels[s].c_str(), xs.data(), series[s].data(), (int)n);
    });
}

// ─── graphArea ─────────────────────────────────────────────────

void plot_area_impl(
    const heza::core::ArithmeticExprPtr& expr,
    const std::string& var_name,
    double lim_i, double lim_s)
{
    if (!expr) throw std::invalid_argument("plot_area: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_area: lim_i debe ser < lim_s");

    const size_t n = 2000;
    auto ys = heza::plotting::evaluate_series(expr, var_name, "", lim_i, lim_s, n);
    std::vector<double> xs(n), y0(n, 0.0);
    const double real_step = (lim_s - lim_i) / (double)(n - 1);
    for (size_t k = 0; k < n; ++k) xs[k] = lim_i + k * real_step;

    double y_min, y_max;
    compute_ylimits({ys}, 0.0, y_min, y_max);

    heza::plotting::run_plot_window("HSCE Area", [&]() {
        ImPlot::SetupAxes(var_name.c_str(), "f");
        ImPlot::SetupAxesLimits(lim_i, lim_s, y_min, y_max, ImPlotCond_Once);
        // PlotShaded(label, xs, ys, count, yref=0) rellena desde ys hasta y=0
        ImPlot::PushStyleVar(ImPlotStyleVar_MinorAlpha, 0.35f);
        ImPlot::PlotShaded("Area", xs.data(), ys.data(), (int)n, 0.0);
        ImPlot::PopStyleVar();
        ImPlot::PlotLine(var_name.c_str(), xs.data(), ys.data(), (int)n);
    });
}

// ─── graphBand (banda de confianza) ────────────────────────────

void plot_band_impl(
    const heza::core::ArithmeticExprPtr& f_lo,
    const heza::core::ArithmeticExprPtr& f_hi,
    const std::string& var_name,
    double lim_i, double lim_s)
{
    if (!f_lo || !f_hi) throw std::invalid_argument("plot_band: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_band: lim_i debe ser < lim_s");

    const size_t n = 2000;
    auto ylo = heza::plotting::evaluate_series(f_lo, var_name, "", lim_i, lim_s, n);
    auto yhi = heza::plotting::evaluate_series(f_hi, var_name, "", lim_i, lim_s, n);
    std::vector<double> xs(n);
    const double real_step = (lim_s - lim_i) / (double)(n - 1);
    for (size_t k = 0; k < n; ++k) xs[k] = lim_i + k * real_step;

    double y_min, y_max;
    compute_ylimits({ylo, yhi}, 0.0, y_min, y_max);

        heza::plotting::run_plot_window("HSCE Band", [&]() {
        ImPlot::SetupAxes(var_name.c_str(), "f");
        ImPlot::SetupAxesLimits(lim_i, lim_s, y_min, y_max, ImPlotCond_Once);
        ImPlot::PushStyleVar(ImPlotStyleVar_MinorAlpha, 0.25f);
        ImPlot::PlotShaded("Band", xs.data(), ylo.data(), yhi.data(), (int)n);
        ImPlot::PopStyleVar();
        ImPlot::PlotLine("f_lo", xs.data(), ylo.data(), (int)n);
        ImPlot::PlotLine("f_hi", xs.data(), yhi.data(), (int)n);
    });
}

// ─── graphStairs ───────────────────────────────────────────────

void plot_stairs_impl(
    const heza::core::ArithmeticExprPtr& expr,
    const std::string& var_name,
    double lim_i, double lim_s)
{
    if (!expr) throw std::invalid_argument("plot_stairs: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_stairs: lim_i debe ser < lim_s");

    const size_t n = 2000;
    auto ys = heza::plotting::evaluate_series(expr, var_name, "", lim_i, lim_s, n);
    std::vector<double> xs(n);
    const double real_step = (lim_s - lim_i) / (double)(n - 1);
    for (size_t k = 0; k < n; ++k) xs[k] = lim_i + k * real_step;

    double y_min, y_max;
    compute_ylimits({ys}, 0.0, y_min, y_max);

    heza::plotting::run_plot_window("HSCE Stairs", [&]() {
        ImPlot::SetupAxes(var_name.c_str(), "f");
        ImPlot::SetupAxesLimits(lim_i, lim_s, y_min, y_max, ImPlotCond_Once);
        ImPlot::PlotStairs(var_name.c_str(), xs.data(), ys.data(), (int)n);
    });
}

// ─── graphParametric2D ─────────────────────────────────────────

void plot_parametric2d_impl(
    const heza::core::ArithmeticExprPtr& fx,
    const heza::core::ArithmeticExprPtr& fy,
    const std::string& var_name,
    double lim_i, double lim_s, double step,
    const std::string& label)
{
    if (!fx || !fy) throw std::invalid_argument("plot_parametric2d: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_parametric2d: lim_i debe ser < lim_s");

    size_t n = resolve_point_count(step, lim_i, lim_s, 2000);
    std::vector<double> xs(n), ys(n);
    const double real_step = (lim_s - lim_i) / (double)(n - 1);

    for (size_t k = 0; k < n; ++k) {
        const double t = lim_i + k * real_step;
        heza::core::Substitution sub;
        sub[var_name] = std::make_shared<heza::atomic::NumberExpr>(t);
        try {
            auto rx = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(fx->subs(sub));
            auto ry = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(fy->subs(sub));
            xs[k] = rx ? rx->to_double() : std::nan("");
            ys[k] = ry ? ry->to_double() : std::nan("");
        } catch (...) {
            xs[k] = ys[k] = std::nan("");
        }
    }

    double x_min =  std::numeric_limits<double>::infinity();
    double x_max = -std::numeric_limits<double>::infinity();
    double y_min =  std::numeric_limits<double>::infinity();
    double y_max = -std::numeric_limits<double>::infinity();
    for (size_t k = 0; k < n; ++k) {
        if (!std::isfinite(xs[k]) || !std::isfinite(ys[k])) continue;
        x_min = std::min(x_min, xs[k]); x_max = std::max(x_max, xs[k]);
        y_min = std::min(y_min, ys[k]); y_max = std::max(y_max, ys[k]);
    }
    double xm = 0.05 * (x_max - x_min + 1e-9);
    double ym = 0.05 * (y_max - y_min + 1e-9);

    heza::plotting::run_plot_window("HSCE Parametric 2D", [&]() {
        ImPlot::SetupAxes("x", "y");
        ImPlot::SetupAxesLimits(x_min - xm, x_max + xm, y_min - ym, y_max + ym, ImPlotCond_Once);
        ImPlot::PlotLine(label.c_str(), xs.data(), ys.data(), (int)n);
    });
}

// ─── graphLogLog / graphSemilogX / graphSemilogY ───────────────

void plot_2d_axes_impl(
    const heza::core::ArithmeticExprPtr& expr,
    const std::string& var_name,
    double lim_i, double lim_s,
    bool log_x, bool log_y,
    const char* title)
{
    if (!expr) throw std::invalid_argument("plot_2d_axes: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_2d_axes: lim_i debe ser < lim_s");
    if ((log_x && lim_i <= 0) || (log_y && lim_i <= 0))
        throw std::invalid_argument("plot_2d_axes: escala log requiere limites positivos");

    const size_t n = 2000;
    auto ys = heza::plotting::evaluate_series(expr, var_name, "", lim_i, lim_s, n);
    std::vector<double> xs(n);
    const double real_step = (lim_s - lim_i) / (double)(n - 1);
    for (size_t k = 0; k < n; ++k) xs[k] = lim_i + k * real_step;

    ImPlotAxisFlags xflags = ImPlotAxisFlags_None;
    ImPlotAxisFlags yflags = ImPlotAxisFlags_None;

    double y_min, y_max;
    compute_ylimits({ys}, 0.0, y_min, y_max);
    if (log_y && y_min <= 0) {
        double pos_min = std::numeric_limits<double>::infinity();
        for (double y : ys) if (std::isfinite(y) && y > 0) pos_min = std::min(pos_min, y);
        y_min = std::isfinite(pos_min) ? pos_min * 0.5 : 1e-9;
    }

    heza::plotting::run_plot_window(title, [&]() {
        ImPlot::SetupAxes(var_name.c_str(), "f", xflags, yflags);
        ImPlot::SetupAxesLimits(lim_i, lim_s, y_min, y_max, ImPlotCond_Once);
        ImPlot::PlotLine(var_name.c_str(), xs.data(), ys.data(), (int)n);
    });
}

void plot_loglog_impl(const heza::core::ArithmeticExprPtr& e, const std::string& v,
                       double i, double s) {
    plot_2d_axes_impl(e, v, i, s, true, true, "HSCE LogLog");
}
void plot_semilog_x_impl(const heza::core::ArithmeticExprPtr& e, const std::string& v,
                          double i, double s) {
    plot_2d_axes_impl(e, v, i, s, true, false, "HSCE Semilog X");
}
void plot_semilog_y_impl(const heza::core::ArithmeticExprPtr& e, const std::string& v,
                          double i, double s) {
    plot_2d_axes_impl(e, v, i, s, false, true, "HSCE Semilog Y");
}

// ─── graphDual (dos ejes Y) ────────────────────────────────────

void plot_dual_impl(
    const heza::core::ArithmeticExprPtr& f1,
    const heza::core::ArithmeticExprPtr& f2,
    const std::string& var_name,
    double lim_i, double lim_s,
    const std::string& label1, const std::string& label2)
{
    if (!f1 || !f2) throw std::invalid_argument("plot_dual: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("plot_dual: lim_i debe ser < lim_s");

    const size_t n = 2000;
    auto y1 = heza::plotting::evaluate_series(f1, var_name, "", lim_i, lim_s, n);
    auto y2 = heza::plotting::evaluate_series(f2, var_name, "", lim_i, lim_s, n);
    std::vector<double> xs(n);
    const double real_step = (lim_s - lim_i) / (double)(n - 1);
    for (size_t k = 0; k < n; ++k) xs[k] = lim_i + k * real_step;

    double y1_min, y1_max, y2_min, y2_max;
    compute_ylimits({y1}, 0.0, y1_min, y1_max);
    compute_ylimits({y2}, 0.0, y2_min, y2_max);

    heza::plotting::run_plot_window("HSCE Dual", [&]() {
        ImPlot::SetupAxes(var_name.c_str(), label1.c_str());
        ImPlot::SetupAxis(ImAxis_Y2, label2.c_str());
        ImPlot::SetupAxesLimits(lim_i, lim_s, y1_min, y1_max, ImPlotCond_Once);
        ImPlot::SetupAxisLimits(ImAxis_Y2, y2_min, y2_max, ImPlotCond_Once);
        ImPlot::SetupLegend(ImPlotLocation_NorthWest, ImPlotLegendFlags_None);

        ImPlot::SetAxes(ImAxis_X1, ImAxis_Y1);
        ImPlot::PlotLine(label1.c_str(), xs.data(), y1.data(), (int)n);

        ImPlot::SetAxes(ImAxis_X1, ImAxis_Y2);
        ImPlot::PlotLine(label2.c_str(), xs.data(), y2.data(), (int)n);

        ImPlot::SetAxes(ImAxis_X1, ImAxis_Y1);
    });
}

}  // namespace

void bind_plotting_2d(py::module_& m) {
    m.def("plot_2d", &plot_2d_impl,
      py::arg("expr"), py::arg("var"),
      py::arg("lim_i"), py::arg("lim_s"),
      py::arg("step") = 0.0, py::arg("dependent_var") = "",
      py::arg("controls") = nullptr,
      "Grafica f(var) con controles interactivos opcionales");

    m.def("plot_2d_lines", &plot_2d_lines_impl,
          py::arg("xs"), py::arg("ys"), py::arg("label") = "line",
          "Curva 2D desde datos arbitrarios");

    m.def("plot_series", &plot_series_impl,
      py::arg("exprs"), py::arg("var"),
      py::arg("lim_i"), py::arg("lim_s"), py::arg("step") = 0.0,
      py::arg("controls") = nullptr,
      "Multiples funciones en el mismo eje con controles opcionales");

    m.def("plot_area", &plot_area_impl,
          py::arg("expr"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          "Area bajo la curva (relleno hasta y=0)");

    m.def("plot_band", &plot_band_impl,
          py::arg("f_lo"), py::arg("f_hi"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          "Banda entre dos curvas (intervalo de confianza)");

    m.def("plot_stairs", &plot_stairs_impl,
          py::arg("expr"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          "Funcion escalonada");

    m.def("plot_parametric2d", &plot_parametric2d_impl,
          py::arg("fx"), py::arg("fy"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          py::arg("step") = 0.0, py::arg("label") = "curve",
          "Curva parametrica (fx(t), fy(t))");

    m.def("plot_loglog", &plot_loglog_impl,
          py::arg("expr"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          "Escala logaritmica en ambos ejes");

    m.def("plot_semilog_x", &plot_semilog_x_impl,
          py::arg("expr"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          "Escala logaritmica solo en X");

    m.def("plot_semilog_y", &plot_semilog_y_impl,
          py::arg("expr"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          "Escala logaritmica solo en Y");

    m.def("plot_dual", &plot_dual_impl,
          py::arg("f1"), py::arg("f2"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          py::arg("label1") = "f1", py::arg("label2") = "f2",
          "Dos funciones con ejes Y independientes");
}