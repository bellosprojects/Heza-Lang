#include <heza/plotting/graph.hpp>
#include "plot_common.hpp"

#include <heza/plotting/plot_controls.hpp>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "implot3d.h"
#include "implot.h"
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

namespace heza::plotting {

namespace {

bool draw_one_control(ControlSpec& c) {
    ImGui::PushID(c.var_name.c_str());
    ImGui::TextUnformatted(c.label.empty() ? c.var_name.c_str() : c.label.c_str());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(120);
    bool changed = false;
    switch (c.type) {
    case ControlType::Slider: {
        float v = (float)c.current_val;
        if (ImGui::SliderFloat("##s", &v, (float)c.min_val, (float)c.max_val, "%.3f")) {
            c.current_val = (double)v; changed = true;
        }
        break;
    }
    case ControlType::SliderInt: {
        int v = c.current_int;
        if (ImGui::SliderInt("##si", &v, (int)c.min_val, (int)c.max_val)) {
            c.current_int = v; changed = true;
        }
        break;
    }
    case ControlType::Check: {
        bool v = c.current_bool;
        if (ImGui::Checkbox("##cb", &v)) { c.current_bool = v; changed = true; }
        break;
    }
    case ControlType::Combo: {
        std::vector<const char*> opts;
        for (auto& s : c.options) opts.push_back(s.c_str());
        int v = c.current_combo;
        if (ImGui::Combo("##cmb", &v, opts.data(), (int)opts.size())) {
            c.current_combo = v; changed = true;
        }
        break;
    }
    }
    ImGui::PopID();
    return changed;
}

void render_section(Section& sec) {
    // ── 1. Título + toggle leyenda ────────────────────────────
    if (!sec.title.empty()) {
        ImGui::TextUnformatted(sec.title.c_str());
        ImGui::SameLine();
    }
    if (sec.graphs.size() > 1) {
        ImGui::Checkbox("Leyenda", &sec.legend_visible);
    } else {
        ImGui::NewLine();
    }

    // ── 2. Controles ──────────────────────────────────────────
    if (sec.controls && !sec.controls->empty()) {
        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::CollapsingHeader("##ctrl_hdr", ImGuiTreeNodeFlags_DefaultOpen)) {
            const int n = (int)sec.controls->size();
            const float avail = ImGui::GetContentRegionAvail().x;
            const int per_row = std::max(1, (int)(avail / 280.0f));
            const int cols = std::min(per_row, n);
            if (ImGui::BeginTable("##ctrl_tbl", cols, ImGuiTableFlags_None)) {
                bool any_changed = false;
                for (auto& c : sec.controls->items()) {
                    ImGui::TableNextColumn();
                    if (draw_one_control(c)) any_changed = true;
                }
                ImGui::EndTable();
                if (any_changed) {
                    for (auto& g : sec.graphs) g->recompute(sec.controls->items());
                }
            }
        }
    }

    std::string plot_id = "##plot_" + std::to_string(
        reinterpret_cast<std::uintptr_t>(&sec));

    Style fallback{};
    const Style& st = sec.style ? *sec.style : fallback;

    auto pick_label = [](const std::string& custom, const std::string& auto_){
        return custom.empty() ? auto_ : custom;
    };

    // ── 3. Dispatch 3D vs 2D ──────────────────────────────────
    if (sec.group == GraphGroup::Space3D) {
        double xmin =  std::numeric_limits<double>::infinity();
        double xmax = -std::numeric_limits<double>::infinity();
        double ymin =  std::numeric_limits<double>::infinity();
        double ymax = -std::numeric_limits<double>::infinity();
        double zmin =  std::numeric_limits<double>::infinity();
        double zmax = -std::numeric_limits<double>::infinity();
        for (auto& g : sec.graphs) {
            double gx0, gx1, gy0, gy1, gz0, gz1;
            g->get_bounds_3d(gx0, gx1, gy0, gy1, gz0, gz1);
            xmin = std::min(xmin, gx0); xmax = std::max(xmax, gx1);
            ymin = std::min(ymin, gy0); ymax = std::max(ymax, gy1);
            zmin = std::min(zmin, gz0); zmax = std::max(zmax, gz1);
        }
        double xm = 0.05 * (xmax - xmin + 1e-9);
        double ym = 0.05 * (ymax - ymin + 1e-9);
        double zm = 0.05 * (zmax - zmin + 1e-9);

        std::string xl = pick_label(st.xlabel, sec.graphs[0]->xlabel());
        std::string yl = pick_label(st.ylabel, sec.graphs[0]->ylabel());
        std::string zl = pick_label(st.zlabel, sec.graphs[0]->zlabel());

        ImPlot3DAxisFlags xf = ImPlot3DAxisFlags_None;
        ImPlot3DAxisFlags yf = ImPlot3DAxisFlags_None;
        ImPlot3DAxisFlags zf = ImPlot3DAxisFlags_None;

        if (ImPlot3D::BeginPlot(plot_id.c_str(), ImVec2(-1, -1))) {
            ImPlot3D::SetupAxes(xl.c_str(), yl.c_str(), zl.c_str(), xf, yf, zf);
            if (st.log_x) ImPlot3D::SetupAxisScale(ImAxis3D_X, ImPlot3DScale_Log10);
            if (st.log_y) ImPlot3D::SetupAxisScale(ImAxis3D_Y, ImPlot3DScale_Log10);
            if (st.log_z) ImPlot3D::SetupAxisScale(ImAxis3D_Z, ImPlot3DScale_Log10);
            ImPlot3D::SetupAxesLimits(xmin - xm, xmax + xm,
                                    ymin - ym, ymax + ym,
                                    zmin - zm, zmax + zm,
                                    ImPlot3DCond_Once);
            for (auto& g : sec.graphs) g->setup_extra_3d();
            for (auto& g : sec.graphs) g->draw_in_plot_3d(sec.legend_visible);
            ImPlot3D::EndPlot();
        }
        return;
    }

    // ─── 2D (Cartesian2D + Matrix + Network) ──────────────
    ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2(0, 0));

        double xmin =  std::numeric_limits<double>::infinity();
    double xmax = -std::numeric_limits<double>::infinity();
    double y1min =  std::numeric_limits<double>::infinity();
    double y1max = -std::numeric_limits<double>::infinity();
    double y2min =  std::numeric_limits<double>::infinity();
    double y2max = -std::numeric_limits<double>::infinity();
    bool   has_y2 = false;

    for (auto& g : sec.graphs) {
        double gx0, gx1, gy0, gy1;
        g->get_bounds(gx0, gx1, gy0, gy1);
        xmin = std::min(xmin, gx0); xmax = std::max(xmax, gx1);
        if (g->y_axis == 2) {
            has_y2 = true;
            y2min = std::min(y2min, gy0); y2max = std::max(y2max, gy1);
        } else {
            y1min = std::min(y1min, gy0); y1max = std::max(y1max, gy1);
        }
    }

    if (!std::isfinite(xmin) || !std::isfinite(xmax)) { xmin = -1.0; xmax = 1.0; }
    if (!std::isfinite(y1min) || !std::isfinite(y1max)) { y1min = -1.0; y1max = 1.0; }
    if (has_y2 && (!std::isfinite(y2min) || !std::isfinite(y2max))) {
        y2min = -1.0; y2max = 1.0;
    }

    double xm = 0.0, ym = 0.0;
    if (!sec.graphs[0]->tight_bounds) {
        xm = 0.05 * (xmax - xmin + 1e-9);
        ym = 0.05 * (y1max - y1min + 1e-9);
    }
    double ym2 = has_y2 ? 0.05 * (y2max - y2min + 1e-9) : 0.0;

    std::string xl = pick_label(st.xlabel, sec.graphs[0]->xlabel());
    std::string yl = pick_label(st.ylabel, sec.graphs[0]->ylabel());

    ImPlotAxisFlags xf = ImPlotAxisFlags_None;
    ImPlotAxisFlags yf = ImPlotAxisFlags_None;
    if (!st.grid_x) xf |= ImPlotAxisFlags_NoGridLines;
    if (!st.grid_y) yf |= ImPlotAxisFlags_NoGridLines;

    if (ImPlot::BeginPlot(plot_id.c_str(), ImVec2(-1, -1))) {
    ImPlot::SetupAxes(xl.c_str(), yl.c_str(), xf, yf);
    if (st.log_x) ImPlot::SetupAxisScale(ImAxis_X1, ImPlotScale_Log10);
    if (st.log_y) ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
    ImPlot::SetupAxesLimits(xmin - xm, xmax + xm, y1min - ym, y1max + ym,
                            ImPlotCond_Once);

    if (has_y2) {
        const std::string y2lbl = st.y2label.empty() ? "Y2" : st.y2label;
        ImPlot::SetupAxis(ImAxis_Y2, y2lbl.c_str(), ImPlotAxisFlags_None);
        ImPlot::SetupAxisLimits(ImAxis_Y2, y2min - ym2, y2max + ym2,
                                ImPlotCond_Once);
    }

    if (sec.graphs.size() > 1) {
        ImPlot::SetupLegend(ImPlotLocation_NorthEast, ImPlotLegendFlags_Outside);
    }
    for (auto& g : sec.graphs) g->setup_extra();
    for (auto& g : sec.graphs) g->draw_in_plot(sec.legend_visible);
    ImPlot::EndPlot();
}
    ImPlot::PopStyleVar();
}

}  // namespace

void plot_sections(const std::vector<SectionPtr>& sections,
                   const std::string& window_title,
                   int width, int height,
                   StylePtr window_style)
{
    if (sections.empty()) throw std::invalid_argument("plot: sin secciones");

    if (!glfwInit()) throw std::runtime_error("GLFW init fallo");
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(width, height, window_title.c_str(),
                                          nullptr, nullptr);
    if (!window) { glfwTerminate(); throw std::runtime_error("ventana fallo"); }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImPlot3D::CreateContext();

    // ─── Theme (window-level) ──────────────────────────────
    const PlotTheme th = window_style ? window_style->theme : PlotTheme::Dark;
    if (th == PlotTheme::Light) {
        ImGui::StyleColorsLight();
        ImPlot::StyleColorsLight();
        ImPlot3D::StyleColorsLight();
    } else {
        ImGui::StyleColorsDark();
        ImPlot::StyleColorsDark();
        ImPlot3D::StyleColorsDark();
        ImGui::GetStyle().Colors[ImGuiCol_WindowBg]   = ImVec4(0.04f, 0.04f, 0.05f, 1.00f);
        ImPlot::GetStyle().Colors[ImPlotCol_PlotBg]   = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
        ImPlot::GetStyle().Colors[ImPlotCol_FrameBg]  = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
        ImPlot::GetStyle().Colors[ImPlotCol_AxisGrid] = ImVec4(0.15f, 0.15f, 0.15f, 0.5f);
    }

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 6));
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::Begin(window_title.c_str(), nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);

        const float total_h = ImGui::GetContentRegionAvail().y;
        const int n = (int)sections.size();
        const float section_h = total_h / (float)n;

        for (int i = 0; i < n; ++i) {
            auto& sec = sections[i];
            ImGui::PushID(i);
            ImGui::BeginChild(("##sec_" + std::to_string(i)).c_str(),
                              ImVec2(0, section_h), true,
                              ImGuiWindowFlags_None);
            render_section(*sec);
            ImGui::EndChild();
            ImGui::PopID();
        }

        ImGui::End();
        ImGui::PopStyleVar();

        ImGui::Render();
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        if (th == PlotTheme::Light) glClearColor(0.95f, 0.95f, 0.97f, 1.0f);
        else                        glClearColor(0.02f, 0.02f, 0.03f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImPlot3D::DestroyContext();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
}

}  // namespace heza::plotting