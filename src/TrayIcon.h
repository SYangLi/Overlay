#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// TrayIcon.h — System tray notification icon + context menu
// ─────────────────────────────────────────────────────────────────────────────

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <shellapi.h>

// Menu item IDs — must match the IDs handled in App::OnTrayCommand()
constexpr UINT ID_TRAY_SHOW_HIDE = 1001;
constexpr UINT ID_TRAY_SETTINGS  = 1002;
constexpr UINT ID_TRAY_QUIT      = 1003;

class TrayIcon
{
public:
    // hWnd         — hidden app window that receives tray messages
    // callbackMsg  — WM_APP+N message used as the tray callback
    // hInstance    — application HINSTANCE
    TrayIcon(HWND hWnd, UINT callbackMsg, HINSTANCE hInstance);
    ~TrayIcon();

    // Non-copyable
    TrayIcon(const TrayIcon&)            = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

    // Adds the icon to the notification area.
    bool Create();

    // Removes the icon and destroys the context menu.
    void Destroy();

    // Called from the main WndProc when the tray callback message arrives.
    // wParam — icon ID, lParam — mouse event.
    void HandleMessage(WPARAM wParam, LPARAM lParam);

private:
    HWND             m_hWnd;
    UINT             m_callbackMsg;
    HINSTANCE        m_hInstance;
    NOTIFYICONDATAW  m_nid{};
    bool             m_created = false;
    HMENU            m_hMenu   = nullptr;

    void ShowContextMenu();
};
