#pragma once
#include <string>
#include <vector>
#include <mutex>
#include <thread>
#include <windows.h>
#include <functional>

class TerminalLink {
public:
    TerminalLink();
    ~TerminalLink();

    bool Start();
    void Stop();
    bool IsRunning() const { return m_running; }

    void Send(const std::string& command);

    void SetOutputCallback(std::function<void(const std::string&)> cb) {
        m_onOutput = cb;
    }

private:
    void ReaderThread();

    HANDLE m_hInRead  = NULL;
    HANDLE m_hInWrite = NULL;
    HANDLE m_hOutRead = NULL;
    HANDLE m_hOutWrite = NULL;

    PROCESS_INFORMATION m_pi = {0};
    bool                m_running = false;
    std::atomic<bool>   m_stopRequested{false};
    std::thread         m_reader;

    std::function<void(const std::string&)> m_onOutput;
};

extern TerminalLink g_Terminal;