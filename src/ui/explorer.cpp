#include "explorer.h"
#include "../design.h"
#include "../utils.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <algorithm>
#include <cstring>
#include <string>

namespace {

bool MenuItemEx(const char* icon, const char* label, const char* shortcut = nullptr, bool enabled = true) {
    ImGuiContext& g = *GImGui;
    ImVec2 pos = ImGui::GetCursorScreenPos();
    float w = ImGui::GetContentRegionAvail().x;
    float h = ImGui::GetTextLineHeight() + 10.0f;

    std::string hiddenId = "##item_" + std::string(label);
    bool clicked = ImGui::Selectable(hiddenId.c_str(), false, ImGuiSelectableFlags_SpanAllColumns, ImVec2(0, h));

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImU32 iconCol = enabled ? T::U32(T::TEXT_MENU_ICON) : T::U32({0.4f, 0.4f, 0.4f, 0.5f});
    ImU32 textCol = enabled ? T::U32(T::TEXT) : T::U32(T::TEXT_DIM);

    dl->AddText({pos.x + 10, pos.y + 5}, iconCol, icon);

    dl->AddText({pos.x + 36, pos.y + 5}, textCol, label);

    if (shortcut) {
        float sw = ImGui::CalcTextSize(shortcut).x;

        dl->AddText({pos.x + w - sw - 12, pos.y + 5}, T::U32(T::TEXT_DIM), shortcut);
    }

    return clicked && enabled;
}

void DrawFileContextMenu(AppState& state, const fs::path& path, bool isDir) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {2, 6});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 2});
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f);

    ImGui::SetNextWindowSizeConstraints({220, 0}, {500, 500});

    if (ImGui::BeginPopupContextItem()) {
        if (!isDir && MenuItemEx(ICO_CODE, "Open", "Enter")) {
            OpenTab(state, path);
        }
        ImGui::Separator();

        if (MenuItemEx(ICO_EDIT, "Rename", "F2")) {
            state.fileOp.target = path;
            strncpy(state.fileOp.buffer, path.filename().string().c_str(), sizeof(state.fileOp.buffer) - 1);
            state.fileOp.showRenameModal = true;
        }
        if (MenuItemEx(ICO_CLOSE, "Delete", "Del")) {
            if (DeleteFile(path)) {
                state.logLines.push_back("[IDE] Deleted: " + path.filename().string());
            }
        }

        ImGui::Separator();
        if (MenuItemEx(ICO_FILE, "New File", "Ctrl+N")) {
            state.fileOp.target = isDir ? path : path.parent_path();
            state.fileOp.buffer[0] = '\0';
            state.fileOp.showNewFileModal = true;
        }
        if (MenuItemEx(ICO_FOLDER, "New Folder")) {
            state.fileOp.target = isDir ? path : path.parent_path();
            state.fileOp.buffer[0] = '\0';
            state.fileOp.showNewFolderModal = true;
        }

        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(3);
}

void RenderTree(const fs::path& dir, AppState& state) {
    std::vector<fs::directory_entry> folders, files;
    try {
        if (!fs::exists(dir)) return;
        for (const auto& e : fs::directory_iterator(dir)) {
            if (e.is_directory()) folders.push_back(e);
            else                  files.push_back(e);
        }
    } catch (...) { return; }

    auto byName = [](const fs::directory_entry& a, const fs::directory_entry& b) {
        return a.path().filename().string() < b.path().filename().string();
    };
    std::sort(folders.begin(), folders.end(), byName);
    std::sort(files.begin(), files.end(), byName);

    for (const auto& e : folders) {
        std::string name   = e.path().filename().string();
        std::string nodeId = name + "##dir_" + e.path().string();
        ImGui::PushStyleColor(ImGuiCol_Text, T::YELLOW);
        const float folderH = 30.0f;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {4, (folderH - ImGui::GetTextLineHeight()) * 0.5f});
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_NavLeftJumpsBackHere;

        bool open = ImGui::TreeNodeEx(nodeId.c_str(), flags, "%s  %s", ICO_FOLDER, name.c_str());
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();
        DrawFileContextMenu(state, e.path(), true);
        if (open) {
            RenderTree(e.path(), state);
            ImGui::TreePop();
        }
    }

    for (const auto& e : files) {
        auto [ico, col] = GetFileVisuals(e.path());
        std::string name  = e.path().filename().string();
        std::string selId = "##fsel_" + e.path().string();
        bool selected = (state.activeTab >= 0 && state.activeTab < (int)state.tabs.size() && state.tabs[state.activeTab].path == e.path().string());

        ImGui::PushStyleColor(ImGuiCol_Header, T::BG_SELECTION);
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, T::BG_HOVER);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 8.0f);
        float currentIndent = ImGui::GetCursorScreenPos().x;
        const float itemH = 30.0f;
        bool clicked = ImGui::Selectable(selId.c_str(), selected, ImGuiSelectableFlags_SpanAllColumns, ImVec2(0, itemH));
        ImGui::PopStyleColor(2);
        DrawFileContextMenu(state, e.path(), false);

        ImVec2 itemMin = ImGui::GetItemRectMin();
        float  textY   = itemMin.y + (itemH - ImGui::GetTextLineHeight()) * 0.5f;
        auto* dl = ImGui::GetWindowDrawList();
        dl->AddText({currentIndent, textY}, T::U32(col), ico);
        dl->AddText({currentIndent + 28.0f, textY}, T::U32(selected ? T::TEXT : col), name.c_str());
        if (clicked) OpenTab(state, e.path());
    }
}
}

void DrawFileModals(AppState& state) {
    if (state.fileOp.showRenameModal) ImGui::OpenPopup("Rename Item");
    if (state.fileOp.showNewFileModal) ImGui::OpenPopup("New File");
    if (state.fileOp.showNewFolderModal) ImGui::OpenPopup("New Folder");

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {16, 16});
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);

    if (ImGui::BeginPopupModal("Rename Item", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("New name for %s:", state.fileOp.target.filename().string().c_str());
        ImGui::Dummy({0, 4});
        ImGui::SetNextItemWidth(300);
        ImGui::InputText("##rename_buf", state.fileOp.buffer, sizeof(state.fileOp.buffer));
        ImGui::Dummy({0, 8});
        if (ImGui::Button("Rename", {140, 32}) || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
            if (RenameFile(state.fileOp.target, state.fileOp.buffer)) {
                state.fileOp.showRenameModal = false;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", {140, 32})) { state.fileOp.showRenameModal = false; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }

    if (ImGui::BeginPopupModal("New File", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Create file in %s:", state.fileOp.target.filename().string().c_str());
        ImGui::Dummy({0, 4});
        ImGui::SetNextItemWidth(300);
        ImGui::InputText("##newfn_buf", state.fileOp.buffer, sizeof(state.fileOp.buffer));
        ImGui::Dummy({0, 8});
        if (ImGui::Button("Create", {140, 32}) || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
            if (CreateNewFile(state.fileOp.target, state.fileOp.buffer)) {
                OpenTab(state, state.fileOp.target / state.fileOp.buffer);
                state.fileOp.showNewFileModal = false;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", {140, 32})) { state.fileOp.showNewFileModal = false; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }

    if (ImGui::BeginPopupModal("New Folder", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Create folder in %s:", state.fileOp.target.filename().string().c_str());
        ImGui::Dummy({0, 4});
        ImGui::SetNextItemWidth(300);
        ImGui::InputText("##newdir_buf", state.fileOp.buffer, sizeof(state.fileOp.buffer));
        ImGui::Dummy({0, 8});
        if (ImGui::Button("Create", {140, 32}) || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
            if (CreateNewFolder(state.fileOp.target, state.fileOp.buffer)) {
                state.fileOp.showNewFolderModal = false;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", {140, 32})) { state.fileOp.showNewFolderModal = false; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(2);
}

void DrawExplorer(AppState& state) {

    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[1]);

    float panelW = ImGui::GetWindowWidth();
    ImGui::SetCursorPosX(14);
    ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
    ImGui::TextUnformatted("EXPLORER");
    ImGui::PopStyleColor();

    ImVec2 sp = ImGui::GetWindowPos();
    float  sy = ImGui::GetCursorScreenPos().y + 6;
    ImGui::GetWindowDrawList()->AddLine({sp.x + 12, sy}, {sp.x + panelW - 12, sy}, T::U32(T::SEP));
    ImGui::Dummy({0, 12});

    if (!state.projectOpen) {
        ImGui::SetCursorPosX(12);
        ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
        ImGui::TextWrapped("Open a project to start coding.");
        ImGui::PopStyleColor();
        ImGui::Dummy({0, 10});
        ImGui::SetCursorPosX(12);
        if (ImGui::Button(ICO_FOLDER_OPEN "  Open Folder", {panelW - 24, 38})) {
            std::string r = OpenFolderDialog();
            if (!r.empty()) {
                state.projectRoot = r;
                state.projectOpen = true;
                AddRecentProject(state, r);
            }
        }
        ImGui::PopFont();
        return;
    }

    ImGui::SetCursorPosX(6);
    ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
    ImGui::Selectable(state.projectRoot.filename().string().c_str(), false);
    DrawFileContextMenu(state, state.projectRoot, true);
    ImGui::PopStyleColor();
    ImGui::Dummy({0, 4});

    ImGui::PushStyleVar(ImGuiStyleVar_IndentSpacing, 12.0f);
    ImGui::BeginChild("##tree", {0, 0}, false, ImGuiWindowFlags_HorizontalScrollbar);
    RenderTree(state.projectRoot, state);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {2, 6});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 2});
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f);
    ImGui::SetNextWindowSizeConstraints({220, 0}, {500, 500});

    if (ImGui::BeginPopupContextWindow("##ExplorerWindowBG", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
        if (MenuItemEx(ICO_FILE, "New File (Root)", "Ctrl+N")) {
            state.fileOp.target = state.projectRoot;
            state.fileOp.buffer[0] = '\0';
            state.fileOp.showNewFileModal = true;
        }
        if (MenuItemEx(ICO_FOLDER, "New Folder (Root)")) {
            state.fileOp.target = state.projectRoot;
            state.fileOp.buffer[0] = '\0';
            state.fileOp.showNewFolderModal = true;
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(3);

    ImGui::EndChild();
    ImGui::PopStyleVar();

    ImGui::PopFont();
}