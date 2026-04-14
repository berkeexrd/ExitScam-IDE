#ifndef NOMINMAX
#  define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#define GLFW_INCLUDE_NONE

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "ide.h"
#include "terminal_manager.h"
#include "design.h"
#include "theme.h"
#include "utils.h"
#include "ui/title_bar.h"
#include "ui/activity_bar.h"
#include "ui/explorer.h"
#include "ui/search.h"
#include "ui/source_control.h"
#include "ui/tab_editor.h"
#include "ui/console.h"
#include "ui/welcome_screen.h"
#include "ui/ai_panel.h"
#include "ui/status_bar.h"
#include "ui/settings_panel.h"

static void LoadFonts(ImGuiIO& io) {

    ImFont* uiFont = io.Fonts->AddFontFromFileTTF(
        "resources/fonts/Inter/InterVariable.ttf", 15.0f);
    if (!uiFont) io.Fonts->AddFontDefault();

    static const ImWchar FA_RANGES[] = { 0xf000, 0xf8ff, 0 };
    ImFontConfig cfg;
    cfg.MergeMode   = true;
    cfg.PixelSnapH  = true;
    cfg.GlyphOffset = ImVec2(0, 2);
    io.Fonts->AddFontFromFileTTF(
        "resources/fonts/FontAwesome/fontawesome-free-6.5.1-desktop/otfs/"
        "Font Awesome 6 Free-Solid-900.otf",
        13.0f, &cfg, FA_RANGES);

    io.Fonts->AddFontFromFileTTF(
        "resources/fonts/Inter/InterVariable.ttf", 17.0f);

    ImFontConfig cfgLarger;
    cfgLarger.MergeMode = true;
    cfgLarger.PixelSnapH = true;
    cfgLarger.GlyphOffset = ImVec2(0, 2.5f);
    io.Fonts->AddFontFromFileTTF(
        "resources/fonts/FontAwesome/fontawesome-free-6.5.1-desktop/otfs/"
        "Font Awesome 6 Free-Solid-900.otf",
        15.0f, &cfgLarger, FA_RANGES);

    io.Fonts->AddFontFromFileTTF(
        "resources/fonts/JetBrainsMono/fonts/ttf/JetBrainsMono-Regular.ttf", 15.0f);

    io.Fonts->Build();
}

static void HandleGlobalKeys(GLFWwindow* win, AppState& state) {
    ImGuiIO& io = ImGui::GetIO();
    bool ctrl   = io.KeyCtrl;

    if (ctrl && ImGui::IsKeyPressed(ImGuiKey_S, false))
        SaveActiveTab(state);

    if (ctrl && ImGui::IsKeyPressed(ImGuiKey_W, false)) {
        if (state.activeTab >= 0 && !state.tabs.empty()) {
            state.tabs.erase(state.tabs.begin() + state.activeTab);
            if (state.activeTab >= (int)state.tabs.size())
                state.activeTab = (int)state.tabs.size() - 1;
        }
    }

    if (ctrl && ImGui::IsKeyPressed(ImGuiKey_O, false)) {
        std::string fp = OpenFileDialog();
        if (!fp.empty()) OpenTab(state, fp);
    }

    if (ctrl && io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_E, false))
        state.sideTab = SP_EXPLORER;

    if (ctrl && ImGui::IsKeyPressed(ImGuiKey_GraveAccent, false))
        state.showConsole = !state.showConsole;

    if (ctrl && ImGui::IsKeyPressed(ImGuiKey_P, false)) {
        state.showQuickOpen = !state.showQuickOpen;
        if (state.showQuickOpen) {
            state.quickOpenInput[0] = '\0';
            state.quickOpenSelected = 0;
            UpdateProjectCache(state);
        }
    }

    if (ctrl && ImGui::IsKeyPressed(ImGuiKey_G, false)) {
        state.showGoLine = !state.showGoLine;
        if (state.showGoLine) state.goLineInput[0] = '\0';
    }

    if (ImGui::IsKeyPressed(ImGuiKey_F9, false)) {
        if (state.activeTab >= 0 && state.activeTab < (int)state.tabs.size()) {
            auto& ed = state.tabs[state.activeTab].editor;
            int line = ed.GetCursorPosition().mLine;
            auto bps = ed.GetBreakpoints();
            if (bps.count(line + 1)) bps.erase(line + 1);
            else bps.insert(line + 1);
            ed.SetBreakpoints(bps);
        }
    }

    if (ctrl && io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_O, false)) {
        state.showQuickOpen = true;
        state.quickOpenSymbolMode = true;
        state.quickOpenInput[0] = '\0';
        state.quickOpenSelected = 0;
    }

    if (io.KeyAlt && ImGui::IsKeyPressed(ImGuiKey_LeftArrow, false)) {
        if (state.navHistoryIndex > 0) {
            state.navHistoryIndex--;
            auto& p = state.navHistory[state.navHistoryIndex];
            OpenTab(state, p.path);
            state.tabs[state.activeTab].editor.SetCursorPosition({p.line - 1, 0});
        }
    }
    if (io.KeyAlt && ImGui::IsKeyPressed(ImGuiKey_RightArrow, false)) {
        if (state.navHistoryIndex < (int)state.navHistory.size() - 1) {
            state.navHistoryIndex++;
            auto& p = state.navHistory[state.navHistoryIndex];
            OpenTab(state, p.path);
            state.tabs[state.activeTab].editor.SetCursorPosition({p.line - 1, 0});
        }
    }
}

static void DrawQuickOpenModal(AppState& state) {
    if (!state.showQuickOpen) return;

    ImGuiIO& io = ImGui::GetIO();
    float W = io.DisplaySize.x;

    ImGui::SetNextWindowPos(ImVec2(W * 0.5f, 100.0f), ImGuiCond_Always, ImVec2(0.5f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(600.0f, 0.0f));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 12.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, T::U32(T::BG_PANEL));

    if (ImGui::Begin("##quickOpen", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(T::ACCENT, state.quickOpenSymbolMode ? "@ Symbol in Editor" : ICO_SEARCH "  Search Files...");

        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();

        if (ImGui::InputText("##search", state.quickOpenInput, 128)) {
            state.quickOpenSelected = 0;
        }

        std::string needle = state.quickOpenInput;
        std::transform(needle.begin(), needle.end(), needle.begin(), ::tolower);

        if (state.quickOpenSymbolMode) {

            auto symbols = GetSymbolsInCurrentFile(state);
            std::vector<CodeSymbol> filtered;
            for (auto& s : symbols) {
                std::string ln = s.name; std::transform(ln.begin(), ln.end(), ln.begin(), ::tolower);
                if (needle.empty() || ln.find(needle) != std::string::npos) filtered.push_back(s);
            }

            if (!filtered.empty()) {
                ImGui::Dummy(ImVec2(0, 8));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 2));
                for (int i = 0; i < (int)filtered.size(); i++) {
                    bool selected = (i == state.quickOpenSelected);
                    if (selected) ImGui::PushStyleColor(ImGuiCol_Header, T::U32(T::BG_HOVER));
                    else ImGui::PushStyleColor(ImGuiCol_Header, 0);

                    std::string symLabel = "  " ICO_CODE "  " + filtered[i].name + "##sym" + std::to_string(i);
                    if (ImGui::Selectable(symLabel.c_str(), selected)) {
                        state.tabs[state.activeTab].editor.SetCursorPosition(TextEditor::Coordinates(filtered[i].line - 1, 0));
                        state.showQuickOpen = false;
                    }
                    ImGui::PopStyleColor();
                    if (selected && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter))) {
                        state.tabs[state.activeTab].editor.SetCursorPosition(TextEditor::Coordinates(filtered[i].line - 1, 0));
                        state.showQuickOpen = false;
                    }
                }
                ImGui::PopStyleVar();
                if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) state.quickOpenSelected = (state.quickOpenSelected + 1) % filtered.size();
                if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) state.quickOpenSelected = (state.quickOpenSelected - 1 + (int)filtered.size()) % filtered.size();
            }
        } else {

            std::vector<std::string> filtered;
            for (const auto& path : state.projectFileCache) {
                std::string name = fs::path(path).filename().string();
                std::string lowerName = name; std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
                if (needle.empty() || lowerName.find(needle) != std::string::npos) {
                    filtered.push_back(path);
                    if (filtered.size() >= 10) break;
                }
            }

            if (!filtered.empty()) {
                ImGui::Dummy(ImVec2(0, 8));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 2));
                for (int i = 0; i < (int)filtered.size(); i++) {
                    bool selected = (i == state.quickOpenSelected);
                    fs::path p(filtered[i]);
                    auto [ico, col] = GetFileVisuals(p);
                    if (selected) ImGui::PushStyleColor(ImGuiCol_Header, T::U32(T::BG_HOVER)); else ImGui::PushStyleColor(ImGuiCol_Header, 0);
                    std::string fileLabel = std::string(ico) + "  " + p.filename().string() + "##qo" + std::to_string(i);
                    if (ImGui::Selectable(fileLabel.c_str(), selected)) {
                        OpenTab(state, filtered[i]);
                        state.showQuickOpen = false;
                    }
                    ImGui::PopStyleColor();
                    if (selected && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter))) {
                        OpenTab(state, filtered[i]);
                        state.showQuickOpen = false;
                    }
                }
                ImGui::PopStyleVar();
                if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) state.quickOpenSelected = (state.quickOpenSelected + 1) % filtered.size();
                if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) state.quickOpenSelected = (state.quickOpenSelected - 1 + (int)filtered.size()) % filtered.size();
            }
        }

        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) state.showQuickOpen = false;
        if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::IsMouseClicked(0)) state.showQuickOpen = false;
        if (!state.showQuickOpen) state.quickOpenSymbolMode = false;

        ImGui::End();
    }
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

static void DrawGoToLineModal(AppState& state) {
    if (!state.showGoLine) return;

    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, 120.0f), ImGuiCond_Always, ImVec2(0.5f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(300.0f, 0.0f));

    if (ImGui::Begin("##goLine", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(T::TEXT, "Go to Line:");
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        if (ImGui::InputText("##lineIn", state.goLineInput, 64, ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_EnterReturnsTrue)) {
            int lineNum = atoi(state.goLineInput);
            if (state.activeTab >= 0 && !state.tabs.empty()) {
                state.tabs[state.activeTab].editor.SetCursorPosition(TextEditor::Coordinates(lineNum - 1, 0));
            }
            state.showGoLine = false;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) state.showGoLine = false;
        ImGui::End();
    }
}

static void DrawMenuBar(GLFWwindow* win, AppState& state) {
    if (!ImGui::BeginMenuBar()) return;

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {10, 4});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {6, 8});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {8, 4});
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Separator, T::U32(T::SEP));

    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem(ICO_FOLDER_OPEN "  Open Folder...", "Ctrl+K Ctrl+O")) {
            std::string r = OpenFolderDialog();
            if (!r.empty()) {
                state.projectRoot = r;
                state.projectOpen = true;
                UpdateProjectCache(state);
                state.logLines.push_back("[IDE] Project: " + r);
            }
        }
        if (ImGui::MenuItem(ICO_FILE "  Open File...", "Ctrl+O")) {
            std::string fp = OpenFileDialog();
            if (!fp.empty()) OpenTab(state, fp);
        }
        ImGui::Separator();
        if (ImGui::MenuItem(ICO_SAVE "  Save", "Ctrl+S", false,
                            state.activeTab >= 0))
            SaveActiveTab(state);
        ImGui::Separator();
        if (ImGui::MenuItem(ICO_CLOSE "  Close Tab", "Ctrl+W", false,
                            state.activeTab >= 0)) {
            if (!state.tabs.empty()) {
                state.tabs.erase(state.tabs.begin() + state.activeTab);
                if (state.activeTab >= (int)state.tabs.size())
                    state.activeTab = (int)state.tabs.size() - 1;
            }
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Exit", "Alt+F4"))
            glfwSetWindowShouldClose(win, GLFW_TRUE);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Edit")) {
        ImGui::MenuItem(ICO_UNDO "  Undo",  "Ctrl+Z");
        ImGui::MenuItem(ICO_REDO "  Redo",  "Ctrl+Y");
        ImGui::Separator();
        ImGui::MenuItem(ICO_CUT "  Cut",   "Ctrl+X");
        ImGui::MenuItem(ICO_COPY "  Copy",  "Ctrl+C");
        ImGui::MenuItem(ICO_PASTE "  Paste", "Ctrl+V");
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("View")) {
        ImGui::MenuItem(ICO_FOLDER "  Explorer",          "Ctrl+Shift+E", false);
        ImGui::Separator();
        if (ImGui::MenuItem(ICO_TERMINAL "  Toggle Console", "Ctrl+`", state.showConsole))
            state.showConsole = !state.showConsole;
        if (ImGui::MenuItem(ICO_ROBOT "  Toggle AI Panel", nullptr, state.showAI))
            state.showAI = !state.showAI;
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Go")) {
        if (ImGui::MenuItem(ICO_CHEVRON_LEFT "  Back", "Alt+LeftArrow")) {
            if (state.navHistoryIndex > 0) {
                state.navHistoryIndex--;
                auto& p = state.navHistory[state.navHistoryIndex];
                OpenTab(state, p.path);
                state.tabs[state.activeTab].editor.SetCursorPosition({p.line - 1, 0});
            }
        }
        if (ImGui::MenuItem(ICO_CHEVRON_RIGHT "  Forward", "Alt+RightArrow", false, state.navHistoryIndex < (int)state.navHistory.size() - 1)) {
            if (state.navHistoryIndex < (int)state.navHistory.size() - 1) {
                state.navHistoryIndex++;
                auto& p = state.navHistory[state.navHistoryIndex];
                OpenTab(state, p.path);
                state.tabs[state.activeTab].editor.SetCursorPosition({p.line - 1, 0});
            }
        }
        if (ImGui::MenuItem(ICO_EDIT "  Last Edit Location", "Ctrl+K Ctrl+Q")) {  }
        ImGui::Separator();
        if (ImGui::BeginMenu(ICO_ROTATE "  Switch Editor")) {
            if (ImGui::MenuItem("Next Editor", "Ctrl+PageDown")) {  }
            if (ImGui::MenuItem("Previous Editor", "Ctrl+PageUp")) {  }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu(ICO_FOLDER "  Switch Group")) {
            ImGui::MenuItem("Group 1");
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem(ICO_FILE "  Go to File...", "Ctrl+P")) {
            state.showQuickOpen = true;
            state.quickOpenSymbolMode = false;
        }
        if (ImGui::MenuItem(ICO_SPARKLES "  Go to Symbol in Workspace...", "Ctrl+T")) {  }
        ImGui::Separator();
        if (ImGui::MenuItem(ICO_CODE "  Go to Symbol in Editor...", "Ctrl+Shift+O")) {
            state.showQuickOpen = true;
            state.quickOpenSymbolMode = true;
            state.quickOpenInput[0] = '\0';
            state.quickOpenSelected = 0;
        }
        if (ImGui::MenuItem(ICO_SEARCH "  Go to Definition", "F12")) {  }
        if (ImGui::MenuItem(ICO_EDIT "  Go to Declaration")) {  }
        if (ImGui::MenuItem(ICO_CODE "  Go to Type Definition")) {  }
        if (ImGui::MenuItem(ICO_CODE_BRANCH "  Go to Implementations", "Ctrl+F12")) {  }
        if (ImGui::MenuItem(ICO_PUZZLE "  Go to References", "Shift+F12")) {  }
        ImGui::Separator();
        if (ImGui::MenuItem(ICO_SEARCH "  Go to Line/Column...", "Ctrl+G")) state.showGoLine = true;
        if (ImGui::MenuItem(ICO_BRAIN "  Go to Bracket", "Ctrl+Shift+\\")) { /* TODO */ }
        ImGui::Separator();
        if (ImGui::MenuItem(ICO_ROBOT "  Next Problem", "F8")) { /* TODO */ }
        if (ImGui::MenuItem(ICO_ROBOT "  Previous Problem", "Shift+F8")) { /* TODO */ }
        ImGui::Separator();
        if (ImGui::MenuItem(ICO_CODE_BRANCH "  Next Change", "Alt+F3")) { /* TODO */ }
        if (ImGui::MenuItem(ICO_CODE_BRANCH "  Previous Change", "Shift+Alt+F3")) { /* TODO */ }
        ImGui::EndMenu();
    }

    // ── Run ──────────────────────────────────────────────────────────────────
    if (ImGui::BeginMenu("Run")) {
        if (state.isBuilding) {
            ImGui::MenuItem(ICO_ROTATE "  Building...", nullptr, false, false);
        } else {
            if (ImGui::MenuItem(ICO_PLAY "  Build Project", "F5")) {
                StartAsyncBuild(state);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::PopStyleColor(); // Separator
    ImGui::PopStyleVar(6); // Added 2 more for FrameRounding/Padding
    ImGui::EndMenuBar();
}

// =============================================================================
//  MAIN
// =============================================================================
int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);   // Borderless — custom title bar

    // Start at native work area size
    int monX = 0, monY = 0, monW = 1280, monH = 800;
    if (GLFWmonitor* m = glfwGetPrimaryMonitor())
        glfwGetMonitorWorkarea(m, &monX, &monY, &monW, &monH);

    GLFWwindow* win = glfwCreateWindow(monW, monH, "ExitScam IDE", NULL, NULL);
    if (!win) return -1;
    glfwSetWindowPos(win, monX, monY);

    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    glewInit();

    // ── ImGui context ─────────────────────────────────────────────────────────
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename  = "ide_layout.ini";

    ImGui_ImplGlfw_InitForOpenGL(win, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    LoadFonts(io);
    
    AppState state;
    ApplyTheme(state.settings.themeIndex);
    io.FontGlobalScale = state.settings.uiScale;

    // Load logo texture
    int lw, lh;
    if (LoadTextureFromFile("src/ui/logo.png", &state.logoTexture, &lw, &lh)) {
        state.logoSize = ImVec2((float)lw, (float)lh);
    }

    state.logLines.push_back("[IDE] Initialized — Open a folder or file to begin");

    // ── Pre-launch setup ──────────────────────────────────────────────────
    g_Terminal.SetOutputCallback([&state](const std::string& out) {
        std::lock_guard<std::mutex> lock(state.logMutex);
        state.logLines.push_back(out);
        if (state.logLines.size() > 2000) state.logLines.erase(state.logLines.begin());
    });
    g_Terminal.Start();

    LoadRecents(state);

    // ── Main render loop ──────────────────────────────────────────────────────
    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();
        HandleBorderlessResize(win);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        int fbW, fbH;
        glfwGetFramebufferSize(win, &fbW, &fbH);
        const float W = (float)fbW, H = (float)fbH;

        // Apply settings changes
        static int lastTheme = -1;
        static float lastScale = -1.0f;
        if (state.settings.themeIndex != lastTheme) {
            lastTheme = state.settings.themeIndex;
            ApplyTheme(lastTheme);
        }
        if (state.settings.uiScale != lastScale) {
            lastScale = state.settings.uiScale;
            ImGui::GetIO().FontGlobalScale = lastScale;
        }

        HandleGlobalKeys(win, state);

        // ── Full-screen root window ───────────────────────────────────────────
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({W, H});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
        ImGui::Begin("##IDE", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
            ImGuiWindowFlags_NoScrollbar);

        // ── 0. Title bar ──────────────────────────────────────────────────────
        // Put Title Bar on the VERY TOP
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
            if (DrawTitleBar(win, state, W))
                glfwSetWindowShouldClose(win, GLFW_TRUE);
            ImGui::PopStyleVar();
        }

        // ── 0b. Menu bar ──────────────────────────────────────────────────────
        // Put Menu Bar BELOW Title Bar
        {
            ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_BASE);
            ImGui::BeginChild("##customMenuBar", {W, T::TOOLBAR_H}, false, ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoScrollbar);
            DrawMenuBar(win, state);
            ImGui::EndChild();
            ImGui::PopStyleColor();
        }

        // ── Hotkeys ──────────────────────────────────────────────────────────
        bool ctrl = ImGui::IsKeyDown(ImGuiKey_LeftCtrl) || ImGui::IsKeyDown(ImGuiKey_RightCtrl);
        if (ctrl && ImGui::IsKeyPressed(ImGuiKey_F)) {
            state.editorSearch.visible = true;
            state.editorSearch.requestFocus = true;
            if (state.activeTab >= 0 && state.activeTab < (int)state.tabs.size()) {
                std::string sel = state.tabs[state.activeTab].editor.GetSelectedText();
                if (!sel.empty() && sel.find('\n') == std::string::npos) {
                    strncpy(state.editorSearch.query, sel.c_str(), sizeof(state.editorSearch.query) - 1);
                }
            }
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape) && state.editorSearch.visible) {
            state.editorSearch.visible = false;
        }

        // --- Splash Mode logic (Consolidated) ---
        // If tabs are open, we MUST be in editor mode, not splash mode.
        if (!state.tabs.empty()) state.showWelcome = false;
        
        bool splashMode = (state.showWelcome && state.tabs.empty());

        // ── Layout Dimensions (Recalculated) ──────────────────────────────────
        const float startY    = ImGui::GetCursorPosY();
        const float mainH     = H - startY - T::STATUS_H;
        
        bool hasSidebar = (state.sideTab != -1);
        const float curActW  = T::ACTBAR_W;
        const float curSideW = hasSidebar ? T::SIDEBAR_W : 0.0f;
        const float curAIW   = state.showAI ? state.aiPanelWidth : 0.0f;
        const float editorW  = W - curActW - curSideW - curAIW;
        
        const float consoleH = state.showConsole ? T::CONSOLE_H : 0.0f;
        const float topPartH = mainH - consoleH;

        // ── 1. TOP SECTION (Sidebars + Editor) ───────────────────────────────
        ImGui::SetCursorPos({0, startY});
        static ImGuiTableFlags topFlags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoSavedSettings;
        if (ImGui::BeginTable("##topLayout", 4, topFlags, {W, topPartH})) {
            ImGui::TableSetupColumn("##actCol",  ImGuiTableColumnFlags_WidthFixed, curActW);
            ImGui::TableSetupColumn("##sideCol", ImGuiTableColumnFlags_WidthFixed, curSideW);
            ImGui::TableSetupColumn("##editCol", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("##aiCol",   ImGuiTableColumnFlags_WidthFixed, curAIW);

            ImGui::TableNextRow(ImGuiTableRowFlags_None, topPartH);

            // --- 1a. Activity Bar ---
            ImGui::TableSetColumnIndex(0);
            ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_ACTBAR);
            if (ImGui::BeginChild("##actBarCell", ImGui::GetContentRegionAvail(), false, ImGuiWindowFlags_NoScrollbar)) {
                DrawActivityBar(state, topPartH);
            }
            ImGui::EndChild();
            ImGui::PopStyleColor();

            // --- 1b. Side Panel ---
            ImGui::TableSetColumnIndex(1);
            if (hasSidebar) {
                ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_PANEL);
                if (ImGui::BeginChild("##sidePanelCell", ImGui::GetContentRegionAvail(), false, ImGuiWindowFlags_NoScrollbar)) {
                    switch (state.sideTab) {
                        case SP_EXPLORER: DrawExplorer(state); break;
                        case SP_SEARCH:   DrawSearch(state);   break;
                        case SP_GIT:      DrawSourceControl(state); break;
                        case SP_SETTINGS: DrawSettingsPanel(state); break;
                    }
                }
                ImGui::EndChild();
                ImGui::PopStyleColor();
            }

            // --- 1c. Editor Area ---
            ImGui::TableSetColumnIndex(2);
            if (ImGui::BeginChild("##editorAreaCell", ImGui::GetContentRegionAvail(), false, ImGuiWindowFlags_NoScrollbar)) {
                float cellW = ImGui::GetContentRegionAvail().x;
                if (state.tabs.empty() && state.showWelcome) {
                    DrawWelcomeScreen(state, cellW, topPartH);
                } else {
                    ImGui::SetCursorPos({0, 0});
                    DrawTabBar(state, cellW);
                    
                    ImGui::SetCursorPos({0, T::TABBAR_H});
                    DrawEditor(state, cellW, topPartH - T::TABBAR_H);
                }
            }
            ImGui::EndChild();

            // --- 1d. AI Panel ---
            ImGui::TableSetColumnIndex(3);
            if (state.showAI) {
                ImGui::PushStyleColor(ImGuiCol_ChildBg, T::BG_PANEL);
                if (ImGui::BeginChild("##aiPanelCell", ImGui::GetContentRegionAvail(), false, ImGuiWindowFlags_NoScrollbar)) {
                    DrawAIPanel(state, topPartH);
                }
                ImGui::EndChild();
                ImGui::PopStyleColor();
            }

            ImGui::EndTable();
        }

        // ── 2. BOTTOM SECTION (Full-Width Console) ───────────────────────────
        if (state.showConsole) {
            ImGui::SetCursorPos({0, startY + topPartH});
            // We draw the console across the full width (or maybe starting from curActW if preferred)
            // Let's make it go across everything except activity bar for a "VS Code" look
            float consoleStartX = curActW;
            float consoleWidth = W - curActW;
            
            // Actually, let's make it full width if the user prefers "harmony" across all panels
            DrawConsole(state, W);
        }

        // ── 3. SEPARATORS (Foreground) ───────────────────────────────────────
        {
            ImDrawList* dl = ImGui::GetForegroundDrawList();
            // Vertical Separators (Stop at topPartH)
            dl->AddLine(ImVec2(curActW, startY), ImVec2(curActW, startY + topPartH), T::U32(T::SEP));
            if (hasSidebar) dl->AddLine(ImVec2(curActW + curSideW, startY), ImVec2(curActW + curSideW, startY + topPartH), T::U32(T::SEP));
            if (state.showAI) dl->AddLine(ImVec2(W - curAIW, startY), ImVec2(W - curAIW, startY + topPartH), T::U32(T::SEP));
            
            // Console Top Border (Full-Width)
            if (state.showConsole) {
                dl->AddLine(ImVec2(0, startY + topPartH), ImVec2(W, startY + topPartH), T::U32(T::SEP));
            }
        }


        // ── 5. Status Bar ─────────────────────────────────────────────────────
        ImGui::SetCursorPos({0, H - T::STATUS_H});
        {
            bool toggleAI = false, toggleCon = false;
            DrawStatusBar(state, W, state.showAI, state.showConsole, toggleAI, toggleCon);
            if (toggleAI)  state.showAI      = !state.showAI;
            if (toggleCon) state.showConsole = !state.showConsole;
        }

        DrawFileModals(state);
        DrawQuickOpenModal(state);
        DrawGoToLineModal(state);

        ImGui::End();
        ImGui::PopStyleVar(); // Root window padding

        // ── Render ────────────────────────────────────────────────────────────
        glViewport(0, 0, fbW, fbH);
        glClearColor(T::BG_BASE.x, T::BG_BASE.y, T::BG_BASE.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(win);
    }

    g_Terminal.Stop();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}