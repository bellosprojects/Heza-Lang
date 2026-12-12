#include "plot_common.hpp"

#include <heza/atomic/atomic.hpp>
#include <heza/core/core.hpp>
#include <pybind11/pybind11.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

#include "imgui.h"
#include "implot.h"

namespace py = pybind11;

namespace {

void plot_network_impl(
    const heza::core::TupleExpr& sources,
    const heza::core::TupleExpr& targets,
    const heza::core::TupleExpr& values,
    int n_cols)
{
    const int n_edges = (int)sources.cardinality()->to_double();
    if ((int)targets.cardinality()->to_double() != n_edges ||
        (int)values.cardinality()->to_double() != n_edges)
        throw std::invalid_argument("plot_network: sources/targets/values deben coincidir");
    if (n_edges == 0 || n_cols <= 0)
        throw std::invalid_argument("plot_network: datos vacios o n_cols invalido");

    std::vector<int>   src(n_edges), tgt(n_edges);
    std::vector<float> vals(n_edges);
    float vmax = -std::numeric_limits<float>::infinity();
    int max_node = 0;

    for (int i = 0; i < n_edges; ++i) {
        auto s = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(sources.extract(i));
        auto t = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(targets.extract(i));
        auto v = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(values.extract(i));
        if (!s || !t || !v)
            throw std::invalid_argument("plot_network: elementos no aritmeticos");
        src[i] = (int)s->to_double();
        tgt[i] = (int)t->to_double();
        vals[i] = std::abs((float)v->to_double());
        vmax = std::max(vmax, vals[i]);
        max_node = std::max({max_node, src[i], tgt[i]});
    }
    if (vmax <= 0.0f) vmax = 1.0f;

    const int n_rows = (max_node / n_cols) + 1;

    std::vector<float> node_val(max_node + 1, 0.0f);
    std::vector<int>   node_count(max_node + 1, 0);
    for (int i = 0; i < n_edges; ++i) {
        node_val[src[i]] += vals[i]; node_count[src[i]]++;
        node_val[tgt[i]] += vals[i]; node_count[tgt[i]]++;
    }
    for (int n = 0; n <= max_node; ++n)
        if (node_count[n] > 0) node_val[n] /= node_count[n];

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
    for (int n = 0; n <= max_node; ++n) node_color[n] = value_to_color(node_val[n]);

    heza::plotting::run_plot_window("HSCE Network", [&]() {
        ImPlot::SetupAxes("x", "y");
        ImPlot::SetupAxesLimits(-0.5, n_cols - 0.5, n_rows - 0.5, -0.5, ImPlotCond_Once);

        ImDrawList* dl = ImPlot::GetPlotDrawList();
        ImPlot::PushPlotClipRect();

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
                const float f0 = (float)k / SEGMENTS;
                const float f1 = (float)(k + 1) / SEGMENTS;
                const ImVec2 q0(p1.x + (p2.x - p1.x) * f0, p1.y + (p2.y - p1.y) * f0);
                const ImVec2 q1(p1.x + (p2.x - p1.x) * f1, p1.y + (p2.y - p1.y) * f1);
                ImVec4 cf;
                cf.x = c1f.x + (c2f.x - c1f.x) * f0;
                cf.y = c1f.y + (c2f.y - c1f.y) * f0;
                cf.z = c1f.z + (c2f.z - c1f.z) * f0;
                cf.w = c1f.w + (c2f.w - c1f.w) * f0;
                dl->AddLine(q0, q1, ImGui::ColorConvertFloat4ToU32(cf), thickness);
            }

            dl->AddCircleFilled(p1, thickness * 0.6f, node_color[src[i]]);
            dl->AddCircleFilled(p2, thickness * 0.6f, node_color[tgt[i]]);
        }

        ImPlot::PopPlotClipRect();
    });
}

}  // namespace

void bind_plotting_network(py::module_& m) {
    m.def("plot_network", &plot_network_impl,
          py::arg("sources"), py::arg("targets"), py::arg("values"), py::arg("n_cols"),
          "Grafo de red con grosor y color proporcional al flujo");
}