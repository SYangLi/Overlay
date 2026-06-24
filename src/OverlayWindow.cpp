// ─────────────────────────────────────────────────────────────────────────────
// OverlayWindow.cpp
// ─────────────────────────────────────────────────────────────────────────────

#include "OverlayWindow.h"

#include "App.h"
#include "Config.h"
#include "Logger.h"
#include "Renderer.h"

#include <windowsx.h>   // GET_X_LPARAM / GET_Y_LPARAM
#include <string>

// ---------------------------------------------------------------------------
// Construction / destruction
// ---------------------------------------------------------------------------

OverlayWindow::OverlayWindow(HINSTANCE hInstance)
    : m_hInstance(hInstance)
{}

OverlayWindow::~OverlayWindow()
{
    Destroy();
}

// ---------------------------------------------------------------------------
// Create / Destroy
// ---------------------------------------------------------------------------

bool OverlayWindow::RegisterWindowClass()
{
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = m_hInstance;
    wc.hCursor       = nullptr; // We set cursor manually in WM_SETCURSOR
    wc.lpszClassName = CLASS_NAME;

    const ATOM atom = RegisterClassExW(&wc);
    return atom != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

bool OverlayWindow::Create(float opacity)
{
    Logger& log = App::Instance()->GetLogger();

    if (!RegisterWindowClass())
    {
        log.Error("OverlayWindow: RegisterClassEx failed, err="
                + std::to_string(GetLastError()));
        return false;
    }

    // Span all monitors
    const int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    const int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);

    m_hWnd = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        CLASS_NAME,
        L"Overlay",
        WS_POPUP,
        vx, vy, vw, vh,
        nullptr, nullptr,
        m_hInstance, nullptr);

    if (!m_hWnd)
    {
        log.Error("OverlayWindow: CreateWindowEx failed, err="
                + std::to_string(GetLastError()));
        return false;
    }

    SetWindowLongPtrW(m_hWnd, GWLP_USERDATA,
                      reinterpret_cast<LONG_PTR>(this));

    const BYTE alpha = static_cast<BYTE>(
        (opacity < 0.f ? 0.f : opacity > 1.f ? 1.f : opacity) * 255.f);
    SetLayeredWindowAttributes(m_hWnd, 0, alpha, LWA_ALPHA);

    // Initialise Direct2D renderer
    m_renderer = std::make_unique<Renderer>();
    if (!m_renderer->Init(m_hWnd))
    {
        log.Error("OverlayWindow: Renderer::Init failed.");
        DestroyWindow(m_hWnd);
        m_hWnd = nullptr;
        return false;
    }

    m_created = true;
    log.Info("OverlayWindow created ("
           + std::to_string(vw) + "x" + std::to_string(vh)
           + ", alpha=" + std::to_string(alpha) + ").");
    return true;
}

void OverlayWindow::Destroy()
{
    if (m_renderer) { m_renderer->Shutdown(); m_renderer.reset(); }
    if (m_hWnd)     { DestroyWindow(m_hWnd);  m_hWnd = nullptr;  }
    UnregisterClassW(CLASS_NAME, m_hInstance);
    m_created = false;
    m_visible = false;
}

// ---------------------------------------------------------------------------
// Show / Hide / Toggle
// ---------------------------------------------------------------------------

void OverlayWindow::Show()
{
    if (!m_hWnd) return;
    ShowWindow(m_hWnd, SW_SHOW);
    SetForegroundWindow(m_hWnd);
    m_visible = true;
    App::Instance()->GetLogger().Info("Overlay shown.");
}

void OverlayWindow::Hide()
{
    if (!m_hWnd) return;
    ShowWindow(m_hWnd, SW_HIDE);
    m_visible = false;
    App::Instance()->GetLogger().Info("Overlay hidden.");
}

void OverlayWindow::Toggle()
{
    if (m_visible) Hide(); else Show();
}

// ---------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------

void OverlayWindow::Render()
{
    if (!m_renderer || !m_renderer->IsReady()) return;

    const AppConfig& cfg = App::Instance()->GetConfig().GetData();
    const D2D1_SIZE_F sz = m_renderer->Size();
    const float W = sz.width;
    const float H = sz.height;

    // ── Colour palette ──────────────────────────────────────────────────────
    const auto bg        = Renderer::ColorFromHex(cfg.themeColor);
    const auto cardFill  = Renderer::Rgba(1.f, 1.f, 1.f, 0.04f);
    const auto cardBorder= Renderer::Rgba(1.f, 1.f, 1.f, 0.09f);
    const auto dot       = Renderer::Rgba(1.f, 1.f, 1.f, 0.04f);
    const auto accent    = Renderer::ColorFromHex("#89B4FA");
    const auto textPrime = Renderer::ColorFromHex("#CDD6F4");
    const auto textMuted = Renderer::ColorFromHex("#A6ADC8");

    m_renderer->BeginDraw();

    // ── Background ──────────────────────────────────────────────────────────
    m_renderer->Clear(bg);

    // ── Dot grid ────────────────────────────────────────────────────────────
    constexpr float GRID = 40.0f;
    constexpr float DOT  = 1.5f;
    for (float gx = GRID; gx < W; gx += GRID)
        for (float gy = GRID; gy < H; gy += GRID)
            m_renderer->FillRect({ gx - DOT, gy - DOT, gx + DOT, gy + DOT }, dot);

    // ── Central info card (shown when no widgets present) ───────────────────
    if (m_widgets.Empty())
    {
        constexpr float CARD_W = 480.f, CARD_H = 220.f;
        const float cx = (W - CARD_W) * 0.5f;
        const float cy = (H - CARD_H) * 0.5f;
        const D2D1_RECT_F card = { cx, cy, cx + CARD_W, cy + CARD_H };

        // Shadow
        m_renderer->FillRoundedRect(
            { card.left + 4.f, card.top + 4.f,
              card.right + 4.f, card.bottom + 4.f },
            16.f, 16.f, Renderer::Rgba(0.f, 0.f, 0.f, 0.30f));

        m_renderer->FillRoundedRect(card, 16.f, 16.f, cardFill);
        m_renderer->DrawRoundedRect(card, 16.f, 16.f, cardBorder, 1.0f);

        // Accent bar
        m_renderer->FillRoundedRect(
            { cx + 24.f, cy + 24.f, cx + 60.f, cy + 28.f },
            2.f, 2.f, accent);

        constexpr float PAD = 32.f;
        m_renderer->DrawText(L"OVERLAY",
            { cx + PAD, cy + 38.f, cx + CARD_W - PAD, cy + 80.f },
            textPrime, 28.0f,
            DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR,
            true);

        m_renderer->DrawText(L"Phase 4  \u00b7  Gadget System",
            { cx + PAD, cy + 82.f, cx + CARD_W - PAD, cy + 112.f },
            accent, 13.0f);

        m_renderer->DrawLine(
            { cx + PAD, cy + 120.f }, { cx + CARD_W - PAD, cy + 120.f },
            Renderer::Rgba(1.f, 1.f, 1.f, 0.08f), 1.0f);

        // Hotkey hint
        const std::string& hk = cfg.hotkey;
        const std::wstring hotkey(hk.begin(), hk.end());
        m_renderer->DrawText(hotkey + L"  \u2014  toggle",
            { cx + PAD, cy + 136.f, cx + CARD_W - PAD, cy + 162.f },
            textMuted, 13.5f);
        m_renderer->DrawText(L"Esc  \u2014  close",
            { cx + PAD, cy + 158.f, cx + CARD_W - PAD, cy + 184.f },
            textMuted, 13.5f);

        m_renderer->DrawText(L"All gadgets closed \u2014 re-open from tray menu",
            { cx + PAD, cy + CARD_H - 38.f,
              cx + CARD_W - PAD, cy + CARD_H - 16.f },
            Renderer::Rgba(1.f, 1.f, 1.f, 0.18f), 11.0f,
            DWRITE_TEXT_ALIGNMENT_TRAILING,
            DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // ── Gadgets ─────────────────────────────────────────────────────────────
    m_widgets.Render(*m_renderer);
            m_launcherToolbar.Paint(*m_renderer);

    const bool ok = m_renderer->EndDraw();
    if (!ok)
    {
        App::Instance()->GetLogger().Warn("Renderer device lost; re-initialising.");
        m_renderer->Init(m_hWnd);
        InvalidateRect(m_hWnd, nullptr, FALSE);
    }
}

// ---------------------------------------------------------------------------
// WndProc
// ---------------------------------------------------------------------------

LRESULT CALLBACK OverlayWindow::WndProc(HWND hwnd, UINT msg,
                                         WPARAM wParam, LPARAM lParam)
{
    auto* self = reinterpret_cast<OverlayWindow*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg)
    {
    // ── Painting ───────────────────────────────────────────────────────────
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        if (self) self->Render();
        ValidateRect(hwnd, nullptr);
        return 0;

    case WM_SIZE:
        if (self && self->m_renderer)
            self->m_renderer->OnResize(LOWORD(lParam), HIWORD(lParam));
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    // ── Click-through ──────────────────────────────────────────────────────
    // Return HTTRANSPARENT for empty overlay areas so mouse events fall
    // through to whatever window is underneath. During drag/resize
    // SetCapture() is active — messages come here regardless.
    case WM_NCHITTEST:
    {
        if (!self) break;

        // If we have mouse capture (drag/resize in progress), handle normally
        if (GetCapture() == hwnd) return HTCLIENT;

        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        ScreenToClient(hwnd, &pt);

        if (self->m_launcherToolbar.HitTest((float)pt.x, (float)pt.y)) return HTCLIENT;
        return self->m_widgets.HitTest((float)pt.x, (float)pt.y) ? HTCLIENT : HTTRANSPARENT;
    }

    // ── Cursor shape ───────────────────────────────────────────────────────
    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT && self)
        {
            POINT pt{};
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            HCURSOR cur = self->m_widgets.CursorAt(
                static_cast<float>(pt.x), static_cast<float>(pt.y));
            SetCursor(cur);
            return TRUE;
        }
        break;

    // ── Mouse input ────────────────────────────────────────────────────────
        case WM_LBUTTONDBLCLK:
        if (self)
        {
            const float mx = static_cast<float>(GET_X_LPARAM(lParam));
            const float my = static_cast<float>(GET_Y_LPARAM(lParam));
            if (self->m_launcherToolbar.HitTest(mx, my)) {
                // Toolbar consumes click
            } else {
                self->m_widgets.OnDoubleClick(static_cast<UINT>(wParam), mx, my, hwnd);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_LBUTTONDOWN:
        if (self)
        {
            const float mx = static_cast<float>(GET_X_LPARAM(lParam));
            const float my = static_cast<float>(GET_Y_LPARAM(lParam));
            if (self->m_launcherToolbar.HitTest(mx, my)) {
                // Toolbar consumes click
            } else {
                self->m_widgets.OnMouseDown(static_cast<UINT>(wParam), mx, my, hwnd);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_MOUSEMOVE:
        if (self)
        {
            const float mx = static_cast<float>(GET_X_LPARAM(lParam));
            const float my = static_cast<float>(GET_Y_LPARAM(lParam));
            if (self->m_widgets.OnMouseMove(
                    static_cast<UINT>(wParam), mx, my))
            {
                InvalidateRect(hwnd, nullptr, FALSE); // position changed
            }
        }
        return 0;

    case WM_LBUTTONUP:
        if (self)
        {
            const float mx = static_cast<float>(GET_X_LPARAM(lParam));
            const float my = static_cast<float>(GET_Y_LPARAM(lParam));
            if (self->m_launcherToolbar.OnMouseUp(mx, my)) {
                // Toolbar handled it
            } else {
                self->m_widgets.OnMouseUp(static_cast<UINT>(wParam), mx, my);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    // ── Keyboard ───────────────────────────────────────────────────────────
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE && self)
            self->Hide();
        return 0;

    // ── Lifecycle ──────────────────────────────────────────────────────────
    case WM_DESTROY:
        if (self) { self->m_hWnd = nullptr; self->m_visible = false; }
        return 0;

    default:
        break;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
