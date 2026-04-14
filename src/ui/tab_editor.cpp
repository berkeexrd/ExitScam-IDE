#include "tab_editor.h"
#include "search.h"
#include "../design.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <algorithm>
#include <string>

namespace {

bool MenuItemEx(const char* icon, const char* label, const char* shortcut = nullptr, bool enabled = true) {
    ImVec2 pos = ImGui::GetCursorScreenPos();
    float w = ImGui::GetContentRegionAvail().x;
    float h = ImGui::GetTextLineHeight() + 10.0f;

    std::string hiddenId = "##ed_item_" + std::string(label);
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

void FindInCurrent(AppState& state, bool reverse) {
    if (state.activeTab < 0 || state.activeTab >= (int)state.tabs.size()) return;
    auto& editor = state.tabs[state.activeTab].editor;
    std::string text = editor.GetText();
    std::string query(state.editorSearch.query);
    if (query.empty()) {
        auto cp = editor.GetCursorPosition();
        editor.SetSelection(cp, cp);
        return;
    }
    auto cp = editor.GetCursorPosition();
    size_t cursorIdx = 0;
    int currentLine = 0;
    while (currentLine < cp.mLine && cursorIdx < text.length()) {
        if (text[cursorIdx] == '\n') currentLine++;
        cursorIdx++;
    }
    cursorIdx += cp.mColumn;
    size_t found = std::string::npos;
    if (!reverse) {
        size_t startSearch = cursorIdx + (editor.HasSelection() ? 1 : 0);
        found = find_insensitive(text.substr((std::min)(startSearch, text.length())), query, state.editorSearch.matchCase);
        if (found != std::string::npos) found += (std::min)(startSearch, text.length());
        else found = find_insensitive(text, query, state.editorSearch.matchCase);
    } else {
        size_t lastFound = std::string::npos;
        size_t searchPos = 0;
        while (true) {
            size_t next = find_insensitive(text.substr(searchPos), query, state.editorSearch.matchCase);
            if (next == std::string::npos || (searchPos + next) >= cursorIdx) break;
            lastFound = searchPos + next;
            searchPos = lastFound + 1;
        }
        if (lastFound != std::string::npos) found = lastFound;
        else {
            searchPos = 0;
            while (true) {
                size_t next = find_insensitive(text.substr(searchPos), query, state.editorSearch.matchCase);
                if (next == std::string::npos) break;
                lastFound = searchPos + next;
                searchPos = lastFound + 1;
            }
            found = lastFound;
        }
    }
    if (found != std::string::npos) {
        int line = 0; size_t lineStart = 0;
        for (size_t i = 0; i < found; i++) { if (text[i] == '\n') { line++; lineStart = i + 1; } }
        int col = (int)(found - lineStart);
        editor.SetCursorPosition({line, col});
        editor.SetSelection({line, col}, {line, (int)(col + query.length())});
    } else {
        editor.SetSelection(cp, cp);
    }
}

void ReplaceNext(AppState& state) {
    if (state.activeTab < 0 || state.activeTab >= (int)state.tabs.size()) return;
    auto& editor = state.tabs[state.activeTab].editor;
    if (editor.HasSelection()) { editor.InsertText(state.editorSearch.replaceQuery); FindInCurrent(state, false); }
    else { FindInCurrent(state, false); }
}

void ReplaceAll(AppState& state) {
    if (state.activeTab < 0 || state.activeTab >= (int)state.tabs.size()) return;
    auto& editor = state.tabs[state.activeTab].editor;
    if (std::string(state.editorSearch.query).empty()) return;
    editor.SetCursorPosition({0, 0});
    int count = 0;
    while (count++ < 5000) {
        FindInCurrent(state, false);
        if (!editor.HasSelection()) break;
        editor.InsertText(state.editorSearch.replaceQuery);
    }
}
}

void DrawTabBar(AppState& state, float width) {
    const float H = T::TABBAR_H;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_BASE);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

    if (ImGui::BeginChild("##tabsScroll", ImVec2(width, H), false, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 pos = ImGui::GetCursorScreenPos();

        dl->AddRectFilled(pos, ImVec2(pos.x + (std::max)(width, ImGui::GetContentRegionMax().x), pos.y + H), T::U32(T::BG_BASE));
        dl->AddLine(ImVec2(pos.x, pos.y + H - 1), ImVec2(pos.x + 10000, pos.y + H - 1), T::U32(T::SEP));

        const float TAB_PAD = 12.0f;
        const float CLOSE_W = 20.0f;
        float tabX = pos.x;
        int closeIdx = -1;

        for (int i = 0; i < (int)state.tabs.size(); i++) {
            const auto& tab = state.tabs[i];
            auto [ico, col] = GetFileVisuals(tab.path);
            float nameW = ImGui::CalcTextSize(tab.name.c_str()).x;
            float tabW = (std::max)(100.0f, (std::min)(190.0f, nameW + TAB_PAD * 2 + CLOSE_W + 30.0f));

            bool active = (i == state.activeTab);
            ImVec2 tMin = ImVec2(tabX, pos.y);
            ImVec2 tMax = ImVec2(tabX + tabW, pos.y + H);

            bool hovered = ImGui::IsMouseHoveringRect(tMin, tMax);

            if (active) {
                ImGui::SetScrollHereX(0.5f);
            }

            dl->AddRectFilled(tMin, tMax, active ? T::U32(T::BG_PANEL) : (hovered ? T::U32(T::BG_HOVER) : T::U32(T::BG_BASE)));
            if (active) dl->AddRectFilled(tMin, ImVec2(tMax.x, tMin.y + 2), T::U32(T::ACCENT));
            dl->AddLine(ImVec2(tMax.x - 1, pos.y + 6), ImVec2(tMax.x - 1, pos.y + H - 6), T::U32(T::SEP));

            float textY = pos.y + (H - ImGui::GetTextLineHeight()) * 0.5f;
            dl->AddText(ImVec2(tabX + TAB_PAD, textY), T::U32(col, active ? 1.0f : 0.55f), ico);

            float textX = tabX + TAB_PAD + 22.0f;
            dl->PushClipRect(ImVec2(textX, pos.y), ImVec2(tabX + tabW - CLOSE_W, pos.y + H), true);
            dl->AddText(ImVec2(textX, textY), active ? T::U32(T::TEXT) : T::U32(T::TEXT_MUTED), (tab.name + (tab.modified ? "  " ICO_DOT : "")).c_str());
            dl->PopClipRect();

            ImVec2 closeMin = ImVec2(tMax.x - CLOSE_W - 2, pos.y + (H - 18) * 0.5f);
            ImVec2 closeMax = ImVec2(tMax.x - 2, closeMin.y + 18);
            bool closeHov = (active || hovered) && ImGui::IsMouseHoveringRect(closeMin, closeMax);

            if (active || hovered) {
                if (closeHov) dl->AddRectFilled(closeMin, closeMax, T::U32(T::BG_HOVER), 3.0f);
                dl->AddText(ImVec2(closeMin.x + (CLOSE_W - ImGui::CalcTextSize(ICO_CLOSE).x)*0.5f, closeMin.y + (18 - ImGui::GetTextLineHeight())*0.5f),
                            closeHov ? T::U32(T::TEXT) : T::U32(T::TEXT_DIM), ICO_CLOSE);
                if (closeHov && ImGui::IsMouseClicked(0)) closeIdx = i;
            }

            if (!closeHov && hovered && ImGui::IsMouseClicked(0)) state.activeTab = i;

            tabX += tabW;
        }

        if (closeIdx >= 0) {
            state.tabs.erase(state.tabs.begin() + closeIdx);
            if (state.activeTab >= (int)state.tabs.size()) state.activeTab = (int)state.tabs.size() - 1;
        }

        ImGui::Dummy(ImVec2(tabX - pos.x, H));
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

void DrawEditorSearchOverlay(AppState& state, float width) {
    if (!state.editorSearch.visible) return;

    ImVec2 oldCursor = ImGui::GetCursorPos();
    const float overlayW = 450.0f;
    const float overlayH = state.editorSearch.replaceVisible ? 122.0f : 84.0f;

    ImGui::SetCursorPos({width - overlayW - 15, 12});

    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {10, 10});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {8, 6});
    ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_POPUP);
    ImGui::PushStyleColor(ImGuiCol_Border, T::SEP);

    if (ImGui::BeginChild("##searchOverlay", {overlayW, overlayH}, true, ImGuiWindowFlags_NoScrollbar)) {

        float startY = ImGui::GetCursorPosY();

        ImGui::SetCursorPosY(startY + 4);
        if (ImGui::Selectable(state.editorSearch.replaceVisible ? ICO_CHEVRON_DOWN : ICO_CHEVRON_UP, false, 0, {18, 18}))
            state.editorSearch.replaceVisible = !state.editorSearch.replaceVisible;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Toggle Replace");

        ImGui::SameLine(32);
        ImGui::SetNextItemWidth(300);
        if (state.editorSearch.requestFocus) { ImGui::SetKeyboardFocusHere(); state.editorSearch.requestFocus = false; }
        if (ImGui::InputTextWithHint("##find_in", "Find...", state.editorSearch.query, sizeof(state.editorSearch.query))) {
            if (state.editorSearch.scope == 2) {
                state.sideTab = SP_SEARCH;
                strncpy(state.searchQuery, state.editorSearch.query, sizeof(state.searchQuery)-1);
                PerformSearchAsync(state);
            } else FindInCurrent(state, false);
        }

        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, {0,0,0,0});
        if (ImGui::Button(ICO_CLOSE "##clsSearch", {24, 24})) state.editorSearch.visible = false;
        ImGui::PopStyleColor();

        if (state.editorSearch.replaceVisible) {
            ImGui::SetCursorPosX(32);
            ImGui::SetNextItemWidth(250);
            ImGui::InputTextWithHint("##rep_in", "Replace with...", state.editorSearch.replaceQuery, sizeof(state.editorSearch.replaceQuery));

            ImGui::SameLine();
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3.0f);
            if (ImGui::Button("Replace", {65, 24})) ReplaceNext(state);
            ImGui::SameLine();
            if (ImGui::Button("All", {40, 24})) ReplaceAll(state);
            ImGui::PopStyleVar();
        }

        ImGui::SetCursorPosX(32);
        ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
        ImGui::SetNextItemWidth(95);
        const char* scopes[] = { "Current", "Open Files", "Project" };
        if (ImGui::Combo("##searchScope", &state.editorSearch.scope, scopes, 3)) {
            if (state.editorSearch.scope == 2) {
                state.sideTab = SP_SEARCH;
                strncpy(state.searchQuery, state.editorSearch.query, sizeof(state.searchQuery)-1);
                PerformSearchAsync(state);
            }
        }
        ImGui::PopStyleColor();

        ImGui::SameLine();
        ImGui::Checkbox("Case", &state.editorSearch.matchCase);

        ImGui::SameLine(overlayW - 90);
        if (ImGui::Button(ICO_CHEVRON_UP "##prevFind", {28, 24})) FindInCurrent(state, true);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Previous (Shift+Enter)");

        ImGui::SameLine();
        if (ImGui::Button(ICO_CHEVRON_DOWN "##nextFind", {28, 24})) FindInCurrent(state, false);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Next (Enter)");

        if (ImGui::IsKeyPressed(ImGuiKey_Enter)) {
            bool reverse = (ImGui::IsKeyDown(ImGuiKey_LeftShift));
            FindInCurrent(state, reverse);
            ImGui::SetKeyboardFocusHere(-1);
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);

    ImGui::SetCursorPos(oldCursor);
    ImGui::Dummy({0, 0});
}

void DrawEditor(AppState& state, float width, float height) {
    if (state.activeTab < 0 || state.activeTab >= (int)state.tabs.size()) {
        float cy = height * 0.42f; ImGui::SetCursorPosY(ImGui::GetCursorPosY() + cy);
        ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
        float tw = ImGui::CalcTextSize("Choose a file to open").x;
        ImGui::SetCursorPosX((width - tw) * 0.5f); ImGui::TextUnformatted("Choose a file to open");
        ImGui::PopStyleColor(); return;
    }
    auto& tab = state.tabs[state.activeTab];
    auto cp = tab.editor.GetCursorPosition();
    size_t lastDot = tab.path.find_last_of(".");
    std::string ext = (lastDot == std::string::npos) ? "" : tab.path.substr(lastDot + 1);
    for (auto& c : ext) c = toupper(c);
    if (ext.empty()) ext = "PLAIN TEXT";

    state.statusRight = "Ln " + std::to_string(cp.mLine + 1) + "  Col " + std::to_string(cp.mColumn + 1) + "    UTF-8    " + ext;

    tab.editor.SetShowLineNumbers(state.settings.showLineNumbers);
    tab.editor.SetTabSize(state.settings.tabSize);

    if (ImGui::GetIO().KeyCtrl && ImGui::IsWindowHovered()) {
        float wheel = ImGui::GetIO().MouseWheel;
        if (wheel != 0.0f) {
            state.settings.fontSize += wheel * 1.0f;
            state.settings.fontSize = std::clamp(state.settings.fontSize, 8.0f, 48.0f);
        }
    }

    tab.editor.SetHandleKeyboardInputs(!state.editorSearch.visible);
    tab.editor.SetImGuiChildIgnored(true);

    const float minimapWidth = 70.0f;
    const float editorWidth = width - minimapWidth;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_BASE);
    ImGui::BeginChild("##edInner", {editorWidth, height}, false, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoMove);

    if (state.editorScrollToRatio >= 0.0f) {
        float maxScroll = ImGui::GetScrollMaxY();
        if (maxScroll > 0) {
            ImGui::SetScrollY(state.editorScrollToRatio * maxScroll);
            state.editorScrollToRatio = -1.0f;
        }
    }

    float fontScale = state.settings.fontSize / 15.0f;
    ImGui::SetWindowFontScale(fontScale);

    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[2]);
    tab.editor.Render("##code", {width, height});
    ImGui::PopFont();

    ImGui::SetWindowFontScale(1.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {2, 6});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 2});
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f);
    ImGui::SetNextWindowSizeConstraints({220, 0}, {500, 500});
    if (ImGui::BeginPopupContextItem("##ed_context")) {
        if (MenuItemEx(ICO_UNDO, "Undo", "Ctrl+Z", tab.editor.CanUndo())) tab.editor.Undo();
        if (MenuItemEx(ICO_REDO, "Redo", "Ctrl+Y", tab.editor.CanRedo())) tab.editor.Redo();
        ImGui::Separator();
        if (MenuItemEx(ICO_CUT, "Cut", "Ctrl+X", tab.editor.HasSelection())) tab.editor.Cut();
        if (MenuItemEx(ICO_COPY, "Copy", "Ctrl+C", tab.editor.HasSelection())) tab.editor.Copy();
        if (MenuItemEx(ICO_PASTE, "Paste", "Ctrl+V")) tab.editor.Paste();
        if (MenuItemEx(ICO_CLOSE, "Delete", "Del", tab.editor.HasSelection())) tab.editor.Delete();
        ImGui::Separator();
        if (MenuItemEx(ICO_FILE, "Select All", "Ctrl+A")) tab.editor.SelectAll();
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(3);
    ImGui::EndChild(); ImGui::PopStyleColor();

    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_SURFACE);
    ImGui::BeginChild("##minimap", {minimapWidth, height}, false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 mStart = ImGui::GetCursorScreenPos();

    const float miniLineH = 2.5f;
    auto lines = tab.editor.GetTextLines();
    int total = (int)lines.size();

    if (ImGui::IsWindowHovered() && ImGui::IsMouseDown(0)) {
        float my = ImGui::GetMousePos().y - mStart.y;
        float ratio = my / (total * miniLineH);
        state.editorScrollToRatio = std::clamp(ratio, 0.0f, 1.0f);
    }

    for (int i = 0; i < total; ++i) {
        float y = mStart.y + i * miniLineH;
        if (y > mStart.y + height) break;

        const auto& line = lines[i];
        if (line.empty()) continue;

        int indent = 0;
        while (indent < (int)line.size() && (line[indent] == ' ' || line[indent] == '\t')) indent++;

        float xOffset = 4.0f + indent * 1.5f;

        float curX = xOffset;
        for (size_t c = indent; c < line.size(); ++c) {
            if (isspace(line[c])) { curX += 1.5f; continue; }

            ImU32 col = T::U32(T::TEXT_DIM);
            if (line.compare(c, 4, "void") == 0 || line.compare(c, 3, "int") == 0 || line.compare(c, 5, "class") == 0 || line.compare(c, 6, "return") == 0) {
                col = T::U32(T::ACCENT);
            } else if (line.find("//") == c) {
                col = T::U32(T::GREEN);
                dl->AddRectFilled({mStart.x + curX, y}, {mStart.x + minimapWidth - 4.0f, y + 1.2f}, col);
                break;
            } else if (ispunct(line[c])) {
                col = T::U32(T::TEXT_MUTED);
            }

            dl->AddRectFilled({mStart.x + curX, y}, {mStart.x + curX + 1.5f, y + 1.2f}, col);
            curX += 1.5f;
            if (curX > minimapWidth - 4.0f) break;
        }
    }

    float visibleLines = height / 15.0f;
    float scrollY = 0;

    ImGui::EndChild();
    ImGui::PopStyleColor();

    DrawEditorSearchOverlay(state, width);
}