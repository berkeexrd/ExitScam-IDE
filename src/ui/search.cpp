#include "search.h"
#include "../design.h"
#include "../utils.h"
#include "imgui.h"
#include <fstream>
#include <algorithm>
#include <string>

namespace {

void SearchThreadFunc(AppState* state, std::string needle, int cancelToken, fs::path root, bool matchCase) {
    try {
        for (const auto& entry : fs::recursive_directory_iterator(root)) {
            if (state->searchCancelToken != cancelToken) return;
            if (!entry.is_regular_file()) continue;

            auto ext = entry.path().extension().string();
            if (ext == ".exe" || ext == ".obj" || ext == ".lib" || ext == ".dll" || ext == ".pdb" || ext == ".bin") continue;

            std::ifstream file(entry.path());
            if (!file.is_open()) continue;

            std::string line;
            int lineNum = 1;
            std::vector<SearchResult> batch;

            while (std::getline(file, line)) {
                if (lineNum % 500 == 0 && state->searchCancelToken != cancelToken) return;

                size_t pos = find_insensitive(line, needle, matchCase);
                if (pos != std::string::npos) {
                    SearchResult res;
                    res.path     = entry.path().string();
                    res.fileName = entry.path().filename().string();
                    res.line     = lineNum;
                    size_t first = line.find_first_not_of(" \t");
                    res.text     = (first != std::string::npos) ? line.substr(first) : line;

                    batch.push_back(res);

                    if (batch.size() >= 5) {
                        std::lock_guard<std::mutex> lock(state->searchMutex);
                        if (state->searchCancelToken != cancelToken) return;
                        state->searchResults.insert(state->searchResults.end(), batch.begin(), batch.end());
                        batch.clear();
                        if (state->searchResults.size() > 1000) break;
                    }
                }
                lineNum++;
            }
            if (!batch.empty()) {
                std::lock_guard<std::mutex> lock(state->searchMutex);
                if (state->searchCancelToken == cancelToken) {
                    state->searchResults.insert(state->searchResults.end(), batch.begin(), batch.end());
                }
            }
            if (state->searchResults.size() > 1000) break;
        }
    } catch (...) {}
    if (state->searchCancelToken == cancelToken) {
        state->searchInProgress = false;
    }
}

}

void PerformSearchAsync(AppState& state) {
    {
        std::lock_guard<std::mutex> lock(state.searchMutex);
        state.searchResults.clear();
    }
    if (!state.projectOpen || strlen(state.searchQuery) < 2) {
        state.searchInProgress = false;
        return;
    }
    state.searchInProgress = true;
    int token = ++state.searchCancelToken;
    std::string needle(state.searchQuery);
    fs::path root = state.projectRoot;
    bool matchCase = state.searchMatchCase;
    std::thread t(SearchThreadFunc, &state, needle, token, root, matchCase);
    t.detach();
}

void DrawSearch(AppState& state) {
    float panelW = ImGui::GetWindowWidth();

    ImGui::Dummy({0, 4});
    ImGui::SetCursorPosX(8);
    ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
    ImGui::TextUnformatted("SEARCH");
    ImGui::PopStyleColor();

    ImVec2 sp = ImGui::GetWindowPos();
    float  sy = ImGui::GetCursorScreenPos().y + 2;
    ImGui::GetWindowDrawList()->AddLine({sp.x, sy}, {sp.x + panelW, sy}, T::U32(T::SEP));
    ImGui::Dummy({0, 4});

    ImGui::SetCursorPosX(8);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 2.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, T::BG_SURFACE);

    ImGui::SetNextItemWidth(panelW - 16);
    if (ImGui::InputTextWithHint("##search_in", "Search in files...", state.searchQuery, sizeof(state.searchQuery))) {
        if (strlen(state.searchQuery) >= 3 || strlen(state.searchQuery) == 0) {
            PerformSearchAsync(state);
        }
    }

    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    std::vector<SearchResult> resultsCopy;
    {
        std::lock_guard<std::mutex> lock(state.searchMutex);
        resultsCopy = state.searchResults;
    }

    if (state.searchInProgress) {
        ImGui::Dummy({0, 2});
        ImGui::SetCursorPosX(8);
        ImGui::PushStyleColor(ImGuiCol_Text, T::ACCENT);
        ImGui::Text("%s Found %d results...", ICO_ROBOT, (int)resultsCopy.size());
        ImGui::PopStyleColor();

        float progress = (float)(fmod(ImGui::GetTime() * 1.5, 1.0));
        ImVec2 pMin = ImGui::GetCursorScreenPos();
        pMin.x += 8;
        ImVec2 pMax = { pMin.x + (panelW - 16), pMin.y + 2 };
        ImGui::GetWindowDrawList()->AddRectFilled(pMin, pMax, T::U32(T::BG_HOVER), 1.0f);
        float headW = 40.0f;
        float headX = pMin.x + (panelW - 16 - headW) * progress;
        ImGui::GetWindowDrawList()->AddRectFilled({headX, pMin.y}, {headX + headW, pMax.y}, T::U32(T::ACCENT), 1.0f);
        ImGui::Dummy({0, 6});
    } else if (!resultsCopy.empty()) {
        ImGui::Dummy({0, 2});
        ImGui::SetCursorPosX(10);
        ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
        ImGui::Text("%d results found.", (int)resultsCopy.size());
        ImGui::PopStyleColor();
        ImGui::Dummy({0, 4});
    } else {
        ImGui::Dummy({0, 4});
    }

    ImGui::BeginChild("##search_results", {0, 0}, false);

    if (resultsCopy.empty() && strlen(state.searchQuery) >= 2 && !state.searchInProgress) {
        ImGui::SetCursorPosX(12);
        ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_MUTED);
        ImGui::TextUnformatted("No results found.");
        ImGui::PopStyleColor();
    } else if (resultsCopy.empty() && !state.searchInProgress) {
        ImGui::SetCursorPosX(12);
        ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_MUTED);
        ImGui::TextWrapped("Type and press Enter to search.");
        ImGui::PopStyleColor();
    }

    std::string currentFile = "";
    for (const auto& res : resultsCopy) {
        if (res.path != currentFile) {
            currentFile = res.path;
            auto [ico, col] = GetFileVisuals(res.path);
            ImGui::Spacing();
            ImGui::SetCursorPosX(8);
            ImGui::PushStyleColor(ImGuiCol_Text, col);
            ImGui::Text("%s  %s", ico, res.fileName.c_str());
            ImGui::PopStyleColor();
        }

        std::string label = std::to_string(res.line) + ": " + res.text + "##" + res.path + std::to_string(res.line);
        ImGui::SetCursorPosX(24);
        if (ImGui::Selectable(label.c_str(), false, ImGuiSelectableFlags_SpanAllColumns)) {
            OpenTab(state, res.path);
            if (state.activeTab >= 0 && state.activeTab < (int)state.tabs.size()) {
                state.tabs[state.activeTab].editor.SetCursorPosition({res.line - 1, 0});
            }
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s:%d", res.path.c_str(), res.line);
    }

    ImGui::EndChild();
}