#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// Config.h — Loads/saves app configuration as JSON
// File path: %APPDATA%\Overlay\config.json
// ─────────────────────────────────────────────────────────────────────────────

#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Config structures
// ---------------------------------------------------------------------------

struct WidgetState
{
    int         id      = 0;
    std::string type;
    float       x       = 0.f;
    float       y       = 0.f;
    float       w       = 0.f;
    float       h       = 0.f;
    bool        visible = true;
    int         zIndex  = 0;
    std::string state;           // custom JSON state from SaveState()
};

struct AppConfig
{
    std::string hotkey      = "Ctrl+Shift+Tab"; // Global hotkey — does not clash with PowerToys
    std::string themeColor       = "#000000ff";         // Overlay background colour
    float       opacity          = 0.0f;             // Overlay opacity [0.0, 1.0]
    bool        startWithWindows = false;            // Auto-start on login
    std::string toolbarPosition  = "Left";           // "Left", "Right", "Top", "Bottom", "Hidden"
    std::vector<WidgetState> widgets;
};

// ---------------------------------------------------------------------------
// Config
// ---------------------------------------------------------------------------
class Config
{
public:
    Config();

    // Reads config.json; writes defaults if file is absent.
    // Returns false only on a hard filesystem error.
    bool Load();

    // Serialises m_data back to disk.
    bool Save() const;

    AppConfig&       GetData()       { return m_data; }
    const AppConfig& GetData() const { return m_data; }

private:
    AppConfig    m_data;
    std::wstring m_configPath;
};
