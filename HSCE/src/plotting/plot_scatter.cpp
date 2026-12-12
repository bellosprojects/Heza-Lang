#include "plot_common.hpp"

#include <heza/core/extract.hpp>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "imgui.h"
#include "implot.h"

namespace py = pybind11;

namespace {

void plot_scatter_impl(py::handle xs_h, py::handle ys_h) {
    auto xs = heza::extract::doubles(xs_h);
    auto ys = heza::extract::doubles(ys_h);
    const int n = (int)xs.size();
    if ((int)ys.size() != n)
        throw std::invalid_argument("plot_scatter: xs y ys deben coincidir");
    if (n == 0) throw std::invalid_argument("plot_scatter: sin puntos");

    double x_min = *std::min_element(xs.begin(), xs.end());
    double x_max = *std::max_element(xs.begin(), xs.end());
    double y_min = *std::min_element(ys.begin(), ys.end());
    double y_max = *std::max_element(ys.begin(), ys.end());
    double xm = 0.05 * (x_max - x_min + 1e-9);
    double ym = 0.05 * (y_max - y_min + 1e-9);

    heza::plotting::run_plot_window("HSCE Scatter", [&]() {
        ImPlot::SetupAxes("x", "y");
        ImPlot::SetupAxesLimits(x_min - xm, x_max + xm, y_min - ym, y_max + ym,
                                ImPlotCond_Once);
        ImPlotSpec spec;
        spec.MarkerSize = 6.0f;
        ImPlot::PlotScatter("Puntos", xs.data(), ys.data(), n, spec);
    });
}

void plot_bars_impl(py::handle values_h, py::handle labels_h) {
    auto values = heza::extract::doubles(values_h);
    const int n = (int)values.size();
    if (n == 0) throw std::invalid_argument("plot_bars: sin valores");

    std::vector<std::string> labels;
    if (!labels_h.is_none()) {
        if (py::isinstance<heza::core::TupleExpr>(labels_h)) {
            auto tup = labels_h.cast<heza::core::TupleExpr>();
            if ((int)tup.cardinality()->to_double() != n)
                throw std::invalid_argument("plot_bars: labels debe coincidir con values");
            for (int i = 0; i < n; ++i) {
                auto txt = std::dynamic_pointer_cast<const heza::core::TextExpr>(tup.extract(i));
                labels.push_back(txt ? txt->to_str() : std::to_string(i));
            }
        } else {
            for (auto item : labels_h)
                labels.push_back(py::str(item).cast<std::string>());
            if ((int)labels.size() != n)
                throw std::invalid_argument("plot_bars: labels debe coincidir con values");
        }
    }

    std::vector<double> xs(n);
    for (int i = 0; i < n; ++i) xs[i] = i;

    double y_min = 0.0, y_max = 0.0;
    for (double v : values) {
        y_min = std::min(y_min, v);
        y_max = std::max(y_max, v);
    }
    double margin = 0.05 * (y_max - y_min + 1e-9);
    y_min -= margin; y_max += margin;

    std::vector<const char*> c_labels;
    for (const auto& s : labels) c_labels.push_back(s.c_str());

    heza::plotting::run_plot_window("HSCE Bars", [&]() {
        ImPlot::SetupAxes("categoria", "valor");
        ImPlot::SetupAxesLimits(-0.5, n - 0.5, y_min, y_max, ImPlotCond_Once);
        if (!c_labels.empty()) {
            ImPlot::SetupAxisTicks(ImAxis_X1, xs.data(), n, c_labels.data());
        }
        ImPlot::PlotBars("valores", xs.data(), values.data(), n, 0.7);
    });
}

void plot_stems_impl(py::handle xs_h, py::handle ys_h,
                     const std::string& label, double ref) {
    auto xs = heza::extract::doubles(xs_h);
    auto ys = heza::extract::doubles(ys_h);
    const int n = (int)xs.size();
    if ((int)ys.size() != n) throw std::invalid_argument("plot_stems: xs y ys deben coincidir");
    if (n == 0) throw std::invalid_argument("plot_stems: sin puntos");

    double x_min = *std::min_element(xs.begin(), xs.end());
    double x_max = *std::max_element(xs.begin(), xs.end());
    double y_min = std::min({ref, *std::min_element(ys.begin(), ys.end())});
    double y_max = std::max({ref, *std::max_element(ys.begin(), ys.end())});
    double xm = 0.05 * (x_max - x_min + 1e-9);
    double ym = 0.05 * (y_max - y_min + 1e-9);

    heza::plotting::run_plot_window("HSCE Stems", [&]() {
        ImPlot::SetupAxes("x", "y");
        ImPlot::SetupAxesLimits(x_min - xm, x_max + xm, y_min - ym, y_max + ym, ImPlotCond_Once);
        ImPlot::PlotStems(label.c_str(), xs.data(), ys.data(), n, ref);
    });
}

void plot_histogram_impl(py::handle xs_h, int bins, double bar_scale) {
    auto xs = heza::extract::doubles(xs_h);
    const int n = (int)xs.size();
    if (n == 0) throw std::invalid_argument("plot_histogram: sin datos");
    if (bins < 1) bins = 1;
    if (bins > 10000) bins = 10000;

    std::vector<float> fx(n);
    for (int i = 0; i < n; ++i) fx[i] = (float)xs[i];

    heza::plotting::run_plot_window("HSCE Histogram", [&]() {
        ImPlot::SetupAxes("valor", "frecuencia");
        ImPlot::PlotHistogram("datos", fx.data(), n, bins, bar_scale);
    });
}

void plot_error_bars_impl(
    py::handle xs_h, py::handle ys_h, py::handle errs_h,
    const std::string& axis, const std::string& label)
{
    auto xs = heza::extract::doubles(xs_h);
    auto ys = heza::extract::doubles(ys_h);
    auto errs = heza::extract::doubles(errs_h);
    const int n = (int)xs.size();
    if ((int)ys.size() != n || (int)errs.size() != n)
        throw std::invalid_argument("plot_error_bars: xs/ys/errs deben coincidir");
    if (n == 0) throw std::invalid_argument("plot_error_bars: sin puntos");

    double x_min = *std::min_element(xs.begin(), xs.end());
    double x_max = *std::max_element(xs.begin(), xs.end());
    double y_min = *std::min_element(ys.begin(), ys.end());
    double y_max = *std::max_element(ys.begin(), ys.end());
    double xm = 0.05 * (x_max - x_min + 1e-9);
    double ym = 0.05 * (y_max - y_min + 1e-9);

    heza::plotting::run_plot_window("HSCE Error Bars", [&]() {
        ImPlot::SetupAxes("x", "y");
        ImPlot::SetupAxesLimits(x_min - xm, x_max + xm, y_min - ym, y_max + ym, ImPlotCond_Once);

        if (axis == "x") {
            ImPlot::PlotErrorBars(label.c_str(), ys.data(), xs.data(), errs.data(), n);
        } else {
            ImPlot::PlotErrorBars(label.c_str(), xs.data(), ys.data(), errs.data(), n);
        }

        ImPlotSpec spec;
        spec.MarkerSize = 6.0f;
        ImPlot::PlotScatter("", xs.data(), ys.data(), n, spec);
    });
}

}  // namespace

void bind_plotting_scatter(py::module_& m) {
    m.def("plot_scatter", &plot_scatter_impl,
          py::arg("xs"), py::arg("ys"),
          "Grafica puntos (xs[i], ys[i])");

    m.def("plot_bars", &plot_bars_impl,
          py::arg("values"), py::arg("labels") = py::none(),
          "Grafica un diagrama de barras");

    m.def("plot_stems", &plot_stems_impl,
          py::arg("xs"), py::arg("ys"),
          py::arg("label") = "stems", py::arg("ref") = 0.0,
          "Tallos verticales desde y=ref hasta cada punto");

    m.def("plot_histogram", &plot_histogram_impl,
          py::arg("values"), py::arg("bins") = 30, py::arg("bar_scale") = 1.0,
          "Histograma de un array de datos");

    m.def("plot_error_bars", &plot_error_bars_impl,
          py::arg("xs"), py::arg("ys"), py::arg("errs"),
          py::arg("axis") = "y", py::arg("label") = "data",
          "Datos con barras de error simetricas (axis = 'x' | 'y')");
}