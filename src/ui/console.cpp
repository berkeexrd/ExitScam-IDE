#include "console.h"
#include "../design.h"
#include "../utils.h"
#include "../terminal_manager.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <thread>
#include <cstring>

namespace {
void DrawProblems(AppState& state, float width, float height) {
    if (state.problems.empty()) {
        ImGui::Dummy({0, 20});
        ImGui::SetCursorPosX(20);
        ImGui::TextDisabled("No problems detected in the workspace.");
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, {8, 4});
    if (ImGui::BeginTable("##problemsTable", 3, ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY, {width, height})) {
        ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 40.0f);
        ImGui::TableSetupColumn("Message", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Location", ImGuiTableColumnFlags_WidthFixed, 150.0f);
        ImGui::TableHeadersRow();

        int id = 0;
        for (const auto& p : state.problems) {
            ImGui::PushID(id++);
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            if (p.isError) ImGui::TextColored(T::RED, ICO_CLOSE);
            else           ImGui::TextColored(T::YELLOW, ICO_GEAR);

            ImGui::TableSetColumnIndex(1);
            if (ImGui::Selectable(p.message.c_str(), false, ImGuiSelectableFlags_SpanAllColumns)) {
                OpenTab(state, p.path);
                if (state.activeTab >= 0) {
                    state.tabs[state.activeTab].editor.SetCursorPosition({p.line - 1, 0});
                }
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Click to jump to source");

            ImGui::TableSetColumnIndex(2);
            std::string loc = p.path.filename().string() + ":" + std::to_string(p.line);
            ImGui::TextDisabled("%s", loc.c_str());
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::PopStyleVar();
}
}

void DrawConsole(AppState& state, float width) {
    const float CONSOLE_H = T::CONSOLE_H;
    const float HEADER_H = 28.0f;
    static int consoleTab = 1;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_PANEL);
    if (ImGui::BeginChild("##consoleContainer", {width, CONSOLE_H}, false, ImGuiWindowFlags_NoScrollbar))
    {

        ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_SURFACE);
        if (ImGui::BeginChild("##conHeader", {width, HEADER_H}, false, ImGuiWindowFlags_NoScrollbar)) {
            static const char* tabs[] = { "OUTPUT", "TERMINAL", "PROBLEMS" };
            ImGui::SetCursorPos({12, 4});
            for (int i = 0; i < 3; i++) {
                bool active = (consoleTab == i);
                if (active) ImGui::PushStyleColor(ImGuiCol_Text, T::ACCENT);
                else        ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);

                if (ImGui::Selectable(tabs[i], active, 0, ImGui::CalcTextSize(tabs[i]))) consoleTab = i;

                if (active) {
                    ImVec2 sp = ImGui::GetItemRectMin();
                    ImVec2 ep = ImGui::GetItemRectMax();
                    ImGui::GetWindowDrawList()->AddLine({sp.x, ep.y}, {ep.x, ep.y}, T::U32(T::ACCENT), 2.0f);
                }
                ImGui::PopStyleColor();
                ImGui::SameLine(0, 24);
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();

        float contentH = CONSOLE_H - HEADER_H;
        ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_BASE);
        if (ImGui::BeginChild("##conContent", {width, contentH}, false, ImGuiWindowFlags_NoScrollbar)) {
            if (consoleTab == 2) {
                DrawProblems(state, width, contentH);
            } else {
                const float inputH = 34.0f;
                ImGui::SetCursorPos({10, 8});
                ImGui::TextColored(T::ACCENT, ICO_CHEVRON_RIGHT);
                ImGui::SameLine(30);

                ImGui::PushStyleColor(ImGuiCol_FrameBg, T::BG_SURFACE);
                ImGui::SetNextItemWidth(width - 120);
                if (ImGui::InputTextWithHint("##term_in", "Type command...", state.consoleInput, sizeof(state.consoleInput), ImGuiInputTextFlags_EnterReturnsTrue)) {
                    g_Terminal.Send(state.consoleInput);
                    memset(state.consoleInput, 0, sizeof(state.consoleInput));
                    ImGui::SetKeyboardFocusHere(-1);
                }
                ImGui::SameLine(width - 85);
                if (ImGui::Button("Run", {75, 24})) {
                    g_Terminal.Send(state.consoleInput);
                    memset(state.consoleInput, 0, sizeof(state.consoleInput));
                }
                ImGui::PopStyleColor();
                ImGui::Separator();

                if (ImGui::BeginChild("##logScroll", {width, contentH - inputH - 10}, false, ImGuiWindowFlags_HorizontalScrollbar)) {
                    std::lock_guard<std::mutex> lock(state.logMutex);
                    for (const auto& line : state.logLines) {
                        ImVec4 col = T::TEXT;
                        if (line.find("error") != std::string::npos || line.find("Error") != std::string::npos) col = T::RED;
                        else if (line.find("warning") != std::string::npos) col = T::YELLOW;
                        else if (!line.empty() && line[0] == '>') col = T::ACCENT;

                        ImGui::SetCursorPosX(10);
                        ImGui::PushStyleColor(ImGuiCol_Text, col);
                        ImGui::TextUnformatted(line.c_str());
                        ImGui::PopStyleColor();
                    }
                    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 30) ImGui::SetScrollHereY(1.0f);
                }
                ImGui::EndChild();
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
}