// ─────────────────────────────────────────────────────────────────────────────
// SettingsWindow.cpp
// ─────────────────────────────────────────────────────────────────────────────

#include "SettingsWindow.h"
#include "App.h"
#include "Config.h"
#include "OverlayWindow.h"
#include "Logger.h"

#include <string>

// Control IDs
#define ID_EDIT_HOTKEY    101
#define ID_EDIT_COLOR     1001
#define ID_EDIT_OPACITY   1002
#define ID_CHK_STARTUP    1003
#define ID_BTN_APPLY      1004
#define ID_CMB_TOOLBAR    1005

// ---------------------------------------------------------------------------
// String helper
// ---------------------------------------------------------------------------
static std::string W2U8(const std::wstring& wstr)
{
    if(wstr.empty()) return "";
    int sz = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), (int)wstr.size(), nullptr, 0, nullptr, nullptr);
    std::string res(sz, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.data(), (int)wstr.size(), res.data(), sz, nullptr, nullptr);
    return res;
}

// ---------------------------------------------------------------------------
// Construction / destruction
// ---------------------------------------------------------------------------

SettingsWindow::SettingsWindow(HINSTANCE hInstance)
    : m_hInstance(hInstance)
{}

SettingsWindow::~SettingsWindow()
{
    if (m_hWnd) DestroyWindow(m_hWnd);
    UnregisterClassW(CLASS_NAME, m_hInstance);
}

// ---------------------------------------------------------------------------
// Creation
// ---------------------------------------------------------------------------

bool SettingsWindow::RegisterWindowClass()
{
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = m_hInstance;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = CLASS_NAME;

    ATOM atom = RegisterClassExW(&wc);
    return atom != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

bool SettingsWindow::Show()
{
    if (m_hWnd)
    {
        ShowWindow(m_hWnd, SW_RESTORE);
        SetForegroundWindow(m_hWnd);
        return true;
    }

    if (!RegisterWindowClass()) return false;

    // Use fixed size dialog
    const int w = 340;
    const int h = 310;
    
    // Adjust window rect so client area matches exactly
    RECT rc = { 0, 0, w, h };
    AdjustWindowRectEx(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE, WS_EX_DLGMODALFRAME);

    m_hWnd = CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        CLASS_NAME, L"Overlay Settings",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, m_hInstance, this
    );

    if (!m_hWnd) return false;

    CreateControls(m_hWnd);
    LoadFromConfig();

    ShowWindow(m_hWnd, SW_SHOW);
    UpdateWindow(m_hWnd);
    return true;
}

void SettingsWindow::Hide()
{
    if (m_hWnd) ShowWindow(m_hWnd, SW_HIDE);
}

bool SettingsWindow::IsVisible() const
{
    return m_hWnd && IsWindowVisible(m_hWnd);
}

void SettingsWindow::CreateControls(HWND hwnd)
{
    HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

    auto createLabel = [&](const wchar_t* text, int x, int y, int width, int height) {
        HWND hLbl = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_LEFT,
                                    x, y, width, height, hwnd, nullptr, m_hInstance, nullptr);
        SendMessageW(hLbl, WM_SETFONT, (WPARAM)hFont, FALSE);
        return hLbl;
    };

    auto createEdit = [&](int id, int x, int y, int width, int height) {
        HWND hEd = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                   x, y, width, height, hwnd, (HMENU)(UINT_PTR)id, m_hInstance, nullptr);
        SendMessageW(hEd, WM_SETFONT, (WPARAM)hFont, FALSE);
        return hEd;
    };

    int y = 20;
    createLabel(L"Hotkey (e.g. Ctrl+Shift+Tab):", 20, y, 280, 20); y += 20;
    m_hwndEditHotkey = createEdit(ID_EDIT_HOTKEY, 20, y, 280, 24); y += 35;

    createLabel(L"Background Hex Color (e.g. #1E1E2E):", 20, y, 280, 20); y += 20;
    m_hwndEditColor = createEdit(ID_EDIT_COLOR, 20, y, 280, 24); y += 35;

    createLabel(L"Opacity (0.0 to 1.0):", 20, y, 280, 20); y += 20;
    m_hwndEditOpacity = createEdit(ID_EDIT_OPACITY, 20, y, 280, 24); y += 35;

    m_hwndChkStartup = CreateWindowExW(0, L"BUTTON", L"Start with Windows", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                       20, y, 280, 20, hwnd, (HMENU)(UINT_PTR)ID_CHK_STARTUP, m_hInstance, nullptr);
    SendMessageW(m_hwndChkStartup, WM_SETFONT, (WPARAM)hFont, FALSE);
    y += 35;

    createLabel(L"Toolbar Position:", 20, y, 280, 20); y += 20;
    m_hwndCmbToolbar = CreateWindowExW(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                       20, y, 280, 150, hwnd, (HMENU)(UINT_PTR)ID_CMB_TOOLBAR, m_hInstance, nullptr);
    SendMessageW(m_hwndCmbToolbar, WM_SETFONT, (WPARAM)hFont, FALSE);
    SendMessageW(m_hwndCmbToolbar, CB_ADDSTRING, 0, (LPARAM)L"Left");
    SendMessageW(m_hwndCmbToolbar, CB_ADDSTRING, 0, (LPARAM)L"Right");
    SendMessageW(m_hwndCmbToolbar, CB_ADDSTRING, 0, (LPARAM)L"Top");
    SendMessageW(m_hwndCmbToolbar, CB_ADDSTRING, 0, (LPARAM)L"Bottom");
    SendMessageW(m_hwndCmbToolbar, CB_ADDSTRING, 0, (LPARAM)L"Hidden");
    y += 45;

    m_hwndBtnApply = CreateWindowExW(0, L"BUTTON", L"Apply & Save", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                     180, y, 120, 30, hwnd, (HMENU)(UINT_PTR)ID_BTN_APPLY, m_hInstance, nullptr);
    SendMessageW(m_hwndBtnApply, WM_SETFONT, (WPARAM)hFont, FALSE);
}

// ---------------------------------------------------------------------------
// Logic
// ---------------------------------------------------------------------------

void SettingsWindow::LoadFromConfig()
{
    auto& cfg = App::Instance()->GetConfig().GetData();

    std::wstring hk(cfg.hotkey.begin(), cfg.hotkey.end());
    std::wstring clr(cfg.themeColor.begin(), cfg.themeColor.end());
    
    // Format float to 2 decimal places to avoid messy std::to_wstring
    wchar_t opBuf[32];
    swprintf(opBuf, 32, L"%.2f", cfg.opacity);

    SetWindowTextW(m_hwndEditHotkey, hk.c_str());
    SetWindowTextW(m_hwndEditColor, clr.c_str());
    SetWindowTextW(m_hwndEditOpacity, opBuf);
    
    SendMessageW(m_hwndChkStartup, BM_SETCHECK, cfg.startWithWindows ? BST_CHECKED : BST_UNCHECKED, 0);

    std::wstring tbPos(cfg.toolbarPosition.begin(), cfg.toolbarPosition.end());
    int sel = 0;
    if (tbPos == L"Right") sel = 1;
    else if (tbPos == L"Top") sel = 2;
    else if (tbPos == L"Bottom") sel = 3;
    else if (tbPos == L"Hidden") sel = 4;
    SendMessageW(m_hwndCmbToolbar, CB_SETCURSEL, sel, 0);
}

void SettingsWindow::ApplyAndSave()
{
    wchar_t buf[256];

    GetWindowTextW(m_hwndEditHotkey, buf, 256);
    std::string hk = W2U8(buf);

    GetWindowTextW(m_hwndEditColor, buf, 256);
    std::string clr = W2U8(buf);

    GetWindowTextW(m_hwndEditOpacity, buf, 256);
    float op = 0.92f;
    try { op = std::stof(W2U8(buf)); } catch (...) {}

    bool startWithWindows = (SendMessageW(m_hwndChkStartup, BM_GETCHECK, 0, 0) == BST_CHECKED);

    int tbIdx = (int)SendMessageW(m_hwndCmbToolbar, CB_GETCURSEL, 0, 0);
    std::string tbPos = "Left";
    if (tbIdx == 1) tbPos = "Right";
    else if (tbIdx == 2) tbPos = "Top";
    else if (tbIdx == 3) tbPos = "Bottom";
    else if (tbIdx == 4) tbPos = "Hidden";

    auto app = App::Instance();
    auto& cfg = app->GetConfig();

    bool hotkeyChanged  = (cfg.GetData().hotkey != hk);
    bool visualsChanged = (cfg.GetData().themeColor != clr || cfg.GetData().opacity != op || cfg.GetData().toolbarPosition != tbPos);
    bool startupChanged = (cfg.GetData().startWithWindows != startWithWindows);

    cfg.GetData().hotkey     = hk;
    cfg.GetData().themeColor = clr;
    cfg.GetData().opacity    = op;
    cfg.GetData().startWithWindows = startWithWindows;
    cfg.GetData().toolbarPosition = tbPos;
    cfg.Save();

    if (startupChanged)
    {
        HKEY hKey;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS)
        {
            if (startWithWindows)
            {
                wchar_t exePath[MAX_PATH];
                GetModuleFileNameW(nullptr, exePath, MAX_PATH);
                RegSetValueExW(hKey, L"OverlayUtility", 0, REG_SZ, (const BYTE*)exePath, (DWORD)((wcslen(exePath) + 1) * sizeof(wchar_t)));
                app->GetLogger().Info("Settings: Added to Windows Startup.");
            }
            else
            {
                RegDeleteValueW(hKey, L"OverlayUtility");
                app->GetLogger().Info("Settings: Removed from Windows Startup.");
            }
            RegCloseKey(hKey);
        }
    }

    if (hotkeyChanged)
    {
        app->GetLogger().Info("Settings: Hotkey changed, re-registering.");
        app->UnregisterHotkey();
        app->RegisterHotkey();
    }

    if (visualsChanged)
    {
        app->GetLogger().Info("Settings: Visuals changed, updating overlay.");
        if (auto* overlay = app->GetOverlayWindow())
        {
            if (overlay->IsCreated())
            {
                // Apply alpha immediately via Win32
                const BYTE alpha = static_cast<BYTE>(
                    (op < 0.f ? 0.f : op > 1.f ? 1.f : op) * 255.f);
                SetLayeredWindowAttributes(overlay->GetHwnd(), 0, alpha, LWA_ALPHA);
                
                // Force repaint to pick up the new hex background color
                InvalidateRect(overlay->GetHwnd(), nullptr, FALSE);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// WndProc
// ---------------------------------------------------------------------------

LRESULT CALLBACK SettingsWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    auto* self = reinterpret_cast<SettingsWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (msg == WM_NCCREATE)
    {
        CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    switch (msg)
    {
    case WM_COMMAND:
        if (LOWORD(wParam) == ID_BTN_APPLY && HIWORD(wParam) == BN_CLICKED)
        {
            if (self) self->ApplyAndSave();
        }
        break;

    case WM_CLOSE:
        // Don't actually destroy, just hide it
        if (self) self->Hide();
        return 0;

    case WM_DESTROY:
        if (self) self->m_hWnd = nullptr;
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
