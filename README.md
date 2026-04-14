<div align="center">

<img src="src/ui/logo.png" alt="ExitScam IDE Logo" height="160"/>

# ExitScam IDE

**A lightweight, AI-powered code editor built entirely from scratch in C++.**  
No Electron. No web engine. Pure native performance on OpenGL + Dear ImGui.

[![Version](https://img.shields.io/badge/version-0.3.0-7aa2f7?style=flat-square)](.)
[![Build](https://img.shields.io/badge/build-2026.04.07-success?style=flat-square)](.)
[![Platform](https://img.shields.io/badge/platform-Windows-blue?style=flat-square)](.)
[![Status](https://img.shields.io/badge/source-closed-red?style=flat-square)](.)

[Discord](https://discord.gg/WFe6WHC5Rp) · [GitHub](https://github.com/sezzyaep) · [Report a Bug](https://discord.gg/WFe6WHC5Rp)

</div>

---

## Overview

ExitScam IDE is a custom-built development environment engineered for speed, style, and AI-powered productivity. Built on a custom OpenGL/ImGui engine with a **Tokyo Night** aesthetic, it provides a distraction-free, professional coding experience without the overhead of traditional web-based editors.

> **No Electron. No web runtime. No compromise.**  
> Every pixel is rendered at native GPU speed. The entire editor — from syntax highlighting to AI streaming — runs as a single native binary.

---

## Download

Head over to the [Releases](https://github.com/berkeexrd/exitscam-ide/releases) page and grab the latest `ExitScamIDE_Package.zip`.

**Requirements:** Windows 10/11 (64-bit) · Visual C++ Redistributable 2022

---

## Features

### Editor

- **Multi-tab editing** with a scrollable, styled tab bar
- **Syntax highlighting** for C/C++, Lua, SQL, GLSL, HLSL and more
- **Automatic language detection** on file open (by extension)
- **Unsaved change indicator** — ● dot badge on modified tabs
- **Code minimap** with real syntax-colored texture — click anywhere to jump
- **Ctrl + Scroll** to zoom font size on the fly (8px – 48px)
- **Right-click context menu**: Undo, Redo, Cut, Copy, Paste, Delete, Select All

### Find & Replace

- `Ctrl+F` — floating overlay search panel, non-blocking, stays inside your editor
- Forward / backward match navigation
- **Replace** and **Replace All** in one click
- Case-sensitive mode toggle
- Scope: **Current File · Open Files · Project-wide**

### File Explorer

- Full recursive directory tree with folders-first sorting
- Color-coded file type icons (`.cpp`, `.h`, `.lua`, `.json`, `.md`, `.ps1`…)
- **Right-click menu**: Open, Rename, Delete, New File, New Folder
- Right-click on empty area → create directly in the project root

### AI Assistant — 6 Models, Real-Time Streaming

The built-in AI panel streams responses **token by token** using SSE. It automatically sends your active file — or just the code you've selected — as context. No copy-paste needed.

| Model | Provider |
|---|---|
| Qwen 3 Coder | OpenRouter |
| Gemini 1.5 Pro | OpenRouter |
| Gemini 1.5 Flash | OpenRouter |
| Gemini 3 Flash Preview | Google Direct |
| Claude 4 Sonnet | Anthropic |
| Claude 3 Opus | Anthropic |

- Switch models from the header dropdown with zero interruption
- **Context-aware**: automatically uses selected code, falls back to full file
- **Stop generation** button available during any ongoing response
- API keys stored locally with password-masked inputs (OpenRouter · Gemini · Anthropic)

### Integrated Build System

Hit `F5` or **Run → Build Project**. The IDE handles everything:

1. **Auto-detects** your project type — `CMakeLists.txt` → CMake, `.sln` → MSBuild
2. **Locates Visual Studio** automatically via `vswhere.exe`
3. **Configures** the build directory on first run — no manual `cmake -B` needed
4. **Streams build output** line by line directly into the Terminal panel
5. **Parses compiler errors and warnings** and surfaces them in the Problems tab
6. Clearly reports `✅ COMPLETED SUCCESSFULLY` or `❌ FAILED` with exit code

Open a folder. Press F5. Done.

### Global Project Search

- Runs on a **background thread** — the UI never freezes
- **Progressive results** — matches appear as they're found, no waiting
- Build artifacts auto-excluded: `.exe`, `.obj`, `.dll`, `.lib`, `.pdb`
- Click any result → file opens and cursor jumps to the exact line
- Instant cancellation — previous search aborts the moment you type something new

### Symbol Navigation

`Ctrl+Shift+O` — Go to any function or symbol in the current file:
- Detects C/C++ function definitions (`void`, `int`, `float`, `bool`, `auto`, `std::string`)
- Detects Lua `function` declarations
- Fuzzy filter as you type, arrow keys to navigate, Enter to jump

### Source Control Panel

- Current branch name displayed at all times
- Live file change list with status badges: **M** Modified · **A** Added · **D** Deleted · **U** Untracked
- Inline commit message box + **Commit All** button
- One-click refresh

### Integrated Console — 3 Tabs

| Tab | What it does |
|---|---|
| **TERMINAL** | Run any shell command. Output streams back in real-time. |
| **OUTPUT** | IDE log feed — errors in red, warnings in yellow, build events in accent color |
| **PROBLEMS** | Compiler errors & warnings, auto-parsed. Click to jump to the exact source line. |

### Settings

| Category | Options |
|---|---|
| Editor | Font size (10–32 px), Tab width (2–8), Line numbers, Word wrap, Auto save |
| Theme | Tokyo Night · Cyberpunk · Nordic · Solarized Dark |
| UI Scale | 0.8× – 1.5× |
| AI Engine | Manage API keys for OpenRouter, Gemini, Anthropic |
| Keybindings | Full shortcut reference table, always accessible |

---

## Keyboard Shortcuts

| Shortcut | Action |
|---|---|
| `Ctrl+P` | Quick Open — fuzzy search across all project files |
| `Ctrl+Shift+O` | Go to Symbol in current file |
| `Ctrl+G` | Go to Line / Column |
| `Ctrl+F` | Find in file |
| `Ctrl+Shift+F` | Global project search |
| `Ctrl+S` | Save file |
| `Ctrl+W` | Close tab |
| `Ctrl+B` | Toggle sidebar |
| `` Ctrl+` `` | Toggle console |
| `Alt+← / →` | Navigate edit history (Back / Forward) |
| `F5` | Build project |
| `F9` | Toggle breakpoint on current line |
| `Esc` | Close search overlay / quick open |

---

## Roadmap

- [ ] LSP integration — real autocomplete, hover docs, go-to-definition
- [ ] Inline Git diff viewer and blame annotations
- [ ] Debugger integration (DAP)
- [ ] Per-project config file
- [ ] Linux / macOS support

---

## Support

Found a bug or have a suggestion? Join the [Discord](https://discord.gg/WFe6WHC5Rp) — that's where active development discussion happens.

---

<div align="center">

**ExitScam IDE** — *Native. Fast. Yours.*

</div>
