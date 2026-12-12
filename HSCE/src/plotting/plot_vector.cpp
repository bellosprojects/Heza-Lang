#include "plot_common.hpp"

#include <heza/core/extract.hpp>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#include "imgui.h"
#include "implot.h"

namespace py = pybind11;

namespace {

void plot_vector_field_impl(
    py::handle xs_h, py::handle ys_h,
    py::handle us_h, py::handle vs_h)
{
    auto xs = heza::extract::doubles(xs_h);
    auto ys = heza::extract::doubles(ys_h);
    auto us = heza::extract::doubles(us_h);
    auto vs = heza::extract::doubles(vs_h);
    const int n = (int)xs.size();
    if ((int)ys.size() != n || (int)us.size() != n || (int)vs.size() != n)
        throw std::invalid_argument("plot_vector_field: los 4 arrays deben tener igual longitud");
    if (n == 0) throw std::invalid_argument("plot_vector_field: sin puntos");

    double x_min = *std::min_element(xs.begin(), xs.end());
    double x_max = *std::max_element(xs.begin(), xs.end());
    double y_min = *std::min_element(ys.begin(), ys.end());
    double y_max = *std::max_element(ys.begin(), ys.end());
    double xm = 0.1 * (x_max - x_min + 1e-9);
    double ym = 0.1 * (y_max - y_min + 1e-9);

    float max_mag = 0.0f;
    for (int i = 0; i < n; ++i) {
        float m = std::sqrt((float)(us[i]*us[i] + vs[i]*vs[i]));
        if (m > max_mag) max_mag = m;
    }
    if (max_mag <= 0) max_mag = 1.0f;

    const int side = std::max(2, (int)std::round(std::sqrt((double)n)));
    const float arrow_scale = 0.85f * (float)((x_max - x_min) / (side - 1));

    heza::plotting::run_plot_window("HSCE Vector Field", [&]() {
        ImPlot::SetupAxes("x", "y");
        ImPlot::SetupAxesLimits(x_min - xm, x_max + xm, y_min - ym, y_max + ym,
                                ImPlotCond_Once);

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
                220
            );
            dl->AddLine(p1, p2, color, 1.8f);

            float dx = p2.x - p1.x, dy = p2.y - p1.y;
            float len = std::sqrt(dx*dx + dy*dy);
            if (len > 2.0f) {
                float ux = dx / len, uy = dy / len;
                float hl = std::min(len * 0.35f, 9.0f);
                ImVec2 h1(p2.x - hl * ux + hl * 0.5f * uy,
                          p2.y - hl * uy - hl * 0.5f * ux);
                ImVec2 h2(p2.x - hl * ux - hl * 0.5f * uy,
                          p2.y - hl * uy + hl * 0.5f * ux);
                dl->AddTriangleFilled(p2, h1, h2, color);
            }
        }

        ImPlot::PopPlotClipRect();
    });
}

}  // namespace

void bind_plotting_vector(py::module_& m) {
    m.def("plot_vector_field", &plot_vector_field_impl,
          py::arg("xs"), py::arg("ys"), py::arg("us"), py::arg("vs"),
          "Campo vectorial (flechas (u,v) en (x,y))");
}