#include "utils.h"
#include <windows.h>
#include <shlobj.h>
#include <commdlg.h>
#include <shellapi.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <regex>
#include <thread>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <array>

std::string OpenFolderDialog() {
    IFileOpenDialog* pFileOpen;
    HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&pFileOpen));
    if (SUCCEEDED(hr)) {
        DWORD dwOptions;
        pFileOpen->GetOptions(&dwOptions);
        pFileOpen->SetOptions(dwOptions | FOS_PICKFOLDERS);
        if (SUCCEEDED(pFileOpen->Show(NULL))) {
            IShellItem* pItem;
            if (SUCCEEDED(pFileOpen->GetResult(&pItem))) {
                PWSTR pszFilePath;
                if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath))) {
                    std::wstring ws(pszFilePath);
                    CoTaskMemFree(pszFilePath);
                    pItem->Release(); pFileOpen->Release();
                    return std::string(ws.begin(), ws.end());
                }
                pItem->Release();
            }
        }
        pFileOpen->Release();
    }
    return "";
}

std::string OpenFileDialog() {
    OPENFILENAMEA ofn;
    char szFile[260] = { 0 };
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = "All Files\0*.*\0C++ Files\0*.cpp;*.h\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&ofn)) return std::string(szFile);
    return "";
}

std::pair<const char*, ImVec4> GetFileVisuals(const fs::path& p) {
    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    if (ext == ".cpp" || ext == ".h" || ext == ".hpp" || ext == ".cc") return { ICO_CODE, T::BLUE };
    if (ext == ".py") return { ICO_CODE, T::YELLOW };
    if (ext == ".json" || ext == ".yaml" || ext == ".yml") return { ICO_CODE, T::ORANGE };
    if (ext == ".md" || ext == ".txt") return { ICO_FILE, T::TEXT_DIM };
    if (ext == ".lua") return { ICO_CODE, T::PURPLE };
    return { ICO_FILE, T::TEXT_DIM };
}

void OpenTab(AppState& state, const fs::path& path) {
    for (int i = 0; i < (int)state.tabs.size(); i++) {
        if (fs::path(state.tabs[i].path) == path) { state.activeTab = i; return; }
    }
    std::ifstream f(path);
    if (!f.is_open()) return;
    std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    FileTab tab;
    tab.path = path.string();
    tab.name = path.filename().string();
    tab.editor.SetText(content);
    tab.editor.SetShowWhitespaces(false);

    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == ".cpp" || ext == ".h" || ext == ".hpp" || ext == ".cxx")
        tab.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::CPlusPlus());
    else if (ext == ".c")
        tab.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::C());
    else if (ext == ".lua")
        tab.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::Lua());
    else if (ext == ".sql")
        tab.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::SQL());
    else if (ext == ".hlsl")
        tab.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::HLSL());
    else if (ext == ".glsl" || ext == ".vert" || ext == ".frag")
        tab.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::GLSL());

    RefreshEditorPalette(tab.editor);
    state.tabs.push_back(tab);
    state.activeTab = (int)state.tabs.size() - 1;
    ScanFileForProblems(state, path);
}

bool SaveActiveTab(AppState& state) {
    if (state.activeTab < 0 || state.activeTab >= (int)state.tabs.size()) return false;
    auto& tab = state.tabs[state.activeTab];
    std::ofstream f(tab.path);
    if (!f.is_open()) return false;
    f << tab.editor.GetText();
    tab.modified = false;
    ScanFileForProblems(state, tab.path);
    return true;
}

void RefreshEditorPalette(TextEditor& ed) {
    auto p = TextEditor::GetDarkPalette();
    p[(int)TextEditor::PaletteIndex::Background] = T::U32(T::BG_BASE);
    p[(int)TextEditor::PaletteIndex::Cursor]     = T::U32(T::ACCENT);
    p[(int)TextEditor::PaletteIndex::Selection]  = T::U32(T::BG_SELECTION);
    ed.SetPalette(p);
}

size_t find_insensitive(const std::string& haystack, const std::string& needle, bool matchCase) {
    if (matchCase) return haystack.find(needle);
    auto it = std::search(haystack.begin(), haystack.end(), needle.begin(), needle.end(), [](char a, char b) {
        return std::tolower(a) == std::tolower(b);
    });
    return (it != haystack.end()) ? std::distance(haystack.begin(), it) : std::string::npos;
}

void DetectProblemsFromLog(AppState& state, const std::string& log) {
    std::lock_guard<std::mutex> lock(state.problemsMutex);

    static std::regex errRegex(R"((.+?)[\(:]([0-9]+)[\):]\s*(error|warning):\s*(.*))", std::regex::icase);
    std::smatch match;
    std::string line;
    std::stringstream ss(log);
    while (std::getline(ss, line)) {
        if (std::regex_search(line, match, errRegex)) {
            Problem p;
            p.path    = match[1].str();
            p.line    = std::stoi(match[2].str());
            p.isError = (match[3].str() == "error" || match[3].str() == "Error");
            p.message = match[4].str();
            state.problems.push_back(p);
        }
    }
}

void ScanFileForProblems(AppState& state, const fs::path& path) {
    std::lock_guard<std::mutex> lock(state.problemsMutex);

    state.problems.erase(std::remove_if(state.problems.begin(), state.problems.end(), [&](const Problem& p) {
        return p.path == path;
    }), state.problems.end());

    std::ifstream f(path);
    if (!f.is_open()) return;
    std::string line;
    int lineNum = 0;
    while (std::getline(f, line)) {
        lineNum++;

        if (line.find("int ") != std::string::npos && line.find(";") == std::string::npos && line.find("(") == std::string::npos) {
            state.problems.push_back({path, lineNum, "Expected ';' after declaration", true});
        }

        if (line.find("TODO") != std::string::npos) {
            state.problems.push_back({path, lineNum, line.substr(line.find("TODO")), false});
        }
    }
}

std::string ExecuteCommand(const std::string& cmd) { return ""; }
void RefreshGitStatus(AppState& state) {}
void GitCommit(AppState& state, const std::string& msg) {}

#include <nlohmann/json.hpp>

using json = nlohmann::json;

void LoadRecents(AppState& state) {
    try {
        std::ifstream f("recents.json");
        if (!f.is_open()) return;
        json j;
        f >> j;
        state.recentProjects = j.get<std::vector<std::string>>();

        state.recentProjects.erase(std::remove_if(state.recentProjects.begin(), state.recentProjects.end(), [](const std::string& p) {
            return !fs::exists(p);
        }), state.recentProjects.end());
    } catch (...) {}
}

void SaveRecents(const AppState& state) {
    try {
        json j = state.recentProjects;
        std::ofstream f("recents.json");
        f << j.dump(4);
    } catch (...) {}
}

void AddRecentProject(AppState& state, const std::string& path) {
    if (path.empty()) return;

    state.recentProjects.erase(std::remove(state.recentProjects.begin(), state.recentProjects.end(), path), state.recentProjects.end());

    state.recentProjects.insert(state.recentProjects.begin(), path);

    if (state.recentProjects.size() > 10) {
        state.recentProjects.resize(10);
    }

    SaveRecents(state);
}

bool RenameFile(const fs::path& oldPath, const std::string& newName) {
    try { fs::rename(oldPath, oldPath.parent_path() / newName); return true; } catch (...) { return false; }
}
bool DeleteFile(const fs::path& path) {
    try { if (fs::is_directory(path)) fs::remove_all(path); else fs::remove(path); return true; } catch (...) { return false; }
}
bool CreateNewFile(const fs::path& parent, const std::string& name) {
    try { std::ofstream f(parent / name); return true; } catch (...) { return false; }
}
bool CreateNewFolder(const fs::path& parent, const std::string& name) {
    try { return fs::create_directory(parent / name); } catch (...) { return false; }
}

#include <GL/glew.h>
#define STB_IMAGE_IMPLEMENTATION
#include "ui/stb_image.h"

bool LoadTextureFromFile(const char* filename, ImTextureID* out_texture, int* out_width, int* out_height) {

    int width, height, channels;
    unsigned char* data = stbi_load(filename, &width, &height, &channels, 4);
    if (!data) return false;

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

#if defined(GL_UNPACK_ROW_LENGTH) && !defined(__EMSCRIPTEN__)
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
#endif
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    stbi_image_free(data);

    *out_texture = static_cast<ImTextureID>(static_cast<uintptr_t>(tex));
    *out_width = width;
    *out_height = height;

    return true;
}

void OpenURL(const std::string& url) {
    ShellExecuteA(NULL, "open", url.c_str(), NULL, NULL, SW_SHOWNORMAL);
}

void UpdateProjectCache(AppState& state) {
    state.projectFileCache.clear();
    if (state.projectRoot.empty() || !fs::exists(state.projectRoot)) return;
    try {
        for (const auto& entry : fs::recursive_directory_iterator(state.projectRoot)) {
            if (entry.is_regular_file()) {
                std::string p = entry.path().string();
                if (p.find(".git") != std::string::npos || p.find("build") != std::string::npos ||
                    p.find(".vs") != std::string::npos || p.find("node_modules") != std::string::npos) continue;
                state.projectFileCache.push_back(p);
            }
        }
    } catch (...) {}
}

void StartAsyncBuild(AppState& state) {
    if (state.isBuilding) return;
    if (state.projectRoot.empty()) {
        state.logLines.push_back("[Build] No project opened.");
        return;
    }

    state.isBuilding = true;
    state.buildStatus = "Building...";
    state.buildProgress = 0.1f;
    state.showConsole = true;

    std::thread buildThread([&state]() {
        try {
            std::string root = state.projectRoot.string();
            std::string buildCmd = "";

            bool isCMake = fs::exists(state.projectRoot / "CMakeLists.txt");

            char buffer[512];
            std::string vsPath = "";
            FILE* pipe = _popen("\"C:\\Program Files (x86)\\Microsoft Visual Studio\\Installer\\vswhere.exe\" -latest -property installationPath", "r");
            if (pipe) {
                if (fgets(buffer, sizeof(buffer), pipe) != NULL) vsPath = buffer;
                vsPath.erase(vsPath.find_last_not_of(" \n\r\t") + 1);
                _pclose(pipe);
            }

            if (isCMake) {
                state.logLines.push_back("[Build] CMake project detected.");

                if (!fs::exists(state.projectRoot / "build")) {
                    state.logLines.push_back("[Build] Configuring CMake...");
                    std::string configCmd = "cmake -B \"" + root + "/build\" -S \"" + root + "\"";
                    system(configCmd.c_str());
                }
                buildCmd = "cmake --build \"" + root + "/build\" --config Debug";
            } else {
                state.logLines.push_back("[Build] Checking for Visual Studio Solution...");

                std::string slnPath = "";
                for (const auto& entry : fs::directory_iterator(state.projectRoot)) {
                    if (entry.path().extension() == ".sln") {
                        slnPath = entry.path().string();
                        break;
                    }
                }

                if (!slnPath.empty()) {
                    std::string msbuild = vsPath + "\\MSBuild\\Current\\Bin\\MSBuild.exe";
                    buildCmd = "\"" + msbuild + "\" \"" + slnPath + "\" /p:Configuration=Debug";
                }
            }

            if (buildCmd.empty()) {
                state.logLines.push_back("[Build] Error: Could not determine build system.");
                state.isBuilding = false;
                return;
            }

            state.logLines.push_back("[Build] Starting: " + buildCmd);

            FILE* buildPipe = _popen(buildCmd.c_str(), "r");
            if (!buildPipe) {
                state.logLines.push_back("[Build] Error: Failed to start process.");
                state.isBuilding = false;
                return;
            }

            while (fgets(buffer, sizeof(buffer), buildPipe) != NULL) {
                std::string line = buffer;
                state.logLines.push_back(line);
                if (state.logLines.size() > 1000) state.logLines.erase(state.logLines.begin());
            }

            int result = _pclose(buildPipe);
            if (result == 0) {
                state.logLines.push_back("[Build] COMPLETED SUCCESSFULLY! 🚀");
                state.buildStatus = "Success";
                state.buildProgress = 1.0f;
            } else {
                state.logLines.push_back("[Build] FAILED with exit code " + std::to_string(result));
                state.buildStatus = "Failed";
            }
        } catch (const std::exception& e) {
            state.logLines.push_back(std::string("[Build] Exception: ") + e.what());
        }
        state.isBuilding = false;
    });

    buildThread.detach();
}

void PushNavPoint(AppState& state, const std::string& path, int line) {
    if (!state.navHistory.empty() &&
        state.navHistory[state.navHistoryIndex].path == path &&
        std::abs(state.navHistory[state.navHistoryIndex].line - line) < 5) return;

    if (state.navHistoryIndex < (int)state.navHistory.size() - 1) {
        state.navHistory.erase(state.navHistory.begin() + state.navHistoryIndex + 1, state.navHistory.end());
    }

    state.navHistory.push_back({path, line});
    state.navHistoryIndex = (int)state.navHistory.size() - 1;
    if (state.navHistory.size() > 50) {
        state.navHistory.erase(state.navHistory.begin());
        state.navHistoryIndex--;
    }
}

std::vector<CodeSymbol> GetSymbolsInCurrentFile(AppState& state) {
    std::vector<CodeSymbol> syms;
    if (state.activeTab < 0 || state.tabs.empty()) return syms;

    auto& ed = state.tabs[state.activeTab].editor;
    std::string text = ed.GetText();
    std::string ext = fs::path(state.tabs[state.activeTab].path).extension().string();

    std::regex re;
    if (ext == ".lua") re = std::regex(R"(function\s+([a-zA-Z_0-9:]+)\s*\()");
    else re = std::regex(R"((?:void|int|float|bool|auto|std::string)\s+([a-zA-Z_0-9:]+)\s*\()");

    auto words_begin = std::sregex_iterator(text.begin(), text.end(), re);
    auto words_end = std::sregex_iterator();

    for (std::sregex_iterator i = words_begin; i != words_end; ++i) {
        std::smatch match = *i;
        CodeSymbol s;
        s.name = match[1].str();
        s.type = "Function";

        size_t pos = match.position();
        int line = 1;
        for (size_t k = 0; k < pos; k++) if (text[k] == '\n') line++;
        s.line = line;

        syms.push_back(s);
        if (syms.size() > 100) break;
    }
    return syms;
}