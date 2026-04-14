#include "settings_panel.h"
#include "../design.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <string>

namespace {

void SectionHeader(const char* icon, const char* label) {
    ImGui::Dummy({0, 10});
    ImGui::PushStyleColor(ImGuiCol_Text, T::ACCENT);
    ImGui::Text("%s  %s", icon, label);
    ImGui::PopStyleColor();
    ImGui::Separator();
    ImGui::Dummy({0, 6});
}

void SettingItem(const char* label, const char* desc = nullptr) {
    ImGui::TextUnformatted(label);
    if (desc) {
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", desc);
    }
}

}

void DrawSettingsPanel(AppState& state) {
    float wW = ImGui::GetContentRegionAvail().x;

    ImGui::Dummy({0, 10});
    ImGui::SetCursorPosX(14);
    ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
    ImGui::TextUnformatted("SETTINGS");
    ImGui::PopStyleColor();

    ImVec2 sp = ImGui::GetWindowPos();
    float  sy = ImGui::GetCursorScreenPos().y + 6;
    ImGui::GetWindowDrawList()->AddLine({sp.x + 12, sy}, {sp.x + wW + 12, sy}, T::U32(T::SEP));
    ImGui::Dummy({0, 12});

    ImGui::BeginChild("##settingsScroll", {0, 0}, false, ImGuiWindowFlags_NoScrollbar);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {8, 12});
    ImGui::SetCursorPosX(14);
    ImGui::BeginGroup();

    SectionHeader(ICO_EDIT, "Editor Preferences");

    SettingItem("Font Size", "Set the font size for the code editor.");
    ImGui::SetNextItemWidth(wW - 40);
    ImGui::SliderFloat("##fontSize", &state.settings.fontSize, 10.0f, 32.0f, "%.0f px");

    SettingItem("Tab Size");
    ImGui::SetNextItemWidth(wW - 40);
    ImGui::SliderInt("##tabSize", &state.settings.tabSize, 2, 8);

    ImGui::Checkbox("Show Line Numbers", &state.settings.showLineNumbers);
    ImGui::Checkbox("Word Wrap", &state.settings.wordWrap);
    ImGui::Checkbox("Auto Save", &state.settings.autoSave);

    SectionHeader(ICO_BRAIN, "AI Engine (API Keys)");

    ImGui::TextUnformatted("OpenRouter API Key");
    ImGui::SetNextItemWidth(wW - 40);
    ImGui::InputText("##orkey_set", state.openRouterKey, sizeof(state.openRouterKey), ImGuiInputTextFlags_Password);

    ImGui::TextUnformatted("Gemini API Key");
    ImGui::SetNextItemWidth(wW - 40);
    ImGui::InputText("##gemkey_set", state.geminiKey, sizeof(state.geminiKey), ImGuiInputTextFlags_Password);

    ImGui::TextUnformatted("Anthropic Claude Key");
    ImGui::SetNextItemWidth(wW - 40);
    ImGui::InputText("##anthkey_set", state.anthropicKey, sizeof(state.anthropicKey), ImGuiInputTextFlags_Password);

    SectionHeader(ICO_PLAY, "Theme & Appearance");

    const char* themes[] = { "Tokyo Night (Default)", "Cyberpunk", "Nordic", "Solarized Dark" };
    SettingItem("UI Theme", "Select the visual theme for the entire IDE.");
    ImGui::SetNextItemWidth(wW - 40);
    ImGui::Combo("##theme", &state.settings.themeIndex, themes, 4);

    SettingItem("UI Scale");
    ImGui::SetNextItemWidth(wW - 40);
    ImGui::SliderFloat("##uiScale", &state.settings.uiScale, 0.8f, 1.5f, "%.1f x");

    SectionHeader(ICO_SEARCH, "Keybindings Guide");

    struct KB { const char* key; const char* action; };
    static const KB kbs[] = {
        {"Ctrl + S",      "Save File"},
        {"Ctrl + P",      "Quick Open"},
        {"Ctrl + F",      "Search in File"},
        {"Ctrl + Shift+F","Global Search"},
        {"Ctrl + B",      "Toggle Sidebar"},
        {"Ctrl + `",      "Toggle Console"},
        {"Ctrl + Enter",  "AI New Line"}
    };

    ImGui::PushStyleColor(ImGuiCol_Header, {0,0,0,0});
    if (ImGui::BeginTable("##kbTable", 2, ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthStretch);

        for (const auto& kb : kbs) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(T::ACCENT, "%s", kb.key);
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(kb.action);
        }
        ImGui::EndTable();
    }
    ImGui::PopStyleColor();

    ImGui::Dummy({0, 40});
    ImGui::EndGroup();
    ImGui::PopStyleVar();
    ImGui::EndChild();
}