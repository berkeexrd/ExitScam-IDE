#include "status_bar.h"
#include "../design.h"
#include "imgui.h"
#include "imgui_internal.h"

void DrawStatusBar(AppState& state, float winW, bool showAI, bool showConsole,
                   bool& outToggleAI, bool& outToggleConsole) {
    outToggleAI = outToggleConsole = false;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 pos     = ImGui::GetCursorScreenPos();
    const float H  = T::STATUS_H;

    dl->AddRectFilled(pos, {pos.x + winW, pos.y + H}, T::U32(T::STATUSBAR_BG));

    float textY = pos.y + (H - ImGui::GetTextLineHeight()) * 0.5f;

    std::string left = state.projectOpen
        ? (std::string(ICO_CODE_BRANCH) + "  " + state.projectRoot.filename().string())
        : "  ExitScam IDE";
    dl->AddText({pos.x + 12, textY}, T::U32({1,1,1,0.85f}), left.c_str());

    float rx = winW - 10;
    auto addRight = [&](const char* txt, bool clickable, bool& toggleOut) {
        float tw = ImGui::CalcTextSize(txt).x + 14;
        rx -= tw;
        bool hov = ImGui::IsMouseHoveringRect({pos.x + rx, pos.y}, {pos.x + rx + tw, pos.y + H});
        if (hov && clickable)
            dl->AddRectFilled({pos.x + rx, pos.y}, {pos.x + rx + tw, pos.y + H},
                              T::U32({1,1,1,0.08f}));
        dl->AddText({pos.x + rx + 7, textY}, T::U32({1,1,1, hov && clickable ? 1.0f : 0.75f}), txt);
        if (hov && clickable && ImGui::IsMouseClicked(0)) toggleOut = true;
    };

    bool dummyAI = false, dummyCon = false;
    addRight(ICO_ROBOT " AI",       true,  outToggleAI);
    addRight(ICO_TERMINAL " Console", true, outToggleConsole);
    if (!state.statusRight.empty())
        addRight(state.statusRight.c_str(), false, dummyAI);

    ImGui::Dummy({winW, H});
}