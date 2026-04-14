#include "terminal_manager.h"
#include <iostream>
#include <array>

TerminalLink g_Terminal;

TerminalLink::TerminalLink() {}
TerminalLink::~TerminalLink() { Stop(); }

bool TerminalLink::Start() {
    if (m_running) return true;

    SECURITY_ATTRIBUTES saAttr;
    saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
    saAttr.bInheritHandle = TRUE;
    saAttr.lpSecurityDescriptor = NULL;

    if (!CreatePipe(&m_hOutRead, &m_hOutWrite, &saAttr, 0)) return false;
    SetHandleInformation(m_hOutRead, HANDLE_FLAG_INHERIT, 0);

    if (!CreatePipe(&m_hInRead, &m_hInWrite, &saAttr, 0)) return false;
    SetHandleInformation(m_hInWrite, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA siStartInfo;
    ZeroMemory(&siStartInfo, sizeof(STARTUPINFOA));
    siStartInfo.cb = sizeof(STARTUPINFOA);
    siStartInfo.hStdError  = m_hOutWrite;
    siStartInfo.hStdOutput = m_hOutWrite;
    siStartInfo.hStdInput  = m_hInRead;
    siStartInfo.dwFlags |= STARTF_USESTDHANDLES;

    char cmd[] = "powershell.exe -NoLogo -NoExit -Command \"$OutputEncoding = [System.Text.Encoding]::UTF8; [Console]::OutputEncoding = [System.Text.Encoding]::UTF8\"";
    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &siStartInfo, &m_pi)) {
        return false;
    }

    m_running = true;
    m_stopRequested = false;
    m_reader = std::thread(&TerminalLink::ReaderThread, this);
    return true;
}

void TerminalLink::Stop() {
    if (!m_running) return;
    m_stopRequested = true;

    if (m_hInWrite)  CloseHandle(m_hInWrite);
    if (m_hOutWrite) CloseHandle(m_hOutWrite);

    if (m_reader.joinable()) m_reader.join();

    TerminateProcess(m_pi.hProcess, 0);
    CloseHandle(m_pi.hProcess);
    CloseHandle(m_pi.hThread);

    m_running = false;
}

void TerminalLink::Send(const std::string& command) {
    if (!m_running || !m_hInWrite) return;
    std::string fullCmd = command + "\n";
    DWORD written;
    WriteFile(m_hInWrite, fullCmd.c_str(), (DWORD)fullCmd.length(), &written, NULL);
}

void TerminalLink::ReaderThread() {
    char buffer[4096];
    DWORD read;
    while (!m_stopRequested) {
        if (!ReadFile(m_hOutRead, buffer, sizeof(buffer) - 1, &read, NULL) || read == 0) break;
        buffer[read] = '\0';
        if (m_onOutput) m_onOutput(std::string(buffer));
    }
}