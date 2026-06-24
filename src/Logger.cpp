// ─────────────────────────────────────────────────────────────────────────────
// Logger.cpp
// ─────────────────────────────────────────────────────────────────────────────

#include "Logger.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <ShlObj.h>

#include <chrono>
#include <filesystem>
#include <iomanip>
#include <sstream>

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static std::wstring GetAppDataDir()
{
    wchar_t path[MAX_PATH]{};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, path)))
        return std::wstring(path) + L"\\Overlay";
    return L".";
}

std::wstring Logger::GetLogPath()
{
    return GetAppDataDir() + L"\\overlay.log";
}

std::string Logger::Timestamp()
{
    const auto now = std::chrono::system_clock::now();
    const auto t   = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    localtime_s(&tm, &t);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

// ---------------------------------------------------------------------------
// Logger
// ---------------------------------------------------------------------------

Logger::Logger()
{
    const std::wstring dir = GetAppDataDir();
    std::filesystem::create_directories(dir);

    m_file.open(GetLogPath(), std::ios::app);
    if (m_file.is_open())
        Write("INFO", "--- Logger started ---");
}

Logger::~Logger()
{
    if (m_file.is_open())
    {
        Write("INFO", "--- Logger stopped ---");
        m_file.close();
    }
}

void Logger::Info (const std::string& msg) { Write("INFO",  msg); }
void Logger::Warn (const std::string& msg) { Write("WARN",  msg); }
void Logger::Error(const std::string& msg) { Write("ERROR", msg); }

void Logger::Write(const char* level, const std::string& msg)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_file.is_open()) return;

    m_file << "[" << Timestamp() << "] [" << level << "] " << msg << "\n";
    m_file.flush();
}
