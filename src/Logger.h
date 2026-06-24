#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// Logger.h — Lightweight file-based logger
// Writes timestamped lines to %APPDATA%\Overlay\overlay.log
// Thread-safe via std::mutex.
// ─────────────────────────────────────────────────────────────────────────────

#include <fstream>
#include <mutex>
#include <string>

class Logger
{
public:
    Logger();
    ~Logger();

    // Non-copyable, non-movable
    Logger(const Logger&)            = delete;
    Logger& operator=(const Logger&) = delete;

    void Info (const std::string& msg);
    void Warn (const std::string& msg);
    void Error(const std::string& msg);

    bool IsOpen() const { return m_file.is_open(); }

private:
    std::ofstream m_file;
    std::mutex    m_mutex;

    void Write(const char* level, const std::string& msg);

    static std::string    Timestamp();
    static std::wstring   GetLogPath();
};
