#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shobjidl.h>

#include <string>
#include <vector>
#include <filesystem>
#include <mutex>
#include <atomic>
#include <thread>

#include "imgui.h"
#include "TextEditor.h"

namespace fs = std::filesystem;

struct Problem {
    fs::path    path;
    int         line;
    std::string message;
    bool        isError;
};

struct FileTab {
    std::string path;
    std::string name;
    bool        modified = false;
    TextEditor  editor;
};

struct SearchResult {
    std::string path;
    int         line;
    std::string text;
    std::string fileName;
};

enum SidePanel { SP_EXPLORER = 0, SP_SEARCH, SP_GIT, SP_EXTENSIONS, SP_SETTINGS };

struct EditorSettings {
    float fontSize = 15.0f;
    int   tabSize = 4;
    bool  showLineNumbers = true;
    bool  wordWrap = false;
    bool  autoSave = false;
    float uiScale = 1.0f;
    int   themeIndex = 0;
};

struct EditorSearch {
    bool visible = false;
    bool replaceVisible = false;
    char query[128] = "";
    char replaceQuery[128] = "";
    int  scope = 0;
    int  currentIndex = -1;
    int  totalMatches = 0;
    bool requestFocus = false;
    bool matchCase = false;
};

struct GitChange {
    std::string path;
    char        status = ' ';
    bool        selected = true;
};

struct SourceControlState {
    std::vector<GitChange> changes;
    char                commitMsg[512] = "";
    bool                inProgress = false;
    std::string         branchName = "main";
};

struct AppState {

    fs::path  projectRoot;
    bool      projectOpen = false;

    struct {
        fs::path target;
        char buffer[128] = "";
        bool showRenameModal = false;
        bool showNewFileModal = false;
        bool showNewFolderModal = false;
    } fileOp;

    std::vector<FileTab> tabs;
    int                  activeTab = -1;

    bool      showConsole = false;
    bool                showAI      = false;

    bool                isBuilding  = false;
    float               buildProgress = 0.0f;
    std::string         buildStatus = "";

    struct NavPoint { std::string path; int line; };
    std::vector<NavPoint> navHistory;
    int                 navHistoryIndex = -1;

    bool                showQuickOpen = false;
    bool                quickOpenSymbolMode = false;
    char                quickOpenInput[128] = "";
    int                 quickOpenSelected = 0;
    std::vector<std::string> projectFileCache;

    bool                showGoLine = false;
    char                goLineInput[64] = "";

    bool                showWelcome = true;
    bool      showCloneModal = false;
    SidePanel sideTab     = SP_EXPLORER;

    std::vector<std::string> logLines;
    std::mutex               logMutex;
    char                     consoleInput[256] = {};

    struct Msg { bool user; std::string text; };
    std::vector<Msg> aiChat;
    char             aiInput[512] = {};
    float            aiPanelWidth = 350.0f;

    int              aiModelIndex = 0;
    char             openRouterKey[128] = "";
    char             geminiKey[128] = "";
    char             anthropicKey[128] = "";
    std::string      aiStreamingResponse;
    std::mutex       aiChatMutex;
    std::atomic<bool> aiIsThinking{false};
    std::atomic<bool> aiAbortRequest{false};
    bool             showAiSettings = false;

    char                       searchQuery[128] = {};
    std::vector<SearchResult>  searchResults;
    bool                       searchRecursive  = true;
    bool                       searchMatchCase  = false;

    std::mutex                 searchMutex;
    std::atomic<bool>          searchInProgress{false};
    std::atomic<int>           searchCancelToken{0};

    EditorSearch               editorSearch;

    SourceControlState         git;

    EditorSettings             settings;

    std::vector<Problem>       problems;
    std::mutex                 problemsMutex;

    std::vector<std::string>   recentProjects;

    std::string statusLeft  = "Ready";
    std::string statusRight = "";

    char cloneUrl[512]  = "";
    char clonePath[512] = "";

    float editorScrollToRatio = -1.0f;

    ImTextureID logoTexture = 0;
    ImVec2      logoSize    = {0, 0};
};