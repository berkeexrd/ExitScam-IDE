#pragma once
#include "ide.h"
#include "design.h"
#include <string>
#include <filesystem>
#include <utility>

namespace fs = std::filesystem;

std::string OpenFolderDialog();
std::string OpenFileDialog();

std::pair<const char*, ImVec4> GetFileVisuals(const fs::path& p);

void OpenTab(AppState& state, const fs::path& path);

bool SaveActiveTab(AppState& state);

void RefreshEditorPalette(TextEditor& ed);

size_t find_insensitive(const std::string& haystack, const std::string& needle, bool matchCase);

std::string ExecuteCommand(const std::string& cmd);
void RefreshGitStatus(AppState& state);
void GitCommit(AppState& state, const std::string& msg);

bool RenameFile(const fs::path& oldPath, const std::string& newName);
bool DeleteFile(const fs::path& path);
bool CreateNewFile(const fs::path& parent, const std::string& name);
void UpdateProjectCache(AppState& state);
void OpenURL(const std::string& url);
bool CreateNewFolder(const fs::path& parent, const std::string& name);

void StartAsyncBuild(AppState& state);

void PushNavPoint(AppState& state, const std::string& path, int line);
struct CodeSymbol { std::string name; int line; std::string type; };
std::vector<CodeSymbol> GetSymbolsInCurrentFile(AppState& state);

void DetectProblemsFromLog(AppState& state, const std::string& log);
void ScanFileForProblems(AppState& state, const fs::path& path);

void LoadRecents(AppState& state);
void SaveRecents(const AppState& state);
void AddRecentProject(AppState& state, const std::string& path);

void OpenURL(const std::string& url);

bool LoadTextureFromFile(const char* filename, ImTextureID* out_texture, int* out_width, int* out_height);