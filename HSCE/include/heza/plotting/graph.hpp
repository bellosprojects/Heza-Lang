#pragma once

#include <heza/core/core.hpp>
#include <heza/plotting/plot_controls.hpp>
#include <heza/sets/sets.hpp>
#include <pybind11/pybind11.h>

#include <memory>
#include <string>
#include <vector>

namespace heza::plotting {

enum class GraphKind {
    // 2D expr-driven
    Line2D, Area2D, Band2D, Stairs2D, Parametric2D,
    // 2D data-driven
    Bars, Scatter2D, Lines2D, Stems, Histogram, ErrorBars,
    // 2D overlay
    Heatmap, Contour, ContourFilled, VectorField, Polar2D,
    // Estadísticos 2D
    BoxPlot, Violin, Histogram2D,
    // Matrix
    Matrix, SparseMatrix,
    // 3D
    Line3D, Scatter3D, Surface3D, SurfaceFn3D, Parametric3D,
    // Network
    Network,

    Annotated, Pie, Image, QuiverFromFn, Streamlines,

    Wireframe, Scatter3DColor, Bars3D, PolarBars,

    RefLine, RefRegion
};

enum class GraphGroup {
    Cartesian2D,
    Matrix,
    Space3D,
    Network,
};

enum class PlotTheme { Dark, Light };

struct Style {
    std::string xlabel;
    std::string ylabel;
    std::string zlabel;
    std::string y2label;
    bool log_x = false;
    bool log_y = false;
    bool log_z = false;
    bool grid_x = true;
    bool grid_y = true;
    PlotTheme theme = PlotTheme::Dark;
};
using StylePtr = std::shared_ptr<Style>;

class Graph {
public:
    GraphKind kind;
    GraphGroup group;

    // Recipe
    heza::core::ArithmeticExprPtr expr;
    heza::core::ArithmeticExprPtr expr2;
    heza::core::ArithmeticExprPtr expr3;
    std::string var_name;
    std::string var2_name;
    std::string dep_var;
    double lim_i = 0.0, lim_s = 1.0;
    double lim2_i = 0.0, lim2_s = 1.0;
    int n_points = 2000;

    std::string label;

    // 2D cartesian data
    std::vector<double> xs, ys;
    std::vector<double> ys2;
    std::vector<double> errs;
    std::string err_axis = "y";
    int bins = 30;
    std::vector<std::string> labels;

    // 3D data
    std::vector<double> zs;
    std::vector<double> us, vs;
    std::vector<double> cs;

    int y_axis = 1;

    std::vector<double> ref_values;
    std::string ref_axis;
    bool   ref_x0_inf = false, ref_x1_inf = false;
    bool   ref_y0_inf = false, ref_y1_inf = false;
    double ref_x0 = 0, ref_x1 = 0, ref_y0 = 0, ref_y1 = 0;
    float  ref_alpha = 0.15f;
    float  ref_color[4] = {1.0f, 0.3f, 0.3f, 1.0f};

    // Matrix / Heatmap / Contour
    std::vector<float> flat_matrix;
    int n_rows = 0, n_cols = 0;
    double hm_xmin = 0.0, hm_xmax = 1.0, hm_ymin = 0.0, hm_ymax = 1.0;
    std::vector<float> paint_mask;
    std::vector<float> levels;
    int n_levels = 12;
    std::string cmap_name;   // colormap registrado en setup_extra
    void* contour_cmap_ctx = nullptr;
    void* matrix_cmap_ctx = nullptr;

    // Annotated / Pie
    std::vector<std::string> texts;

    // Image
    std::vector<float> img_data;
    int img_w = 0, img_h = 0, img_channels = 4;
    unsigned int img_texture_id = 0;
    void* img_ctx = nullptr;

    int n_steps = 200;
    double step_size= 0.02;

    // BoxPlot / Violin: varios datasets por graph
    std::vector<std::vector<double>> datasets;

    // Network
    std::vector<int> net_src, net_tgt;
    std::vector<double> net_val;
    int net_n_cols = 0;

    bool tight_bounds = false;

    Graph(GraphKind k, GraphGroup g) : kind(k), group(g) {}

    void recompute(const std::vector<ControlSpec>& controls);
    void get_bounds(double& x_min, double& x_max,
                    double& y_min, double& y_max) const;
    void get_bounds_3d(double& x_min, double& x_max,
                       double& y_min, double& y_max,
                       double& z_min, double& z_max) const;
    void setup_extra();
    void setup_extra_3d();
    void set_y_axis(int a);
    void draw_in_plot(bool show_label = true);
    void draw_in_plot_3d(bool show_label = true);
    std::string xlabel() const;
    std::string ylabel() const;
    std::string zlabel() const;

private:
    void assert_no_free_vars(const heza::core::ArithmeticExprPtr& reduced) const;
    void assert_no_free_vars_2(const heza::core::ArithmeticExprPtr& reduced) const;
    void draw_marching_squares(const std::string& prefix);
    void draw_boxplot_body(const std::string& lbl);
    void draw_violin_body(const std::string& lbl);
};

using GraphPtr = std::shared_ptr<Graph>;

class Section {
public:
    std::string title;
    std::vector<GraphPtr> graphs;
    std::shared_ptr<ControlList> controls;
    GraphGroup group;
    bool legend_visible = true;
    StylePtr style;

    Section(std::vector<GraphPtr> graphs, std::string title,
        std::shared_ptr<ControlList> controls = nullptr,
        StylePtr style = nullptr);
};

using SectionPtr = std::shared_ptr<Section>;

void plot_sections(const std::vector<SectionPtr>& sections,
                   const std::string& window_title = "HSCE Plot",
                   int width = 1280, int height = 800,
                   StylePtr window_style = nullptr);

GraphPtr make_line2d(const heza::core::ArithmeticExprPtr&, const std::string&,
                     double, double, const std::string&, const std::string&);
GraphPtr make_area2d(const heza::core::ArithmeticExprPtr&, const std::string&,
                     double, double, const std::string&);
GraphPtr make_band2d(const heza::core::ArithmeticExprPtr&, const heza::core::ArithmeticExprPtr&,
                     const std::string&, double, double, const std::string&);
GraphPtr make_stairs2d(const heza::core::ArithmeticExprPtr&, const std::string&,
                       double, double, const std::string&);
GraphPtr make_parametric2d(const heza::core::ArithmeticExprPtr&, const heza::core::ArithmeticExprPtr&,
                           const std::string&, double, double, const std::string&);
GraphPtr make_bars(const std::vector<double>&, const std::vector<std::string>&, const std::string&);
GraphPtr make_scatter2d(const std::vector<double>&, const std::vector<double>&, const std::string&);
GraphPtr make_lines2d(const std::vector<double>&, const std::vector<double>&, const std::string&);
GraphPtr make_stems(const std::vector<double>&, const std::vector<double>&, const std::string&);
GraphPtr make_histogram(const std::vector<double>&, int, const std::string&);
GraphPtr make_error_bars(const std::vector<double>&, const std::vector<double>&,
                         const std::vector<double>&, const std::string&, const std::string&);
GraphPtr make_matrix(const heza::core::TupleExpr&, std::shared_ptr<heza::sets::FiniteSet>, const std::string&);
GraphPtr make_heatmap(const heza::core::TupleExpr&, double, double, double, double, const std::string&);
GraphPtr make_sparse_matrix(const std::vector<double>&, const std::vector<int>&,
                            const std::vector<int>&, const std::string&);
GraphPtr make_contour(const heza::core::ArithmeticExprPtr&, const std::string&, const std::string&,
                      double, double, double, double, int, int, const std::string&);
GraphPtr make_line3d(const std::vector<double>&, const std::vector<double>&,
                     const std::vector<double>&, const std::string&);
GraphPtr make_scatter3d(const std::vector<double>&, const std::vector<double>&,
                        const std::vector<double>&, const std::string&);
GraphPtr make_surface3d(const std::vector<double>&, const std::vector<double>&,
                        const std::vector<double>&, int, int, const std::string&);
GraphPtr make_parametric3d(const heza::core::ArithmeticExprPtr&,
                           const heza::core::ArithmeticExprPtr&,
                           const heza::core::ArithmeticExprPtr&,
                           const std::string&, double, double, const std::string&);
GraphPtr make_surface_fn3d(const heza::core::ArithmeticExprPtr&,
                           const std::string&, const std::string&,
                           double, double, double, double, int, const std::string&);
GraphPtr make_vector_field(const std::vector<double>&, const std::vector<double>&,
                           const std::vector<double>&, const std::vector<double>&,
                           const std::string&);
GraphPtr make_network(const std::vector<int>&, const std::vector<int>&,
                      const std::vector<double>&, int, const std::string&);

GraphPtr make_polar(const heza::core::ArithmeticExprPtr&, const std::string&,
                    double, double, const std::string&);
GraphPtr make_contour_filled(const heza::core::ArithmeticExprPtr&,
                             const std::string&, const std::string&,
                             double, double, double, double, int, int, const std::string&);
GraphPtr make_boxplot(const std::vector<std::vector<double>>&,
                      const std::vector<std::string>&, const std::string&);
GraphPtr make_violin(const std::vector<std::vector<double>>&,
                     const std::vector<std::string>&, const std::string&);
GraphPtr make_histogram2d(const std::vector<double>&, const std::vector<double>&,
                          int, const std::string&);

GraphPtr make_annotated(const std::vector<double>&, const std::vector<double>&,
                        const std::vector<std::string>&, const std::string&);
GraphPtr make_pie(const std::vector<double>&, const std::vector<std::string>&,
                  const std::string&);
GraphPtr make_image(const std::vector<double>&, int, int, int,
                    double, double, double, double, const std::string&);
GraphPtr make_quiver_from_fn(const heza::core::ArithmeticExprPtr&,
                             const heza::core::ArithmeticExprPtr&,
                             const std::string&, double, double,
                             const std::string&, double, double,
                             int, const std::string&);
GraphPtr make_streamlines(const heza::core::ArithmeticExprPtr&,
                          const heza::core::ArithmeticExprPtr&,
                          const std::string&, double, double,
                          const std::string&, double, double,
                          int, int, double, const std::string&);

                          GraphPtr make_wireframe(const std::vector<double>&, const std::vector<double>&,
                        const std::vector<double>&, int, int, const std::string&);
GraphPtr make_wireframe_fn(const heza::core::ArithmeticExprPtr&,
                           const std::string&, const std::string&,
                           double, double, double, double, int, const std::string&);
GraphPtr make_scatter3d_color(const std::vector<double>&, const std::vector<double>&,
                              const std::vector<double>&, const std::vector<double>&,
                              const std::string&);
GraphPtr make_bars3d(const std::vector<double>&, const std::vector<double>&,
                     const std::vector<double>&, const std::string&);
GraphPtr make_polar_bars(const std::vector<double>&, const std::vector<std::string>&,
                         const std::string&);

                         GraphPtr make_ref_line(const std::vector<double>&, const std::string&,
                       const std::string&, const std::string&);
GraphPtr make_ref_region(double, double, double, double, float,
                         const std::string&, const std::string&);

void bind_plotting_graph(pybind11::module_& m);

}  // namespace heza::plotting