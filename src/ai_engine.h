#pragma once
#include "ide.h"
#include <string>
#include <vector>

namespace AI {

struct ModelInfo {
    std::string name;
    std::string api_id;
    std::string provider;
};

const std::vector<ModelInfo> AVAILABLE_MODELS = {
    {"Qwen 3 Coder", "qwen/qwen3-coder-next", "openrouter"},
    {"Gemini-1.5-Pro", "google/gemini-pro-1.5", "openrouter"},
    {"Gemini-1.5-Flash", "google/gemini-flash-1.5", "openrouter"},
    {"Gemini-3-Flash-Preview", "gemini-3-flash-preview", "google"},
    {"Claude 4 Sonnet", "claude-sonnet-4-20250514", "anthropic"},
    {"Claude 3 Opus", "claude-3-opus-20240229", "anthropic"}
};

void SendRequestAsync(AppState& state, const std::string& userPrompt);

void AIThreadWorker(AppState& state, std::string userPrompt, std::string contextCode, std::string selectedCode, std::string fileName, ModelInfo model);

}