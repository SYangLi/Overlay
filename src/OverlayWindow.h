#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// OverlayWindow.h — Transparent, topmost, borderless overlay window
//
// Owns the Renderer (Direct2D) and WidgetManager.
// Handles mouse input, click-through for empty areas, and the Escape key.
// ─────────────────────────────────────────────────────────────────────────────

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <memory>

#include "WidgetManager.h"
#include "LauncherToolbar.h"

class Renderer;

class OverlayWindow
{
public:
    explicit OverlayWindow(HINSTANCE hInstance);
    ~OverlayWindow();

    OverlayWindow(const OverlayWindow&)            = delete;
    OverlayWindow& operator=(const OverlayWindow&) = delete;

    // Creates the window (initially hidden). Call after message pump starts.
    bool Create(float opacity = 0.92f);

    // Destroys the window and releases all resources.
    void Destroy();

    void Show();
    void Hide();
    void Toggle();

    bool IsVisible() const { return m_visible; }
    bool IsCreated() const { return m_created; }
    HWND GetHwnd()   const { return m_hWnd; }

    // Access the gadget manager (used to spawn overlay controls)
    WidgetManager& GetWidgetManager() { return m_widgets; }

    float GetScreenWidth() const { return (float)GetSystemMetrics(SM_CXSCREEN); }
    float GetScreenHeight() const { return (float)GetSystemMetrics(SM_CYSCREEN); }

    // Access the renderer (for direct drawing by App or gadgets in Phase 4+)
    Renderer* GetRenderer() { return m_renderer.get(); }

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg,
                                    WPARAM wParam, LPARAM lParam);
    bool RegisterWindowClass();

    // Render the overlay frame (background + card + gadgets)
    void Render();

    HINSTANCE                 m_hInstance;
    HWND                      m_hWnd      = nullptr;
    bool                      m_visible   = false;
    bool                      m_created   = false;
    std::unique_ptr<Renderer> m_renderer;
    WidgetManager             m_widgets;
    LauncherToolbar           m_launcherToolbar;

    static constexpr const wchar_t* CLASS_NAME = L"OverlayMainWnd";
};
