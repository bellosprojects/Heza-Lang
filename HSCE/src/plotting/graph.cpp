#include <heza/plotting/graph.hpp>
#include "plot_common.hpp"

#include <heza/atomic/atomic.hpp>
#include "imgui.h"
#include "implot.h"
#include "implot3d.h"

#include <algorithm>
#include <numeric>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <unordered_set>
#include <float.h>
#include <GLFW/glfw3.h>
#include <set>
#include <cstdio>
#include <cctype>

namespace py = pybind11;

namespace {
static void parse_color_into(const std::string& s, float out[4]) {
    if (s.empty()) {
        out[0] = 1.0f; out[1] = 0.3f; out[2] = 0.3f; out[3] = 1.0f;
        return;
    }
    if (s[0] == '#') {
        if (s.size() == 7) {
            int r = std::stoi(s.substr(1, 2), nullptr, 16);
            int g = std::stoi(s.substr(3, 2), nullptr, 16);
            int b = std::stoi(s.substr(5, 2), nullptr, 16);
            out[0] = r / 255.0f; out[1] = g / 255.0f; out[2] = b / 255.0f; out[3] = 1.0f;
            return;
        }
        if (s.size() == 4) {
            auto ex = [](char c) {
                int v = (c >= '0' && c <= '9') ? c - '0'
                      : (c >= 'a' && c <= 'f') ? c - 'a' + 10
                      : c - 'A' + 10;
                return v * 17;
            };
            out[0] = ex(s[1]) / 255.0f;
            out[1] = ex(s[2]) / 255.0f;
            out[2] = ex(s[3]) / 255.0f;
            out[3] = 1.0f;
            return;
        }
    }
    std::string lower;
    lower.reserve(s.size());
    for (char c : s) lower += (char)std::tolower((unsigned char)c);
    if (lower == "red")     { out[0]=1.0f; out[1]=0.3f; out[2]=0.3f; out[3]=1.0f; return; }
    if (lower == "green")   { out[0]=0.2f; out[1]=0.8f; out[2]=0.3f; out[3]=1.0f; return; }
    if (lower == "blue")    { out[0]=0.3f; out[1]=0.5f; out[2]=1.0f; out[3]=1.0f; return; }
    if (lower == "yellow")  { out[0]=1.0f; out[1]=0.9f; out[2]=0.2f; out[3]=1.0f; return; }
    if (lower == "cyan")    { out[0]=0.2f; out[1]=0.9f; out[2]=0.9f; out[3]=1.0f; return; }
    if (lower == "magenta") { out[0]=0.9f; out[1]=0.3f; out[2]=0.9f; out[3]=1.0f; return; }
    if (lower == "orange")  { out[0]=1.0f; out[1]=0.6f; out[2]=0.2f; out[3]=1.0f; return; }
    if (lower == "gray" || lower == "grey") { out[0]=0.5f; out[1]=0.5f; out[2]=0.5f; out[3]=1.0f; return; }
    if (lower == "white")   { out[0]=1.0f; out[1]=1.0f; out[2]=1.0f; out[3]=1.0f; return; }
    if (lower == "black")   { out[0]=0.0f; out[1]=0.0f; out[2]=0.0f; out[3]=1.0f; return; }
    throw std::invalid_argument("color: nombre o hex desconocido: '" + s + "'");
}
}

namespace heza::plotting {

// ─── Constructores ────────────────────────────────────────────────

GraphPtr make_line2d(const heza::core::ArithmeticExprPtr& expr,
                     const std::string& var,
                     double lim_i, double lim_s,
                     const std::string& dep_var,
                     const std::string& label)
{
    if (!expr) throw std::invalid_argument("G2D: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("G2D: lim_i debe ser < lim_s");
    auto g = std::make_shared<Graph>(GraphKind::Line2D, GraphGroup::Cartesian2D);
    g->expr = expr; g->var_name = var; g->dep_var = dep_var;
    g->lim_i = lim_i; g->lim_s = lim_s; g->n_points = 2000; g->label = label;
    return g;
}

GraphPtr make_area2d(const heza::core::ArithmeticExprPtr& expr,
                     const std::string& var,
                     double lim_i, double lim_s,
                     const std::string& label)
{
    if (!expr) throw std::invalid_argument("GArea: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("GArea: lim_i debe ser < lim_s");
    auto g = std::make_shared<Graph>(GraphKind::Area2D, GraphGroup::Cartesian2D);
    g->expr = expr; g->var_name = var;
    g->lim_i = lim_i; g->lim_s = lim_s; g->n_points = 2000; g->label = label;
    return g;
}

GraphPtr make_band2d(const heza::core::ArithmeticExprPtr& f_lo,
                     const heza::core::ArithmeticExprPtr& f_hi,
                     const std::string& var,
                     double lim_i, double lim_s,
                     const std::string& label)
{
    if (!f_lo || !f_hi) throw std::invalid_argument("GBand: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("GBand: lim_i debe ser < lim_s");
    auto g = std::make_shared<Graph>(GraphKind::Band2D, GraphGroup::Cartesian2D);
    g->expr = f_lo; g->expr2 = f_hi; g->var_name = var;
    g->lim_i = lim_i; g->lim_s = lim_s; g->n_points = 2000; g->label = label;
    return g;
}

GraphPtr make_stairs2d(const heza::core::ArithmeticExprPtr& expr,
                       const std::string& var,
                       double lim_i, double lim_s,
                       const std::string& label)
{
    if (!expr) throw std::invalid_argument("GStairs: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("GStairs: lim_i debe ser < lim_s");
    auto g = std::make_shared<Graph>(GraphKind::Stairs2D, GraphGroup::Cartesian2D);
    g->expr = expr; g->var_name = var;
    g->lim_i = lim_i; g->lim_s = lim_s; g->n_points = 2000; g->label = label;
    return g;
}

GraphPtr make_parametric2d(const heza::core::ArithmeticExprPtr& fx,
                           const heza::core::ArithmeticExprPtr& fy,
                           const std::string& var,
                           double lim_i, double lim_s,
                           const std::string& label)
{
    if (!fx || !fy) throw std::invalid_argument("GParametric2D: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("GParametric2D: lim_i debe ser < lim_s");
    auto g = std::make_shared<Graph>(GraphKind::Parametric2D, GraphGroup::Cartesian2D);
    g->expr = fx; g->expr2 = fy; g->var_name = var;
    g->lim_i = lim_i; g->lim_s = lim_s; g->n_points = 2000; g->label = label;
    return g;
}

GraphPtr make_bars(const std::vector<double>& values,
                   const std::vector<std::string>& labels,
                   const std::string& label)
{
    if (values.empty()) throw std::invalid_argument("GBars: sin valores");
    auto g = std::make_shared<Graph>(GraphKind::Bars, GraphGroup::Cartesian2D);
    g->ys = values;
    g->labels = labels;
    g->label = label;
    g->xs.resize(values.size());
    for (size_t i = 0; i < values.size(); ++i) g->xs[i] = (double)i;
    return g;
}

GraphPtr make_scatter2d(const std::vector<double>& xs,
                        const std::vector<double>& ys,
                        const std::string& label)
{
    if (xs.size() != ys.size()) throw std::invalid_argument("GScatter: xs y ys deben coincidir");
    if (xs.empty()) throw std::invalid_argument("GScatter: sin puntos");
    auto g = std::make_shared<Graph>(GraphKind::Scatter2D, GraphGroup::Cartesian2D);
    g->xs = xs; g->ys = ys; g->label = label;
    return g;
}

GraphPtr make_lines2d(const std::vector<double>& xs,
                      const std::vector<double>& ys,
                      const std::string& label)
{
    if (xs.size() != ys.size()) throw std::invalid_argument("GLines: xs y ys deben coincidir");
    if (xs.size() < 2) throw std::invalid_argument("GLines: al menos 2 puntos");
    auto g = std::make_shared<Graph>(GraphKind::Lines2D, GraphGroup::Cartesian2D);
    g->xs = xs; g->ys = ys; g->label = label;
    return g;
}

GraphPtr make_stems(const std::vector<double>& xs,
                    const std::vector<double>& ys,
                    const std::string& label)
{
    if (xs.size() != ys.size()) throw std::invalid_argument("GStems: xs y ys deben coincidir");
    if (xs.empty()) throw std::invalid_argument("GStems: sin puntos");
    auto g = std::make_shared<Graph>(GraphKind::Stems, GraphGroup::Cartesian2D);
    g->xs = xs; g->ys = ys; g->label = label;
    return g;
}

GraphPtr make_histogram(const std::vector<double>& values,
                        int bins,
                        const std::string& label)
{
    if (values.empty()) throw std::invalid_argument("GHistogram: sin datos");
    if (bins < 1) bins = 1;
    if (bins > 10000) bins = 10000;
    auto g = std::make_shared<Graph>(GraphKind::Histogram, GraphGroup::Cartesian2D);
    g->xs = values;   // datos crudos
    g->bins = bins;
    g->label = label;
    return g;
}

GraphPtr make_error_bars(const std::vector<double>& xs,
                         const std::vector<double>& ys,
                         const std::vector<double>& errs,
                         const std::string& axis,
                         const std::string& label)
{
    if (xs.size() != ys.size() || xs.size() != errs.size())
        throw std::invalid_argument("GErrorBars: xs/ys/errs deben coincidir");
    if (xs.empty()) throw std::invalid_argument("GErrorBars: sin puntos");
    if (axis != "x" && axis != "y")
        throw std::invalid_argument("GErrorBars: axis debe ser 'x' o 'y'");
    auto g = std::make_shared<Graph>(GraphKind::ErrorBars, GraphGroup::Cartesian2D);
    g->xs = xs; g->ys = ys; g->errs = errs;
    g->err_axis = axis; g->label = label;
    return g;
}

// ─── Tanda 2: constructores ──────────────────────────────────────

GraphPtr make_matrix(const heza::core::TupleExpr& matrix,
                     std::shared_ptr<heza::sets::FiniteSet> paint,
                     const std::string& label)
{
    const int n_rows = (int)matrix.cardinality()->to_double();
    if (n_rows == 0) throw std::invalid_argument("GMatrix: matriz vacia");

    std::vector<float> flat;
    int n_cols = -1;
    for (int r = 0; r < n_rows; ++r) {
        auto row_expr = matrix.extract(r);
        auto row_tuple = std::dynamic_pointer_cast<const heza::core::TupleExpr>(row_expr);
        if (!row_tuple) throw std::invalid_argument("GMatrix: cada fila debe ser tupla");
        const int cols = (int)row_tuple->cardinality()->to_double();
        if (n_cols < 0) n_cols = cols;
        else if (cols != n_cols) throw std::invalid_argument("GMatrix: filas de distinto tamano");
        flat.reserve((size_t)n_rows * n_cols);
        for (int c = 0; c < cols; ++c) {
            auto cell = row_tuple->extract(c);
            auto arith = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(cell);
            if (!arith) throw std::invalid_argument("GMatrix: celda no aritmetica");
            flat.push_back((float)arith->to_double());
        }
    }

    std::vector<double> paint_values;
    if (paint) {
        for (const auto& item : paint->get_iter()) {
            auto arith = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(item);
            if (arith) paint_values.push_back(arith->to_double());
        }
    }

    auto g = std::make_shared<Graph>(GraphKind::Matrix, GraphGroup::Matrix);
    g->flat_matrix = std::move(flat);
    g->n_rows = n_rows;
    g->n_cols = n_cols;
    g->label = label;
    g->tight_bounds = true;

    if (!paint_values.empty()) {
        g->paint_mask.assign((size_t)n_rows * n_cols, 0.0f);
        for (int r = 0; r < n_rows; ++r) {
            for (int c = 0; c < n_cols; ++c) {
                const float v = g->flat_matrix[r * n_cols + c];
                for (double p : paint_values) {
                    if (std::abs((double)v - p) < 1e-9) {
                        g->paint_mask[r * n_cols + c] = 1.0f;
                        break;
                    }
                }
            }
        }
    }
    return g;
}

GraphPtr make_heatmap(const heza::core::TupleExpr& matrix,
                      double xmin, double xmax, double ymin, double ymax,
                      const std::string& label)
{
    auto g = make_matrix(matrix, nullptr, label);
    g->kind = GraphKind::Heatmap;
    g->group = GraphGroup::Cartesian2D;
    g->hm_xmin = xmin; g->hm_xmax = xmax;
    g->hm_ymin = ymin; g->hm_ymax = ymax;
    return g;
}

GraphPtr make_sparse_matrix(const std::vector<double>& vals,
                            const std::vector<int>& rows,
                            const std::vector<int>& cols,
                            const std::string& label)
{
    if (vals.size() != rows.size() || vals.size() != cols.size())
        throw std::invalid_argument("GSparseMatrix: vals/rows/cols deben coincidir");
    if (vals.empty()) throw std::invalid_argument("GSparseMatrix: no hay elementos");

    auto g = std::make_shared<Graph>(GraphKind::SparseMatrix, GraphGroup::Matrix);
    g->xs.resize(vals.size());
    g->ys.resize(vals.size());
    g->errs.resize(vals.size());
    for (size_t i = 0; i < vals.size(); ++i) {
        if (rows[i] < 0 || cols[i] < 0)
            throw std::invalid_argument("GSparseMatrix: filas y columnas >= 0");
        g->xs[i] = (double)rows[i];
        g->ys[i] = (double)cols[i];
        g->errs[i] = vals[i];
    }
    g->label = label;
    g->tight_bounds = true;
    return g;
}

GraphPtr make_contour(const heza::core::ArithmeticExprPtr& f,
                      const std::string& var1_name, const std::string& var2_name,
                      double lim1_i, double lim1_s,
                      double lim2_i, double lim2_s,
                      int n, int n_levels,
                      const std::string& label)
{
    if (!f) throw std::invalid_argument("GContour: expresion nula");
    if (lim1_i >= lim1_s || lim2_i >= lim2_s)
        throw std::invalid_argument("GContour: limites invalidos");
    if (n < 2) n = 2;
    if (n > 500) n = 500;
    if (n_levels < 2) n_levels = 2;
    if (n_levels > 64) n_levels = 64;

    auto g = std::make_shared<Graph>(GraphKind::Contour, GraphGroup::Cartesian2D);
    g->expr = f;
    g->var_name = var1_name;
    g->var2_name = var2_name;
    g->lim_i = lim1_i; g->lim_s = lim1_s;
    g->lim2_i = lim2_i; g->lim2_s = lim2_s;
    g->n_points = n;              // usamos n_points como "n" de grilla
    g->n_levels = n_levels;
    g->label = label;
    g->tight_bounds = true;
    return g;
}

// ─── Tanda 3: 3D ─────────────────────────────────────────────────

GraphPtr make_line3d(const std::vector<double>& xs,
                     const std::vector<double>& ys,
                     const std::vector<double>& zs,
                     const std::string& label)
{
    if (xs.size() != ys.size() || xs.size() != zs.size())
        throw std::invalid_argument("GLine3D: xs/ys/zs deben coincidir");
    if (xs.size() < 2) throw std::invalid_argument("GLine3D: al menos 2 puntos");
    auto g = std::make_shared<Graph>(GraphKind::Line3D, GraphGroup::Space3D);
    g->xs = xs; g->ys = ys; g->zs = zs; g->label = label;
    return g;
}

GraphPtr make_scatter3d(const std::vector<double>& xs,
                        const std::vector<double>& ys,
                        const std::vector<double>& zs,
                        const std::string& label)
{
    if (xs.size() != ys.size() || xs.size() != zs.size())
        throw std::invalid_argument("GScatter3D: xs/ys/zs deben coincidir");
    if (xs.empty()) throw std::invalid_argument("GScatter3D: sin puntos");
    auto g = std::make_shared<Graph>(GraphKind::Scatter3D, GraphGroup::Space3D);
    g->xs = xs; g->ys = ys; g->zs = zs; g->label = label;
    return g;
}

GraphPtr make_surface3d(const std::vector<double>& xs,
                        const std::vector<double>& ys,
                        const std::vector<double>& zs,
                        int n_cols, int n_rows,
                        const std::string& label)
{
    const size_t expected = (size_t)n_cols * n_rows;
    if (xs.size() != expected || ys.size() != expected || zs.size() != expected)
        throw std::invalid_argument("GSurface3D: se esperaba n_cols*n_rows elementos");
    if (n_cols < 2 || n_rows < 2)
        throw std::invalid_argument("GSurface3D: n_cols y n_rows >= 2");
    auto g = std::make_shared<Graph>(GraphKind::Surface3D, GraphGroup::Space3D);
    g->xs = xs; g->ys = ys; g->zs = zs;
    g->n_cols = n_cols; g->n_rows = n_rows;
    g->label = label;
    return g;
}

GraphPtr make_parametric3d(const heza::core::ArithmeticExprPtr& fx,
                           const heza::core::ArithmeticExprPtr& fy,
                           const heza::core::ArithmeticExprPtr& fz,
                           const std::string& var,
                           double lim_i, double lim_s,
                           const std::string& label)
{
    if (!fx || !fy || !fz) throw std::invalid_argument("GParametric3D: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("GParametric3D: lim_i < lim_s");
    auto g = std::make_shared<Graph>(GraphKind::Parametric3D, GraphGroup::Space3D);
    g->expr = fx; g->expr2 = fy; g->expr3 = fz;
    g->var_name = var;
    g->lim_i = lim_i; g->lim_s = lim_s;
    g->n_points = 1000;
    g->label = label;
    return g;
}

GraphPtr make_surface_fn3d(const heza::core::ArithmeticExprPtr& f,
                           const std::string& var1, const std::string& var2,
                           double lim1_i, double lim1_s,
                           double lim2_i, double lim2_s,
                           int n, const std::string& label)
{
    if (!f) throw std::invalid_argument("GSurfaceFn3D: expresion nula");
    if (lim1_i >= lim1_s || lim2_i >= lim2_s)
        throw std::invalid_argument("GSurfaceFn3D: limites invalidos");
    if (n < 2) n = 2;
    if (n > 5000) n = 5000;
    auto g = std::make_shared<Graph>(GraphKind::SurfaceFn3D, GraphGroup::Space3D);
    g->expr = f;
    g->var_name = var1; g->var2_name = var2;
    g->lim_i = lim1_i; g->lim_s = lim1_s;
    g->lim2_i = lim2_i; g->lim2_s = lim2_s;
    g->n_rows = n; g->n_cols = n;
    g->label = label;
    return g;
}

// ─── Tanda 4: VectorField + Network ──────────────────────────────

GraphPtr make_vector_field(const std::vector<double>& xs,
                           const std::vector<double>& ys,
                           const std::vector<double>& us,
                           const std::vector<double>& vs,
                           const std::string& label)
{
    const size_t n = xs.size();
    if (ys.size() != n || us.size() != n || vs.size() != n)
        throw std::invalid_argument("GVectorField: los 4 arrays deben coincidir");
    if (n == 0) throw std::invalid_argument("GVectorField: sin puntos");
    auto g = std::make_shared<Graph>(GraphKind::VectorField, GraphGroup::Cartesian2D);
    g->xs = xs; g->ys = ys; g->us = us; g->vs = vs; g->label = label;
    return g;
}

GraphPtr make_network(const std::vector<int>& src,
                      const std::vector<int>& tgt,
                      const std::vector<double>& vals,
                      int n_cols, const std::string& label)
{
    if (src.size() != tgt.size() || src.size() != vals.size())
        throw std::invalid_argument("GNetwork: sources/targets/values deben coincidir");
    if (src.empty() || n_cols <= 0)
        throw std::invalid_argument("GNetwork: datos vacios o n_cols invalido");
    auto g = std::make_shared<Graph>(GraphKind::Network, GraphGroup::Network);
    g->net_src = src; g->net_tgt = tgt; g->net_val = vals;
    g->net_n_cols = n_cols;
    g->label = label;
    g->tight_bounds = true;
    return g;
}

// ─── Tanda 5: Polar, ContourFilled, BoxPlot, Violin, Histogram2D ──

GraphPtr make_polar(const heza::core::ArithmeticExprPtr& r_expr,
                    const std::string& theta_var,
                    double lim_i, double lim_s,
                    const std::string& label)
{
    if (!r_expr) throw std::invalid_argument("GPolar: expresion nula");
    if (lim_i >= lim_s) throw std::invalid_argument("GPolar: lim_i < lim_s");
    auto g = std::make_shared<Graph>(GraphKind::Polar2D, GraphGroup::Cartesian2D);
    g->expr = r_expr;
    g->var_name = theta_var;
    g->lim_i = lim_i; g->lim_s = lim_s;
    g->n_points = 2000;
    g->label = label;
    return g;
}

GraphPtr make_contour_filled(const heza::core::ArithmeticExprPtr& f,
                             const std::string& var1, const std::string& var2,
                             double lim1_i, double lim1_s,
                             double lim2_i, double lim2_s,
                             int n, int n_levels,
                             const std::string& label)
{
    auto g = make_contour(f, var1, var2, lim1_i, lim1_s, lim2_i, lim2_s,
                          n, n_levels, label);
    g->kind = GraphKind::ContourFilled;
    return g;
}

GraphPtr make_boxplot(const std::vector<std::vector<double>>& datasets,
                      const std::vector<std::string>& labels,
                      const std::string& label)
{
    if (datasets.empty()) throw std::invalid_argument("GBoxPlot: sin datasets");
    for (auto& d : datasets) {
        if (d.empty()) throw std::invalid_argument("GBoxPlot: dataset vacio");
    }
    auto g = std::make_shared<Graph>(GraphKind::BoxPlot, GraphGroup::Cartesian2D);
    g->datasets = datasets;
    g->labels = labels;
    g->label = label;
    return g;
}

GraphPtr make_violin(const std::vector<std::vector<double>>& datasets,
                     const std::vector<std::string>& labels,
                     const std::string& label)
{
    if (datasets.empty()) throw std::invalid_argument("GViolin: sin datasets");
    for (auto& d : datasets) {
        if (d.empty()) throw std::invalid_argument("GViolin: dataset vacio");
    }
    auto g = std::make_shared<Graph>(GraphKind::Violin, GraphGroup::Cartesian2D);
    g->datasets = datasets;
    g->labels = labels;
    g->label = label;
    return g;
}

GraphPtr make_histogram2d(const std::vector<double>& xs,
                          const std::vector<double>& ys,
                          int bins,
                          const std::string& label)
{
    if (xs.size() != ys.size()) throw std::invalid_argument("GHistogram2D: xs y ys deben coincidir");
    if (xs.empty()) throw std::invalid_argument("GHistogram2D: sin datos");
    if (bins < 2) bins = 2;
    if (bins > 500) bins = 500;
    auto g = std::make_shared<Graph>(GraphKind::Histogram2D, GraphGroup::Cartesian2D);
    g->xs = xs;
    g->ys = ys;
    g->bins = bins;
    g->label = label;
    return g;
}

// ─── Tanda 6 ─────────────────────────────────────────────────────

GraphPtr make_annotated(const std::vector<double>& xs,
                        const std::vector<double>& ys,
                        const std::vector<std::string>& texts,
                        const std::string& label)
{
    if (xs.size() != ys.size()) throw std::invalid_argument("GAnnotated: xs y ys deben coincidir");
    if (xs.size() != texts.size()) throw std::invalid_argument("GAnnotated: xs y texts deben coincidir");
    if (xs.empty()) throw std::invalid_argument("GAnnotated: sin puntos");
    auto g = std::make_shared<Graph>(GraphKind::Annotated, GraphGroup::Cartesian2D);
    g->xs = xs; g->ys = ys; g->texts = texts; g->label = label;
    return g;
}

GraphPtr make_pie(const std::vector<double>& values,
                  const std::vector<std::string>& labels,
                  const std::string& label)
{
    if (values.empty()) throw std::invalid_argument("GPie: sin valores");
    for (double v : values) if (v < 0) throw std::invalid_argument("GPie: valores deben ser >= 0");
    auto g = std::make_shared<Graph>(GraphKind::Pie, GraphGroup::Cartesian2D);
    g->ys = values;
    g->labels = labels;
    g->label = label;
    return g;
}

GraphPtr make_image(const std::vector<double>& data,
                    int width, int height, int channels,
                    double xmin, double xmax, double ymin, double ymax,
                    const std::string& label)
{
    if (width <= 0 || height <= 0) throw std::invalid_argument("GImage: dimensiones invalidas");
    if (channels != 3 && channels != 4) throw std::invalid_argument("GImage: channels debe ser 3 o 4");
    const size_t expected = (size_t)width * height * channels;
    if (data.size() != expected)
        throw std::invalid_argument("GImage: tamano de data no coincide con width*height*channels");

    auto g = std::make_shared<Graph>(GraphKind::Image, GraphGroup::Cartesian2D);
    g->img_data.resize(expected);
    for (size_t i = 0; i < expected; ++i) g->img_data[i] = (float)data[i];
    g->img_w = width; g->img_h = height; g->img_channels = channels;
    g->hm_xmin = xmin; g->hm_xmax = xmax; g->hm_ymin = ymin; g->hm_ymax = ymax;
    g->label = label;
    g->tight_bounds = true;
    return g;
}

GraphPtr make_quiver_from_fn(const heza::core::ArithmeticExprPtr& fx,
                             const heza::core::ArithmeticExprPtr& fy,
                             const std::string& var1, double lim1_i, double lim1_s,
                             const std::string& var2, double lim2_i, double lim2_s,
                             int n, const std::string& label)
{
    if (!fx || !fy) throw std::invalid_argument("GQuiverFromFn: expresion nula");
    if (lim1_i >= lim1_s || lim2_i >= lim2_s)
        throw std::invalid_argument("GQuiverFromFn: limites invalidos");
    if (n < 2) n = 2;
    if (n > 100) n = 100;
    auto g = std::make_shared<Graph>(GraphKind::QuiverFromFn, GraphGroup::Cartesian2D);
    g->expr = fx; g->expr2 = fy;
    g->var_name = var1; g->var2_name = var2;
    g->lim_i = lim1_i; g->lim_s = lim1_s;
    g->lim2_i = lim2_i; g->lim2_s = lim2_s;
    g->n_rows = n; g->n_cols = n;
    g->label = label;
    return g;
}

GraphPtr make_streamlines(const heza::core::ArithmeticExprPtr& fx,
                          const heza::core::ArithmeticExprPtr& fy,
                          const std::string& var1, double lim1_i, double lim1_s,
                          const std::string& var2, double lim2_i, double lim2_s,
                          int n_seeds, int n_steps, double step_size,
                          const std::string& label)
{
    if (!fx || !fy) throw std::invalid_argument("GStreamlines: expresion nula");
    if (lim1_i >= lim1_s || lim2_i >= lim2_s)
        throw std::invalid_argument("GStreamlines: limites invalidos");
    if (n_seeds < 1) n_seeds = 1;
    if (n_seeds > 1000) n_seeds = 1000;
    if (n_steps < 5) n_steps = 5;
    if (n_steps > 5000) n_steps = 5000;
    if (step_size <= 0) step_size = 0.02;
    auto g = std::make_shared<Graph>(GraphKind::Streamlines, GraphGroup::Cartesian2D);
    g->expr = fx; g->expr2 = fy;
    g->var_name = var1; g->var2_name = var2;
    g->lim_i = lim1_i; g->lim_s = lim1_s;
    g->lim2_i = lim2_i; g->lim2_s = lim2_s;
    g->n_points = n_seeds;      // seeds
    g->n_steps = n_steps;
    g->step_size = step_size;
    g->label = label;
    return g;
}

// ─── Tanda 7 ─────────────────────────────────────────────────────

GraphPtr make_wireframe(const std::vector<double>& xs,
                        const std::vector<double>& ys,
                        const std::vector<double>& zs,
                        int n_cols, int n_rows,
                        const std::string& label)
{
    const size_t expected = (size_t)n_cols * n_rows;
    if (xs.size() != expected || ys.size() != expected || zs.size() != expected)
        throw std::invalid_argument("GWireframe: se esperaba n_cols*n_rows elementos");
    if (n_cols < 2 || n_rows < 2)
        throw std::invalid_argument("GWireframe: n_cols y n_rows >= 2");
    auto g = std::make_shared<Graph>(GraphKind::Wireframe, GraphGroup::Space3D);
    g->xs = xs; g->ys = ys; g->zs = zs;
    g->n_cols = n_cols; g->n_rows = n_rows;
    g->label = label;
    return g;
}

GraphPtr make_wireframe_fn(const heza::core::ArithmeticExprPtr& f,
                           const std::string& var1, const std::string& var2,
                           double lim1_i, double lim1_s,
                           double lim2_i, double lim2_s,
                           int n, const std::string& label)
{
    if (!f) throw std::invalid_argument("GWireframeFn: expresion nula");
    if (lim1_i >= lim1_s || lim2_i >= lim2_s)
        throw std::invalid_argument("GWireframeFn: limites invalidos");
    if (n < 2) n = 2;
    if (n > 500) n = 500;
    auto g = std::make_shared<Graph>(GraphKind::Wireframe, GraphGroup::Space3D);
    g->expr = f; g->var_name = var1; g->var2_name = var2;
    g->lim_i = lim1_i; g->lim_s = lim1_s;
    g->lim2_i = lim2_i; g->lim2_s = lim2_s;
    g->n_cols = n; g->n_rows = n;
    g->label = label;
    return g;
}

GraphPtr make_scatter3d_color(const std::vector<double>& xs,
                              const std::vector<double>& ys,
                              const std::vector<double>& zs,
                              const std::vector<double>& cs,
                              const std::string& label)
{
    if (xs.size() != ys.size() || xs.size() != zs.size() || xs.size() != cs.size())
        throw std::invalid_argument("GScatter3DColor: xs/ys/zs/cs deben coincidir");
    if (xs.empty()) throw std::invalid_argument("GScatter3DColor: sin puntos");
    auto g = std::make_shared<Graph>(GraphKind::Scatter3DColor, GraphGroup::Space3D);
    g->xs = xs; g->ys = ys; g->zs = zs; g->cs = cs; g->label = label;
    return g;
}

GraphPtr make_bars3d(const std::vector<double>& xs,
                     const std::vector<double>& ys,
                     const std::vector<double>& zs,
                     const std::string& label)
{
    if (xs.size() != ys.size() || xs.size() != zs.size())
        throw std::invalid_argument("GBars3D: xs/ys/zs deben coincidir");
    if (xs.empty()) throw std::invalid_argument("GBars3D: sin barras");
    auto g = std::make_shared<Graph>(GraphKind::Bars3D, GraphGroup::Space3D);
    g->xs = xs; g->ys = ys; g->zs = zs; g->label = label;
    return g;
}

GraphPtr make_polar_bars(const std::vector<double>& values,
                         const std::vector<std::string>& labels,
                         const std::string& label)
{
    if (values.empty()) throw std::invalid_argument("GPolarBars: sin valores");
    for (double v : values) if (v < 0) throw std::invalid_argument("GPolarBars: valores >= 0");
    auto g = std::make_shared<Graph>(GraphKind::PolarBars, GraphGroup::Cartesian2D);
    g->ys = values;
    g->labels = labels;
    g->label = label;
    g->tight_bounds = true;
    return g;
}

GraphPtr make_ref_line(const std::vector<double>& values,
                       const std::string& axis,
                       const std::string& label,
                       const std::string& color)
{
    if (values.empty()) throw std::invalid_argument("GRefLine: sin valores");
    if (axis != "x" && axis != "y")
        throw std::invalid_argument("GRefLine: axis debe ser 'x' o 'y'");
    auto g = std::make_shared<Graph>(GraphKind::RefLine, GraphGroup::Cartesian2D);
    g->ref_values = values;
    g->ref_axis = axis;
    g->label = label;
    parse_color_into(color, g->ref_color);
    return g;
}

GraphPtr make_ref_region(double x0, double x1, double y0, double y1,
                         float alpha, const std::string& label,
                         const std::string& color)
{
    auto g = std::make_shared<Graph>(GraphKind::RefRegion, GraphGroup::Cartesian2D);
    g->ref_x0_inf = std::isinf(x0) && x0 < 0;
    g->ref_x1_inf = std::isinf(x1) && x1 > 0;
    g->ref_y0_inf = std::isinf(y0) && y0 < 0;
    g->ref_y1_inf = std::isinf(y1) && y1 > 0;
    g->ref_x0 = g->ref_x0_inf ? 0 : x0;
    g->ref_x1 = g->ref_x1_inf ? 0 : x1;
    g->ref_y0 = g->ref_y0_inf ? 0 : y0;
    g->ref_y1 = g->ref_y1_inf ? 0 : y1;
    g->ref_alpha = alpha;
    g->label = label;
    parse_color_into(color, g->ref_color);
    return g;
}

void Graph::set_y_axis(int a) {
    if (a != 1 && a != 2)
        throw std::invalid_argument("set_y_axis: axis debe ser 1 o 2");
    y_axis = a;
}

// ─── Section ──────────────────────────────────────────────────────

Section::Section(std::vector<GraphPtr> gs, std::string t,
                 std::shared_ptr<ControlList> c,
                 StylePtr s)
    : title(std::move(t)), graphs(std::move(gs)),
      controls(std::move(c)), style(std::move(s))
{
    if (graphs.empty()) throw std::invalid_argument("Section: sin graphs");
    group = graphs[0]->group;
    for (auto& g : graphs) {
        if (g->group != group)
            throw std::invalid_argument("Section: graphs de grupos distintos");
    }
    std::vector<ControlSpec> items;
    if (controls) items = controls->items();
    for (auto& g : graphs) g->recompute(items);
}

// ─── Helpers ──────────────────────────────────────────────────────

void Graph::assert_no_free_vars(const heza::core::ArithmeticExprPtr& reduced) const {
    heza::core::Substitution probe;
    probe[var_name] = std::make_shared<heza::atomic::NumberExpr>(
        0.5 * (lim_i + lim_s));
    if (!dep_var.empty()) {
        probe[dep_var] = std::make_shared<heza::atomic::NumberExpr>(1.0);
    }
    auto test = reduced->subs(probe);
    auto test_arith = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(test);
    if (!test_arith || !test_arith->is_numeric()) {
        throw std::runtime_error(
            "Graph: la expresion tiene variables libres sin sustituir. "
            "Usa controls(...) para cada variable libre, o sustituyelas con eval().");
    }
}

void Graph::assert_no_free_vars_2(const heza::core::ArithmeticExprPtr& reduced) const {
    heza::core::Substitution probe;
    probe[var_name]  = std::make_shared<heza::atomic::NumberExpr>(0.5 * (lim_i + lim_s));
    probe[var2_name] = std::make_shared<heza::atomic::NumberExpr>(0.5 * (lim2_i + lim2_s));
    auto test = reduced->subs(probe);
    auto test_arith = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(test);
    if (!test_arith || !test_arith->is_numeric()) {
        throw std::runtime_error(
            "Graph: la expresion tiene variables libres sin sustituir. "
            "Usa controls(...) para cada variable libre.");
    }
}

// ─── Graph::recompute ────────────────────────────────────────────

void Graph::recompute(const std::vector<ControlSpec>& controls) {
    switch (kind) {
    case GraphKind::Line2D:
    case GraphKind::Area2D:
    case GraphKind::Stairs2D: {
        auto reduced = controls.empty()
            ? expr
            : reduce_with_controls(expr, controls);
        assert_no_free_vars(reduced);
        ys = evaluate_series(reduced, var_name, dep_var, lim_i, lim_s, n_points);
        xs.resize(n_points);
        double step = (lim_s - lim_i) / (double)(n_points - 1);
        for (size_t k = 0; k < n_points; ++k) xs[k] = lim_i + k * step;
        break;
    }
    case GraphKind::Band2D: {
        auto r_lo = controls.empty() ? expr : reduce_with_controls(expr, controls);
        auto r_hi = controls.empty() ? expr2 : reduce_with_controls(expr2, controls);
        assert_no_free_vars(r_lo);
        assert_no_free_vars(r_hi);
        ys  = evaluate_series(r_lo, var_name, "", lim_i, lim_s, n_points);
        ys2 = evaluate_series(r_hi, var_name, "", lim_i, lim_s, n_points);
        xs.resize(n_points);
        double step = (lim_s - lim_i) / (double)(n_points - 1);
        for (size_t k = 0; k < n_points; ++k) xs[k] = lim_i + k * step;
        break;
    }
    case GraphKind::Parametric2D: {
        auto rfx = controls.empty() ? expr : reduce_with_controls(expr, controls);
        auto rfy = controls.empty() ? expr2 : reduce_with_controls(expr2, controls);
        assert_no_free_vars(rfx);
        assert_no_free_vars(rfy);
        xs.resize(n_points); ys.resize(n_points);
        double step = (lim_s - lim_i) / (double)(n_points - 1);
        for (size_t k = 0; k < n_points; ++k) {
            const double t = lim_i + k * step;
            heza::core::Substitution sub;
            sub[var_name] = std::make_shared<heza::atomic::NumberExpr>(t);
            try {
                auto rx = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfx->subs(sub));
                auto ry = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfy->subs(sub));
                xs[k] = rx ? rx->to_double() : std::nan("");
                ys[k] = ry ? ry->to_double() : std::nan("");
            } catch (...) { xs[k] = ys[k] = std::nan(""); }
        }
        break;
    }
    case GraphKind::ContourFilled:
    case GraphKind::Contour: {
        auto reduced = controls.empty() ? expr : reduce_with_controls(expr, controls);
        assert_no_free_vars_2(reduced);
        const int n = n_points;
        flat_matrix.resize((size_t)n * n);
        n_rows = n_cols = n;
        const double step1 = (lim_s - lim_i) / (n - 1);
        const double step2 = (lim2_s - lim2_i) / (n - 1);
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                const int idx = j + i * n;
                heza::core::Substitution sub;
                sub[var_name]  = std::make_shared<heza::atomic::NumberExpr>(lim_i + j * step1);
                sub[var2_name] = std::make_shared<heza::atomic::NumberExpr>(lim2_i + i * step2);
                try {
                    auto rz = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(reduced->subs(sub));
                    flat_matrix[idx] = rz ? (float)rz->to_double() : std::nanf("");
                } catch (...) { flat_matrix[idx] = std::nanf(""); }
            }
        }
        float vmin =  std::numeric_limits<float>::infinity();
        float vmax = -std::numeric_limits<float>::infinity();
        for (float v : flat_matrix) {
            if (!std::isfinite(v)) continue;
            vmin = std::min(vmin, v); vmax = std::max(vmax, v);
        }
        if (!std::isfinite(vmin) || !std::isfinite(vmax) || vmin == vmax) {
            vmin = -1.0f; vmax = 1.0f;
        }
        levels.resize(n_levels);
        for (int k = 0; k < n_levels; ++k)
            levels[k] = vmin + (vmax - vmin) * (float)k / (float)(n_levels - 1);
        break;
    }
    case GraphKind::Parametric3D: {
        auto rfx = controls.empty() ? expr  : reduce_with_controls(expr,  controls);
        auto rfy = controls.empty() ? expr2 : reduce_with_controls(expr2, controls);
        auto rfz = controls.empty() ? expr3 : reduce_with_controls(expr3, controls);
        assert_no_free_vars(rfx);
        assert_no_free_vars(rfy);
        assert_no_free_vars(rfz);
        xs.resize(n_points); ys.resize(n_points); zs.resize(n_points);
        double step = (lim_s - lim_i) / (double)(n_points - 1);
        for (size_t k = 0; k < n_points; ++k) {
            const double t = lim_i + k * step;
            heza::core::Substitution sub;
            sub[var_name] = std::make_shared<heza::atomic::NumberExpr>(t);
            try {
                auto rx = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfx->subs(sub));
                auto ry = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfy->subs(sub));
                auto rz = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfz->subs(sub));
                xs[k] = rx ? rx->to_double() : std::nan("");
                ys[k] = ry ? ry->to_double() : std::nan("");
                zs[k] = rz ? rz->to_double() : std::nan("");
            } catch (...) { xs[k] = ys[k] = zs[k] = std::nan(""); }
        }
        break;
    }
    case GraphKind::SurfaceFn3D: {
        auto reduced = controls.empty() ? expr : reduce_with_controls(expr, controls);
        assert_no_free_vars_2(reduced);
        const int n = n_cols;
        const size_t total = (size_t)n * n;
        xs.resize(total); ys.resize(total); zs.resize(total);
        const double step1 = (lim_s - lim_i) / (n - 1);
        const double step2 = (lim2_s - lim2_i) / (n - 1);
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                const int idx = j + i * n;
                const double v1 = lim_i + j * step1;
                const double v2 = lim2_i + i * step2;
                xs[idx] = v1;
                ys[idx] = v2;
                heza::core::Substitution sub;
                sub[var_name]  = std::make_shared<heza::atomic::NumberExpr>(v1);
                sub[var2_name] = std::make_shared<heza::atomic::NumberExpr>(v2);
                try {
                    auto rz = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(reduced->subs(sub));
                    zs[idx] = rz ? rz->to_double() : std::nan("");
                } catch (...) { zs[idx] = std::nan(""); }
            }
        }
        break;
    }
        case GraphKind::Polar2D: {
        auto reduced = controls.empty() ? expr : reduce_with_controls(expr, controls);
        assert_no_free_vars(reduced);
        xs.resize(n_points); ys.resize(n_points);
        double step = (lim_s - lim_i) / (double)(n_points - 1);
        for (size_t k = 0; k < n_points; ++k) {
            const double theta = lim_i + k * step;
            heza::core::Substitution sub;
            sub[var_name] = std::make_shared<heza::atomic::NumberExpr>(theta);
            try {
                auto r = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(reduced->subs(sub));
                if (r && std::isfinite(r->to_double())) {
                    const double rv = r->to_double();
                    xs[k] = rv * std::cos(theta);
                    ys[k] = rv * std::sin(theta);
                } else {
                    xs[k] = ys[k] = std::nan("");
                }
            } catch (...) { xs[k] = ys[k] = std::nan(""); }
        }
        break;
    }
        case GraphKind::QuiverFromFn: {
        auto rfx = controls.empty() ? expr  : reduce_with_controls(expr,  controls);
        auto rfy = controls.empty() ? expr2 : reduce_with_controls(expr2, controls);
        assert_no_free_vars_2(rfx);
        assert_no_free_vars_2(rfy);
        const int n = n_cols;
        const size_t total = (size_t)n * n;
        xs.resize(total); ys.resize(total);
        us.resize(total); vs.resize(total);
        const double step1 = (lim_s - lim_i) / (n - 1);
        const double step2 = (lim2_s - lim2_i) / (n - 1);
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                const int idx = j + i * n;
                const double v1 = lim_i + j * step1;
                const double v2 = lim2_i + i * step2;
                xs[idx] = v1; ys[idx] = v2;
                heza::core::Substitution sub;
                sub[var_name]  = std::make_shared<heza::atomic::NumberExpr>(v1);
                sub[var2_name] = std::make_shared<heza::atomic::NumberExpr>(v2);
                try {
                    auto r1 = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfx->subs(sub));
                    auto r2 = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfy->subs(sub));
                    us[idx] = r1 ? r1->to_double() : 0.0;
                    vs[idx] = r2 ? r2->to_double() : 0.0;
                } catch (...) { us[idx] = vs[idx] = 0.0; }
            }
        }
        break;
    }
    case GraphKind::Streamlines: {
        auto rfx = controls.empty() ? expr  : reduce_with_controls(expr,  controls);
        auto rfy = controls.empty() ? expr2 : reduce_with_controls(expr2, controls);
        assert_no_free_vars_2(rfx);
        assert_no_free_vars_2(rfy);

        auto eval_field = [&](double x, double y, double& fx_out, double& fy_out) {
            heza::core::Substitution sub;
            sub[var_name]  = std::make_shared<heza::atomic::NumberExpr>(x);
            sub[var2_name] = std::make_shared<heza::atomic::NumberExpr>(y);
            try {
                auto r1 = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfx->subs(sub));
                auto r2 = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rfy->subs(sub));
                fx_out = r1 ? r1->to_double() : 0.0;
                fy_out = r2 ? r2->to_double() : 0.0;
            } catch (...) { fx_out = fy_out = 0.0; }
        };

        // Seeds distribuidas en una grilla cuadrada dentro del dominio
        const int n_seeds = n_points;
        const int per_side = std::max(1, (int)std::ceil(std::sqrt((double)n_seeds)));
        const double sx = (lim_s - lim_i) / (per_side + 1);
        const double sy = (lim2_s - lim2_i) / (per_side + 1);

        datasets.clear();
        datasets.reserve(n_seeds);

        for (int si = 0; si < per_side && (int)datasets.size() < n_seeds; ++si) {
            for (int sj = 0; sj < per_side && (int)datasets.size() < n_seeds; ++sj) {
                double x = lim_i + (sj + 1) * sx;
                double y = lim2_i + (si + 1) * sy;
                std::vector<double> traj;
                traj.reserve((n_steps + 1) * 2);
                traj.push_back(x); traj.push_back(y);
                bool escaped = false;
                for (int st = 0; st < n_steps; ++st) {
                    double fx1, fy1, fx2, fy2, fx3, fy3, fx4, fy4;
                    eval_field(x, y, fx1, fy1);
                    // RK4
                    double k1x = fx1, k1y = fy1;
                    double x2 = x + 0.5 * step_size * k1x;
                    double y2 = y + 0.5 * step_size * k1y;
                    eval_field(x2, y2, fx2, fy2);
                    double k2x = fx2, k2y = fy2;
                    double x3 = x + 0.5 * step_size * k2x;
                    double y3 = y + 0.5 * step_size * k2y;
                    eval_field(x3, y3, fx3, fy3);
                    double k3x = fx3, k3y = fy3;
                    double x4 = x + step_size * k3x;
                    double y4 = y + step_size * k3y;
                    eval_field(x4, y4, fx4, fy4);
                    double k4x = fx4, k4y = fy4;

                    // Normalizar magnitud del campo a 1 para paso uniforme
                    double mag = std::sqrt(k1x*k1x + k1y*k1y);
                    if (mag < 1e-9) break;

                    double dx = step_size * (k1x + 2*k2x + 2*k3x + k4x) / 6.0;
                    double dy = step_size * (k1y + 2*k2y + 2*k3y + k4y) / 6.0;
                    // Normalizar
                    double dm = std::sqrt(dx*dx + dy*dy);
                    if (dm > 1e-12) { dx /= dm; dy /= dm; }
                    x += dx * step_size;
                    y += dy * step_size;

                    // Si sale del dominio, parar
                    if (x < lim_i || x > lim_s || y < lim2_i || y > lim2_s) {
                        escaped = true;
                        traj.push_back(x); traj.push_back(y);
                        break;
                    }
                    traj.push_back(x); traj.push_back(y);
                }
                datasets.push_back(std::move(traj));
            }
        }
        break;
    }
        case GraphKind::Wireframe: {
        if (expr) {
            auto reduced = controls.empty() ? expr : reduce_with_controls(expr, controls);
            assert_no_free_vars_2(reduced);
            const int n = n_cols;
            const size_t total = (size_t)n * n;
            xs.resize(total); ys.resize(total); zs.resize(total);
            const double step1 = (lim_s - lim_i) / (n - 1);
            const double step2 = (lim2_s - lim2_i) / (n - 1);
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < n; ++j) {
                    const int idx = j + i * n;
                    const double v1 = lim_i + j * step1;
                    const double v2 = lim2_i + i * step2;
                    xs[idx] = v1; ys[idx] = v2;
                    heza::core::Substitution sub;
                    sub[var_name]  = std::make_shared<heza::atomic::NumberExpr>(v1);
                    sub[var2_name] = std::make_shared<heza::atomic::NumberExpr>(v2);
                    try {
                        auto rz = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(reduced->subs(sub));
                        zs[idx] = rz ? rz->to_double() : std::nan("");
                    } catch (...) { zs[idx] = std::nan(""); }
                }
            }
        }
        break;
    }
    case GraphKind::Scatter3DColor:
    case GraphKind::Bars3D:
    case GraphKind::PolarBars:
    case GraphKind::Annotated:
    case GraphKind::Pie:
    case GraphKind::Image:
    case GraphKind::Line3D:
    case GraphKind::Scatter3D:
    case GraphKind::Surface3D:
    case GraphKind::VectorField:
    case GraphKind::Network:
    case GraphKind::Matrix:
    case GraphKind::Heatmap:
    case GraphKind::SparseMatrix:
    case GraphKind::Bars:
    case GraphKind::Scatter2D:
    case GraphKind::Lines2D:
    case GraphKind::Stems:
    case GraphKind::Histogram:
    case GraphKind::ErrorBars:
    case GraphKind::BoxPlot:
    case GraphKind::Violin:
    case GraphKind::Histogram2D:
    case GraphKind::RefLine:
    case GraphKind::RefRegion:
        break;
    }
}

// ─── Graph::get_bounds ───────────────────────────────────────────

void Graph::get_bounds(double& x_min, double& x_max,
                       double& y_min, double& y_max) const
{
    switch (kind) {
    case GraphKind::Line2D:
    case GraphKind::Area2D:
    case GraphKind::Stairs2D: {
        x_min = lim_i; x_max = lim_s;
        y_min = std::numeric_limits<double>::infinity();
        y_max = -std::numeric_limits<double>::infinity();
        for (double y : ys) {
            if (!std::isfinite(y)) continue;
            y_min = std::min(y_min, y); y_max = std::max(y_max, y);
        }
        if (!std::isfinite(y_min) || !std::isfinite(y_max) || y_min == y_max) {
            y_min = -1.0; y_max = 1.0;
        }
        // Area: incluir y=0 en los límites
        if (kind == GraphKind::Area2D) {
            y_min = std::min(y_min, 0.0);
            y_max = std::max(y_max, 0.0);
        }
        break;
    }
    case GraphKind::Band2D: {
        x_min = lim_i; x_max = lim_s;
        y_min = std::numeric_limits<double>::infinity();
        y_max = -std::numeric_limits<double>::infinity();
        for (double y : ys) {
            if (!std::isfinite(y)) continue;
            y_min = std::min(y_min, y); y_max = std::max(y_max, y);
        }
        for (double y : ys2) {
            if (!std::isfinite(y)) continue;
            y_min = std::min(y_min, y); y_max = std::max(y_max, y);
        }
        if (!std::isfinite(y_min) || !std::isfinite(y_max) || y_min == y_max) {
            y_min = -1.0; y_max = 1.0;
        }
        break;
    }
    case GraphKind::Parametric2D:
    case GraphKind::Scatter2D:
    case GraphKind::Lines2D:
    case GraphKind::Stems:
    case GraphKind::ErrorBars: {
        x_min = std::numeric_limits<double>::infinity();
        x_max = -std::numeric_limits<double>::infinity();
        y_min = std::numeric_limits<double>::infinity();
        y_max = -std::numeric_limits<double>::infinity();
        for (size_t i = 0; i < xs.size(); ++i) {
            if (!std::isfinite(xs[i]) || !std::isfinite(ys[i])) continue;
            x_min = std::min(x_min, xs[i]); x_max = std::max(x_max, xs[i]);
            y_min = std::min(y_min, ys[i]); y_max = std::max(y_max, ys[i]);
        }
        if (kind == GraphKind::ErrorBars) {
            for (size_t i = 0; i < xs.size(); ++i) {
                if (!std::isfinite(xs[i]) || !std::isfinite(ys[i]) || !std::isfinite(errs[i])) continue;
                if (err_axis == "y") {
                    y_min = std::min(y_min, ys[i] - errs[i]);
                    y_max = std::max(y_max, ys[i] + errs[i]);
                } else {
                    x_min = std::min(x_min, xs[i] - errs[i]);
                    x_max = std::max(x_max, xs[i] + errs[i]);
                }
            }
        }
        if (!std::isfinite(x_min)) { x_min = -1.0; x_max = 1.0; }
        if (!std::isfinite(y_min)) { y_min = -1.0; y_max = 1.0; }
        break;
    }
    case GraphKind::Bars: {
        x_min = -0.5; x_max = (double)xs.size() - 0.5;
        y_min = 0.0; y_max = 0.0;
        for (double y : ys) {
            y_min = std::min(y_min, y); y_max = std::max(y_max, y);
        }
        break;
    }
    case GraphKind::Histogram: {
        // X = rango de los datos crudos
        x_min = *std::min_element(xs.begin(), xs.end());
        x_max = *std::max_element(xs.begin(), xs.end());
        if (x_min == x_max) { x_min -= 1.0; x_max += 1.0; }
        // Y: rango aproximado (ImPlot con AutoFit ajusta después)
        y_min = 0.0; y_max = 1.0;
        break;
    }
        case GraphKind::Matrix: {
        x_min = -0.5; x_max = (double)n_cols - 0.5;
        y_min = (double)n_rows - 0.5; y_max = -0.5;   // Y invertido
        break;
    }
    case GraphKind::Heatmap: {
        x_min = hm_xmin; x_max = hm_xmax;
        y_min = hm_ymin; y_max = hm_ymax;
        break;
    }
    case GraphKind::SparseMatrix: {
        int max_row = 0, max_col = 0;
        for (size_t i = 0; i < xs.size(); ++i) {
            max_row = std::max(max_row, (int)xs[i]);
            max_col = std::max(max_col, (int)ys[i]);
        }
        x_min = -0.5; x_max = max_col + 0.5;
        y_min = max_row + 0.5; y_max = -0.5;   // Y invertido
        break;
    }
    case GraphKind::Contour: {
        x_min = lim_i; x_max = lim_s;
        y_min = lim2_i; y_max = lim2_s;
        break;
    }
        case GraphKind::Polar2D: {
        x_min = std::numeric_limits<double>::infinity();
        x_max = -std::numeric_limits<double>::infinity();
        y_min = std::numeric_limits<double>::infinity();
        y_max = -std::numeric_limits<double>::infinity();
        for (size_t i = 0; i < xs.size(); ++i) {
            if (!std::isfinite(xs[i]) || !std::isfinite(ys[i])) continue;
            x_min = std::min(x_min, xs[i]); x_max = std::max(x_max, xs[i]);
            y_min = std::min(y_min, ys[i]); y_max = std::max(y_max, ys[i]);
        }
        if (!std::isfinite(x_min)) { x_min = -1; x_max = 1; }
        if (!std::isfinite(y_min)) { y_min = -1; y_max = 1; }
        break;
    }
    case GraphKind::ContourFilled: {
        x_min = lim_i; x_max = lim_s;
        y_min = lim2_i; y_max = lim2_s;
        break;
    }
    case GraphKind::BoxPlot:
    case GraphKind::Violin: {
        x_min = -0.5;
        x_max = (double)datasets.size() - 0.5;
        y_min = std::numeric_limits<double>::infinity();
        y_max = -std::numeric_limits<double>::infinity();
        for (auto& d : datasets) {
            for (double v : d) {
                y_min = std::min(y_min, v);
                y_max = std::max(y_max, v);
            }
        }
        if (!std::isfinite(y_min)) { y_min = 0; y_max = 1; }
        if (y_min == y_max) { y_min -= 1; y_max += 1; }
        break;
    }
    case GraphKind::Histogram2D: {
        x_min = *std::min_element(xs.begin(), xs.end());
        x_max = *std::max_element(xs.begin(), xs.end());
        y_min = *std::min_element(ys.begin(), ys.end());
        y_max = *std::max_element(ys.begin(), ys.end());
        if (x_min == x_max) { x_min -= 1; x_max += 1; }
        if (y_min == y_max) { y_min -= 1; y_max += 1; }
        break;
    }
    case GraphKind::VectorField: {
        x_min = *std::min_element(xs.begin(), xs.end());
        x_max = *std::max_element(xs.begin(), xs.end());
        y_min = *std::min_element(ys.begin(), ys.end());
        y_max = *std::max_element(ys.begin(), ys.end());
        double xm = 0.1 * (x_max - x_min + 1e-9);
        double ym = 0.1 * (y_max - y_min + 1e-9);
        x_min -= xm; x_max += xm; y_min -= ym; y_max += ym;
        break;
    }
    case GraphKind::Network: {
        int max_node = 0;
        for (size_t i = 0; i < net_src.size(); ++i) {
            max_node = std::max({max_node, net_src[i], net_tgt[i]});
        }
        const int n_rows = (max_node / net_n_cols) + 1;
        x_min = -0.5; x_max = net_n_cols - 0.5;
        y_min = n_rows - 0.5; y_max = -0.5;   // Y invertido
        break;
    }
        case GraphKind::Annotated: {
        x_min = *std::min_element(xs.begin(), xs.end());
        x_max = *std::max_element(xs.begin(), xs.end());
        y_min = *std::min_element(ys.begin(), ys.end());
        y_max = *std::max_element(ys.begin(), ys.end());
        double xm = 0.1 * (x_max - x_min + 1e-9);
        double ym = 0.1 * (y_max - y_min + 1e-9);
        x_min -= xm; x_max += xm; y_min -= ym; y_max += ym;
        break;
    }
    case GraphKind::Pie: {
        // Cuadrado [0, 1] x [0, 1]
        x_min = 0.0; x_max = 1.0; y_min = 0.0; y_max = 1.0;
        break;
    }
    case GraphKind::Image: {
        x_min = hm_xmin; x_max = hm_xmax;
        y_min = hm_ymin; y_max = hm_ymax;
        break;
    }
    case GraphKind::QuiverFromFn:
    case GraphKind::Streamlines: {
        x_min = lim_i; x_max = lim_s;
        y_min = lim2_i; y_max = lim2_s;
        break;
    }
        case GraphKind::PolarBars: {
        x_min = -1.1; x_max = 1.1; y_min = -1.1; y_max = 1.1;
        break;
    }
    case GraphKind::Wireframe:
    case GraphKind::Scatter3DColor:
    case GraphKind::Bars3D: {
        x_min = -1; x_max = 1; y_min = -1; y_max = 1;
        break;
    }
    case GraphKind::RefLine: {
        if (ref_axis == "x") {
            x_min = *std::min_element(ref_values.begin(), ref_values.end());
            x_max = *std::max_element(ref_values.begin(), ref_values.end());
            y_min =  std::numeric_limits<double>::infinity();
            y_max = -std::numeric_limits<double>::infinity();
        } else {
            x_min =  std::numeric_limits<double>::infinity();
            x_max = -std::numeric_limits<double>::infinity();
            y_min = *std::min_element(ref_values.begin(), ref_values.end());
            y_max = *std::max_element(ref_values.begin(), ref_values.end());
        }
        break;
    }
    case GraphKind::RefRegion: {
        x_min = ref_x0_inf ?  std::numeric_limits<double>::infinity() : ref_x0;
        x_max = ref_x1_inf ? -std::numeric_limits<double>::infinity() : ref_x1;
        y_min = ref_y0_inf ?  std::numeric_limits<double>::infinity() : ref_y0;
        y_max = ref_y1_inf ? -std::numeric_limits<double>::infinity() : ref_y1;
        break;
    }
    case GraphKind::Line3D:
    case GraphKind::Scatter3D:
    case GraphKind::Surface3D:
    case GraphKind::SurfaceFn3D:
    case GraphKind::Parametric3D: {
        x_min = -1; x_max = 1; y_min = -1; y_max = 1;
        break;
    }
    }
}

void Graph::get_bounds_3d(double& x_min, double& x_max,
                          double& y_min, double& y_max,
                          double& z_min, double& z_max) const
{
    x_min = y_min = z_min = std::numeric_limits<double>::infinity();
    x_max = y_max = z_max = -std::numeric_limits<double>::infinity();
    for (size_t i = 0; i < xs.size(); ++i) {
        if (!std::isfinite(xs[i]) || !std::isfinite(ys[i]) || !std::isfinite(zs[i])) continue;
        x_min = std::min(x_min, xs[i]); x_max = std::max(x_max, xs[i]);
        y_min = std::min(y_min, ys[i]); y_max = std::max(y_max, ys[i]);
        z_min = std::min(z_min, zs[i]); z_max = std::max(z_max, zs[i]);
    }
    if (!std::isfinite(x_min) || x_min == x_max) {
        x_min = -1; x_max = 1;
    }
    if (!std::isfinite(y_min) || y_min == y_max) {
        y_min = -1; y_max = 1;
    }
    if (!std::isfinite(z_min) || z_min == z_max) {
        z_min = -1; z_max = 1;
    }
    if (kind == GraphKind::Bars3D) {
        z_min = 0.0;
        z_max = *std::max_element(zs.begin(), zs.end());
        if (z_max <= 0) z_max = 1.0;
    }
}

void Graph::setup_extra_3d() {
}

void Graph::draw_in_plot_3d(bool show_label) {
    const std::string ptr_id =
        std::to_string(reinterpret_cast<std::uintptr_t>(this) % 100000);

    std::string lbl;
    if (show_label) {
        if (!label.empty()) {
            lbl = label;
        } else {
            const char* kind_str = "data3d";
            switch (kind) {
            case GraphKind::Line3D:       kind_str = "line3d";       break;
            case GraphKind::Scatter3D:    kind_str = "scatter3d";    break;
            case GraphKind::Surface3D:    kind_str = "surface3d";    break;
            case GraphKind::SurfaceFn3D:  kind_str = "surfacefn3d";  break;
            case GraphKind::Parametric3D: kind_str = "parametric3d"; break;
            }
            lbl = std::string(kind_str) + "_" + ptr_id;
        }
    } else {
        lbl = "##g" + ptr_id;
    }

    std::vector<float> fxs(xs.size()), fys(ys.size()), fzs(zs.size());
    for (size_t i = 0; i < xs.size(); ++i) {
        fxs[i] = (float)xs[i];
        fys[i] = (float)ys[i];
        fzs[i] = (float)zs[i];
    }

    switch (kind) {
    case GraphKind::Line3D:
    case GraphKind::Parametric3D:
        ImPlot3D::PlotLine(lbl.c_str(), fxs.data(), fys.data(), fzs.data(),
                           (int)fxs.size());
        break;
    case GraphKind::Scatter3D:
        ImPlot3D::PlotScatter(lbl.c_str(), fxs.data(), fys.data(), fzs.data(),
                              (int)fxs.size());
        break;
    case GraphKind::Surface3D:
    case GraphKind::SurfaceFn3D:
        ImPlot3D::PlotSurface(lbl.c_str(), fxs.data(), fys.data(), fzs.data(),
                              n_cols, n_rows);
        break;
        case GraphKind::Wireframe: {
        const int nc = n_cols, nr = n_rows;
        if (nc < 2 || nr < 2) break;

        // Filas (varían en x)
        std::vector<float> lx(nc), ly(nc), lz(nc);
        for (int i = 0; i < nr; ++i) {
            for (int j = 0; j < nc; ++j) {
                const int idx = j + i * nc;
                lx[j] = (float)xs[idx]; ly[j] = (float)ys[idx]; lz[j] = (float)zs[idx];
            }
            std::string l = "##wr_" + ptr_id + "_r" + std::to_string(i);
            ImPlot3D::PlotLine(l.c_str(), lx.data(), ly.data(), lz.data(), nc);
        }
        // Columnas (varían en y)
        lx.resize(nr); ly.resize(nr); lz.resize(nr);
        for (int j = 0; j < nc; ++j) {
            for (int i = 0; i < nr; ++i) {
                const int idx = j + i * nc;
                lx[i] = (float)xs[idx]; ly[i] = (float)ys[idx]; lz[i] = (float)zs[idx];
            }
            std::string l = "##wr_" + ptr_id + "_c" + std::to_string(j);
            ImPlot3D::PlotLine(l.c_str(), lx.data(), ly.data(), lz.data(), nr);
        }
        break;
    }

    case GraphKind::Scatter3DColor: {
        const size_t n = xs.size();
        const int N_BUCKETS = 16;
        float cmin =  std::numeric_limits<float>::infinity();
        float cmax = -std::numeric_limits<float>::infinity();
        for (double c : cs) {
            if (!std::isfinite(c)) continue;
            cmin = std::min(cmin, (float)c);
            cmax = std::max(cmax, (float)c);
        }
        if (!std::isfinite(cmin) || !std::isfinite(cmax) || cmin == cmax) {
            cmin = 0.0f; cmax = 1.0f;
        }

        std::vector<std::vector<int>> buckets(N_BUCKETS);
        for (size_t i = 0; i < n; ++i) {
            if (!std::isfinite(cs[i])) continue;
            int b = (int)((cs[i] - cmin) / (cmax - cmin) * (N_BUCKETS - 1));
            b = std::max(0, std::min(N_BUCKETS - 1, b));
            buckets[b].push_back((int)i);
        }

        for (int bi = 0; bi < N_BUCKETS; ++bi) {
            if (buckets[bi].empty()) continue;
            std::vector<float> bx, by, bz;
            bx.reserve(buckets[bi].size());
            for (int idx : buckets[bi]) {
                bx.push_back((float)xs[idx]);
                by.push_back((float)ys[idx]);
                bz.push_back((float)zs[idx]);
            }
            const float t = (float)bi / (float)(N_BUCKETS - 1);
            float cr, cg, cb;
            if (t < 0.25f)      { float lt = t/0.25f;            cr=0; cg=lt; cb=1; }
            else if (t < 0.5f)  { float lt = (t-0.25f)/0.25f;    cr=0; cg=1; cb=1-lt; }
            else if (t < 0.75f) { float lt = (t-0.5f)/0.25f;     cr=lt; cg=1; cb=0; }
            else                { float lt = (t-0.75f)/0.25f;    cr=1; cg=1-lt; cb=0; }

            ImPlot3DSpec spec;
            spec.MarkerFillColor = ImVec4(cr, cg, cb, 1.0f);
            std::string l = "##s3c_" + ptr_id + "_b" + std::to_string(bi);
            ImPlot3D::PlotScatter(l.c_str(),
                                  bx.data(), by.data(), bz.data(),
                                  (int)bx.size(), spec);
        }
        break;
    }

    case GraphKind::Bars3D: {
        const size_t n = xs.size();
        if (n == 0) break;
        float max_h = 0.0f;
        for (double z : zs) {
            if (!std::isfinite(z)) continue;
            max_h = std::max(max_h, (float)z);
        }
        if (max_h <= 0.0f) max_h = 1.0f;

        // Ancho de barra proporcional al espaciado
        const float bar_w = 0.35f;

        for (size_t i = 0; i < n; ++i) {
            const float x = (float)xs[i];
            const float y = (float)ys[i];
            const float h = (float)zs[i];
            if (!std::isfinite(h) || h == 0.0f) continue;

            const std::string base = "##b3d_" + ptr_id + "_" + std::to_string(i);

            // 5 caras del cubo (omitiendo la cara inferior)
            // Cada cara es un PlotSurface 2×2
            std::vector<double> fx(4), fy(4), fz(4);

            // Top face (z = h)
            fx = {x - bar_w, x + bar_w, x - bar_w, x + bar_w};
            fy = {y - bar_w, y - bar_w, y + bar_w, y + bar_w};
            fz = {h, h, h, h};
            ImPlot3D::PlotSurface((base + "_t").c_str(),
                                  fx.data(), fy.data(), fz.data(),
                                  2, 2, 0.0, (double)max_h);

            // Front face (y = y - bar_w)
            fx = {x - bar_w, x + bar_w, x - bar_w, x + bar_w};
            fy = {y - bar_w, y - bar_w, y - bar_w, y - bar_w};
            fz = {0, 0, h, h};
            ImPlot3D::PlotSurface((base + "_f").c_str(),
                                  fx.data(), fy.data(), fz.data(),
                                  2, 2, 0.0, (double)max_h);

            // Back face (y = y + bar_w)
            fx = {x - bar_w, x + bar_w, x - bar_w, x + bar_w};
            fy = {y + bar_w, y + bar_w, y + bar_w, y + bar_w};
            fz = {0, 0, h, h};
            ImPlot3D::PlotSurface((base + "_b").c_str(),
                                  fx.data(), fy.data(), fz.data(),
                                  2, 2, 0.0, (double)max_h);

            // Left face (x = x - bar_w)
            fx = {x - bar_w, x - bar_w, x - bar_w, x - bar_w};
            fy = {y - bar_w, y + bar_w, y - bar_w, y + bar_w};
            fz = {0, 0, h, h};
            ImPlot3D::PlotSurface((base + "_l").c_str(),
                                  fx.data(), fy.data(), fz.data(),
                                  2, 2, 0.0, (double)max_h);

            // Right face (x = x + bar_w)
            fx = {x + bar_w, x + bar_w, x + bar_w, x + bar_w};
            fy = {y - bar_w, y + bar_w, y - bar_w, y + bar_w};
            fz = {0, 0, h, h};
            ImPlot3D::PlotSurface((base + "_r").c_str(),
                                  fx.data(), fy.data(), fz.data(),
                                  2, 2, 0.0, (double)max_h);
        }
        break;
    }
    default: break;
    }
}

// ─── Graph::setup_extra ──────────────────────────────────────────

void Graph::setup_extra() {
    switch (kind) {
    case GraphKind::Bars: {
        if (!labels.empty() && labels.size() == xs.size()) {
            std::vector<const char*> clbl;
            for (auto& s : labels) clbl.push_back(s.c_str());
            ImPlot::SetupAxisTicks(ImAxis_X1, xs.data(), (int)xs.size(), clbl.data());
        }
        break;
    }
    case GraphKind::Histogram: {
        // Auto-fit Y para que el histograma ajuste
        ImPlot::SetupAxis(ImAxis_Y1, "frecuencia", ImPlotAxisFlags_AutoFit);
        break;
    }
    case GraphKind::Histogram2D: {
        ImPlot::SetupAxis(ImAxis_X1, nullptr, ImPlotAxisFlags_AutoFit);
        ImPlot::SetupAxis(ImAxis_Y1, nullptr, ImPlotAxisFlags_AutoFit);
        break;
    }
    case GraphKind::Matrix: {
        if (!paint_mask.empty()) {
            void* cur = ImPlot::GetCurrentContext();
            if (cur != matrix_cmap_ctx) {
                static ImU32 paint_cmap[2] = {
                    IM_COL32(255, 255, 255, 0),
                    IM_COL32(255, 255, 255, 255)
                };
                ImPlot::AddColormap("HSCE_PaintMask", paint_cmap, 2, false);
                matrix_cmap_ctx = cur;
            }
        }
        break;
    }
    case GraphKind::ContourFilled: {
        void* cur = ImPlot::GetCurrentContext();
        if (cur == contour_cmap_ctx) break;

        const std::string id =
            std::to_string(reinterpret_cast<std::uintptr_t>(this) % 100000);
        cmap_name = "ContourFill_" + id;
        std::vector<ImU32> cols((size_t)n_levels);
        for (int i = 0; i < n_levels; ++i) {
            const float t = (float)i / (float)std::max(1, n_levels - 1);
            float r, g, b;
            if (t < 0.25f)      { float lt = t/0.25f;            r=0; g=lt; b=1; }
            else if (t < 0.5f)  { float lt = (t-0.25f)/0.25f;    r=0; g=1; b=1-lt; }
            else if (t < 0.75f) { float lt = (t-0.5f)/0.25f;     r=lt; g=1; b=0; }
            else                { float lt = (t-0.75f)/0.25f;    r=1; g=1-lt; b=0; }
            cols[i] = IM_COL32((int)(r*255), (int)(g*255), (int)(b*255), 255);
        }
        ImPlot::AddColormap(cmap_name.c_str(), cols.data(), n_levels, true);
        contour_cmap_ctx = cur;
        break;
    }
        case GraphKind::Pie: {
        // Ocultar ejes — no tiene sentido en un pie chart
        ImPlot::SetupAxis(ImAxis_X1, nullptr,
                          ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines);
        ImPlot::SetupAxis(ImAxis_Y1, nullptr,
                          ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines);
        break;
    }
    case GraphKind::Image: {
        // Crear la textura OpenGL una sola vez por contexto
        void* cur = ImPlot::GetCurrentContext();
        if (cur != img_ctx) {
            GLuint tex = 0;
            glGenTextures(1, &tex);
            glBindTexture(GL_TEXTURE_2D, tex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

            // Si channels == 3 (RGB), expandir a RGBA
            std::vector<unsigned char> rgba;
            if (img_channels == 4) {
                rgba.resize(img_data.size());
                for (size_t i = 0; i < img_data.size(); ++i)
                    rgba[i] = (unsigned char)std::min(255.0f, std::max(0.0f, img_data[i] * 255.0f));
            } else {
                const size_t n_pix = (size_t)img_w * img_h;
                rgba.resize(n_pix * 4);
                for (size_t p = 0; p < n_pix; ++p) {
                    rgba[p * 4 + 0] = (unsigned char)std::min(255.0f, std::max(0.0f, img_data[p * 3 + 0] * 255.0f));
                    rgba[p * 4 + 1] = (unsigned char)std::min(255.0f, std::max(0.0f, img_data[p * 3 + 1] * 255.0f));
                    rgba[p * 4 + 2] = (unsigned char)std::min(255.0f, std::max(0.0f, img_data[p * 3 + 2] * 255.0f));
                    rgba[p * 4 + 3] = 255;
                }
            }
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img_w, img_h, 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
            glBindTexture(GL_TEXTURE_2D, 0);
            img_texture_id = tex;
            img_ctx = cur;
        }
        break;
    }
    case GraphKind::PolarBars: {
        ImPlot::SetupAxis(ImAxis_X1, nullptr,
                          ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines);
        ImPlot::SetupAxis(ImAxis_Y1, nullptr,
                          ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines);
        break;
    }
    case GraphKind::QuiverFromFn:
    case GraphKind::Streamlines:
        break;
    default:
        break;
    }
}

// ─── Graph::draw_in_plot ─────────────────────────────────────────

void Graph::draw_in_plot(bool show_label) {
    const std::string ptr_id =
        std::to_string(reinterpret_cast<std::uintptr_t>(this) % 100000);

    std::string lbl;
    if (show_label) {
        if (!label.empty()) {
            lbl = label;
        } else {
            const char* kind_str = "data";
            switch (kind) {
            case GraphKind::Line2D:       kind_str = "line";       break;
            case GraphKind::Area2D:       kind_str = "area";       break;
            case GraphKind::Band2D:       kind_str = "band";       break;
            case GraphKind::Stairs2D:     kind_str = "stairs";     break;
            case GraphKind::Parametric2D: kind_str = "parametric"; break;
            case GraphKind::Bars:         kind_str = "bars";       break;
            case GraphKind::Scatter2D:    kind_str = "scatter";    break;
            case GraphKind::Lines2D:      kind_str = "lines";      break;
            case GraphKind::Stems:        kind_str = "stems";      break;
            case GraphKind::Histogram:    kind_str = "hist";       break;
            case GraphKind::ErrorBars:    kind_str = "errbars";    break;
            }
            lbl = std::string(kind_str) + "_" + ptr_id;
        }
    } else {
        lbl = "##g" + ptr_id;
    }

    if (y_axis == 2) ImPlot::SetAxes(ImAxis_X1, ImAxis_Y2);
    else             ImPlot::SetAxes(ImAxis_X1, ImAxis_Y1);

    switch (kind) {
    case GraphKind::Line2D:
    case GraphKind::Parametric2D:
    case GraphKind::Lines2D:
        ImPlot::PlotLine(lbl.c_str(), xs.data(), ys.data(), (int)xs.size());
        break;

    case GraphKind::Area2D: {
        ImPlot::PushStyleVar(ImPlotStyleVar_MinorAlpha, 0.35f);
        ImPlot::PlotShaded(lbl.c_str(), xs.data(), ys.data(), (int)xs.size(), 0.0);
        ImPlot::PopStyleVar();
        ImPlot::PlotLine(lbl.c_str(), xs.data(), ys.data(), (int)xs.size());
        break;
    }

    case GraphKind::Band2D: {
        ImPlot::PushStyleVar(ImPlotStyleVar_MinorAlpha, 0.25f);
        ImPlot::PlotShaded(lbl.c_str(), xs.data(), ys.data(), ys2.data(), (int)xs.size());
        ImPlot::PopStyleVar();
        ImPlot::PlotLine(lbl.c_str(), xs.data(), ys.data(), (int)xs.size());
        ImPlot::PlotLine(lbl.c_str(), xs.data(), ys2.data(), (int)xs.size());
        break;
    }

    case GraphKind::Stairs2D:
        ImPlot::PlotStairs(lbl.c_str(), xs.data(), ys.data(), (int)xs.size());
        break;

    case GraphKind::Bars:
        ImPlot::PlotBars(lbl.c_str(), xs.data(), ys.data(), (int)xs.size(), 0.7);
        break;

    case GraphKind::Scatter2D: {
        ImPlotSpec spec;
        spec.MarkerSize = 6.0f;
        ImPlot::PlotScatter(lbl.c_str(), xs.data(), ys.data(), (int)xs.size(), spec);
        break;
    }

    case GraphKind::Stems:
        ImPlot::PlotStems(lbl.c_str(), xs.data(), ys.data(), (int)xs.size(), 0.0);
        break;

    case GraphKind::Histogram: {
        std::vector<float> fx(xs.size());
        for (size_t i = 0; i < xs.size(); ++i) fx[i] = (float)xs[i];
        ImPlot::PlotHistogram(lbl.c_str(), fx.data(), (int)xs.size(), bins);
        break;
    }

    case GraphKind::ErrorBars: {
        if (err_axis == "x") {
            ImPlot::PlotErrorBars(lbl.c_str(), ys.data(), xs.data(),
                                  errs.data(), (int)xs.size());
        } else {
            ImPlot::PlotErrorBars(lbl.c_str(), xs.data(), ys.data(),
                                  errs.data(), (int)xs.size());
        }
        ImPlotSpec spec;
        spec.MarkerSize = 6.0f;
        ImPlot::PlotScatter(lbl.c_str(), xs.data(), ys.data(), (int)xs.size(), spec);
        break;
    }
    case GraphKind::Matrix: {
        ImPlot::PlotHeatmap("##m_heat",
                            flat_matrix.data(), n_rows, n_cols,
                            -FLT_MAX, FLT_MAX, nullptr,
                            ImPlotPoint(-0.5, -0.5),
                            ImPlotPoint(n_cols - 0.5, n_rows - 0.5));
        if (!paint_mask.empty()) {
            ImPlot::PushColormap("HSCE_PaintMask");
            ImPlot::PlotHeatmap("##m_paint",
                                paint_mask.data(), n_rows, n_cols,
                                0.0f, 1.0f, nullptr,
                                ImPlotPoint(-0.5, -0.5),
                                ImPlotPoint(n_cols - 0.5, n_rows - 0.5));
            ImPlot::PopColormap();
        }
        break;
    }

    case GraphKind::Heatmap: {
        // Encuentra min/max de flat_matrix
        float vmin =  FLT_MAX, vmax = -FLT_MAX;
        for (float v : flat_matrix) {
            if (!std::isfinite(v)) continue;
            vmin = std::min(vmin, v); vmax = std::max(vmax, v);
        }
        if (vmin == vmax) { vmin -= 0.5f; vmax += 0.5f; }
        ImPlot::PlotHeatmap("##h_heat",
                            flat_matrix.data(), n_rows, n_cols,
                            vmin, vmax, nullptr,
                            ImPlotPoint(hm_xmin, hm_ymin),
                            ImPlotPoint(hm_xmax, hm_ymax));
        break;
    }

    case GraphKind::SparseMatrix: {
        std::vector<float> neg_x, neg_y, pos_x, pos_y;
        for (size_t i = 0; i < xs.size(); ++i) {
            float ci = (float)ys[i];
            float ri = (float)xs[i];
            if (errs[i] < 0) { neg_x.push_back(ci); neg_y.push_back(ri); }
            else             { pos_x.push_back(ci); pos_y.push_back(ri); }
        }
        std::string base = lbl;
        if (!neg_x.empty()) {
            ImPlotSpec spec;
            spec.Marker = ImPlotMarker_Circle;
            spec.MarkerSize = 4.0f;
            spec.MarkerFillColor = ImVec4(0.2f, 0.4f, 1.0f, 1.0f);
            spec.MarkerLineColor = spec.MarkerFillColor;
            ImPlot::PlotScatter((base + "(-)").c_str(), neg_x.data(), neg_y.data(),
                                (int)neg_x.size(), spec);
        }
        if (!pos_x.empty()) {
            ImPlotSpec spec;
            spec.Marker = ImPlotMarker_Circle;
            spec.MarkerSize = 4.0f;
            spec.MarkerFillColor = ImVec4(1.0f, 0.3f, 0.3f, 1.0f);
            spec.MarkerLineColor = spec.MarkerFillColor;
            ImPlot::PlotScatter((base + "(+)").c_str(), pos_x.data(), pos_y.data(),
                                (int)pos_x.size(), spec);
        }
        break;
    }

    case GraphKind::Contour: {
        draw_marching_squares(lbl);
        break;
    }
    case GraphKind::VectorField: {
        const int n = (int)xs.size();
        float max_mag = 0.0f;
        for (int i = 0; i < n; ++i) {
            float m = std::sqrt((float)(us[i]*us[i] + vs[i]*vs[i]));
            if (m > max_mag) max_mag = m;
        }
        if (max_mag <= 0) max_mag = 1.0f;

        double x_min = *std::min_element(xs.begin(), xs.end());
        double x_max = *std::max_element(xs.begin(), xs.end());
        const int side = std::max(2, (int)std::round(std::sqrt((double)n)));
        const float arrow_scale = 0.85f * (float)((x_max - x_min) / (side - 1));

        ImDrawList* dl = ImPlot::GetPlotDrawList();
        ImPlot::PushPlotClipRect();

        for (int i = 0; i < n; ++i) {
            const float mag = std::sqrt((float)(us[i]*us[i] + vs[i]*vs[i])) / max_mag;
            const ImVec2 p1 = ImPlot::PlotToPixels(xs[i], ys[i]);
            const ImVec2 p2 = ImPlot::PlotToPixels(
                xs[i] + arrow_scale * us[i] / max_mag,
                ys[i] + arrow_scale * vs[i] / max_mag
            );
            const ImU32 color = IM_COL32(
                (int)(50 + 205 * mag),
                (int)(180 - 80 * mag),
                (int)(255 - 205 * mag),
                220);
            dl->AddLine(p1, p2, color, 1.8f);
            float dx = p2.x - p1.x, dy = p2.y - p1.y;
            float len = std::sqrt(dx*dx + dy*dy);
            if (len > 2.0f) {
                float ux = dx / len, uy = dy / len;
                float hl = std::min(len * 0.35f, 9.0f);
                ImVec2 h1(p2.x - hl * ux + hl * 0.5f * uy, p2.y - hl * uy - hl * 0.5f * ux);
                ImVec2 h2(p2.x - hl * ux - hl * 0.5f * uy, p2.y - hl * uy + hl * 0.5f * ux);
                dl->AddTriangleFilled(p2, h1, h2, color);
            }
        }
        ImPlot::PopPlotClipRect();
        break;
    }
    case GraphKind::Network: {
        const int n_edges = (int)net_src.size();
        const int n_cols = net_n_cols;
        float vmax = 0.0f;
        int max_node = 0;
        for (int i = 0; i < n_edges; ++i) {
            vmax = std::max(vmax, (float)std::abs(net_val[i]));
            max_node = std::max({max_node, net_src[i], net_tgt[i]});
        }
        if (vmax <= 0.0f) vmax = 1.0f;

        // Node val avg (para gradiente)
        std::vector<float> node_val(max_node + 1, 0.0f);
        std::vector<int> node_count(max_node + 1, 0);
        for (int i = 0; i < n_edges; ++i) {
            float v = std::abs((float)net_val[i]);
            node_val[net_src[i]] += v; node_count[net_src[i]]++;
            node_val[net_tgt[i]] += v; node_count[net_tgt[i]]++;
        }
        for (int nn = 0; nn <= max_node; ++nn)
            if (node_count[nn] > 0) node_val[nn] /= node_count[nn];

        auto value_to_color = [vmax](float v) -> ImU32 {
            const float t = std::sqrt(std::min(v / vmax, 1.0f));
            float r, g, b;
            if (t < 0.25f)      { float lt = t / 0.25f;           r = 0.0f; g = lt;   b = 1.0f; }
            else if (t < 0.5f)  { float lt = (t - 0.25f) / 0.25f; r = 0.0f; g = 1.0f; b = 1.0f - lt; }
            else if (t < 0.75f) { float lt = (t - 0.5f) / 0.25f;  r = lt;   g = 1.0f; b = 0.0f; }
            else                { float lt = (t - 0.75f) / 0.25f; r = 1.0f; g = 1.0f - lt; b = 0.0f; }
            return IM_COL32((int)(r*255), (int)(g*255), (int)(b*255), 230);
        };
        std::vector<ImU32> node_color(max_node + 1);
        for (int nn = 0; nn <= max_node; ++nn) node_color[nn] = value_to_color(node_val[nn]);

        ImDrawList* dl = ImPlot::GetPlotDrawList();
        ImPlot::PushPlotClipRect();

        for (int i = 0; i < n_edges; ++i) {
            const int u = net_src[i], v = net_tgt[i];
            const int r1 = u / n_cols, c1 = u % n_cols;
            const int r2 = v / n_cols, c2 = v % n_cols;
            const ImVec2 p1 = ImPlot::PlotToPixels(c1, r1);
            const ImVec2 p2 = ImPlot::PlotToPixels(c2, r2);

            const float vv = std::abs((float)net_val[i]);
            const float t = std::sqrt(vv / vmax);
            const float thickness = 2.0f + 8.0f * t;

            const ImVec4 c1f = ImGui::ColorConvertU32ToFloat4(node_color[u]);
            const ImVec4 c2f = ImGui::ColorConvertU32ToFloat4(node_color[v]);

            const int SEG = 20;
            for (int k = 0; k < SEG; ++k) {
                const float f0 = (float)k / SEG;
                const float f1 = (float)(k + 1) / SEG;
                const ImVec2 q0(p1.x + (p2.x - p1.x) * f0, p1.y + (p2.y - p1.y) * f0);
                const ImVec2 q1(p1.x + (p2.x - p1.x) * f1, p1.y + (p2.y - p1.y) * f1);
                ImVec4 cf;
                cf.x = c1f.x + (c2f.x - c1f.x) * f0;
                cf.y = c1f.y + (c2f.y - c1f.y) * f0;
                cf.z = c1f.z + (c2f.z - c1f.z) * f0;
                cf.w = c1f.w + (c2f.w - c1f.w) * f0;
                dl->AddLine(q0, q1, ImGui::ColorConvertFloat4ToU32(cf), thickness);
            }
            dl->AddCircleFilled(p1, thickness * 0.6f, node_color[u]);
            dl->AddCircleFilled(p2, thickness * 0.6f, node_color[v]);
        }
        ImPlot::PopPlotClipRect();
        break;
    }
        case GraphKind::Polar2D:
        ImPlot::PlotLine(lbl.c_str(), xs.data(), ys.data(), (int)xs.size());
        break;

    case GraphKind::ContourFilled: {
        // 1) Heatmap relleno con colormap discreto
        float vmin =  std::numeric_limits<float>::infinity();
        float vmax = -std::numeric_limits<float>::infinity();
        for (float v : flat_matrix) {
            if (!std::isfinite(v)) continue;
            vmin = std::min(vmin, v); vmax = std::max(vmax, v);
        }
        if (!std::isfinite(vmin) || vmin == vmax) { vmin = -1; vmax = 1; }
        ImPlot::PushColormap(cmap_name.c_str());
        ImPlot::PlotHeatmap("##cf_heat",
                            flat_matrix.data(), n_rows, n_cols,
                            vmin, vmax, nullptr,
                            ImPlotPoint(lim_i, lim2_i),
                            ImPlotPoint(lim_s, lim2_s));
        ImPlot::PopColormap();
        // 2) Contorno encima
        draw_marching_squares("##cf_c");
        break;
    }

    case GraphKind::BoxPlot: {
        draw_boxplot_body(lbl);
        break;
    }

    case GraphKind::Violin: {
        draw_violin_body(lbl);
        break;
    }

    case GraphKind::Histogram2D: {
        std::vector<float> fx(xs.size()), fy(ys.size());
        for (size_t i = 0; i < xs.size(); ++i) {
            fx[i] = (float)xs[i]; fy[i] = (float)ys[i];
        }
        const double xlo = *std::min_element(xs.begin(), xs.end());
        const double xhi = *std::max_element(xs.begin(), xs.end());
        const double ylo = *std::min_element(ys.begin(), ys.end());
        const double yhi = *std::max_element(ys.begin(), ys.end());
        ImPlotRect range(xlo, xhi, ylo, yhi);
        ImPlot::PlotHistogram2D(lbl.c_str(), fx.data(), fy.data(),
                                (int)fx.size(), bins, bins, range);
        break;
    }
        case GraphKind::Annotated: {
        // Scatter de puntos
        ImPlotSpec spec;
        spec.MarkerSize = 6.0f;
        spec.MarkerFillColor = ImVec4(0.9f, 0.7f, 0.2f, 1.0f);
        spec.MarkerLineColor = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
        ImPlot::PlotScatter(lbl.c_str(), xs.data(), ys.data(), (int)xs.size(), spec);

        // Textos — usar AddText sobre draw list
        ImDrawList* dl = ImPlot::GetPlotDrawList();
        ImPlot::PushPlotClipRect();
        for (size_t i = 0; i < xs.size(); ++i) {
            const ImVec2 p = ImPlot::PlotToPixels(xs[i], ys[i]);
            if (!std::isfinite(p.x) || !std::isfinite(p.y)) continue;
            dl->AddText(ImVec2(p.x + 6.0f, p.y - 6.0f),
                        IM_COL32(240, 240, 240, 255),
                        texts[i].c_str());
        }
        ImPlot::PopPlotClipRect();
        break;
    }

    case GraphKind::Pie: {
        // ImPlot::PlotPieChart requiere const char* const* y const double*
        std::vector<const char*> c_lbl;
        for (size_t i = 0; i < ys.size(); ++i) {
            if (i < labels.size() && !labels[i].empty()) c_lbl.push_back(labels[i].c_str());
            else {
                static std::vector<std::string> tmp;
                // Fallback: usar índice
                char buf[32];
                std::snprintf(buf, sizeof(buf), "%zu", i);
                tmp.push_back(buf);
                c_lbl.push_back(tmp.back().c_str());
            }
        }
        // Copiar valores a float (PlotPieChart requiere const T*)
        std::vector<double> vals = ys;
        ImPlot::PlotPieChart(c_lbl.data(), vals.data(), (int)vals.size(),
                              0.5, 0.5, 0.4, "%.1f", 90.0);
        break;
    }

    case GraphKind::Image: {
        if (img_texture_id != 0) {
            ImPlot::PlotImage(lbl.c_str(),
                              (ImTextureID)(intptr_t)img_texture_id,
                              ImPlotPoint(hm_xmin, hm_ymin),
                              ImPlotPoint(hm_xmax, hm_ymax));
        }
        break;
    }

    case GraphKind::QuiverFromFn: {
        // Mismo código que VectorField pero con us/vs ya pre-evaluados
        const int n = (int)xs.size();
        float max_mag = 0.0f;
        for (int i = 0; i < n; ++i) {
            float m = std::sqrt((float)(us[i]*us[i] + vs[i]*vs[i]));
            if (m > max_mag) max_mag = m;
        }
        if (max_mag <= 0) max_mag = 1.0f;

        double x_min = *std::min_element(xs.begin(), xs.end());
        double x_max = *std::max_element(xs.begin(), xs.end());
        const int side = std::max(2, (int)std::round(std::sqrt((double)n)));
        const float arrow_scale = 0.85f * (float)((x_max - x_min) / (side - 1));

        ImDrawList* dl = ImPlot::GetPlotDrawList();
        ImPlot::PushPlotClipRect();
        for (int i = 0; i < n; ++i) {
            const float mag = std::sqrt((float)(us[i]*us[i] + vs[i]*vs[i])) / max_mag;
            const ImVec2 p1 = ImPlot::PlotToPixels(xs[i], ys[i]);
            const ImVec2 p2 = ImPlot::PlotToPixels(
                xs[i] + arrow_scale * us[i] / max_mag,
                ys[i] + arrow_scale * vs[i] / max_mag);
            const ImU32 color = IM_COL32(
                (int)(50 + 205 * mag),
                (int)(180 - 80 * mag),
                (int)(255 - 205 * mag), 220);
            dl->AddLine(p1, p2, color, 1.8f);
            float dx = p2.x - p1.x, dy = p2.y - p1.y;
            float len = std::sqrt(dx*dx + dy*dy);
            if (len > 2.0f) {
                float ux = dx / len, uy = dy / len;
                float hl = std::min(len * 0.35f, 9.0f);
                ImVec2 h1(p2.x - hl * ux + hl * 0.5f * uy, p2.y - hl * uy - hl * 0.5f * ux);
                ImVec2 h2(p2.x - hl * ux - hl * 0.5f * uy, p2.y - hl * uy + hl * 0.5f * ux);
                dl->AddTriangleFilled(p2, h1, h2, color);
            }
        }
        ImPlot::PopPlotClipRect();
        break;
    }

    case GraphKind::Streamlines: {
        // Cada dataset es una trayectoria interleaved [x0, y0, x1, y1, ...]
        ImDrawList* dl = ImPlot::GetPlotDrawList();
        ImPlot::PushPlotClipRect();
        for (size_t di = 0; di < datasets.size(); ++di) {
            const auto& traj = datasets[di];
            const int n_pts = (int)traj.size() / 2;
            if (n_pts < 2) continue;
            std::vector<ImVec2> pix(n_pts);
            for (int k = 0; k < n_pts; ++k) {
                pix[k] = ImPlot::PlotToPixels(traj[2*k], traj[2*k + 1]);
            }
            // Color según posición en la lista (gradiente)
            const float t = (float)di / (float)std::max((size_t)1, datasets.size() - 1);
            const ImU32 col = IM_COL32(
                (int)(60 + 195 * t), (int)(200 - 60 * t), (int)(255 - 200 * t), 200);
            dl->AddPolyline(pix.data(), n_pts, col, 0, 1.5f);
        }
        ImPlot::PopPlotClipRect();
        break;
    }
        case GraphKind::PolarBars: {
        ImDrawList* dl = ImPlot::GetPlotDrawList();
        ImPlot::PushPlotClipRect();
        const int n = (int)ys.size();
        if (n == 0) break;
        const double two_pi = 6.283185307179586;
        double max_val = *std::max_element(ys.begin(), ys.end());
        if (max_val <= 0) max_val = 1.0;

        // Grilla polar: círculos concéntricos
        const ImU32 grid_col = IM_COL32(60, 60, 60, 120);
        for (int g = 1; g <= 5; ++g) {
            const double rr = (double)g / 5.0;
            const int SEG = 72;
            for (int s = 0; s < SEG; ++s) {
                double a0 = two_pi * s / SEG;
                double a1 = two_pi * (s + 1) / SEG;
                ImVec2 p0 = ImPlot::PlotToPixels(rr * std::cos(a0), rr * std::sin(a0));
                ImVec2 p1 = ImPlot::PlotToPixels(rr * std::cos(a1), rr * std::sin(a1));
                dl->AddLine(p0, p1, grid_col, 1.0f);
            }
        }

        // Sectores
        for (int i = 0; i < n; ++i) {
            const double a0 = two_pi * i / n;
            const double a1 = two_pi * (i + 1) / n;
            const double r = ys[i] / max_val;
            std::vector<ImVec2> poly;
            poly.reserve(32);
            poly.push_back(ImPlot::PlotToPixels(0, 0));
            const int SEG = std::max(4, (int)((a1 - a0) / 0.1) + 1);
            for (int s = 0; s <= SEG; ++s) {
                double a = a0 + (a1 - a0) * s / SEG;
                poly.push_back(ImPlot::PlotToPixels(r * std::cos(a), r * std::sin(a)));
            }
            const float t = (float)i / (float)std::max(1, n - 1);
            float cr, cg, cb;
            if (t < 0.25f)      { float lt = t/0.25f;            cr=0; cg=lt; cb=1; }
            else if (t < 0.5f)  { float lt = (t-0.25f)/0.25f;    cr=0; cg=1; cb=1-lt; }
            else if (t < 0.75f) { float lt = (t-0.5f)/0.25f;     cr=lt; cg=1; cb=0; }
            else                { float lt = (t-0.75f)/0.25f;    cr=1; cg=1-lt; cb=0; }
            const ImU32 col = IM_COL32((int)(cr*255), (int)(cg*255), (int)(cb*255), 200);
            dl->AddConvexPolyFilled(poly.data(), (int)poly.size(), col);
            dl->AddPolyline(poly.data(), (int)poly.size(),
                            IM_COL32(0, 0, 0, 200), ImDrawFlags_Closed, 1.5f);
        }
        ImPlot::PopPlotClipRect();
        break;
    }
        case GraphKind::RefLine: {
        ImDrawList* dl = ImPlot::GetPlotDrawList();
        ImPlot::PushPlotClipRect();
        const ImU32 col = IM_COL32(
            (int)(ref_color[0] * 255),
            (int)(ref_color[1] * 255),
            (int)(ref_color[2] * 255),
            220);
        for (double v : ref_values) {
            ImVec2 p1, p2;
            if (ref_axis == "x") {
                p1 = ImPlot::PlotToPixels(v, -1e9);
                p2 = ImPlot::PlotToPixels(v,  1e9);
            } else {
                p1 = ImPlot::PlotToPixels(-1e9, v);
                p2 = ImPlot::PlotToPixels( 1e9, v);
            }
            dl->AddLine(p1, p2, col, 1.5f);
        }
        ImPlot::PopPlotClipRect();
        break;
    }

    case GraphKind::RefRegion: {
        const double x0 = ref_x0_inf ? -1e9 : ref_x0;
        const double x1 = ref_x1_inf ?  1e9 : ref_x1;
        const double y0 = ref_y0_inf ? -1e9 : ref_y0;
        const double y1 = ref_y1_inf ?  1e9 : ref_y1;
        ImDrawList* dl = ImPlot::GetPlotDrawList();
        ImPlot::PushPlotClipRect();
        const ImVec2 p1 = ImPlot::PlotToPixels(x0, y0);
        const ImVec2 p2 = ImPlot::PlotToPixels(x1, y1);
        const ImU32 col = IM_COL32(
            (int)(ref_color[0] * 255),
            (int)(ref_color[1] * 255),
            (int)(ref_color[2] * 255),
            (int)(ref_alpha * 255));
        dl->AddRectFilled(p1, p2, col);
        ImPlot::PopPlotClipRect();
        break;
    }
    default:{
        ImPlot::SetAxes(ImAxis_X1, ImAxis_Y1);
        break;}
    }
}

void Graph::draw_marching_squares(const std::string& prefix) {
    const int n = n_rows;
    if (n < 2 || flat_matrix.size() < (size_t)n * n) return;
    ImDrawList* dl = ImPlot::GetPlotDrawList();
    ImPlot::PushPlotClipRect();
    const double step1 = (lim_s - lim_i) / (n - 1);
    const double step2 = (lim2_s - lim2_i) / (n - 1);
    for (size_t kk = 0; kk < levels.size(); ++kk) {
        const float level = levels[kk];
        const float t = (float)kk / (float)std::max((size_t)1, levels.size() - 1);
        float r, g, b;
        if (t < 0.25f)      { float lt = t/0.25f;            r=0; g=lt; b=1; }
        else if (t < 0.5f)  { float lt = (t-0.25f)/0.25f;    r=0; g=1; b=1-lt; }
        else if (t < 0.75f) { float lt = (t-0.5f)/0.25f;     r=lt; g=1; b=0; }
        else                { float lt = (t-0.75f)/0.25f;    r=1; g=1-lt; b=0; }
        const ImU32 col = IM_COL32((int)(r*255),(int)(g*255),(int)(b*255), 230);
        for (int i = 0; i < n - 1; ++i) {
            for (int j = 0; j < n - 1; ++j) {
                const float v00 = flat_matrix[(size_t)i * n + j];
                const float v10 = flat_matrix[(size_t)i * n + (j + 1)];
                const float v01 = flat_matrix[(size_t)(i + 1) * n + j];
                const float v11 = flat_matrix[(size_t)(i + 1) * n + (j + 1)];
                if (!std::isfinite(v00) || !std::isfinite(v10) ||
                    !std::isfinite(v01) || !std::isfinite(v11)) continue;
                const int code = (v00>level?1:0)|(v10>level?2:0)|(v11>level?4:0)|(v01>level?8:0);
                if (code == 0 || code == 15) continue;
                const double x0 = lim_i + j * step1, x1 = lim_i + (j + 1) * step1;
                const double y0 = lim2_i + i * step2, y1 = lim2_i + (i + 1) * step2;
                auto lerp = [](float a, float b, float l) {
                    float d = b - a;
                    return std::abs(d) < 1e-12f ? 0.5f : (l - a) / d;
                };
                auto eb = [&]() { float tt=lerp(v00,v10,level); return ImPlot::PlotToPixels(x0+(x1-x0)*tt, y0); };
                auto er = [&]() { float tt=lerp(v10,v11,level); return ImPlot::PlotToPixels(x1, y0+(y1-y0)*tt); };
                auto et = [&]() { float tt=lerp(v01,v11,level); return ImPlot::PlotToPixels(x0+(x1-x0)*tt, y1); };
                auto el = [&]() { float tt=lerp(v00,v01,level); return ImPlot::PlotToPixels(x0, y0+(y1-y0)*tt); };
                switch (code) {
                    case 1: case 14: dl->AddLine(el(), eb(), col, 1.5f); break;
                    case 2: case 13: dl->AddLine(eb(), er(), col, 1.5f); break;
                    case 3: case 12: dl->AddLine(el(), er(), col, 1.5f); break;
                    case 4: case 11: dl->AddLine(er(), et(), col, 1.5f); break;
                    case 6: case 9:  dl->AddLine(eb(), et(), col, 1.5f); break;
                    case 7: case 8:  dl->AddLine(el(), et(), col, 1.5f); break;
                    case 5:  dl->AddLine(el(), eb(), col, 1.5f);
                             dl->AddLine(er(), et(), col, 1.5f); break;
                    case 10: dl->AddLine(el(), et(), col, 1.5f);
                             dl->AddLine(eb(), er(), col, 1.5f); break;
                    default: break;
                }
            }
        }
    }
    ImPlot::PopPlotClipRect();
    (void)prefix;
}

void Graph::draw_boxplot_body(const std::string& lbl) {
    ImDrawList* dl = ImPlot::GetPlotDrawList();
    ImPlot::PushPlotClipRect();
    const ImU32 col_box   = IM_COL32( 80, 160, 220, 220);
    const ImU32 col_med   = IM_COL32(255, 200,  80, 255);
    const ImU32 col_whisk = IM_COL32(180, 180, 180, 220);

    for (size_t di = 0; di < datasets.size(); ++di) {
        auto d = datasets[di];
        std::sort(d.begin(), d.end());
        const size_t n = d.size();
        auto q = [&](double p) {
            double pos = p * (n - 1);
            size_t lo = (size_t)pos;
            size_t hi = std::min(lo + 1, n - 1);
            double frac = pos - lo;
            return d[lo] * (1 - frac) + d[hi] * frac;
        };
        const double q1 = q(0.25), med = q(0.5), q3 = q(0.75);
        const double iqr = q3 - q1;
        const double wlo = q1 - 1.5 * iqr;
        const double whi = q3 + 1.5 * iqr;
        double wmin = d.front(), wmax = d.back();
        for (double v : d) {
            if (v >= wlo && v <= q1) { wmin = v; break; }
        }
        for (auto it = d.rbegin(); it != d.rend(); ++it) {
            if (*it <= whi && *it >= q3) { wmax = *it; break; }
        }

        const double xc = (double)di;
        const double halfbox = 0.3;
        const double halfcap = 0.15;

        const ImVec2 p_whisk_lo = ImPlot::PlotToPixels(xc, wmin);
        const ImVec2 p_whisk_hi = ImPlot::PlotToPixels(xc, wmax);
        const ImVec2 p_box_lo   = ImPlot::PlotToPixels(xc - halfbox, q1);
        const ImVec2 p_box_hi   = ImPlot::PlotToPixels(xc + halfbox, q3);
        const ImVec2 p_med_a    = ImPlot::PlotToPixels(xc - halfbox, med);
        const ImVec2 p_med_b    = ImPlot::PlotToPixels(xc + halfbox, med);
        const ImVec2 p_cap_lo_a = ImPlot::PlotToPixels(xc - halfcap, wmin);
        const ImVec2 p_cap_lo_b = ImPlot::PlotToPixels(xc + halfcap, wmin);
        const ImVec2 p_cap_hi_a = ImPlot::PlotToPixels(xc - halfcap, wmax);
        const ImVec2 p_cap_hi_b = ImPlot::PlotToPixels(xc + halfcap, wmax);

        dl->AddLine(p_whisk_lo, p_whisk_hi, col_whisk, 1.5f);
        dl->AddLine(p_cap_lo_a, p_cap_lo_b, col_whisk, 1.5f);
        dl->AddLine(p_cap_hi_a, p_cap_hi_b, col_whisk, 1.5f);
        dl->AddRectFilled(p_box_lo, p_box_hi,
                          IM_COL32(80, 160, 220, 80));
        dl->AddRect(p_box_lo, p_box_hi, col_box, 0.0f, 0, 2.0f);
        dl->AddLine(p_med_a, p_med_b, col_med, 3.0f);

        // Outliers
        for (double v : d) {
            if (v < wmin || v > wmax) {
                const ImVec2 po = ImPlot::PlotToPixels(xc, v);
                dl->AddCircleFilled(po, 4.0f, IM_COL32(255, 80, 80, 220));
            }
        }
    }
    ImPlot::PopPlotClipRect();
    (void)lbl;
}

void Graph::draw_violin_body(const std::string& lbl) {
    ImDrawList* dl = ImPlot::GetPlotDrawList();
    ImPlot::PushPlotClipRect();

    const int M = 80;   // muestras verticales de KDE
    for (size_t di = 0; di < datasets.size(); ++di) {
        auto d = datasets[di];
        const size_t n = d.size();
        if (n < 2) continue;

        // Scott's rule para bandwidth
        double mean = std::accumulate(d.begin(), d.end(), 0.0) / n;
        double var = 0.0;
        for (double v : d) var += (v - mean) * (v - mean);
        var /= n;
        double sd = std::sqrt(var);
        const double bw = std::pow((double)n, -0.2) * sd;
        if (bw <= 1e-9) continue;

        double dmin = *std::min_element(d.begin(), d.end());
        double dmax = *std::max_element(d.begin(), d.end());
        double lo = dmin - 3 * bw;
        double hi = dmax + 3 * bw;

        // Evaluar KDE en M puntos
        std::vector<double> ys_d(M), dens(M);
        double max_d = 0.0;
        const double inv = 1.0 / (bw * std::sqrt(2.0 * 3.14159265358979));
        for (int k = 0; k < M; ++k) {
            const double y = lo + (hi - lo) * (double)k / (M - 1);
            ys_d[k] = y;
            double s = 0.0;
            for (double v : d) {
                double z = (y - v) / bw;
                s += std::exp(-0.5 * z * z);
            }
            dens[k] = s * inv / n;
            if (dens[k] > max_d) max_d = dens[k];
        }
        if (max_d <= 0) continue;
        const double half_w = 0.4;

        // Polígono: derecha (arriba) + izquierda (abajo)
        std::vector<ImVec2> poly;
        poly.reserve(M * 2);
        for (int k = 0; k < M; ++k) {
            const double xr = (double)di + half_w * (dens[k] / max_d);
            poly.push_back(ImPlot::PlotToPixels(xr, ys_d[k]));
        }
        for (int k = M - 1; k >= 0; --k) {
            const double xl = (double)di - half_w * (dens[k] / max_d);
            poly.push_back(ImPlot::PlotToPixels(xl, ys_d[k]));
        }
        dl->AddConcavePolyFilled(poly.data(), (int)poly.size(),
                                 IM_COL32(80, 160, 220, 110));
        dl->AddPolyline(poly.data(), (int)poly.size(),
                        IM_COL32(80, 160, 220, 220),
                        ImDrawFlags_Closed, 1.5f);
    }
    ImPlot::PopPlotClipRect();
    (void)lbl;
}

std::string Graph::xlabel() const {
    switch (kind) {
    case GraphKind::Line2D:
    case GraphKind::Area2D:
    case GraphKind::Band2D:
    case GraphKind::Stairs2D: return var_name;
    case GraphKind::Parametric2D: return "x";
    case GraphKind::Bars:   return "categoria";
    case GraphKind::Scatter2D:
    case GraphKind::Lines2D:
    case GraphKind::Stems:
    case GraphKind::ErrorBars: return "x";
    case GraphKind::Histogram: return "valor";
    case GraphKind::Matrix:       return "columna";
    case GraphKind::Heatmap:      return "x";
    case GraphKind::SparseMatrix: return "columna";
    case GraphKind::Contour:      return var_name;
    case GraphKind::VectorField:  return "x";
    case GraphKind::Network:      return "x";
    case GraphKind::Line3D:
    case GraphKind::Scatter3D:
    case GraphKind::Surface3D:
    case GraphKind::SurfaceFn3D:
    case GraphKind::Parametric3D: return "x";
    case GraphKind::Polar2D:      return "x";
    case GraphKind::ContourFilled: return var_name;
    case GraphKind::BoxPlot:
    case GraphKind::Violin:        return "grupo";
    case GraphKind::Histogram2D:   return "x";
    case GraphKind::Annotated: return "x";
    case GraphKind::Pie:      return "";
    case GraphKind::Image:    return "x";
    case GraphKind::QuiverFromFn: return var_name;
    case GraphKind::Streamlines:  return var_name;
    case GraphKind::Wireframe:      return "x";
    case GraphKind::Scatter3DColor: return "x";
    case GraphKind::Bars3D:         return "x";
    case GraphKind::PolarBars:      return "";
    case GraphKind::RefLine:
    case GraphKind::RefRegion:  return "x";
    }
    return "x";
}

std::string Graph::ylabel() const {
    switch (kind) {
    case GraphKind::Line2D:
    case GraphKind::Area2D:
    case GraphKind::Band2D:
    case GraphKind::Stairs2D: return "f(" + var_name + ")";
    case GraphKind::Parametric2D: return "y";
    case GraphKind::Bars:   return "valor";
    case GraphKind::Scatter2D:
    case GraphKind::Lines2D:
    case GraphKind::Stems:
    case GraphKind::ErrorBars: return "y";
    case GraphKind::Histogram: return "frecuencia";
    case GraphKind::Matrix:       return "fila";
    case GraphKind::Heatmap:      return "y";
    case GraphKind::SparseMatrix: return "fila";
    case GraphKind::Contour:      return var2_name;
    case GraphKind::VectorField:  return "y";
    case GraphKind::Network:      return "y";
    case GraphKind::Line3D:
    case GraphKind::Scatter3D:
    case GraphKind::Surface3D:
    case GraphKind::SurfaceFn3D:
    case GraphKind::Parametric3D: return "y";
    case GraphKind::Polar2D:      return "y";
    case GraphKind::ContourFilled: return var2_name;
    case GraphKind::BoxPlot:
    case GraphKind::Violin:        return "valor";
    case GraphKind::Histogram2D:   return "y";
    case GraphKind::Annotated: return "y";
    case GraphKind::Pie:      return "";
    case GraphKind::Image:    return "y";
    case GraphKind::QuiverFromFn: return var2_name;
    case GraphKind::Streamlines:  return var2_name;
    case GraphKind::Wireframe:      return "y";
    case GraphKind::Scatter3DColor: return "y";
    case GraphKind::Bars3D:         return "y";
    case GraphKind::PolarBars:      return "";
    case GraphKind::RefLine:
    case GraphKind::RefRegion:  return "y";
    }
    return "y";
}

std::string Graph::zlabel() const {
    switch (kind) {
    case GraphKind::SurfaceFn3D: return "f";
    case GraphKind::Surface3D:
    case GraphKind::Line3D:
    case GraphKind::Scatter3D:
    case GraphKind::Parametric3D: return "z";
    case GraphKind::Wireframe:      return "f";
    case GraphKind::Scatter3DColor: return "z";
    case GraphKind::Bars3D:         return "valor";
    default: return "z";
    }
}

// ─── Bindings ─────────────────────────────────────────────────────

void bind_plotting_graph(py::module_& m) {
    py::enum_<GraphKind>(m, "GraphKind")
        .value("Line2D", GraphKind::Line2D)
        .value("Area2D", GraphKind::Area2D)
        .value("Band2D", GraphKind::Band2D)
        .value("Stairs2D", GraphKind::Stairs2D)
        .value("Parametric2D", GraphKind::Parametric2D)
        .value("Bars", GraphKind::Bars)
        .value("Scatter2D", GraphKind::Scatter2D)
        .value("Lines2D", GraphKind::Lines2D)
        .value("Stems", GraphKind::Stems)
        .value("Histogram", GraphKind::Histogram)
        .value("ErrorBars", GraphKind::ErrorBars)
        .value("Matrix", GraphKind::Matrix)
        .value("Heatmap", GraphKind::Heatmap)
        .value("SparseMatrix", GraphKind::SparseMatrix)
        .value("Contour", GraphKind::Contour)
        .value("Line3D", GraphKind::Line3D)
        .value("Scatter3D", GraphKind::Scatter3D)
        .value("Surface3D", GraphKind::Surface3D)
        .value("SurfaceFn3D", GraphKind::SurfaceFn3D)
        .value("Parametric3D", GraphKind::Parametric3D)
        .value("VectorField", GraphKind::VectorField)
        .value("Network", GraphKind::Network)
        .value("Polar2D", GraphKind::Polar2D)
        .value("ContourFilled", GraphKind::ContourFilled)
        .value("BoxPlot", GraphKind::BoxPlot)
        .value("Violin", GraphKind::Violin)
        .value("Histogram2D", GraphKind::Histogram2D)
        .value("Annotated", GraphKind::Annotated)
        .value("Pie", GraphKind::Pie)
        .value("Image", GraphKind::Image)
        .value("QuiverFromFn", GraphKind::QuiverFromFn)
        .value("Streamlines", GraphKind::Streamlines)
        .value("Wireframe", GraphKind::Wireframe)
        .value("Scatter3DColor", GraphKind::Scatter3DColor)
        .value("Bars3D", GraphKind::Bars3D)
        .value("PolarBars", GraphKind::PolarBars)
        .value("RefLine", GraphKind::RefLine)
        .value("RefRegion", GraphKind::RefRegion);

    py::enum_<GraphGroup>(m, "GraphGroup")
        .value("Cartesian2D", GraphGroup::Cartesian2D)
        .value("Matrix", GraphGroup::Matrix)
        .value("Space3D", GraphGroup::Space3D)
        .value("Network", GraphGroup::Network);

    py::class_<Graph, GraphPtr>(m, "Graph")
        .def("set_y_axis", &Graph::set_y_axis, py::arg("axis"))
        .def_property_readonly("y_axis", [](const Graph& g) { return g.y_axis; });

    py::class_<Style, StylePtr>(m, "Style")
        .def(py::init([]() { return std::make_shared<Style>(); }))
        .def_readonly("xlabel", &Style::xlabel)
        .def_readonly("ylabel", &Style::ylabel)
        .def_readonly("zlabel", &Style::zlabel)
        .def_readonly("log_x",  &Style::log_x)
        .def_readonly("log_y",  &Style::log_y)
        .def_readonly("log_z",  &Style::log_z)
        .def_readonly("grid_x", &Style::grid_x)
        .def_readonly("grid_y", &Style::grid_y);

    m.def("make_style", [](py::list pairs) {
        auto s = std::make_shared<Style>();
        for (auto item : pairs) {
            py::tuple t = item.cast<py::tuple>();
            if (t.size() != 2)
                throw std::invalid_argument("style: cada entrada debe ser (key, value)");
            std::string key = t[0].cast<std::string>();
            py::object val = t[1];
            if      (key == "xlabel") s->xlabel = val.cast<std::string>();
            else if (key == "ylabel") s->ylabel = val.cast<std::string>();
            else if (key == "zlabel") s->zlabel = val.cast<std::string>();
            else if (key == "y2label") s->y2label = val.cast<std::string>();
            else if (key == "log_x")  s->log_x  = val.cast<bool>();
            else if (key == "log_y")  s->log_y  = val.cast<bool>();
            else if (key == "log_z")  s->log_z  = val.cast<bool>();
            else if (key == "grid_x") s->grid_x = val.cast<bool>();
            else if (key == "grid_y") s->grid_y = val.cast<bool>();
            else if (key == "theme") {
                std::string v = val.cast<std::string>();
                if      (v == "dark")  s->theme = PlotTheme::Dark;
                else if (v == "light") s->theme = PlotTheme::Light;
                else throw std::invalid_argument("style: theme debe ser 'dark' o 'light'");
            }
            else throw std::invalid_argument("style: key desconocida: '" + key + "'");
        }
        return s;
    }, py::arg("pairs"));

    py::class_<Section, SectionPtr>(m, "Section")
        .def(py::init<std::vector<GraphPtr>, std::string,
                      std::shared_ptr<ControlList>, StylePtr>(),
             py::arg("graphs"), py::arg("title") = "",
             py::arg("controls") = nullptr, py::arg("style") = nullptr);

    m.def("plot_sections", &plot_sections,
      py::arg("sections"),
      py::arg("window_title") = "HSCE Plot",
      py::arg("width") = 1280, py::arg("height") = 800,
      py::arg("style") = nullptr);

    m.def("make_ref_line", &make_ref_line,
          py::arg("values"), py::arg("axis") = "x",
          py::arg("label") = "", py::arg("color") = "");
    m.def("make_ref_region", &make_ref_region,
          py::arg("x0"), py::arg("x1"), py::arg("y0"), py::arg("y1"),
          py::arg("alpha") = 0.15f, py::arg("label") = "",
          py::arg("color") = "");

    m.def("make_line2d", &make_line2d,
          py::arg("expr"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          py::arg("dep_var") = "", py::arg("label") = "");
    m.def("make_area2d", &make_area2d,
          py::arg("expr"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          py::arg("label") = "");
    m.def("make_band2d", &make_band2d,
          py::arg("f_lo"), py::arg("f_hi"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          py::arg("label") = "");
    m.def("make_stairs2d", &make_stairs2d,
          py::arg("expr"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          py::arg("label") = "");
    m.def("make_parametric2d", &make_parametric2d,
          py::arg("fx"), py::arg("fy"), py::arg("var"),
          py::arg("lim_i"), py::arg("lim_s"),
          py::arg("label") = "");
    m.def("make_bars", &make_bars,
          py::arg("values"), py::arg("labels") = std::vector<std::string>{},
          py::arg("label") = "");
    m.def("make_scatter2d", &make_scatter2d,
          py::arg("xs"), py::arg("ys"), py::arg("label") = "");
    m.def("make_lines2d", &make_lines2d,
          py::arg("xs"), py::arg("ys"), py::arg("label") = "");
    m.def("make_stems", &make_stems,
          py::arg("xs"), py::arg("ys"), py::arg("label") = "");
    m.def("make_histogram", &make_histogram,
          py::arg("values"), py::arg("bins") = 30, py::arg("label") = "");
    m.def("make_error_bars", &make_error_bars,
          py::arg("xs"), py::arg("ys"), py::arg("errs"),
          py::arg("axis") = "y", py::arg("label") = "");

    m.def("make_matrix", &make_matrix,
          py::arg("matrix"), py::arg("paint") = nullptr, py::arg("label") = "");
    m.def("make_heatmap", &make_heatmap,
          py::arg("matrix"), py::arg("xmin"), py::arg("xmax"),
          py::arg("ymin"), py::arg("ymax"), py::arg("label") = "");
    m.def("make_sparse_matrix", &make_sparse_matrix,
          py::arg("vals"), py::arg("rows"), py::arg("cols"), py::arg("label") = "");
    m.def("make_contour", &make_contour,
          py::arg("f"), py::arg("var1"), py::arg("var2"),
          py::arg("lim1_i"), py::arg("lim1_s"),
          py::arg("lim2_i"), py::arg("lim2_s"),
          py::arg("n") = 100, py::arg("levels") = 12, py::arg("label") = "");

    m.def("make_line3d", &make_line3d,
          py::arg("xs"), py::arg("ys"), py::arg("zs"), py::arg("label") = "");
    m.def("make_scatter3d", &make_scatter3d,
          py::arg("xs"), py::arg("ys"), py::arg("zs"), py::arg("label") = "");
    m.def("make_surface3d", &make_surface3d,
          py::arg("xs"), py::arg("ys"), py::arg("zs"),
          py::arg("n_cols"), py::arg("n_rows"), py::arg("label") = "");
    m.def("make_parametric3d", &make_parametric3d,
          py::arg("fx"), py::arg("fy"), py::arg("fz"),
          py::arg("var"), py::arg("lim_i"), py::arg("lim_s"),
          py::arg("label") = "");
    m.def("make_surface_fn3d", &make_surface_fn3d,
          py::arg("f"), py::arg("var1"), py::arg("var2"),
          py::arg("lim1_i"), py::arg("lim1_s"),
          py::arg("lim2_i"), py::arg("lim2_s"),
          py::arg("n") = 40, py::arg("label") = "");
    m.def("make_vector_field", &make_vector_field,
          py::arg("xs"), py::arg("ys"), py::arg("us"), py::arg("vs"),
          py::arg("label") = "");
    m.def("make_network", &make_network,
          py::arg("src"), py::arg("tgt"), py::arg("vals"),
          py::arg("n_cols"), py::arg("label") = "");

    m.def("make_polar", &make_polar,
          py::arg("r_expr"), py::arg("theta_var"),
          py::arg("lim_i"), py::arg("lim_s"), py::arg("label") = "");
    m.def("make_contour_filled", &make_contour_filled,
          py::arg("f"), py::arg("var1"), py::arg("var2"),
          py::arg("lim1_i"), py::arg("lim1_s"),
          py::arg("lim2_i"), py::arg("lim2_s"),
          py::arg("n") = 100, py::arg("levels") = 12, py::arg("label") = "");
    m.def("make_boxplot", &make_boxplot,
          py::arg("datasets"), py::arg("labels") = std::vector<std::string>{},
          py::arg("label") = "");
    m.def("make_violin", &make_violin,
          py::arg("datasets"), py::arg("labels") = std::vector<std::string>{},
          py::arg("label") = "");
    m.def("make_histogram2d", &make_histogram2d,
          py::arg("xs"), py::arg("ys"),
          py::arg("bins") = 30, py::arg("label") = "");

    m.def("make_annotated", &make_annotated,
          py::arg("xs"), py::arg("ys"), py::arg("texts"),
          py::arg("label") = "");
    m.def("make_pie", &make_pie,
          py::arg("values"), py::arg("labels") = std::vector<std::string>{},
          py::arg("label") = "");
    m.def("make_image", &make_image,
          py::arg("data"), py::arg("width"), py::arg("height"),
          py::arg("channels") = 4,
          py::arg("xmin") = -0.5, py::arg("xmax") = 0.5,
          py::arg("ymin") = -0.5, py::arg("ymax") = 0.5,
          py::arg("label") = "");
    m.def("make_quiver_from_fn", &make_quiver_from_fn,
          py::arg("fx"), py::arg("fy"),
          py::arg("var1"), py::arg("lim1_i"), py::arg("lim1_s"),
          py::arg("var2"), py::arg("lim2_i"), py::arg("lim2_s"),
          py::arg("n") = 20, py::arg("label") = "");
    m.def("make_streamlines", &make_streamlines,
          py::arg("fx"), py::arg("fy"),
          py::arg("var1"), py::arg("lim1_i"), py::arg("lim1_s"),
          py::arg("var2"), py::arg("lim2_i"), py::arg("lim2_s"),
          py::arg("n_seeds") = 40, py::arg("n_steps") = 200,
          py::arg("step_size") = 0.02, py::arg("label") = "");

    m.def("make_wireframe", &make_wireframe,
          py::arg("xs"), py::arg("ys"), py::arg("zs"),
          py::arg("n_cols"), py::arg("n_rows"), py::arg("label") = "");
    m.def("make_wireframe_fn", &make_wireframe_fn,
          py::arg("f"), py::arg("var1"), py::arg("var2"),
          py::arg("lim1_i"), py::arg("lim1_s"),
          py::arg("lim2_i"), py::arg("lim2_s"),
          py::arg("n") = 40, py::arg("label") = "");
    m.def("make_scatter3d_color", &make_scatter3d_color,
          py::arg("xs"), py::arg("ys"), py::arg("zs"), py::arg("cs"),
          py::arg("label") = "");
    m.def("make_bars3d", &make_bars3d,
          py::arg("xs"), py::arg("ys"), py::arg("zs"), py::arg("label") = "");
    m.def("make_polar_bars", &make_polar_bars,
          py::arg("values"), py::arg("labels") = std::vector<std::string>{},
          py::arg("label") = "");
}

}  // namespace heza::plotting