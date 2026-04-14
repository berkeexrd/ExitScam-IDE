#pragma once
#include "imgui.h"
#include <algorithm>
#include <cstdint>

#define ICO_FOLDER       "\xef\x81\xbb"
#define ICO_FOLDER_OPEN  "\xef\x81\xbc"
#define ICO_SEARCH       "\xef\x80\x82"
#define ICO_CODE_BRANCH  "\xef\x84\xa6"
#define ICO_PUZZLE       "\xef\x84\xae"
#define ICO_GEAR         "\xef\x80\x93"
#define ICO_ROBOT        "\xef\x95\x84"
#define ICO_BRAIN        "\xef\x97\x9c"
#define ICO_SPARKLES     "\xee\x94\xb3"
#define ICO_FILE         "\xef\x85\x9b"
#define ICO_CODE         "\xef\x84\xa1"
#define ICO_TERMINAL     "\xef\x84\xa0"
#define ICO_CLOSE        "\xef\x80\x8d"
#define ICO_SAVE         "\xef\x83\x87"
#define ICO_NEW_FILE     "\xef\x81\xa7"
#define ICO_MAXIMIZE     "\xef\x83\xbc"
#define ICO_MINIMIZE     "\xef\x83\x86"
#define ICO_PLAY         "\xef\x81\x8b"
#define ICO_DOT          "\xef\x84\x9c"
#define ICO_CHEVRON_UP   "\xef\x81\xb7"
#define ICO_CHEVRON_DOWN "\xef\x81\xb8"
#define ICO_CHEVRON_LEFT "\xef\x81\x93"
#define ICO_CHEVRON_RIGHT "\xef\x81\x94"
#define ICO_ROTATE       "\xef\x80\x9e"
#define ICO_EDIT         "\xef\x81\x84"
#define ICO_UNDO         "\xef\x83\xa2"
#define ICO_REDO         "\xef\x80\x9e"
#define ICO_CUT          "\xef\x83\x84"
#define ICO_COPY         "\xef\x83\x85"
#define ICO_PASTE        "\xef\x83\xaa"

namespace T {

    constexpr float ACTBAR_W   = 42.0f;
    constexpr float SIDEBAR_W  = 240.0f;
    constexpr float AI_W       = 285.0f;
    constexpr float TITLEBAR_H = 32.0f;
    constexpr float TOOLBAR_H  = 30.0f;
    constexpr float TABBAR_H   = 35.0f;
    constexpr float STATUS_H   = 22.0f;
    constexpr float CONSOLE_H  = 180.0f;
    constexpr float PANEL_PAD  = 10.0f;
    constexpr float RESIZE_HIT = 5.0f;

    constexpr ImVec4 BG_BASE      = {0.106f, 0.110f, 0.150f, 1.0f};
    constexpr ImVec4 BG_PANEL     = {0.122f, 0.129f, 0.176f, 1.0f};
    constexpr ImVec4 BG_SURFACE   = {0.141f, 0.151f, 0.208f, 1.0f};
    constexpr ImVec4 BG_POPUP     = {0.153f, 0.165f, 0.227f, 1.0f};
    constexpr ImVec4 BG_HOVER     = {0.173f, 0.188f, 0.259f, 1.0f};
    constexpr ImVec4 BG_SELECTION = {0.203f, 0.218f, 0.298f, 1.0f};
    constexpr ImVec4 TEXT_MENU_ICON = {0.55f, 0.60f, 0.75f, 0.85f};

    constexpr ImVec4 BG_TITLEBAR  = {0.086f, 0.090f, 0.122f, 1.0f};
    constexpr ImVec4 BG_ACTBAR    = {0.094f, 0.098f, 0.133f, 1.0f};

    constexpr ImVec4 TEXT         = {0.753f, 0.796f, 0.961f, 1.0f};
    constexpr ImVec4 TEXT_DIM     = {0.388f, 0.420f, 0.569f, 1.0f};
    constexpr ImVec4 TEXT_MUTED   = {0.235f, 0.255f, 0.353f, 1.0f};

    constexpr ImVec4 ACCENT       = {0.478f, 0.635f, 0.969f, 1.0f};
    constexpr ImVec4 ACCENT_DIM   = {0.478f, 0.635f, 0.969f, 0.25f};
    constexpr ImVec4 STATUSBAR_BG = {0.141f, 0.200f, 0.486f, 1.0f};

    constexpr ImVec4 GREEN   = {0.255f, 0.647f, 0.451f, 1.0f};
    constexpr ImVec4 YELLOW  = {0.878f, 0.690f, 0.408f, 1.0f};
    constexpr ImVec4 RED     = {0.941f, 0.392f, 0.369f, 1.0f};
    constexpr ImVec4 PURPLE  = {0.612f, 0.459f, 0.965f, 1.0f};
    constexpr ImVec4 BLUE    = {0.478f, 0.635f, 0.969f, 1.0f};
    constexpr ImVec4 ORANGE  = {0.941f, 0.549f, 0.259f, 1.0f};

    constexpr ImVec4 SEP     = {0.157f, 0.169f, 0.231f, 1.0f};

    constexpr ImVec4 FC_CPP  = {0.478f, 0.635f, 0.969f, 1.0f};
    constexpr ImVec4 FC_H    = {0.612f, 0.459f, 0.965f, 1.0f};
    constexpr ImVec4 FC_CMAKE= {0.941f, 0.549f, 0.259f, 1.0f};
    constexpr ImVec4 FC_MD   = {0.255f, 0.647f, 0.451f, 1.0f};
    constexpr ImVec4 FC_PS1  = {0.337f, 0.694f, 0.941f, 1.0f};
    constexpr ImVec4 FC_JSON = {0.878f, 0.690f, 0.408f, 1.0f};
    constexpr ImVec4 FC_LUA  = {0.541f, 0.722f, 1.000f, 1.0f};

    inline ImU32 U32(ImVec4 v, float a = -1.f) {
        if (a >= 0.f) v.w = a;
        return ImGui::ColorConvertFloat4ToU32(v);
    }
}