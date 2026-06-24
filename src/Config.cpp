// ─────────────────────────────────────────────────────────────────────────────
// Config.cpp
// ─────────────────────────────────────────────────────────────────────────────

#include "Config.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <ShlObj.h>

#include <filesystem>
#include <fstream>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

void to_json(json& j, const WidgetState& w) {
    j = json{
        {"id", w.id},
        {"type", w.type},
        {"x", w.x}, {"y", w.y}, {"w", w.w}, {"h", w.h},
        {"visible", w.visible},
        {"zIndex", w.zIndex},
        {"state", w.state}
    };
}

void from_json(const json& j, WidgetState& w) {
    w.id      = j.value("id", 0);
    w.type    = j.value("type", "");
    w.x       = j.value("x", 0.f);
    w.y       = j.value("y", 0.f);
    w.w       = j.value("w", 0.f);
    w.h       = j.value("h", 0.f);
    w.visible = j.value("visible", true);
    w.zIndex  = j.value("zIndex", 0);
    w.state   = j.value("state", "{}");
}

// ---------------------------------------------------------------------------
// Internal helper
// ---------------------------------------------------------------------------

static std::wstring GetAppDataDir()
{
    wchar_t path[MAX_PATH]{};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, path)))
        return std::wstring(path) + L"\\Overlay";
    return L".";
}

// ---------------------------------------------------------------------------
// Config
// ---------------------------------------------------------------------------

Config::Config()
{
    m_configPath = GetAppDataDir() + L"\\config.json";
}

bool Config::Load()
{
    // Ensure the directory exists
    std::filesystem::create_directories(
        std::filesystem::path(m_configPath).parent_path());

    std::ifstream f(m_configPath);
    if (!f.is_open())
    {
        // First run — write defaults to disk
        return Save();
    }

    try
    {
        json j;
        f >> j;

        m_data.hotkey           = j.value("hotkey", m_data.hotkey);
        m_data.themeColor       = j.value("theme_color", m_data.themeColor);
        m_data.opacity          = j.value("opacity", m_data.opacity);
        m_data.startWithWindows = j.value("startWithWindows", m_data.startWithWindows);
        m_data.toolbarPosition  = j.value("toolbarPosition", m_data.toolbarPosition);
        
        if (j.contains("widgets") && j["widgets"].is_array())
        {
            m_data.widgets = j["widgets"].get<std::vector<WidgetState>>();
        }
    }
    catch (const json::exception&)
    {
        // Corrupt file — overwrite with defaults
        return Save();
    }

    return true;
}

bool Config::Save() const
{
    json j;
    j["hotkey"]           = m_data.hotkey;
    j["theme_color"]      = m_data.themeColor;
    j["opacity"]          = m_data.opacity;
    j["startWithWindows"] = m_data.startWithWindows;
    j["toolbarPosition"]  = m_data.toolbarPosition;
    j["widgets"]          = m_data.widgets;

    std::ofstream f(m_configPath);
    if (!f.is_open()) return false;

    f << j.dump(4) << "\n";
    return f.good();
}
