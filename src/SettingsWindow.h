#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// SettingsWindow.h — Native Win32 settings UI
//
// Allows user to configure hotkey, theme colour, and opacity without JSON edits.
// ─────────────────────────────────────────────────────────────────────────────

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

class SettingsWindow
{
public:
    explicit SettingsWindow(HINSTANCE hInstance);
    ~SettingsWindow();

    SettingsWindow(const SettingsWindow&)            = delete;
    SettingsWindow& operator=(const SettingsWindow&) = delete;

    // Shows the window (creates it if necessary)
    bool Show();

    // Hides the window
    void Hide();

    bool IsVisible() const;

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    bool RegisterWindowClass();

    void CreateControls(HWND hwnd);
    void LoadFromConfig();
    void ApplyAndSave();

    HINSTANCE m_hInstance;
    HWND      m_hWnd = nullptr;

    // Child controls
    HWND m_hwndEditHotkey  = nullptr;
    HWND m_hwndEditColor   = nullptr;
    HWND m_hwndEditOpacity = nullptr;
    HWND m_hwndChkStartup  = nullptr;
    HWND m_hwndCmbToolbar  = nullptr;
    HWND m_hwndBtnApply    = nullptr;

    static constexpr const wchar_t* CLASS_NAME = L"OverlaySettingsWnd";
};
