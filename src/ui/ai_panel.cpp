#include "ai_panel.h"
#include "../design.h"
#include "../ai_engine.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <cstring>
#include <algorithm>

void DrawAIPanel(AppState& state, float height) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    float  wW     = ImGui::GetWindowWidth();

    const float HEADER_H = 36.0f;
    ImVec2 hp = ImGui::GetCursorScreenPos();
    dl->AddRectFilled(hp, {hp.x + wW, hp.y + HEADER_H}, T::U32(T::BG_SURFACE));
    dl->AddLine({hp.x, hp.y + HEADER_H - 1}, {hp.x + wW, hp.y + HEADER_H - 1}, T::U32(T::SEP));

    float iy = hp.y + (HEADER_H - ImGui::GetTextLineHeight()) * 0.5f;
    if (wW > 180.0f) {
        dl->AddText({hp.x + 10, iy}, T::U32(T::TEXT_DIM), "AI ASSISTANT");
    }

    float comboW = std::clamp(wW * 0.4f, 80.0f, 160.0f);
    ImGui::SetCursorPos({wW - comboW - 40, (HEADER_H - 24.0f) * 0.5f});

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {4, 3});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {8, 4});
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, T::BG_HOVER);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, T::BG_SELECTION);

    ImGui::SetNextItemWidth(comboW);
    if (ImGui::BeginCombo("##modelSel", AI::AVAILABLE_MODELS[state.aiModelIndex].name.c_str(), ImGuiComboFlags_NoArrowButton)) {
        for (int i = 0; i < (int)AI::AVAILABLE_MODELS.size(); i++) {
            bool sel = (state.aiModelIndex == i);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {8, 8});
            if (ImGui::Selectable(AI::AVAILABLE_MODELS[i].name.c_str(), sel)) state.aiModelIndex = i;
            if (sel) ImGui::SetItemDefaultFocus();
            ImGui::PopStyleVar();
        }
        ImGui::EndCombo();
    }
    ImGui::PopStyleColor(2);

    ImGui::SameLine(0, 8);
    ImGui::PushStyleColor(ImGuiCol_Button, {0,0,0,0});
    if (ImGui::Button(ICO_GEAR)) state.showAiSettings = true;
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);

    ImGui::Dummy({wW, HEADER_H});

    if (state.showAiSettings) ImGui::OpenPopup("AI Settings");
    ImGui::SetNextWindowSize({380, 0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {20, 20});
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, T::BG_POPUP);

    if (ImGui::BeginPopupModal("AI Settings", &state.showAiSettings, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoScrollbar)) {
        ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0]);
        ImGui::TextColored(T::ACCENT, ICO_SPARKLES " CONFIGURE AI ENGINE");
        ImGui::Separator();
        ImGui::Dummy({0, 10});

        ImGui::TextDisabled("API keys are stored locally and encrypted in memory.");
        ImGui::Dummy({0, 15});

        ImGui::TextUnformatted("OpenRouter Key");
        ImGui::PushStyleColor(ImGuiCol_FrameBg, T::BG_SURFACE);
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##orkey", state.openRouterKey, sizeof(state.openRouterKey), ImGuiInputTextFlags_Password);
        ImGui::PopStyleColor();

        ImGui::Dummy({0, 10});

        ImGui::TextUnformatted("Gemini Key (Google)");
        ImGui::PushStyleColor(ImGuiCol_FrameBg, T::BG_SURFACE);
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##gemkey", state.geminiKey, sizeof(state.geminiKey), ImGuiInputTextFlags_Password);
        ImGui::PopStyleColor();

        ImGui::Dummy({0, 10});

        ImGui::TextUnformatted("Anthropic Key (Claude)");
        ImGui::PushStyleColor(ImGuiCol_FrameBg, T::BG_SURFACE);
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##anthkey", state.anthropicKey, sizeof(state.anthropicKey), ImGuiInputTextFlags_Password);
        ImGui::PopStyleColor();

        ImGui::Dummy({0, 25});

        ImGui::PushStyleColor(ImGuiCol_Button, T::ACCENT);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {T::ACCENT.x * 1.1f, T::ACCENT.y * 1.1f, T::ACCENT.z * 1.1f, 1.0f});
        if (ImGui::Button("SAVE CHANGES", {-1, 40})) state.showAiSettings = false;
        ImGui::PopStyleColor(2);

        ImGui::PopFont();
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);

    const float INPUT_AREA_H = 80.0f;
    const float chatH   = height - HEADER_H - INPUT_AREA_H - 12.0f;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_BASE);
    ImGui::BeginChild("##aiChat", {wW, chatH}, false);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {8, 12});

    if (state.aiChat.empty()) {
        float ph = chatH * 0.25f;
        ImGui::SetCursorPosY(ph);

        if (state.logoTexture) {
            float displayH = 200.0f;
            float displayW = (state.logoSize.y > 0) ? (state.logoSize.x * (displayH / state.logoSize.y)) : 200.0f;
            ImGui::SetCursorPosX((wW - displayW) * 0.5f);

            ImGui::Image(state.logoTexture, ImVec2(displayW, displayH));
            ImGui::Dummy(ImVec2(0, 20));
        }

        const char* hint = "Ask AI about your code...";
        float hw = ImGui::CalcTextSize(hint).x;
        ImGui::SetCursorPosX((wW - hw) * 0.5f);
        ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_MUTED);
        ImGui::TextUnformatted(hint);
        ImGui::PopStyleColor();
    }

    {
        std::lock_guard<std::mutex> lock(state.aiChatMutex);
        for (int i = 0; i < (int)state.aiChat.size(); i++) {
            const auto& msg = state.aiChat[i];

            if (msg.user) {

                float maxW = wW * 0.85f;
                ImVec2 textSize = ImGui::CalcTextSize(msg.text.c_str(), nullptr, false, maxW - 24.0f);
                float bubbleW = textSize.x + 24.0f;
                float bubbleH = textSize.y + 16.0f;

                ImVec2 p = ImGui::GetCursorScreenPos();
                float startX = hp.x + wW - bubbleW - 12.0f;

                dl->AddRectFilled({startX, p.y}, {startX + bubbleW, p.y + bubbleH}, T::U32(T::BG_SELECTION), 8.0f);

                ImGui::SetCursorScreenPos({startX + 12.0f, p.y + 8.0f});
                ImGui::PushTextWrapPos(startX + bubbleW - 12.0f);
                ImGui::TextUnformatted(msg.text.c_str());
                ImGui::PopTextWrapPos();

                ImGui::SetCursorScreenPos({hp.x, p.y + bubbleH + 8.0f});
            } else {

                ImGui::SetCursorPosX(8);
                ImGui::PushStyleColor(ImGuiCol_Text, T::ACCENT);
                ImGui::TextUnformatted(ICO_BRAIN);
                ImGui::PopStyleColor();

                ImGui::SameLine(34.0f);
                ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
                ImGui::PushTextWrapPos(wW - 12.0f);
                ImGui::TextWrapped("%s", msg.text.c_str());
                ImGui::PopTextWrapPos();
                ImGui::PopStyleColor();

                ImGui::Dummy({0, 6.0f});
            }
        }
    }

    if (state.aiIsThinking) {
        ImGui::SetCursorPosX(34);
        ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT_DIM);
        ImGui::Text("AI is typing...");
        ImGui::SameLine();
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 36);
        if (ImGui::Button(ICO_CLOSE "##stop", {24, 24})) {
            state.aiAbortRequest = true;
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Stop generating");
        ImGui::PopStyleColor();
    }

    static int lastChatSize = 0;
    bool newMsg = ((int)state.aiChat.size() > lastChatSize) || state.aiIsThinking;
    if (newMsg) {
        ImGui::SetScrollHereY(1.0f);
        if (!state.aiIsThinking) lastChatSize = (int)state.aiChat.size();
    }

    ImGui::PopStyleVar();
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImVec2 divPos = ImGui::GetCursorScreenPos();
    dl->AddLine(divPos, {divPos.x + wW, divPos.y}, T::U32(T::SEP));
    ImGui::Dummy({0, 6});

    ImGui::SetCursorPosX(8);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, T::BG_SURFACE);
    ImGui::PushStyleColor(ImGuiCol_Text, T::TEXT);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {8, 8});

    ImGui::SetNextItemWidth(wW - 16.0f);
    bool enterPressed = ImGui::InputTextMultiline("##aiIn", state.aiInput, sizeof(state.aiInput),
                                           {wW - 16.0f, 50.0f},
                                           ImGuiInputTextFlags_CtrlEnterForNewLine);

    bool isEnter = ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter);
    bool isCtrl = ImGui::GetIO().KeyCtrl;
    bool shouldSend = false;
    if (ImGui::IsItemFocused() && isEnter) {
        if (!isCtrl) {

            shouldSend = true;
        }
    }

    ImGui::SetCursorPos({wW - 35, height - 35});
    if (ImGui::Button(ICO_PLAY, {25, 25})) shouldSend = true;

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);

    if (shouldSend && state.aiInput[0] && !state.aiIsThinking) {
        state.aiChat.push_back({true, state.aiInput});
        AI::SendRequestAsync(state, state.aiInput);
        memset(state.aiInput, 0, sizeof(state.aiInput));
        ImGui::SetKeyboardFocusHere(-1);
    }
}