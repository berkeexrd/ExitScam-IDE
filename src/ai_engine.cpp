#include "ai_engine.h"
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <sstream>

using json = nlohmann::json;

namespace AI {

struct StreamContext {
    AppState* state;
    bool isGoogle;
    bool isAnthropic;
    std::string buffer;
};

static size_t WriteCallback(void* ptr, size_t size, size_t nmemb, StreamContext* ctx) {
    size_t total = size * nmemb;
    std::string chunk((char*)ptr, total);
    ctx->buffer += chunk;

    size_t pos;
    while ((pos = ctx->buffer.find('\n')) != std::string::npos) {
        std::string line = ctx->buffer.substr(0, pos);
        ctx->buffer.erase(0, pos + 1);

        if (line.empty()) continue;

        std::string data;
        if (line.substr(0, 6) == "data: ") {
            data = line.substr(6);
            if (data == "[DONE]") break;
        } else if (ctx->isGoogle) {

            data = line;
        } else {
            continue;
        }

        try {
            auto j = json::parse(data);
            std::string token = "";

            if (ctx->isAnthropic) {
                if (j.contains("type") && j["type"] == "content_block_delta") {
                    token = j["delta"]["text"];
                }
            } else if (ctx->isGoogle) {
                if (j.contains("candidates") && !j["candidates"].empty()) {
                    token = j["candidates"][0]["content"]["parts"][0]["text"];
                }
            } else {
                if (j.contains("choices") && !j["choices"].empty()) {
                    auto& choice = j["choices"][0];
                    if (choice.contains("delta") && choice["delta"].contains("content")) {
                        token = choice["delta"]["content"];
                    }
                }
            }

            if (!token.empty()) {
                std::lock_guard<std::mutex> lock(ctx->state->aiChatMutex);
                if (!ctx->state->aiChat.empty()) {
                    ctx->state->aiChat.back().text += token;
                }
            }
        } catch (...) {}
    }
    return total;
}

static int ProgressCallback(void* clientp, curl_off_t dltotal, curl_off_t dlnow, curl_off_t ultotal, curl_off_t ulnow) {
    AppState* state = static_cast<AppState*>(clientp);
    if (state->aiAbortRequest) return 1;
    return 0;
}

void SendRequestAsync(AppState& state, const std::string& userPrompt) {
    if (state.aiIsThinking) return;

    std::string contextCode = "";
    std::string selectedCode = "";
    std::string fileName = "none";
    if (state.activeTab >= 0 && state.activeTab < (int)state.tabs.size()) {
        auto& ed = state.tabs[state.activeTab].editor;
        contextCode = ed.GetText();
        selectedCode = ed.GetSelectedText();
        fileName = state.tabs[state.activeTab].name;
    }

    state.aiIsThinking = true;
    state.aiAbortRequest = false;
    state.aiStreamingResponse = "";

    {
        std::lock_guard<std::mutex> lock(state.aiChatMutex);
        state.aiChat.push_back({false, ""});
    }

    int idx = std::clamp(state.aiModelIndex, 0, (int)AVAILABLE_MODELS.size() - 1);
    ModelInfo model = AVAILABLE_MODELS[idx];

    std::thread([&state, userPrompt, contextCode, selectedCode, fileName, model]() {
        AIThreadWorker(state, userPrompt, contextCode, selectedCode, fileName, model);
    }).detach();
}

void AIThreadWorker(AppState& state, std::string userPrompt, std::string contextCode, std::string selectedCode, std::string fileName, ModelInfo model) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        state.aiIsThinking = false;
        return;
    }

    bool isGoogle = (model.provider == "google");
    bool isAnthropic = (model.provider == "anthropic");
    std::string apiKey = isGoogle ? state.geminiKey : (isAnthropic ? state.anthropicKey : state.openRouterKey);

    if (apiKey.empty()) {
        std::lock_guard<std::mutex> lock(state.aiChatMutex);
        std::string providerName = isGoogle ? "Gemini" : (isAnthropic ? "Anthropic" : "OpenRouter");
        if (!state.aiChat.empty()) state.aiChat.back().text = "Error: Key missing. Check " + providerName + " settings!";
        state.aiIsThinking = false;
        curl_easy_cleanup(curl);
        return;
    }

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    if (isGoogle) {
        headers = curl_slist_append(headers, ("x-goog-api-key: " + apiKey).c_str());
    } else if (isAnthropic) {
        headers = curl_slist_append(headers, ("x-api-key: " + apiKey).c_str());
        headers = curl_slist_append(headers, "anthropic-version: 2023-06-01");
    } else {
        headers = curl_slist_append(headers, ("Authorization: Bearer " + apiKey).c_str());
        headers = curl_slist_append(headers, "HTTP-Referer: https://modern-ai-ide.local");
        headers = curl_slist_append(headers, "X-Title: ExitScam IDE");
    }

    std::string contextBanner = "Editing '" + fileName + "'.\n";
    if (!selectedCode.empty()) {
        contextBanner += "--- SELECTED CODE ---\n" + selectedCode + "\n---------------------\n";
    } else if (!contextCode.empty()) {
        contextBanner += "--- FILE CONTENT ---\n" + contextCode + "\n--------------------\n";
    }
    std::string fullPrompt = "System: Prof coding assistant. Use Markdown.\n" + contextBanner + "User: " + userPrompt;

    json payload;
    payload["stream"] = true;

    if (isGoogle) {
        json part = {{"text", fullPrompt}};
        payload["contents"] = {{{"parts", {part}}}};
    } else if (isAnthropic) {
        payload["model"] = model.api_id;
        payload["max_tokens"] = 2048;
        payload["messages"] = {{{"role", "user"}, {"content", fullPrompt}}};
    } else {
        json sys = {{"role", "system"}, {"content", "Professional coding assistant."}};
        json usr = {{"role", "user"}, {"content", contextBanner + userPrompt}};
        payload["model"] = model.api_id;
        payload["messages"] = {sys, usr};
    }

    std::string jsonStr = payload.dump();
    std::string apiUrl = isGoogle ? ("https://generativelanguage.googleapis.com/v1beta/models/" + model.api_id + ":streamGenerateContent") :
                        (isAnthropic ? "https://api.anthropic.com/v1/messages" : "https://openrouter.ai/api/v1/chat/completions");

    StreamContext ctx{&state, isGoogle, isAnthropic, ""};

    curl_easy_setopt(curl, CURLOPT_URL, apiUrl.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonStr.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &ctx);
    curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, ProgressCallback);
    curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &state);
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 60L);

    CURLcode res = curl_easy_perform(curl);

    if (res != CURLE_OK) {
        std::lock_guard<std::mutex> lock(state.aiChatMutex);
        std::string errStr = (res == CURLE_ABORTED_BY_CALLBACK) ? "Generation stopped by user." : ("Network Error: " + std::string(curl_easy_strerror(res)));
        if (!state.aiChat.empty()) state.aiChat.back().text += "\n[" + errStr + "]";
    }

    state.aiIsThinking = false;
    state.aiAbortRequest = false;
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
}

}
