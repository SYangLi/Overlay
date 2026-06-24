// ─────────────────────────────────────────────────────────────────────────────
// TrayIcon.cpp
// ─────────────────────────────────────────────────────────────────────────────

#include "TrayIcon.h"

#include "App.h"
#include "Logger.h"

constexpr UINT TRAY_ICON_ID = 1;

// ---------------------------------------------------------------------------
// Construction / destruction
// ---------------------------------------------------------------------------

TrayIcon::TrayIcon(HWND hWnd, UINT callbackMsg, HINSTANCE hInstance)
    : m_hWnd(hWnd)
    , m_callbackMsg(callbackMsg)
    , m_hInstance(hInstance)
{}

TrayIcon::~TrayIcon()
{
    Destroy();
}

// ---------------------------------------------------------------------------
// Create / Destroy
// ---------------------------------------------------------------------------

bool TrayIcon::Create()
{
    ZeroMemory(&m_nid, sizeof(m_nid));
    m_nid.cbSize           = sizeof(NOTIFYICONDATAW);
    m_nid.hWnd             = m_hWnd;
    m_nid.uID              = TRAY_ICON_ID;
    m_nid.uFlags           = NIF_ICON | NIF_TIP | NIF_MESSAGE;
    m_nid.uCallbackMessage = m_callbackMsg;

    // Load a 16×16 system icon — safe even if the application has no .ico
    m_nid.hIcon = static_cast<HICON>(
        LoadImageW(nullptr, IDI_APPLICATION, IMAGE_ICON, 16, 16, LR_SHARED));

    wcscpy_s(m_nid.szTip, L"Overlay");

    Logger& log = App::Instance()->GetLogger();
    log.Info(std::string("TrayIcon::Create — hWnd=")
           + std::to_string(reinterpret_cast<uintptr_t>(m_hWnd))
           + ", IsWindow=" + std::to_string(IsWindow(m_hWnd))
           + ", hIcon=" + std::to_string(reinterpret_cast<uintptr_t>(m_nid.hIcon)));

    if (Shell_NotifyIconW(NIM_ADD, &m_nid) == FALSE)
    {
        DWORD err = GetLastError();
        log.Error(std::string("Shell_NotifyIconW(NIM_ADD) failed — GetLastError=")
                + std::to_string(err));
        m_created = false;
        return false;
    }

    // Set version for balloon tip support (Vista+)
    m_nid.uVersion = NOTIFYICON_VERSION_4;
    Shell_NotifyIconW(NIM_SETVERSION, &m_nid);

    m_created = true;
    log.Info("Shell_NotifyIconW succeeded — tray icon is visible.");
    return true;
}

void TrayIcon::Destroy()
{
    if (m_created)
    {
        Shell_NotifyIconW(NIM_DELETE, &m_nid);
        m_created = false;
    }

    if (m_hMenu)
    {
        DestroyMenu(m_hMenu);
        m_hMenu = nullptr;
    }
}

// ---------------------------------------------------------------------------
// Message handling
// ---------------------------------------------------------------------------

void TrayIcon::HandleMessage(WPARAM /*wParam*/, LPARAM lParam)
{
    // With NOTIFYICON_VERSION_4, the event is in LOWORD(lParam)
    switch (LOWORD(lParam))
    {
    case WM_RBUTTONUP:
    case WM_CONTEXTMENU:
        ShowContextMenu();
        break;

    case WM_LBUTTONDBLCLK:
        // Double-click behaves like Show/Hide
        PostMessageW(m_hWnd, WM_COMMAND, MAKEWPARAM(ID_TRAY_SHOW_HIDE, 0), 0);
        break;

    default:
        break;
    }
}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

void TrayIcon::ShowContextMenu()
{
    // Rebuild the menu each time so state (greyed items) can change later
    if (m_hMenu)
    {
        DestroyMenu(m_hMenu);
        m_hMenu = nullptr;
    }

    m_hMenu = CreatePopupMenu();
    if (!m_hMenu) return;

    // Show/Hide is now functional (Phase 2+); Settings greyed until Phase 6
    InsertMenuW(m_hMenu, 0, MF_BYPOSITION | MF_STRING, ID_TRAY_SHOW_HIDE, L"Toggle Overlay");
    InsertMenuW(m_hMenu, 1, MF_BYPOSITION | MF_SEPARATOR, 0, nullptr);
    InsertMenuW(m_hMenu, 2, MF_BYPOSITION | MF_STRING, ID_TRAY_SETTINGS, L"Settings...");
    InsertMenuW(m_hMenu, 3, MF_BYPOSITION | MF_SEPARATOR, 0, nullptr);
    InsertMenuW(m_hMenu, 4, MF_BYPOSITION | MF_STRING, ID_TRAY_QUIT, L"Quit Overlay");

    // Required so the menu dismisses when the user clicks elsewhere
    SetForegroundWindow(m_hWnd);

    POINT pt{};
    GetCursorPos(&pt);

    TrackPopupMenu(
        m_hMenu,
        TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_RIGHTALIGN,
        pt.x, pt.y,
        0, m_hWnd, nullptr);

    // Ensure the window processes any pending messages after TrackPopupMenu
    PostMessageW(m_hWnd, WM_NULL, 0, 0);
}
