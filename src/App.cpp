// ─────────────────────────────────────────────────────────────────────────────
// App.cpp
// ─────────────────────────────────────────────────────────────────────────────

#include "App.h"

#include "Config.h"
#include "Logger.h"
#include "OverlayWindow.h"
#include "TrayIcon.h"
#include "SettingsWindow.h"
#include "widgets/PanelWidget.h"
#include "widgets/TimerWidget.h"
#include "widgets/TodoWidget.h"
#include "widgets/CalculatorWidget.h"

#include <sstream>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------

namespace
{
    constexpr const wchar_t* APP_WNDCLASS = L"OverlayHiddenWnd";

    // ---------------------------------------------------------------------------
    // Hotkey string parser — "Shift+F1", "Ctrl+Alt+F2", "Win+G", etc.
    // ---------------------------------------------------------------------------

    struct HotkeySpec { UINT mod; UINT vk; bool valid; };

    static HotkeySpec ParseHotkey(const std::string& s)
    {
        HotkeySpec spec{ 0, 0, false };

        // Tokenize on '+'
        std::vector<std::string> parts;
        std::istringstream ss(s);
        std::string token;
        while (std::getline(ss, token, '+'))
        {
            // Trim spaces
            while (!token.empty() && token.front() == ' ') token.erase(token.begin());
            while (!token.empty() && token.back()  == ' ') token.pop_back();
            if (!token.empty()) parts.push_back(token);
        }

        if (parts.empty()) return spec;

        // Last part is the key; all preceding parts are modifiers
        const std::string& keyStr = parts.back();

        for (size_t i = 0; i + 1 < parts.size(); ++i)
        {
            const auto& m = parts[i];
            if (m == "Ctrl"  || m == "Control") spec.mod |= MOD_CONTROL;
            else if (m == "Shift")              spec.mod |= MOD_SHIFT;
            else if (m == "Alt")                spec.mod |= MOD_ALT;
            else if (m == "Win" || m == "Windows") spec.mod |= MOD_WIN;
        }

        // Function keys F1–F24
        if (keyStr.size() >= 2 && (keyStr[0] == 'F' || keyStr[0] == 'f'))
        {
            int n = 0;
            try { n = std::stoi(keyStr.substr(1)); } catch (...) {}
            if (n >= 1 && n <= 24) { spec.vk = VK_F1 + (n - 1); spec.valid = true; return spec; }
        }

        // Single letter A–Z
        if (keyStr.size() == 1 && std::isalpha((unsigned char)keyStr[0]))
        {
            spec.vk   = static_cast<UINT>(std::toupper((unsigned char)keyStr[0]));
            spec.valid = true;
            return spec;
        }

        // Single digit 0–9
        if (keyStr.size() == 1 && std::isdigit((unsigned char)keyStr[0]))
        {
            spec.vk   = static_cast<UINT>(keyStr[0]); // '0'–'9' map directly
            spec.valid = true;
            return spec;
        }

        // Named special keys
        static const struct { const char* name; UINT vk; } k[] = {
            {"Space", VK_SPACE}, {"Tab", VK_TAB}, {"Enter", VK_RETURN},
            {"Escape", VK_ESCAPE}, {"Esc", VK_ESCAPE},
            {"Insert", VK_INSERT}, {"Delete", VK_DELETE},
            {"Home", VK_HOME}, {"End", VK_END},
            {"PageUp", VK_PRIOR}, {"PageDown", VK_NEXT},
            {"Left", VK_LEFT}, {"Right", VK_RIGHT},
            {"Up", VK_UP}, {"Down", VK_DOWN},
        };
        for (const auto& e : k)
            if (keyStr == e.name) { spec.vk = e.vk; spec.valid = true; return spec; }

        return spec; // unrecognised
    }
}

HWND App::GetOverlayHwnd() const
{
    return m_overlay ? m_overlay->GetHwnd() : nullptr;
}

// ---------------------------------------------------------------------------
// Statics
// ---------------------------------------------------------------------------

App* App::s_instance = nullptr;

// ---------------------------------------------------------------------------
// Construction / destruction
// ---------------------------------------------------------------------------

App::App(HINSTANCE hInstance)
    : m_hInstance(hInstance)
{
    s_instance = this;
}

App::~App()
{
    Shutdown();
    s_instance = nullptr;
}

// ---------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------

bool App::Init()
{
    // -- Logger (must be first) ------------------------------------------------
    m_logger = std::make_unique<Logger>();
    m_logger->Info("App::Init - starting.");

    // -- Config ----------------------------------------------------------------
    m_config = std::make_unique<Config>();
    if (!m_config->Load())
        m_logger->Warn("Config::Load failed - using defaults.");
    else
        m_logger->Info("Config loaded.");

    // -- Hidden window ---------------------------------------------------------
    if (!RegisterWindowClass())
    {
        m_logger->Error("RegisterWindowClass failed.");
        return false;
    }
    if (!CreateHiddenWindow())
    {
        m_logger->Error("CreateHiddenWindow failed.");
        return false;
    }
    m_logger->Info("Hidden message window created.");

    // -- Register for TaskbarCreated (Explorer restart notification) -----------
    m_taskbarCreatedMsg = RegisterWindowMessageW(L"TaskbarCreated");
    if (m_taskbarCreatedMsg == 0)
        m_logger->Warn("RegisterWindowMessageW(TaskbarCreated) failed.");
    else
        m_logger->Info("Registered TaskbarCreated message: "
                     + std::to_string(m_taskbarCreatedMsg));

    // -- Construct subsystem objects (don't call Create yet) -------------------
    // Shell_NotifyIconW fails before the message pump is running.
    // OverlayWindow::Create likewise needs the pump active.
    // Both are initialised in OnDeferredInit() via WM_APP_INIT.
    m_tray    = std::make_unique<TrayIcon>(m_hWnd, WM_APP_TRAY, m_hInstance);
    m_overlay = std::make_unique<OverlayWindow>(m_hInstance);
    m_settingsWindow = std::make_unique<SettingsWindow>(m_hInstance);
    PostMessageW(m_hWnd, WM_APP_INIT, 0, 0);
    m_logger->Info("Deferred init posted.");

    m_logger->Info("App::Init - complete.");
    return true;
}

// ---------------------------------------------------------------------------
// Run / Shutdown
// ---------------------------------------------------------------------------

int App::Run()
{
    m_logger->Info("Entering message loop.");

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    m_logger->Info("Message loop exited.");
    return static_cast<int>(msg.wParam);
}

void App::Shutdown()
{
    UnregisterHotkey();

    if (m_overlay && m_config)
    {
        // Save gadget layout
        m_config->GetData().widgets.clear();
        for (const auto& w : m_overlay->GetWidgetManager().GetWidgets())
        {
            WidgetState s;
            s.id      = w->id;
            s.type    = w->GetType();
            s.x       = w->x;
            s.y       = w->y;
            s.w       = w->w;
            s.h       = w->h;
            s.visible = w->visible;
            s.zIndex  = w->zIndex;
            s.state   = w->SaveState();
            m_config->GetData().widgets.push_back(s);
        }
        m_config->Save();
    }

    if (m_overlay)
    {
        m_overlay->Destroy();
        m_overlay.reset();
    }

    if (m_tray)
    {
        m_tray->Destroy();
        m_tray.reset();
    }

    if (m_hWnd)
    {
        DestroyWindow(m_hWnd);
        m_hWnd = nullptr;
    }

    UnregisterClassW(APP_WNDCLASS, m_hInstance);

    if (m_logger)
        m_logger->Info("App::Shutdown complete.");
}

// ---------------------------------------------------------------------------
// Private — window setup
// ---------------------------------------------------------------------------

bool App::RegisterWindowClass()
{
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = m_hInstance;
    wc.lpszClassName = APP_WNDCLASS;
    return RegisterClassExW(&wc) != 0;
}

bool App::CreateHiddenWindow()
{
    // WS_OVERLAPPEDWINDOW but never shown — provides a proper HWND for
    // Shell_NotifyIconW and SetForegroundWindow (needed for the tray menu).
    m_hWnd = CreateWindowExW(
        0,
        APP_WNDCLASS,
        L"Overlay",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
        nullptr, nullptr,
        m_hInstance, nullptr);

    if (m_hWnd)
    {
        // Start a 1000ms timer for gadgets (like TimerWidget)
        SetTimer(m_hWnd, 1, 1000, nullptr);
    }

    return m_hWnd != nullptr;
}

// ---------------------------------------------------------------------------
// Hotkey
// ---------------------------------------------------------------------------

bool App::RegisterHotkey()
{
    const std::string& keyStr = m_config->GetData().hotkey;
    const HotkeySpec   spec   = ParseHotkey(keyStr);

    if (!spec.valid)
    {
        m_logger->Warn("Hotkey \"" + keyStr + "\" could not be parsed; "
                       "using default Shift+F1.");
        // Fall back to Shift+F1
        if (!::RegisterHotKey(m_hWnd, HOTKEY_TOGGLE_OVERLAY, MOD_SHIFT, VK_F1))
        {
            m_logger->Error("RegisterHotKey(Shift+F1) failed, err="
                           + std::to_string(GetLastError()));
            return false;
        }
    }
    else
    {
        if (!::RegisterHotKey(m_hWnd, HOTKEY_TOGGLE_OVERLAY, spec.mod, spec.vk))
        {
            m_logger->Error("RegisterHotKey(\"" + keyStr + "\") failed, err="
                           + std::to_string(GetLastError())
                           + " — key may already be in use by another app.");
            return false;
        }
    }

    m_hotkeyRegistered = true;
    m_logger->Info("Global hotkey registered: " + keyStr);
    return true;
}

void App::UnregisterHotkey()
{
    if (m_hotkeyRegistered)
    {
        ::UnregisterHotKey(m_hWnd, HOTKEY_TOGGLE_OVERLAY);
        m_hotkeyRegistered = false;
        if (m_logger) m_logger->Info("Global hotkey unregistered.");
    }
}

void App::OnHotkeyToggle()
{
    m_logger->Info("Hotkey fired — toggling overlay.");
    if (m_overlay) m_overlay->Toggle();
}

// ---------------------------------------------------------------------------
// Deferred init (first pump iteration)
// ---------------------------------------------------------------------------

void App::OnDeferredInit()
{
    m_logger->Info("OnDeferredInit - creating tray icon.");
    if (!m_tray->Create())
        m_logger->Error("TrayIcon::Create failed in OnDeferredInit.");
    else
        m_logger->Info("Tray icon created successfully.");

    m_logger->Info("OnDeferredInit - creating overlay window.");
    if (!m_overlay->Create(m_config->GetData().opacity))
        m_logger->Error("OverlayWindow::Create failed.");
    else
        m_logger->Info("Overlay window created.");

    m_logger->Info("OnDeferredInit - registering hotkey.");
    if (!RegisterHotkey())
        m_logger->Warn("Hotkey registration failed — toggle unavailable.");

    // -- Add gadgets from Config (or defaults if empty) --------------------
    if (m_overlay && m_overlay->IsCreated())
    {
        WidgetManager& wm = m_overlay->GetWidgetManager();
        const auto& saved = m_config->GetData().widgets;

        if (saved.empty())
        {
            // First run defaults
            auto timer = std::make_unique<TimerWidget>(1, L"Pomodoro", 80.f, 80.f, 260.f, 220.f);
            wm.Add(std::move(timer));

            auto todo = std::make_unique<TodoWidget>(2, L"Tasks", 360.f, 80.f, 320.f, 260.f);
            wm.Add(std::move(todo));
            
            auto calc = std::make_unique<CalculatorWidget>(3, L"Calculator", 700.f, 80.f, 280.f, 380.f);
            wm.Add(std::move(calc));
            
            m_logger->Info("Default gadgets added.");
        }
        else
        {
            // Restore from config
            for (const auto& s : saved)
            {
                std::wstring title = L"Gadget";
                if (s.type == "timer") title = L"Pomodoro";
                if (s.type == "todo")  title = L"Tasks";
                if (s.type == "calculator") title = L"Calculator";
                if (s.type == "panel") title = L"Panel";

                std::unique_ptr<Widget> w;
                if (s.type == "timer") w = std::make_unique<TimerWidget>(s.id, title, s.x, s.y, s.w, s.h);
                else if (s.type == "todo") w = std::make_unique<TodoWidget>(s.id, title, s.x, s.y, s.w, s.h);
                else if (s.type == "calculator") w = std::make_unique<CalculatorWidget>(s.id, title, s.x, s.y, s.w, s.h);
                else w = std::make_unique<PanelWidget>(s.id, title, s.x, s.y, s.w, s.h);

                w->visible = s.visible;
                w->zIndex  = s.zIndex;
                w->LoadState(s.state);
                wm.Add(std::move(w));
            }
            m_logger->Info("Restored " + std::to_string(saved.size()) + " gadgets from config.");
        }
    }
}

// ---------------------------------------------------------------------------
// TaskbarCreated — Explorer restarted, re-add our icon
// ---------------------------------------------------------------------------

void App::OnTaskbarCreated()
{
    m_logger->Info("TaskbarCreated received - re-creating tray icon.");
    if (m_tray)
    {
        m_tray->Destroy();
        if (!m_tray->Create())
            m_logger->Error("TrayIcon::Create failed after TaskbarCreated.");
    }
}

// ---------------------------------------------------------------------------
// Tray command handler
// ---------------------------------------------------------------------------

void App::OnTrayCommand(UINT id)
{
    switch (id)
    {
    case ID_TRAY_SHOW_HIDE:
        if (m_overlay) m_overlay->Toggle();
        break;

    case ID_TRAY_SETTINGS:
        m_logger->Info("Settings requested from tray.");
        if (m_settingsWindow) m_settingsWindow->Show();
        break;

    case ID_TRAY_QUIT:
        m_logger->Info("Quit requested.");
        Shutdown();
        PostQuitMessage(0);
        break;

    default:
        break;
    }
}

// ---------------------------------------------------------------------------
// WndProc
// ---------------------------------------------------------------------------

LRESULT CALLBACK App::WndProc(HWND hwnd, UINT msg,
                               WPARAM wParam, LPARAM lParam)
{
    App* app = App::Instance();

    switch (msg)
    {
    case WM_APP_TRAY:
        if (app && app->m_tray)
            app->m_tray->HandleMessage(wParam, lParam);
        return 0;

    case WM_APP_INIT:
        if (app) app->OnDeferredInit();
        return 0;

    case WM_TIMER:
        if (app && app->m_overlay && app->m_overlay->IsCreated())
        {
            if (app->m_overlay->GetWidgetManager().OnTimer(wParam))
            {
                if (app->m_overlay->IsVisible())
                    InvalidateRect(app->m_overlay->GetHwnd(), nullptr, FALSE);
            }
        }
        return 0;

    case WM_HOTKEY:
        if (app && static_cast<int>(wParam) == HOTKEY_TOGGLE_OVERLAY)
            app->OnHotkeyToggle();
        return 0;

    case WM_COMMAND:
        if (app)
            app->OnTrayCommand(LOWORD(wParam));
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    default:
        // Handle the dynamic TaskbarCreated message
        if (app && msg == app->m_taskbarCreatedMsg)
        {
            app->OnTaskbarCreated();
            return 0;
        }
        break;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
