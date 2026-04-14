#include "activity_bar.h"
#include "../design.h"
#include "imgui.h"
#include "imgui_internal.h"

void DrawActivityBar(AppState& state, float totalHeight) {
    ImDrawList* dl   = ImGui::GetWindowDrawList();
    ImVec2      wPos = ImGui::GetWindowPos();
    const float BTN  = 42.0f;

    struct Item { const char* ico; SidePanel id; const char* tip; };
    static const Item kItems[] = {
        {ICO_FOLDER,      SP_EXPLORER,   "Explorer (Ctrl+Shift+E)"},
        {ICO_SEARCH,      SP_SEARCH,     "Search   (Ctrl+Shift+F)"},
        {ICO_CODE_BRANCH, SP_GIT,        "Source Control"},
    };

    ImGui::Dummy({BTN, 8.0f});

    ImGui::Dummy({BTN, 6.0f});

    for (const auto& item : kItems) {
        bool active  = (state.sideTab == item.id);
        ImVec2 cp    = ImGui::GetCursorScreenPos();

        if (active)
            dl->AddRectFilled({wPos.x, cp.y + 4}, {wPos.x + 2.5f, cp.y + BTN - 4},
                              T::U32(T::ACCENT));

        bool hov = ImGui::IsMouseHoveringRect(cp, {cp.x + BTN, cp.y + BTN});
        if (active || hov)
            dl->AddRectFilled(cp, {cp.x + BTN, cp.y + BTN},
                              T::U32(T::BG_HOVER, active ? 0.5f : 0.25f));

        const char* ico = item.ico;
        float icoW = ImGui::CalcTextSize(ico).x;
        float icoH = ImGui::GetTextLineHeight();
        dl->AddText({cp.x + (BTN - icoW) * 0.5f, cp.y + (BTN - icoH) * 0.5f},
                    T::U32(active ? T::TEXT : T::TEXT_DIM), ico);

        ImGui::InvisibleButton(("##act_" + std::string(item.tip)).c_str(), {BTN, BTN});
        if (ImGui::IsItemClicked()) state.sideTab = item.id;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", item.tip);

        ImGui::Dummy({BTN, 2.0f});
    }

    {
        float yBot = totalHeight - BTN - 4.0f;
        ImVec2 cp  = {wPos.x, wPos.y + yBot};
        bool active = (state.sideTab == SP_SETTINGS);
        bool hov    = ImGui::IsMouseHoveringRect(cp, {cp.x + BTN, cp.y + BTN});
        if (hov || active) dl->AddRectFilled(cp, {cp.x + BTN, cp.y + BTN}, T::U32(T::BG_HOVER, active ? 0.5f : 0.25f));
        if (active) dl->AddRectFilled({wPos.x, cp.y + 4}, {wPos.x + 2.5f, cp.y + BTN - 4}, T::U32(T::ACCENT));

        float icoW = ImGui::CalcTextSize(ICO_GEAR).x;
        float icoH = ImGui::GetTextLineHeight();
        dl->AddText({cp.x + (BTN - icoW) * 0.5f, cp.y + (BTN - icoH) * 0.5f},
                    T::U32(active ? T::TEXT : T::TEXT_DIM), ICO_GEAR);
        ImGui::SetCursorScreenPos({cp.x, cp.y});
        ImGui::InvisibleButton("##act_settings", {BTN, BTN});
        if (ImGui::IsItemClicked()) state.sideTab = SP_SETTINGS;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Settings");
    }
}