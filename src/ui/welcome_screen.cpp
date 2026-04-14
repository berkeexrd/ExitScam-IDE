#include "welcome_screen.h"
#include "../design.h"
#include "../utils.h"
#include "../theme.h"
#include "../terminal_manager.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <functional>
#include <algorithm>

namespace {
    void DrawWelcomeCard(const char* icon, const char* title, const char* desc, std::function<void()> onClick) {
        ImGui::BeginGroup();
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 size = {320, 80};
        ImDrawList* dl = ImGui::GetWindowDrawList();

        bool hovered = ImGui::IsMouseHoveringRect(p, {p.x + size.x, p.y + size.y});
        ImU32 bg = hovered ? T::U32(T::BG_HOVER) : T::U32(T::BG_SURFACE);
        ImU32 border = hovered ? T::U32(T::ACCENT) : T::U32(T::SEP);

        if (hovered) {
             dl->AddRectFilled({p.x - 2, p.y - 2}, {p.x + size.x + 2, p.y + size.y + 2}, T::U32(T::ACCENT, 0.15f), 8.0f);
        }

        dl->AddRectFilled(p, {p.x + size.x, p.y + size.y}, bg, 8.0f);
        dl->AddRect(p, {p.x + size.x, p.y + size.y}, border, 8.0f, 0, 1.5f);

        ImVec2 icPos = {p.x + 40, p.y + 40};
        dl->AddCircleFilled(icPos, 24.0f, T::U32(T::BG_BASE), 32);
        dl->AddText(ImGui::GetIO().Fonts->Fonts[0], 20.0f, {icPos.x - 10, icPos.y - 12}, T::U32(T::ACCENT), icon);

        ImGui::SetCursorScreenPos({p.x + 80, p.y + 18});
        ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0]);
        ImGui::TextColored(T::TEXT, "%s", title);
        ImGui::PopFont();

        ImGui::SetCursorScreenPos({p.x + 80, p.y + 42});
        ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
        ImGui::TextWrapped("%s", desc);
        ImGui::PopStyleColor();

        ImGui::SetCursorScreenPos(p);
        if (ImGui::InvisibleButton(title, size)) {
            onClick();
        }
        ImGui::EndGroup();
    }

    void DrawCloneModal(AppState& state) {
        if (!state.showCloneModal) return;
        ImGui::OpenPopup(ICO_SEARCH "  Clone Repository");
        ImGui::SetNextWindowSize({500, 0});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {20, 20});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.0f);
        if (ImGui::BeginPopupModal(ICO_SEARCH "  Clone Repository", &state.showCloneModal, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
            ImGui::TextColored(T::TEXT, "Repository URL");
            ImGui::SetNextItemWidth(-1);
            if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
            ImGui::InputTextWithHint("##clone_url", "https://github.com/user/repo.git", state.cloneUrl, sizeof(state.cloneUrl));
            ImGui::Dummy({0, 10});
            ImGui::TextColored(T::TEXT, "Target Directory");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##clone_path", state.clonePath, sizeof(state.clonePath));
            if (ImGui::Button("BROWSE...")) {
                std::string r = OpenFolderDialog();
                if (!r.empty()) strncpy(state.clonePath, r.c_str(), sizeof(state.clonePath)-1);
            }
            ImGui::Dummy({0, 20});
            ImGui::Separator();
            if (ImGui::Button("CLONE", {120, 40})) {
                std::string cmd = "git clone " + std::string(state.cloneUrl);
                if (strlen(state.clonePath) > 0) cmd = "cd /d \"" + std::string(state.clonePath) + "\" && " + cmd;
                g_Terminal.Send(cmd);
                state.showConsole = true;
                state.showCloneModal = false;
            }
            ImGui::SameLine();
            if (ImGui::Button("CANCEL", {100, 40})) state.showCloneModal = false;
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar(2);
    }
}

void DrawWelcomeScreen(AppState& state, float width, float height) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 winPos = ImGui::GetWindowPos();

    for (int i = 0; i < (int)width; i += 40) {
        dl->AddLine({winPos.x + (float)i, winPos.y}, {winPos.x + (float)i, winPos.y + height}, T::U32(T::SEP, 0.3f));
    }
    for (int i = 0; i < (int)height; i += 40) {
        dl->AddLine({winPos.x, winPos.y + (float)i}, {winPos.x + width, winPos.y + (float)i}, T::U32(T::SEP, 0.3f));
    }

    DrawCloneModal(state);

    float heroY = height * 0.15f;
    ImGui::SetCursorPos({(width - 400) * 0.5f, heroY});
    ImGui::BeginGroup();
    {
        if (state.logoTexture) {
            float displayH = 250.0f;
            float displayW = (state.logoSize.y > 0) ? (state.logoSize.x * (displayH / state.logoSize.y)) : 250.0f;
            ImGui::SetCursorPosX((width - displayW) * 0.5f);
            ImGui::Image(state.logoTexture, {displayW, displayH});
        } else {
            ImGui::SetWindowFontScale(3.0f);
            float logoW = ImGui::CalcTextSize(ICO_ROBOT).x;
            ImGui::SetCursorPosX((width - logoW) * 0.5f);
            ImGui::TextColored(T::ACCENT, ICO_ROBOT);
            ImGui::SetWindowFontScale(1.0f);
        }

    }
    ImGui::EndGroup();

    float gridWidth = 660.0f;
    ImGui::SetCursorPos({(width - gridWidth) * 0.5f, heroY + 160});

    if (ImGui::BeginTable("##cards", 2, ImGuiTableFlags_SizingFixedFit, {gridWidth, 0})) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        DrawWelcomeCard(ICO_FILE, "New File", "Start a new project or script.", [&]() {
            if (state.projectRoot.empty()) {
                std::string r = OpenFolderDialog();
                if (!r.empty()) { state.fileOp.target = r; state.fileOp.showNewFileModal = true; }
            } else {
                state.fileOp.target = state.projectRoot;
                state.fileOp.showNewFileModal = true;
            }
        });

        ImGui::TableSetColumnIndex(1);
        DrawWelcomeCard(ICO_FOLDER_OPEN, "Open Folder", "Browse from local filesystem.", [&]() {
            std::string r = OpenFolderDialog();
            if (!r.empty()) {
                state.projectRoot = r;
                state.projectOpen = true;
                state.showWelcome = false;
                UpdateProjectCache(state);
                AddRecentProject(state, r);
            }
        });

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        DrawWelcomeCard(ICO_SEARCH, "Git Clone", "Checkout from a remote repository.", [&]() {
            state.showCloneModal = true;
            if (strlen(state.clonePath) == 0) strncpy(state.clonePath, fs::current_path().string().c_str(), 127);
        });

        ImGui::TableSetColumnIndex(1);
        DrawWelcomeCard(ICO_GEAR, "Settings", "Configure themes and AI keys.", [&]() {
            state.sideTab = SP_SETTINGS;
            state.showWelcome = false;
        });

        ImGui::EndTable();
    }

    float recY = heroY + 360;
    ImGui::SetCursorPos({(width - gridWidth) * 0.5f, recY});
    ImGui::BeginGroup();
    {
        ImGui::TextColored(T::ACCENT, "RECENT PROJECTS");
        ImGui::Separator();
        ImGui::Dummy({0, 10});

        if (state.recentProjects.empty()) {
            ImGui::TextDisabled("   No local history found.");
        } else {
            for (int i = 0; i < std::min((int)state.recentProjects.size(), 5); ++i) {
                const auto& path = state.recentProjects[i];
                ImGui::PushStyleColor(ImGuiCol_Header, {0,0,0,0});
                if (ImGui::Selectable((std::string("  ") + ICO_FOLDER + "  " + fs::path(path).filename().string()).c_str(), false, 0, {gridWidth, 24})) {
                    state.projectRoot = path;
                    state.projectOpen = true;
                    state.showWelcome = false;
                    AddRecentProject(state, path);
                }
                ImGui::PopStyleColor();
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", path.c_str());
            }
        }
    }
    ImGui::EndGroup();

    float footY = height - 40;
    ImGui::SetCursorPos({0, footY});
    dl->AddLine({winPos.x, winPos.y + footY}, {winPos.x + width, winPos.y + footY}, T::U32(T::SEP));

    ImGui::SetCursorPos({20, footY + 10});
    ImGui::TextDisabled("v0.3.0 Build 2026.04.07");

    auto DrawFooterLink = [&](const char* icon, const char* label, const char* url, float& xPos) {
        std::string full = std::string(icon) + " " + label;
        float w = ImGui::CalcTextSize(full.c_str()).x;
        xPos -= (w + 24.0f);
        ImGui::SetCursorPos({xPos, footY + 10});

        ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
        if (ImGui::Selectable(full.c_str(), false, 0, {w, 20})) {
            OpenURL(url);
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            ImGui::SetTooltip("%s", url);
        }
        ImGui::PopStyleColor();
    };

    float currentX = width - 20.0f;
    DrawFooterLink(ICO_EDIT, "Discord", "https://discord.gg/WFe6WHC5Rp", currentX);
    DrawFooterLink(ICO_SEARCH, "GitHub", "https://github.com/sezzyaep", currentX);
    DrawFooterLink(ICO_PLAY, "Documentation", "DOCUMENTATION.md", currentX);
}