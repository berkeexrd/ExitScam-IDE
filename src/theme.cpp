#include "theme.h"
#include "design.h"
#include "imgui.h"

void ApplyTheme(int i) {
    ImGuiStyle& s = ImGui::GetStyle();

    s.WindowPadding     = {10.0f, 10.0f};
    s.FramePadding      = {8.0f, 4.0f};
    s.ItemSpacing       = {8.0f, 6.0f};
    s.ItemInnerSpacing  = {6.0f, 4.0f};
    s.IndentSpacing     = 12.0f;
    s.ScrollbarSize     = 7.0f;
    s.GrabMinSize       = 7.0f;
    s.WindowRounding    = 0.0f;
    s.ChildRounding     = 4.0f;
    s.FrameRounding     = 4.0f;
    s.PopupRounding     = 6.0f;
    s.ScrollbarRounding = 10.0f;
    s.GrabRounding      = 4.0f;
    s.TabRounding       = 4.0f;
    s.WindowBorderSize  = 0.0f;
    s.ChildBorderSize   = 0.0f;
    s.FrameBorderSize   = 0.0f;
    s.PopupBorderSize   = 1.0f;
    s.TabBorderSize     = 0.0f;

    struct P { ImVec4 bg, panel, surface, popup, hover, selection, accent, text, dim, sep; };
    P p;

    if (i == 1) {
        p = { {0.05f, 0.05f, 0.08f, 1.0f}, {0.1f, 0.08f, 0.15f, 1.0f}, {0.15f, 0.12f, 0.22f, 1.0f},
              {0.2f, 0.15f, 0.3f, 1.0f}, {0.3f, 0.2f, 0.5f, 1.0f}, {0.4f, 0.1f, 0.6f, 1.0f},
              {1.0f, 0.0f, 1.0f, 1.0f}, {0.9f, 0.9f, 1.0f, 1.0f}, {0.5f, 0.4f, 0.6f, 1.0f}, {0.25f, 0.2f, 0.4f, 1.0f} };
    } else if (i == 2) {
        p = { {0.18f, 0.2f, 0.25f, 1.0f}, {0.23f, 0.25f, 0.31f, 1.0f}, {0.29f, 0.34f, 0.41f, 1.0f},
              {0.34f, 0.38f, 0.46f, 1.0f}, {0.38f, 0.42f, 0.51f, 1.0f}, {0.44f, 0.50f, 0.59f, 1.0f},
              {0.53f, 0.75f, 0.82f, 1.0f}, {0.85f, 0.87f, 0.91f, 1.0f}, {0.58f, 0.61f, 0.67f, 1.0f}, {0.25f, 0.28f, 0.35f, 1.0f} };
    } else if (i == 3) {
        p = { {0.0f, 0.16f, 0.21f, 1.0f}, {0.02f, 0.21f, 0.26f, 1.0f}, {0.04f, 0.26f, 0.32f, 1.0f},
              {0.07f, 0.31f, 0.38f, 1.0f}, {0.11f, 0.38f, 0.45f, 1.0f}, {0.15f, 0.46f, 0.53f, 1.0f},
              {0.14f, 0.54f, 0.82f, 1.0f}, {0.51f, 0.58f, 0.58f, 1.0f}, {0.35f, 0.44f, 0.44f, 1.0f}, {0.08f, 0.34f, 0.41f, 1.0f} };
    } else {
        p = { {0.106f, 0.110f, 0.150f, 1.0f}, {0.122f, 0.129f, 0.176f, 1.0f}, {0.141f, 0.151f, 0.208f, 1.0f},
              {0.153f, 0.165f, 0.227f, 1.0f}, {0.173f, 0.188f, 0.259f, 1.0f}, {0.203f, 0.218f, 0.298f, 1.0f},
              {0.478f, 0.635f, 0.969f, 1.0f}, {0.753f, 0.796f, 0.961f, 1.0f}, {0.388f, 0.420f, 0.569f, 1.0f}, {0.157f, 0.169f, 0.231f, 1.0f} };
    }

    ImVec4* C = s.Colors;
    C[ImGuiCol_Text]                  = p.text;
    C[ImGuiCol_TextDisabled]          = p.dim;
    C[ImGuiCol_WindowBg]              = p.panel;
    C[ImGuiCol_ChildBg]               = {0,0,0,0};
    C[ImGuiCol_PopupBg]               = p.popup;
    C[ImGuiCol_Border]                = p.sep;
    C[ImGuiCol_BorderShadow]          = {0,0,0,0};
    C[ImGuiCol_FrameBg]               = p.surface;
    C[ImGuiCol_FrameBgHovered]        = p.hover;
    C[ImGuiCol_FrameBgActive]         = p.hover;
    C[ImGuiCol_TitleBg]               = p.bg;
    C[ImGuiCol_TitleBgActive]         = p.bg;
    C[ImGuiCol_TitleBgCollapsed]      = p.bg;
    C[ImGuiCol_MenuBarBg]             = p.bg;
    C[ImGuiCol_ScrollbarBg]           = {0,0,0,0};
    C[ImGuiCol_ScrollbarGrab]         = p.hover;
    C[ImGuiCol_ScrollbarGrabHovered]  = p.dim;
    C[ImGuiCol_ScrollbarGrabActive]   = p.accent;
    C[ImGuiCol_CheckMark]             = p.accent;
    C[ImGuiCol_SliderGrab]            = p.accent;
    C[ImGuiCol_SliderGrabActive]      = p.accent;
    C[ImGuiCol_Button]                = p.surface;
    C[ImGuiCol_ButtonHovered]         = p.hover;
    C[ImGuiCol_ButtonActive]          = p.selection;
    C[ImGuiCol_Header]                = p.surface;
    C[ImGuiCol_HeaderHovered]         = p.hover;
    C[ImGuiCol_HeaderActive]          = p.selection;
    C[ImGuiCol_Separator]             = p.sep;
    C[ImGuiCol_SeparatorHovered]      = p.accent;
    C[ImGuiCol_SeparatorActive]       = p.accent;
    C[ImGuiCol_Tab]                   = p.panel;
    C[ImGuiCol_TabHovered]            = p.hover;
    C[ImGuiCol_TabActive]             = p.surface;
    C[ImGuiCol_TabUnfocused]          = p.panel;
    C[ImGuiCol_TabUnfocusedActive]    = p.surface;
    C[ImGuiCol_DockingPreview]        = p.accent;
    C[ImGuiCol_DockingEmptyBg]        = p.bg;
    C[ImGuiCol_NavHighlight]          = p.accent;
}