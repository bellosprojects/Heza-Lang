#include "plot_common.hpp"
#include <heza/plotting/plot_controls.hpp>

#include <heza/atomic/atomic.hpp>
#include <heza/core/core.hpp>
#include <heza/sets/sets.hpp>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <vector>

#include "imgui.h"
#include "implot.h"

namespace py = pybind11;

namespace {

void draw_marching_squares(
    const std::vector<float>& values, int n,
    const std::vector<float>& levels,
    double lim1_i, double lim1_s,
    double lim2_i, double lim2_s)
{
    ImDrawList* dl = ImPlot::GetPlotDrawList();
    ImPlot::PushPlotClipRect();

    const double step1 = (lim1_s - lim1_i) / (n - 1);
    const double step2 = (lim2_i >= lim2_s) ? 0.0 : (lim2_s - lim2_i) / (n - 1);

    auto level_color = [&](int k) -> ImU32 {
        const float t = (float)k / (float)std::max(1, (int)levels.size() - 1);
        float r, g, b;
        if (t < 0.25f)      { float lt = t / 0.25f;           r = 0.0f; g = lt;   b = 1.0f; }
        else if (t < 0.5f)  { float lt = (t - 0.25f) / 0.25f; r = 0.0f; g = 1.0f; b = 1.0f - lt; }
        else if (t < 0.75f) { float lt = (t - 0.5f) / 0.25f;  r = lt;   g = 1.0f; b = 0.0f; }
        else                { float lt = (t - 0.75f) / 0.25f; r = 1.0f; g = 1.0f - lt; b = 0.0f; }
        return IM_COL32((int)(r*255), (int)(g*255), (int)(b*255), 230);
    };

    for (int k = 0; k < (int)levels.size(); ++k) {
        const float level = levels[k];
        const ImU32 color = level_color(k);
        for (int i = 0; i < n - 1; ++i) {
            for (int j = 0; j < n - 1; ++j) {
                const float v00 = values[(size_t)i * n + j];
                const float v10 = values[(size_t)i * n + (j + 1)];
                const float v01 = values[(size_t)(i + 1) * n + j];
                const float v11 = values[(size_t)(i + 1) * n + (j + 1)];
                if (!std::isfinite(v00) || !std::isfinite(v10) ||
                    !std::isfinite(v01) || !std::isfinite(v11)) continue;
                const int code = (v00 > level ? 1 : 0) | (v10 > level ? 2 : 0)
                               | (v11 > level ? 4 : 0) | (v01 > level ? 8 : 0);
                if (code == 0 || code == 15) continue;

                const double x0 = lim1_i + j * step1;
                const double x1 = lim1_i + (j + 1) * step1;
                const double y0 = lim2_i + i * step2;
                const double y1 = lim2_i + (i + 1) * step2;
                auto lerp_t = [](float a, float b, float l) {
                    float den = b - a;
                    return std::abs(den) < 1e-12f ? 0.5f : (l - a) / den;
                };
                auto eb = [&]() { float t = lerp_t(v00, v10, level); return ImPlot::PlotToPixels(x0 + (x1-x0)*t, y0); };
                auto er = [&]() { float t = lerp_t(v10, v11, level); return ImPlot::PlotToPixels(x1, y0 + (y1-y0)*t); };
                auto et = [&]() { float t = lerp_t(v01, v11, level); return ImPlot::PlotToPixels(x0 + (x1-x0)*t, y1); };
                auto el = [&]() { float t = lerp_t(v00, v01, level); return ImPlot::PlotToPixels(x0, y0 + (y1-y0)*t); };
                switch (code) {
                    case 1: case 14: dl->AddLine(el(), eb(), color, 1.5f); break;
                    case 2: case 13: dl->AddLine(eb(), er(), color, 1.5f); break;
                    case 3: case 12: dl->AddLine(el(), er(), color, 1.5f); break;
                    case 4: case 11: dl->AddLine(er(), et(), color, 1.5f); break;
                    case 6: case 9:  dl->AddLine(eb(), et(), color, 1.5f); break;
                    case 7: case 8:  dl->AddLine(el(), et(), color, 1.5f); break;
                    case 5:  dl->AddLine(el(), eb(), color, 1.5f); dl->AddLine(er(), et(), color, 1.5f); break;
                    case 10: dl->AddLine(el(), et(), color, 1.5f); dl->AddLine(eb(), er(), color, 1.5f); break;
                    default: break;
                }
            }
        }
    }
    ImPlot::PopPlotClipRect();
}

void plot_matrix_impl(
    const heza::core::TupleExpr& matrix,
    std::shared_ptr<heza::sets::FiniteSet> paint)
{
    const int n_rows = (int)matrix.cardinality()->to_double();
    if (n_rows == 0) throw std::invalid_argument("plot_matrix: matriz vacia");

    std::vector<std::vector<double>> data(n_rows);
    int n_cols = -1;
    for (int r = 0; r < n_rows; ++r) {
        auto row_expr  = matrix.extract(r);
        auto row_tuple = std::dynamic_pointer_cast<const heza::core::TupleExpr>(row_expr);
        if (!row_tuple) throw std::invalid_argument("plot_matrix: cada fila debe ser tupla");
        const int cols = (int)row_tuple->cardinality()->to_double();
        if (n_cols < 0) n_cols = cols;
        else if (cols != n_cols) throw std::invalid_argument("plot_matrix: filas de distinto tamano");
        data[r].reserve(cols);
        for (int c = 0; c < cols; ++c) {
            auto cell  = row_tuple->extract(c);
            auto arith = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(cell);
            if (!arith) throw std::invalid_argument("plot_matrix: celda no aritmetica");
            data[r].push_back(arith->to_double());
        }
    }

    std::vector<double> paint_values;
    if (paint) {
        for (const auto& item : paint->get_iter()) {
            auto arith = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(item);
            if (!arith) throw std::invalid_argument("plot_matrix: paint debe contener numeros");
            paint_values.push_back(arith->to_double());
        }
    }

    std::vector<float> flat((size_t)n_rows * n_cols);
    float vmin = (float)data[0][0];
    float vmax = vmin;
    for (int r = 0; r < n_rows; ++r) {
        for (int c = 0; c < n_cols; ++c) {
            const float v = (float)data[r][c];
            flat[r * n_cols + c] = v;
            vmin = std::min(vmin, v);
            vmax = std::max(vmax, v);
        }
    }
    if (vmin == vmax) { vmin -= 0.5f; vmax += 0.5f; }

    std::vector<float> paint_x, paint_y;
    if (!paint_values.empty()) {
        for (int r = 0; r < n_rows; ++r) {
            for (int c = 0; c < n_cols; ++c) {
                for (double p : paint_values) {
                    if (std::abs(data[r][c] - p) < 1e-9) {
                        paint_x.push_back((float)c);
                        paint_y.push_back((float)r);
                        break;
                    }
                }
            }
        }
    }

    std::vector<float> mask((size_t)n_rows * n_cols, 0.0f);
    for (size_t i = 0; i < paint_x.size(); ++i) {
        const int c = (int)paint_x[i];
        const int r = (int)paint_y[i];
        mask[(size_t)r * n_cols + c] = 1.0f;
    }

    static ImU32 paint_cmap[2];
    paint_cmap[0] = IM_COL32(255, 255, 255, 0);
    paint_cmap[1] = IM_COL32(255, 255, 255, 255);

    
    heza::plotting::run_plot_window("HSCE Matrix", [&]() {

        static bool colormap_ready = false;
        if(!paint_x.empty() && !colormap_ready){
            ImPlot::AddColormap("HSCE_PaintMask", paint_cmap, 2, false);
            colormap_ready = true;
        }
        ImPlot::SetupAxes("columna", "fila");
        ImPlot::SetupAxesLimits(-0.5, n_cols - 0.5, n_rows - 0.5, -0.5, ImPlotCond_Once);
        ImPlot::SetupAxis(ImAxis_X1, nullptr, ImPlotAxisFlags_AutoFit);
        ImPlot::SetupAxis(ImAxis_Y1, nullptr, ImPlotAxisFlags_AutoFit);

        ImPlot::PlotHeatmap("##heat", flat.data(), n_rows, n_cols,
                            vmin, vmax, nullptr,
                            ImPlotPoint(-0.5, -0.5),
                            ImPlotPoint(n_cols - 0.5, n_rows - 0.5));

        if (!paint_x.empty()) {
            ImPlot::PushColormap("HSCE_PaintMask");
            ImPlot::PlotHeatmap("##paint_heat", mask.data(), n_rows, n_cols,
                                0.0f, 1.0f, nullptr,
                                ImPlotPoint(-0.5, -0.5),
                                ImPlotPoint(n_cols - 0.5, n_rows - 0.5));
            ImPlot::PopColormap();
        }
    });
}

void plot_sparse_matrix_impl(
    const heza::core::TupleExpr& vals,
    const heza::core::TupleExpr& rows,
    const heza::core::TupleExpr& cols)
{
    const int n = (int)vals.cardinality()->to_double();
    if ((int)rows.cardinality()->to_double() != n ||
        (int)cols.cardinality()->to_double() != n)
        throw std::invalid_argument("plot_sparse_matrix: vals/rows/cols deben tener el mismo tamano");
    if (n == 0) throw std::invalid_argument("plot_sparse_matrix: no hay elementos");

    std::vector<float> xs(n), ys(n), zs(n);
    float vmin =  std::numeric_limits<float>::infinity();
    float vmax = -std::numeric_limits<float>::infinity();
    int max_row = 0, max_col = 0;

    for (int i = 0; i < n; ++i) {
        auto v = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(vals.extract(i));
        auto r = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rows.extract(i));
        auto c = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(cols.extract(i));
        if (!v || !r || !c)
            throw std::invalid_argument("plot_sparse_matrix: elementos no aritmeticos");
        const float fv = (float)v->to_double();
        const int ri = (int)r->to_double();
        const int ci = (int)c->to_double();
        if (ri < 0 || ci < 0)
            throw std::invalid_argument("plot_sparse_matrix: filas y columnas >= 0");
        xs[i] = (float)ci; ys[i] = (float)ri; zs[i] = fv;
        vmin = std::min(vmin, fv); vmax = std::max(vmax, fv);
        max_row = std::max(max_row, ri);
        max_col = std::max(max_col, ci);
    }

    std::vector<float> neg_x, neg_y, pos_x, pos_y;
    for (int i = 0; i < n; ++i) {
        if (zs[i] < 0) { neg_x.push_back(xs[i]); neg_y.push_back(ys[i]); }
        else           { pos_x.push_back(xs[i]); pos_y.push_back(ys[i]); }
    }

    heza::plotting::run_plot_window("HSCE Sparse", [&]() {
        ImPlot::SetupAxes("columna", "fila");
        ImPlot::SetupAxesLimits(-0.5, max_col + 0.5, max_row + 0.5, -0.5, ImPlotCond_Once);

        if (!neg_x.empty()) {
            ImPlotSpec spec;
            spec.Marker          = ImPlotMarker_Circle;
            spec.MarkerSize      = 4.0f;
            spec.MarkerFillColor = ImVec4(0.2f, 0.4f, 1.0f, 1.0f);
            spec.MarkerLineColor = spec.MarkerFillColor;
            ImPlot::PlotScatter("Origenes (-1)", neg_x.data(), neg_y.data(),
                                (int)neg_x.size(), spec);
        }
        if (!pos_x.empty()) {
            ImPlotSpec spec;
            spec.Marker          = ImPlotMarker_Circle;
            spec.MarkerSize      = 4.0f;
            spec.MarkerFillColor = ImVec4(1.0f, 0.3f, 0.3f, 1.0f);
            spec.MarkerLineColor = spec.MarkerFillColor;
            ImPlot::PlotScatter("Destinos (+1)", pos_x.data(), pos_y.data(),
                                (int)pos_x.size(), spec);
        }
    });
}

void plot_heatmap_impl(
    const heza::core::TupleExpr& matrix,
    double xmin, double xmax, double ymin, double ymax)
{
    const int n_rows = (int)matrix.cardinality()->to_double();
    if (n_rows == 0) throw std::invalid_argument("plot_heatmap: matriz vacia");

    std::vector<std::vector<double>> data(n_rows);
    int n_cols = -1;
    for (int r = 0; r < n_rows; ++r) {
        auto row_expr = matrix.extract(r);
        auto row_tuple = std::dynamic_pointer_cast<const heza::core::TupleExpr>(row_expr);
        if (!row_tuple) throw std::invalid_argument("plot_heatmap: cada fila debe ser tupla");
        const int cols = (int)row_tuple->cardinality()->to_double();
        if (n_cols < 0) n_cols = cols;
        else if (cols != n_cols) throw std::invalid_argument("plot_heatmap: filas distintas");
        data[r].reserve(cols);
        for (int c = 0; c < cols; ++c) {
            auto cell = row_tuple->extract(c);
            auto arith = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(cell);
            if (!arith) throw std::invalid_argument("plot_heatmap: celda no aritmetica");
            data[r].push_back(arith->to_double());
        }
    }

    std::vector<float> flat((size_t)n_rows * n_cols);
    float vmin = (float)data[0][0], vmax = vmin;
    for (int r = 0; r < n_rows; ++r) {
        for (int c = 0; c < n_cols; ++c) {
            const float v = (float)data[r][c];
            flat[r * n_cols + c] = v;
            vmin = std::min(vmin, v); vmax = std::max(vmax, v);
        }
    }
    if (vmin == vmax) { vmin -= 0.5f; vmax += 0.5f; }

    heza::plotting::run_plot_window("HSCE Heatmap", [&]() {
        ImPlot::SetupAxes("x", "y");
        ImPlot::SetupAxesLimits(xmin, xmax, ymin, ymax, ImPlotCond_Once);
        ImPlot::PlotHeatmap("heat", flat.data(), n_rows, n_cols,
                            vmin, vmax, nullptr,
                            ImPlotPoint(xmin, ymin),
                            ImPlotPoint(xmax, ymax));
    });
}

void plot_contour_impl(
    const heza::core::ArithmeticExprPtr& f,
    const std::string& var1_name, const std::string& var2_name,
    double lim1_i, double lim1_s,
    double lim2_i, double lim2_s,
    int n, int n_levels,
    heza::plotting::ControlListPtr controls)
{
    if (!f) throw std::invalid_argument("plot_contour: expresion nula");
    if (lim1_i >= lim1_s || lim2_i >= lim2_s) throw std::invalid_argument("limites invalidos");
    if (n < 2) n = 2; if (n > 500) n = 500;
    if (n_levels < 2) n_levels = 2; if (n_levels > 64) n_levels = 64;

    const double step1 = (lim1_s - lim1_i) / (n - 1);
    const double step2 = (lim2_s - lim2_i) / (n - 1);
    std::vector<float> values((size_t)n * n);

    auto eval_all = [&]() {
        auto reduced = controls && !controls->empty()
            ? heza::plotting::reduce_with_controls(f, controls->items())
            : f;
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                const int idx = j + i * n;
                const double v1 = lim1_i + j * step1;
                const double v2 = lim2_i + i * step2;
                heza::core::Substitution sub;
                sub[var1_name] = std::make_shared<heza::atomic::NumberExpr>(v1);
                sub[var2_name] = std::make_shared<heza::atomic::NumberExpr>(v2);
                try {
                    auto rz = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(reduced->subs(sub));
                    values[idx] = rz ? (float)rz->to_double() : std::nanf("");
                } catch (...) { values[idx] = std::nanf(""); }
            }
        }
    };
    eval_all();

    auto compute_levels = [&]() {
        float vmin =  std::numeric_limits<float>::infinity();
        float vmax = -std::numeric_limits<float>::infinity();
        for (float v : values) {
            if (!std::isfinite(v)) continue;
            vmin = std::min(vmin, v); vmax = std::max(vmax, v);
        }
        if (!std::isfinite(vmin) || !std::isfinite(vmax) || vmin == vmax) { vmin = -1.0f; vmax = 1.0f; }
        std::vector<float> lv(n_levels);
        for (int k = 0; k < n_levels; ++k)
            lv[k] = vmin + (vmax - vmin) * (float)k / (float)(n_levels - 1);
        return lv;
    };

    auto levels = compute_levels();
    const bool interactive = (controls && !controls->empty());
    const float panel_h = interactive ? 20.0f + 28.0f * (float)controls->size() : 0.0f;

    auto draw_plot = [&]() {
        ImPlot::SetupAxes(var1_name.c_str(), var2_name.c_str());
        ImPlot::SetupAxesLimits(lim1_i, lim1_s, lim2_i, lim2_s, ImPlotCond_Once);
        draw_marching_squares(values, n, levels, lim1_i, lim1_s, lim2_i, lim2_s);
    };

    if (interactive) {
        heza::plotting::run_plot_window_free("HSCE Contour (interactive)", [&]() {
            ImGui::BeginChild("##ctrl", ImVec2(0, panel_h), false);
            bool any_changed = heza::plotting::draw_controls_panel(controls->items());
            ImGui::EndChild();
            ImGui::Separator();
            if (any_changed) { eval_all(); levels = compute_levels(); }

            ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2(0, 0));
            if (ImPlot::BeginPlot("##plot", ImVec2(-1, -1))) { draw_plot(); ImPlot::EndPlot(); }
            ImPlot::PopStyleVar();
        });
    } else {
        heza::plotting::run_plot_window("HSCE Contour", [&]() { draw_plot(); });
    }
}

}  // namespace

void bind_plotting_matrix(py::module_& m) {
    m.def("plot_matrix", &plot_matrix_impl,
          py::arg("matrix"), py::arg("paint") = py::none(),
          "Heatmap de una matriz con resaltado opcional de celdas");

    m.def("plot_sparse_matrix", &plot_sparse_matrix_impl,
          py::arg("vals"), py::arg("rows"), py::arg("cols"),
          "Spy plot de una matriz dispersa (puntos por entrada no-cero)");

    m.def("plot_heatmap", &plot_heatmap_impl,
          py::arg("matrix"),
          py::arg("xmin"), py::arg("xmax"),
          py::arg("ymin"), py::arg("ymax"),
          "Heatmap de matriz con ejes reales [xmin,xmax] x [ymin,ymax]");

    m.def("plot_contour", &plot_contour_impl,
      py::arg("f"), py::arg("var1"), py::arg("var2"),
      py::arg("lim1_i"), py::arg("lim1_s"),
      py::arg("lim2_i"), py::arg("lim2_s"),
      py::arg("n") = 100, py::arg("levels") = 12,
      py::arg("controls") = nullptr,
      "Curvas de nivel con controles opcionales");
}