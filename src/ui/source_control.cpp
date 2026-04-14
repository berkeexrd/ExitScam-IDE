#include "source_control.h"
#include "../design.h"
#include "../utils.h"
#include "imgui.h"
#include <cstring>

void DrawSourceControl(AppState& state) {
    float panelW = ImGui::GetWindowWidth();

    ImGui::Dummy({0, 4});
    ImGui::SetCursorPosX(8);
    ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
    ImGui::TextUnformatted("SOURCE CONTROL");
    ImGui::PopStyleColor();

    ImGui::SameLine(panelW - 32);
    if (ImGui::Button(ICO_ROTATE "##gitRefresh")) {
        RefreshGitStatus(state);
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Refresh Status");

    ImVec2 sp = ImGui::GetWindowPos();
    float  sy = ImGui::GetCursorScreenPos().y + 2;
    ImGui::GetWindowDrawList()->AddLine({sp.x, sy}, {sp.x + panelW, sy}, T::U32(T::SEP));
    ImGui::Dummy({0, 8});

    if (!state.projectOpen) {
        ImGui::SetCursorPosX(12);
        ImGui::TextDisabled("No project open.");
        return;
    }

    ImGui::SetCursorPosX(12);
    ImGui::PushStyleColor(ImGuiCol_Text, T::ACCENT);
    ImGui::Text("%s  %s", ICO_CODE_BRANCH, state.git.branchName.c_str());
    ImGui::PopStyleColor();
    ImGui::Dummy({0, 8});

    ImGui::SetCursorPosX(8);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 2.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, T::BG_SURFACE);

    ImGui::SetNextItemWidth(panelW - 16);
    ImGui::InputTextMultiline("##commit_in", state.git.commitMsg, sizeof(state.git.commitMsg),
                             {panelW - 16, 60}, ImGuiInputTextFlags_AllowTabInput);
    if (ImGui::IsItemHovered() && strlen(state.git.commitMsg) == 0) {

        ImGui::SetTooltip("Commit message...");
    }

    ImGui::Dummy({0, 4});
    ImGui::SetCursorPosX(8);
    if (ImGui::Button("Commit All", {panelW - 16, 26})) {
        if (strlen(state.git.commitMsg) > 0) {
            GitCommit(state, state.git.commitMsg);
            memset(state.git.commitMsg, 0, sizeof(state.git.commitMsg));
        }
    }

    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    ImGui::Dummy({0, 12});

    ImGui::SetCursorPosX(8);
    ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
    ImGui::Text("%s  CHANGES (%d)", ICO_CHEVRON_DOWN, (int)state.git.changes.size());
    ImGui::PopStyleColor();
    ImGui::Dummy({0, 4});

    ImGui::BeginChild("##gitChanges", {0, 0}, false);
    if (state.git.changes.empty()) {
        ImGui::SetCursorPosX(24);
        ImGui::TextDisabled("No changes detected.");
    } else {
        for (auto& change : state.git.changes) {
            ImGui::SetCursorPosX(8);

            const char* statusStr = "M";
            ImVec4 col = T::TEXT;
            if (change.status == 'A' || change.status == 'U') {
                statusStr = "A"; col = {0.4f, 0.8f, 0.4f, 1.0f};
            } else if (change.status == 'M') {
                statusStr = "M"; col = {0.9f, 0.8f, 0.3f, 1.0f};
            } else if (change.status == 'D') {
                statusStr = "D"; col = {0.9f, 0.3f, 0.3f, 1.0f};
            } else if (change.status == '?') {
                statusStr = "U"; col = T::TEXT_DIM;
            }

            ImGui::PushStyleColor(ImGuiCol_Text, col);
            ImGui::TextUnformatted(statusStr);
            ImGui::PopStyleColor();

            ImGui::SameLine(32);
            if (ImGui::Selectable(change.path.c_str(), false, ImGuiSelectableFlags_SpanAllColumns)) {
                OpenTab(state, state.projectRoot / change.path);
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", change.path.c_str());
        }
    }
    ImGui::EndChild();
}