#include "title_bar.h"
#include "../design.h"
#include "imgui.h"
#include "imgui_internal.h"

static bool  s_dragging    = false;
static double s_dragOffX   = 0.0, s_dragOffY = 0.0;
static bool  s_maximized   = false;
static int   s_restoreX = 100, s_restoreY = 60;
static int   s_restoreW = 1280, s_restoreH = 800;

static void ToggleMaximize(GLFWwindow* win) {
    if (s_maximized) {
        glfwSetWindowPos (win, s_restoreX, s_restoreY);
        glfwSetWindowSize(win, s_restoreW, s_restoreH);
        s_maximized = false;
    } else {
        glfwGetWindowPos (win, &s_restoreX, &s_restoreY);
        glfwGetWindowSize(win, &s_restoreW, &s_restoreH);
        GLFWmonitor* mon = glfwGetPrimaryMonitor();
        int mx, my, mw, mh;
        glfwGetMonitorWorkarea(mon, &mx, &my, &mw, &mh);
        glfwSetWindowPos (win, mx, my);
        glfwSetWindowSize(win, mw, mh);
        s_maximized = true;
    }
}

static struct { bool active; int edge; double startMX, startMY; int startWX, startWY, startWW, startWH; } resizeState = {};

void HandleBorderlessResize(GLFWwindow* win) {
    if (s_maximized) return;

    int ww, wh;
    glfwGetWindowSize(win, &ww, &wh);
    double mx, my;
    glfwGetCursorPos(win, &mx, &my);
    const float R = T::RESIZE_HIT;

    bool onL = mx < R, onR = mx > ww - R, onT = my < R, onB = my > wh - R;
    int edge = (onL ? 1 : 0) | (onR ? 2 : 0) | (onT ? 4 : 0) | (onB ? 8 : 0);

    if      (edge == (1|4) || edge == (2|8)) glfwSetCursor(win, glfwCreateStandardCursor(GLFW_RESIZE_NWSE_CURSOR));
    else if (edge == (2|4) || edge == (1|8)) glfwSetCursor(win, glfwCreateStandardCursor(GLFW_RESIZE_NESW_CURSOR));
    else if (edge == 1 || edge == 2)         glfwSetCursor(win, glfwCreateStandardCursor(GLFW_RESIZE_EW_CURSOR));
    else if (edge == 4 || edge == 8)         glfwSetCursor(win, glfwCreateStandardCursor(GLFW_RESIZE_NS_CURSOR));
    else                                     glfwSetCursor(win, nullptr);

    if (edge && glfwGetMouseButton(win, 0) == GLFW_PRESS && !resizeState.active) {
        resizeState.active  = true;
        resizeState.edge    = edge;
        glfwGetCursorPos(win, &resizeState.startMX, &resizeState.startMY);
        glfwGetWindowPos (win, &resizeState.startWX, &resizeState.startWY);
        glfwGetWindowSize(win, &resizeState.startWW, &resizeState.startWH);
    }
    if (glfwGetMouseButton(win, 0) == GLFW_RELEASE) resizeState.active = false;

    if (resizeState.active) {
        double cx, cy; glfwGetCursorPos(win, &cx, &cy);
        double dx = cx - resizeState.startMX, dy = cy - resizeState.startMY;
        int nx = resizeState.startWX, ny = resizeState.startWY;
        int nw = resizeState.startWW, nh = resizeState.startWH;

        if (resizeState.edge & 1) { nx += (int)dx; nw -= (int)dx; }
        if (resizeState.edge & 2) { nw += (int)dx; }
        if (resizeState.edge & 4) { ny += (int)dy; nh -= (int)dy; }
        if (resizeState.edge & 8) { nh += (int)dy; }
        if (nw < 600) nw = 600;
        if (nh < 400) nh = 400;
        glfwSetWindowPos(win, nx, ny);
        glfwSetWindowSize(win, nw, nh);
    }
}

bool DrawTitleBar(GLFWwindow* win, AppState& state, float winW) {
    bool shouldClose = false;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    const float H = T::TITLEBAR_H;

    dl->AddRectFilled(p, {p.x + winW, p.y + H}, T::U32(T::BG_TITLEBAR));

    dl->AddLine({p.x, p.y + H - 1}, {p.x + winW, p.y + H - 1}, T::U32(T::SEP));

    ImGui::SetCursorScreenPos(p);
    ImGui::InvisibleButton("##tbDrag", {winW - 3 * 46.0f, H});
    if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(0)) {
        s_dragging = true;
        double mx, my; glfwGetCursorPos(win, &mx, &my);
        int wx, wy;    glfwGetWindowPos(win, &wx, &wy);
        s_dragOffX = mx; s_dragOffY = my;
    }
    if (ImGui::IsMouseDoubleClicked(0) && ImGui::IsItemHovered())
        ToggleMaximize(win);

    if (s_dragging) {
        double mx, my; glfwGetCursorPos(win, &mx, &my);
        int wx, wy;    glfwGetWindowPos(win, &wx, &wy);
        glfwSetWindowPos(win, wx + (int)(mx - s_dragOffX), wy + (int)(my - s_dragOffY));
        if (!ImGui::IsMouseDown(0)) s_dragging = false;
    }

    std::string project = state.projectOpen ? state.projectRoot.filename().string() : "ExitScam IDE";
    std::string file    = (state.activeTab >= 0) ? state.tabs[state.activeTab].name : "";
    std::string title   = file.empty() ? project : (project + "  >  " + file);

    ImVec2 ts = ImGui::CalcTextSize(title.c_str());
    dl->AddText({p.x + (winW - ts.x) * 0.5f, p.y + (H - ts.y) * 0.5f},
                T::U32(T::TEXT_DIM), title.c_str());

    const float BTN_W = 46.0f;
    struct Btn { const char* label; ImU32 hoverBg; };
    Btn btns[] = {
        {" —  ", T::U32(T::BG_HOVER)},
        {s_maximized ? " ❐  " : " □  ", T::U32(T::BG_HOVER)},
        {" ✕  ", T::U32({0.75f,0.15f,0.15f,1.0f})},
    };

    float bx = winW - 3 * BTN_W;
    for (int i = 0; i < 3; i++) {
        ImVec2 bp = {p.x + bx, p.y};
        bool hov = ImGui::IsMouseHoveringRect(bp, {bp.x + BTN_W, bp.y + H});
        if (hov) dl->AddRectFilled(bp, {bp.x + BTN_W, bp.y + H}, btns[i].hoverBg);
        ImVec2 ts2 = ImGui::CalcTextSize(btns[i].label);
        dl->AddText({bp.x + (BTN_W - ts2.x) * 0.5f, bp.y + (H - ts2.y) * 0.5f},
                    T::U32(hov ? T::TEXT : T::TEXT_DIM), btns[i].label);

        if (hov && ImGui::IsMouseClicked(0)) {
            if (i == 0) glfwIconifyWindow(win);
            else if (i == 1) ToggleMaximize(win);
            else shouldClose = true;
        }
        bx += BTN_W;
    }

    ImGui::SetCursorScreenPos({p.x, p.y + H});
    ImGui::Dummy({winW, 0});

    return shouldClose;
}