// ============================================================
// 1) Headers de Heza PRIMERO (nada de macros de Windows)
// ============================================================
#include "heza/core/graph.hpp"
#include <heza/atomic/atomic.hpp>
#include <heza/core/core.hpp>
#include <heza/utils/utf.hpp>
#include <heza/sets/sets.hpp>

// ============================================================
// 2) Windows + OpenGL (con defensas)
// ============================================================
#define GLFW_INCLUDE_NONE
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>

// ============================================================
// 3) GLFW + ImGui + ImPlot
// ============================================================
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "implot.h"

// ============================================================
// 4) Librería estándar + pybind11
// ============================================================
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstdio>

namespace py = pybind11;

namespace {

    struct DepAxisFormatterData {
    std::string var_name;
};

int dep_axis_formatter(double value, char* buff, int size, void* user_data) {
    auto* data = static_cast<DepAxisFormatterData*>(user_data);
    const std::string& var = data->var_name;
    const double eps = 1e-9;

    // 0 → "0"
    if (std::abs(value) < eps)
        return std::snprintf(buff, size, "0");

    // ±1 → "±a"
    if (std::abs(value - 1.0) < eps)
        return std::snprintf(buff, size, "%s", var.c_str());
    if (std::abs(value + 1.0) < eps)
        return std::snprintf(buff, size, "-%s", var.c_str());

    // Enteros → "2a", "-3a"
    if (std::abs(value - std::round(value)) < eps && std::abs(value) < 1e6) {
        long n = static_cast<long>(std::round(value));
        return std::snprintf(buff, size, "%ld%s", n, var.c_str());
    }

    // Fracciones simples → "a/2", "2a/3", "-a/4"
    for (int den = 2; den <= 16; ++den) {
        double num_d = value * den;
        if (std::abs(num_d - std::round(num_d)) < eps && std::abs(num_d) <= 100) {
            long num = static_cast<long>(std::round(num_d));
            if (num ==  1) return std::snprintf(buff, size, "%s/%d",  var.c_str(), den);
            if (num == -1) return std::snprintf(buff, size, "-%s/%d", var.c_str(), den);
            return std::snprintf(buff, size, "%ld%s/%d", num, var.c_str(), den);
        }
    }

    // Fallback: dejar que ImPlot use su formatter por defecto
    return 0;
}

std::vector<double> evaluate_series(
    const heza::core::ArithmeticExprPtr& expr,
    const std::string& var_name,
    const std::string& dep_var_name,
    double lim_i, double lim_s, size_t n)
{
    std::vector<double> ys;
    ys.reserve(n);

    const double nan  = std::numeric_limits<double>::quiet_NaN();
    const double step = (lim_s - lim_i) / static_cast<double>(n - 1);

    std::shared_ptr<heza::atomic::VariableExpr> dep_var;
    std::shared_ptr<heza::atomic::NumberExpr>   one;
    if (!dep_var_name.empty()) {
        dep_var = std::make_shared<heza::atomic::VariableExpr>(
            heza::utils::utf8_to_u32(dep_var_name));
        one = std::make_shared<heza::atomic::NumberExpr>(1.0);
    }

    for (size_t k = 0; k < n; ++k) {
        const double x = lim_i + k * step;

        heza::core::Substitution sub;
        sub[var_name] = std::make_shared<heza::atomic::NumberExpr>(x);
        if (dep_var) sub[dep_var_name] = one;

        try {
            auto result = expr->subs(sub);
            auto arith  = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(result);
            ys.push_back(arith ? arith->to_double() : nan);
        } catch (...) {
            ys.push_back(nan);
        }
    }
    return ys;
}

void plot_2d_impl(
    const heza::core::ArithmeticExprPtr& expr,
    const std::string& var_name,
    double lim_i, double lim_s, double step,
    const std::string& dependent_var)
{
    if (!expr)
        throw std::invalid_argument("plot_2d: expresion nula");
    if (lim_i >= lim_s)
        throw std::invalid_argument("plot_2d: lim_i debe ser menor que lim_s");

    // 1) Resolver cuántos puntos
    size_t n;
    if (step > 0.0) {
        n = static_cast<size_t>((lim_s - lim_i) / step) + 1;
    } else {
        n = 2000;
    }
    if (n < 2) n = 2;
    if (n > 5'000'000)
        throw std::invalid_argument("plot_2d: demasiados puntos (>5M)");

    auto ys = evaluate_series(expr, var_name, dependent_var, lim_i, lim_s, n);

    // 3) Reconstruir X lineal
    std::vector<double> xs(n);
    const double real_step = (lim_s - lim_i) / static_cast<double>(n - 1);
    for (size_t k = 0; k < n; ++k)
        xs[k] = lim_i + k * real_step;

    double y_min =  std::numeric_limits<double>::infinity();
    double y_max = -std::numeric_limits<double>::infinity();
    for (double y : ys) {
        if (!std::isfinite(y)) continue;
        y_min = y < y_min ? y : y_min;
        y_max = y > y_max ? y : y_max;
    }
    if (!std::isfinite(y_min) || !std::isfinite(y_max) || y_min == y_max) {
        y_min = -1.0;
        y_max =  1.0;
    } else {
        const double margin = 0.05 * (y_max - y_min);
        y_min -= margin;
        y_max += margin;
    }

    // 5) Inicializar GLFW + ImGui
    if (!glfwInit())
        throw std::runtime_error("plot_2d: no se pudo inicializar GLFW");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 800, "HSCE Plot", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        throw std::runtime_error("plot_2d: no se pudo crear la ventana");
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // 6) Bucle de render
    while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // --- Ventana ImGui sin padding, ocupa toda la pantalla ---
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("HSCE Plot", nullptr,
                 ImGuiWindowFlags_NoTitleBar        |
                 ImGuiWindowFlags_NoResize          |
                 ImGuiWindowFlags_NoMove            |
                 ImGuiWindowFlags_NoCollapse        |
                 ImGuiWindowFlags_NoScrollbar       |
                 ImGuiWindowFlags_NoScrollWithMouse |
                 ImGuiWindowFlags_NoBringToFrontOnFocus);

    // --- Canvas de ImPlot sin padding ---
    ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2(0, 0));

    // -1, -1 significa "llena todo el espacio disponible"
    DepAxisFormatterData y_formatter_data{ dependent_var };

    if (ImPlot::BeginPlot("##plot", ImVec2(-1, -1))) {
        const std::string ylabel = "f(" + var_name + ")";
        ImPlot::SetupAxes(var_name.c_str(), ylabel.c_str());
        ImPlot::SetupAxesLimits(lim_i, lim_s, y_min, y_max, ImPlotCond_Once);

        if (!dependent_var.empty()) {
            ImPlot::SetupAxisFormat(ImAxis_Y1, dep_axis_formatter, &y_formatter_data);
        }

        ImPlot::PlotLine(var_name.c_str(), xs.data(), ys.data(),
                        static_cast<int>(xs.size()));
        ImPlot::EndPlot();
    }

    ImPlot::PopStyleVar();
    ImGui::End();
    ImGui::PopStyleVar();

    ImGui::Render();
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);
    glViewport(0, 0, w, h);
    glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(window);
}

    // 7) Limpieza
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
}

void plot_matrix_impl(
    const heza::core::TupleExpr& matrix,
    std::shared_ptr<heza::sets::FiniteSet> paint)
{
    const int n_rows = static_cast<int>(matrix.cardinality()->to_double());
    if (n_rows == 0)
        throw std::invalid_argument("plot_matrix: matriz vacia");

    std::vector<std::vector<double>> data(n_rows);
    int n_cols = -1;
    for (int r = 0; r < n_rows; ++r) {
        auto row_expr  = matrix.extract(r);
        auto row_tuple = std::dynamic_pointer_cast<const heza::core::TupleExpr>(row_expr);
        if (!row_tuple)
            throw std::invalid_argument("plot_matrix: cada fila debe ser una tupla");

        const int cols = static_cast<int>(row_tuple->cardinality()->to_double());
        if (n_cols < 0) n_cols = cols;
        else if (cols != n_cols)
            throw std::invalid_argument("plot_matrix: filas de distinto tamano");

        data[r].reserve(cols);
        for (int c = 0; c < cols; ++c) {
            auto cell  = row_tuple->extract(c);
            auto arith = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(cell);
            if (!arith)
                throw std::invalid_argument("plot_matrix: celda no aritmetica");
            data[r].push_back(arith->to_double());
        }
    }

    // --- 2. Extraer los valores a resaltar ---
    std::vector<double> paint_values;
    if (paint) {
        for (const auto& item : paint->get_iter()) {
            auto arith = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(item);
            if (!arith)
                throw std::invalid_argument("plot_matrix: paint debe contener numeros");
            paint_values.push_back(arith->to_double());
        }
    }

    // --- 3. Aplanar para PlotHeatmap (row-major) y calcular min/max ---
    std::vector<float> flat(static_cast<size_t>(n_rows) * n_cols);
    float vmin = static_cast<float>(data[0][0]);
    float vmax = vmin;
    for (int r = 0; r < n_rows; ++r) {
        for (int c = 0; c < n_cols; ++c) {
            const float v = static_cast<float>(data[r][c]);
            flat[r * n_cols + c] = v;
            vmin = std::min(vmin, v);
            vmax = std::max(vmax, v);
        }
    }
    if (vmin == vmax) { vmin -= 0.5f; vmax += 0.5f; }

    // --- 4. Posiciones (centros de celda) que cumplen paint ---
    std::vector<float> paint_x, paint_y;
    if (!paint_values.empty()) {
        for (int r = 0; r < n_rows; ++r) {
            for (int c = 0; c < n_cols; ++c) {
                for (double p : paint_values) {
                    if (std::abs(data[r][c] - p) < 1e-9) {
                        paint_x.push_back(static_cast<float>(c));
                        paint_y.push_back(static_cast<float>(r));
                        break;
                    }
                }
            }
        }
    }

    // --- 5. GLFW + ImGui (igual que plot_2d_impl) ---
    if (!glfwInit())
        throw std::runtime_error("plot_matrix: no se pudo inicializar GLFW");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 800, "HSCE Matrix", nullptr, nullptr);
    if (!window) { glfwTerminate(); throw std::runtime_error("plot_matrix: no se pudo crear la ventana"); }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // Construir la máscara 0/1 a partir de paint_x/paint_y
    std::vector<float> mask(static_cast<size_t>(n_rows) * n_cols, 0.0f);
    for (size_t i = 0; i < paint_x.size(); ++i) {
        const int c = static_cast<int>(paint_x[i]);
        const int r = static_cast<int>(paint_y[i]);
        mask[static_cast<size_t>(r) * n_cols + c] = 1.0f;
    }

    // Colormap: 0 → transparente, 1 → blanco puro
    static ImU32 paint_cmap[2];
    paint_cmap[0] = IM_COL32(255, 255, 255, 0);
    paint_cmap[1] = IM_COL32(255, 255, 255, 255);
    ImPlot::AddColormap("HSCE_PaintMask", paint_cmap, 2, false);

    // --- 6. Bucle de render ---
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::Begin("HSCE Matrix", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2(0, 0));
        ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2(0, 0));

        if (ImPlot::BeginPlot("##matrix", ImVec2(-1, -1))) {
            ImPlot::SetupAxes("columna", "fila");
            ImPlot::SetupAxesLimits(-0.5, n_cols - 0.5, n_rows - 0.5, -0.5,
                                    ImPlotCond_Once);

            ImPlot::SetupAxis(ImAxis_X1, nullptr, ImPlotAxisFlags_AutoFit);
            ImPlot::SetupAxis(ImAxis_Y1, nullptr, ImPlotAxisFlags_AutoFit);

            // 1) Heatmap base (sin etiquetas)
            ImPlot::PlotHeatmap("##heat",
                                flat.data(), n_rows, n_cols,
                                vmin, vmax, nullptr,
                                ImPlotPoint(-0.5, -0.5),
                                ImPlotPoint(n_cols - 0.5, n_rows - 0.5));

            // 2) Overlay: celdas pintadas de blanco
            if (!paint_x.empty()) {
                ImPlot::PushColormap("HSCE_PaintMask");
                ImPlot::PlotHeatmap("##paint_heat",
                                    mask.data(), n_rows, n_cols,
                                    0.0f, 1.0f, nullptr,
                                    ImPlotPoint(-0.5, -0.5),
                                    ImPlotPoint(n_cols - 0.5, n_rows - 0.5));
                ImPlot::PopColormap();
            }

            ImPlot::EndPlot();
        }
        ImPlot::PopStyleVar();
        ImGui::End();
        ImGui::PopStyleVar();

        ImGui::Render();
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
}

void plot_sparse_matrix_impl(
    const heza::core::TupleExpr& vals,
    const heza::core::TupleExpr& rows,
    const heza::core::TupleExpr& cols)
{
    const int n = static_cast<int>(vals.cardinality()->to_double());
    if (static_cast<int>(rows.cardinality()->to_double()) != n ||
        static_cast<int>(cols.cardinality()->to_double()) != n)
        throw std::invalid_argument("plot_sparse_matrix: vals/rows/cols deben tener el mismo tamano");
    if (n == 0)
        throw std::invalid_argument("plot_sparse_matrix: no hay elementos");

    std::vector<float> xs(n), ys(n), zs(n);
    float vmin =  std::numeric_limits<float>::infinity();
    float vmax = -std::numeric_limits<float>::infinity();
    int max_row = 0, max_col = 0;

    for (int i = 0; i < n; ++i) {
        auto v = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(vals.extract(i));
        auto r = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(rows.extract(i));
        auto c = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(cols.extract(i));
        if (!v || !r || !c)
            throw std::invalid_argument("plot_sparse_matrix: todos los elementos deben ser aritmeticos");

        const float fv = static_cast<float>(v->to_double());
        const int   ri = static_cast<int>(r->to_double());
        const int   ci = static_cast<int>(c->to_double());
        if (ri < 0 || ci < 0)
            throw std::invalid_argument("plot_sparse_matrix: filas y columnas deben ser >= 0");

        xs[i] = static_cast<float>(ci);
        ys[i] = static_cast<float>(ri);
        zs[i] = fv;

        vmin = std::min(vmin, fv);
        vmax = std::max(vmax, fv);
        max_row = std::max(max_row, ri);
        max_col = std::max(max_col, ci);
    }

    if (!glfwInit())
        throw std::runtime_error("plot_sparse_matrix: no se pudo inicializar GLFW");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 800, "HSCE Sparse", nullptr, nullptr);
    if (!window) { glfwTerminate(); throw std::runtime_error("plot_sparse_matrix: fallo la ventana"); }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    std::vector<float> neg_x, neg_y, pos_x, pos_y;
    for (int i = 0; i < n; ++i) {
        if (zs[i] < 0) { neg_x.push_back(xs[i]); neg_y.push_back(ys[i]); }
        else           { pos_x.push_back(xs[i]); pos_y.push_back(ys[i]); }
    }

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::Begin("HSCE Sparse", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2(0, 0));

        if (ImPlot::BeginPlot("##sparse", ImVec2(-1, -1))) {
            ImPlot::SetupAxes("columna", "fila");
            ImPlot::SetupAxesLimits(-0.5, max_col + 0.5, max_row + 0.5, -0.5,
                                     ImPlotCond_Once);

            // Dentro del plot
            if (!neg_x.empty()) {
                ImPlotSpec spec;
                spec.Marker          = ImPlotMarker_Circle;
                spec.MarkerSize      = 4.0f;
                spec.MarkerFillColor = ImVec4(0.2f, 0.4f, 1.0f, 1.0f);
                spec.MarkerLineColor = spec.MarkerFillColor;
                ImPlot::PlotScatter("Origenes (-1)", neg_x.data(), neg_y.data(),
                                    static_cast<int>(neg_x.size()), spec);
            }
            if (!pos_x.empty()) {
                ImPlotSpec spec;
                spec.Marker          = ImPlotMarker_Circle;
                spec.MarkerSize      = 4.0f;
                spec.MarkerFillColor = ImVec4(1.0f, 0.3f, 0.3f, 1.0f);
                spec.MarkerLineColor = spec.MarkerFillColor;
                ImPlot::PlotScatter("Destinos (+1)", pos_x.data(), pos_y.data(),
                                    static_cast<int>(pos_x.size()), spec);
            }

            ImPlot::EndPlot();
        }

        ImPlot::PopStyleVar();
        ImGui::End();
        ImGui::PopStyleVar();

        ImGui::Render();
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
}

void plot_network_impl(
    const heza::core::TupleExpr& sources,
    const heza::core::TupleExpr& targets,
    const heza::core::TupleExpr& values,
    int n_cols)
{
    const int n_edges = static_cast<int>(sources.cardinality()->to_double());
    if (static_cast<int>(targets.cardinality()->to_double()) != n_edges ||
        static_cast<int>(values.cardinality()->to_double()) != n_edges)
        throw std::invalid_argument("plot_network: sources/targets/values deben tener el mismo tamano");
    if (n_edges == 0 || n_cols <= 0)
        throw std::invalid_argument("plot_network: datos vacios o n_cols invalido");

    // Extraer aristas y valores
    std::vector<int>   src(n_edges), tgt(n_edges);
    std::vector<float> vals(n_edges);
    float vmin = std::numeric_limits<float>::infinity();
    float vmax = -std::numeric_limits<float>::infinity();
    int max_node = 0;

    for (int i = 0; i < n_edges; ++i) {
        auto s = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(sources.extract(i));
        auto t = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(targets.extract(i));
        auto v = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(values.extract(i));
        if (!s || !t || !v)
            throw std::invalid_argument("plot_network: todos los elementos deben ser aritmeticos");
        src[i]  = static_cast<int>(s->to_double());
        tgt[i]  = static_cast<int>(t->to_double());
        vals[i] = std::abs(static_cast<float>(v->to_double()));
        vmin = std::min(vmin, vals[i]);
        vmax = std::max(vmax, vals[i]);
        max_node = std::max({max_node, src[i], tgt[i]});
    }
    if (vmax <= 0.0f) vmax = 1.0f;

    const int n_rows = (max_node / n_cols) + 1;

    if (!glfwInit()) throw std::runtime_error("plot_network: fallo GLFW");
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(1280, 800, "HSCE Network", nullptr, nullptr);
    if (!window) { glfwTerminate(); throw std::runtime_error("plot_network: fallo ventana"); }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImGui::StyleColorsDark();

    ImGuiStyle& style = ImGui::GetStyle();
    ImPlotStyle& pstyle = ImPlot::GetStyle();

    // Fondo de la ventana de ImGui (un gris muy oscuro, casi negro)
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.04f, 0.04f, 0.05f, 1.00f);

    // Fondo del área de dibujo de ImPlot (negro absoluto para máximo contraste)
    pstyle.Colors[ImPlotCol_PlotBg]  = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
    pstyle.Colors[ImPlotCol_FrameBg] = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);

    // Opcional: suavizar un poco las líneas de la cuadrícula para que no distraigan
    pstyle.Colors[ImPlotCol_AxisGrid] = ImVec4(0.15f, 0.15f, 0.15f, 0.5f);

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::Begin("HSCE Network", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2(0, 0));

        if (ImPlot::BeginPlot("##net", ImVec2(-1, -1))) {
            ImPlot::SetupAxes("x", "y");
            ImPlot::SetupAxesLimits(-0.5, n_cols - 0.5, n_rows - 0.5, -0.5,
                                     ImPlotCond_Once);

            ImDrawList* dl = ImPlot::GetPlotDrawList();
            ImPlot::PushPlotClipRect();

            // Dibujar cada calle con grosor y color segun |flujo|
                        // Dibujar cada calle con grosor y color segun |flujo|
            // --- 1. Calcular el valor promedio en cada nodo ---
std::vector<float> node_val(max_node + 1, 0.0f);
std::vector<int>   node_count(max_node + 1, 0);
for (int i = 0; i < n_edges; ++i) {
    node_val[src[i]] += vals[i]; node_count[src[i]]++;
    node_val[tgt[i]] += vals[i]; node_count[tgt[i]]++;
}
for (int n = 0; n <= max_node; ++n) {
    if (node_count[n] > 0) node_val[n] /= node_count[n];
}

// --- 2. Función de color (misma escala que antes) ---
auto value_to_color = [vmax](float v) -> ImU32 {
    const float t = std::sqrt(std::min(v / vmax, 1.0f));
    float r, g, b;
    if (t < 0.25f)      { float lt = t / 0.25f;              r = 0.0f; g = lt;   b = 1.0f; }
    else if (t < 0.5f)  { float lt = (t - 0.25f) / 0.25f;    r = 0.0f; g = 1.0f; b = 1.0f - lt; }
    else if (t < 0.75f) { float lt = (t - 0.5f) / 0.25f;     r = lt;   g = 1.0f; b = 0.0f; }
    else                { float lt = (t - 0.75f) / 0.25f;    r = 1.0f; g = 1.0f - lt; b = 0.0f; }
    return IM_COL32(int(r*255), int(g*255), int(b*255), 230);
};

std::vector<ImU32> node_color(max_node + 1);
for (int n = 0; n <= max_node; ++n) node_color[n] = value_to_color(node_val[n]);

// --- 3. Dibujar cada arista como degradado ---
            for (int i = 0; i < n_edges; ++i) {
                const int r1 = src[i] / n_cols, c1 = src[i] % n_cols;
                const int r2 = tgt[i] / n_cols, c2 = tgt[i] % n_cols;
                const ImVec2 p1 = ImPlot::PlotToPixels(c1, r1);
                const ImVec2 p2 = ImPlot::PlotToPixels(c2, r2);

                const float t = std::sqrt(vals[i] / vmax);
                const float thickness = 2.0f + 8.0f * t;

                const ImVec4 c1f = ImGui::ColorConvertU32ToFloat4(node_color[src[i]]);
                const ImVec4 c2f = ImGui::ColorConvertU32ToFloat4(node_color[tgt[i]]);

                const int SEGMENTS = 20;
                for (int k = 0; k < SEGMENTS; ++k) {
                    const float f0 = float(k) / SEGMENTS;
                    const float f1 = float(k + 1) / SEGMENTS;

                    const ImVec2 q0 = ImVec2(p1.x + (p2.x - p1.x) * f0, p1.y + (p2.y - p1.y) * f0);
                    const ImVec2 q1 = ImVec2(p1.x + (p2.x - p1.x) * f1, p1.y + (p2.y - p1.y) * f1);

                    ImVec4 cf;
                    cf.x = c1f.x + (c2f.x - c1f.x) * f0;
                    cf.y = c1f.y + (c2f.y - c1f.y) * f0;
                    cf.z = c1f.z + (c2f.z - c1f.z) * f0;
                    cf.w = c1f.w + (c2f.w - c1f.w) * f0;
                    const ImU32 col = ImGui::ColorConvertFloat4ToU32(cf);

                    dl->AddLine(q0, q1, col, thickness);
                }

                dl->AddCircleFilled(p1, thickness * 0.6f, node_color[src[i]]);
                dl->AddCircleFilled(p2, thickness * 0.6f, node_color[tgt[i]]);
            }

            ImPlot::PopPlotClipRect();
            ImPlot::EndPlot();
        }

        ImPlot::PopStyleVar();
        ImGui::End();
        ImGui::PopStyleVar();

        ImGui::Render();
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.02f, 0.02f, 0.03f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
}

std::vector<double> solve_sor_cpp(
    const std::vector<std::vector<int>>& neighbors,
    const std::vector<double>& b,
    double omega, int max_iter, double tol)
{
    const int n = static_cast<int>(b.size());
    std::vector<double> y(n, 0.0);

    for (int iter = 0; iter < max_iter; ++iter) {
        double diff = 0.0;
        for (int i = 1; i < n; ++i) {
            if (neighbors[i].empty()) continue;
            double sum = 0.0;
            for (int v : neighbors[i]) sum += y[v];
            const double nuevo = (b[i] + sum) / static_cast<double>(neighbors[i].size());
            const double old = y[i];
            y[i] = old + omega * (nuevo - old);
            const double delta = std::abs(y[i] - old);
            if (delta > diff) diff = delta;
        }
        if (diff < tol) break;
    }
    return y;
}

}  // namespace

void bind_plotting(py::module_& m) {
    m.def("plot_2d", &plot_2d_impl,
      py::arg("expr"),
      py::arg("var"),
      py::arg("lim_i"),
      py::arg("lim_s"),
      py::arg("step") = 0.0,
      py::arg("dependent_var") = "",
      R"pbdoc(
          Grafica una expresion de una variable en [lim_i, lim_s].

          Si dependent_var no esta vacio, esa variable se sustituye por 1
          durante el muestreo y las etiquetas del eje Y se muestran como
          multiplos de ella (a, a/2, 2a, ...).
      )pbdoc");

    m.def("plot_matrix", &plot_matrix_impl,
      py::arg("matrix"),
      py::arg("paint") = py::none(),
      R"pbdoc(
          Muestra una matriz como heatmap, opcionalmente resaltando celdas.

          Parameters
          ----------
          matrix : HSCE.TupleExpr
              Tupla de tuplas con valores aritmeticos.
          paint : HSCE.FiniteSet, opcional
              Conjunto de valores a resaltar sobre el heatmap.
              Si es None o vacio, no se resalta ninguna celda.
      )pbdoc");

      m.def("plot_sparse_matrix", &plot_sparse_matrix_impl,
      py::arg("vals"), py::arg("rows"), py::arg("cols"),
      R"pbdoc(
          Grafica una matriz dispersa con un punto por entrada no-cero.

          Cada tupla i-esima (vals[i], rows[i], cols[i]) representa la
          entrada en la fila rows[i], columna cols[i] con valor vals[i].
          El color codifica el valor: azul para negativos, blanco para
          valores cercanos a 0, rojo para positivos.
      )pbdoc");

    m.def("plot_network", &plot_network_impl,
      py::arg("sources"), py::arg("targets"), py::arg("values"), py::arg("n_cols"),
      R"pbdoc(
          Dibuja una red de calles con grosor y color proporcional al flujo.

          Parameters
          ----------
          sources, targets : HSCE.TupleExpr
              Indices de nodo origen y destino de cada calle.
          values : HSCE.TupleExpr
              Flujo asociado a cada calle. El grosor y color dependen de |value|.
          n_cols : int
              Numero de columnas de la cuadricula (κ).
      )pbdoc");

    m.def("solve_sor", &solve_sor_cpp,
      py::arg("neighbors"), py::arg("b"),
      py::arg("omega"), py::arg("max_iter"), py::arg("tol"),
      R"pbdoc(
          Resuelve el sistema Laplaciano con Gauss-Seidel SOR en C++.

          Parameters
          ----------
          neighbors : list[list[int]]
              Vecinos de cada nodo.
          b : list[float]
              Vector de inyecciones/extracciones netas.
          omega : float
              Factor de sobrerrelajación (1 < omega < 2).
          max_iter : int
              Número máximo de iteraciones.
          tol : float
              Tolerancia para el criterio de parada.

          Returns
          -------
          list[float]
              Vector de potenciales y.
      )pbdoc");
}