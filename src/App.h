#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// App.h — Central application object
//
// Owns Logger, Config, TrayIcon, and OverlayWindow.
// Runs the Win32 message loop and dispatches tray menu commands.
// ─────────────────────────────────────────────────────────────────────────────

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <memory>

class Logger;
class Config;
class TrayIcon;
class OverlayWindow;
class SettingsWindow;

// Message sent from the tray icon back to the hidden window
constexpr UINT WM_APP_TRAY  = WM_APP + 1;

// Posted to ourselves after the message loop starts — deferred init
constexpr UINT WM_APP_INIT  = WM_APP + 2;

// Hotkey ID used with RegisterHotKey / WM_HOTKEY
constexpr int  HOTKEY_TOGGLE_OVERLAY = 1;

class App
{
public:
    explicit App(HINSTANCE hInstance);
    ~App();

    // Non-copyable
    App(const App&)            = delete;
    App& operator=(const App&) = delete;

    // Initialise subsystems.  Returns false on failure.
    bool Init();

    // Enter the Win32 message loop. Returns the exit code.
    int  Run();

    // Tear down subsystems gracefully.
    void Shutdown();

    // Global singleton accessor — valid between Init() and Shutdown().
    static App* Instance() { return s_instance; }

    Logger&        GetLogger()  { return *m_logger; }
    Config&        GetConfig()  { return *m_config; }
    OverlayWindow* GetOverlayWindow() const { return m_overlay.get(); }
    HWND GetOverlayHwnd() const;

    // Global hotkey registration / removal
    bool RegisterHotkey();
    void UnregisterHotkey();

private:
    // Win32 window procedure (static trampoline)
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg,
                                    WPARAM wParam, LPARAM lParam);

    bool RegisterWindowClass();
    bool CreateHiddenWindow();

    // Deferred initialisation — called once the message loop is running
    void OnDeferredInit();

    // Called when Explorer restarts (TaskbarCreated broadcast)
    void OnTaskbarCreated();

    // Dispatched when the toggle hotkey fires
    void OnHotkeyToggle();

    // Dispatched when a tray menu item is selected
    void OnTrayCommand(UINT id);

    HINSTANCE m_hInstance;
    HWND      m_hWnd     = nullptr;

    // Registered message broadcast by Explorer when the taskbar is (re-)created
    UINT      m_taskbarCreatedMsg = 0;

    // True while the global hotkey is registered
    bool      m_hotkeyRegistered = false;

    std::unique_ptr<Logger>        m_logger;
    std::unique_ptr<Config>        m_config;
    std::unique_ptr<TrayIcon>      m_tray;
    std::unique_ptr<OverlayWindow> m_overlay;
    std::unique_ptr<SettingsWindow> m_settingsWindow;

    static App* s_instance;
};
