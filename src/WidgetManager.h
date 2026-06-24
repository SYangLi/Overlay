#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// WidgetManager.h — Owns and coordinates all overlay gadgets
//
// Responsibilities:
//   - Render all visible widgets back-to-front (z-order)
//   - Dispatch mouse events; handle drag and resize internally
//   - Provide hit-testing so OverlayWindow can implement click-through
//   - Manage z-order (bring-to-front on click)
// ─────────────────────────────────────────────────────────────────────────────

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <memory>
#include <vector>

#include "Widget.h"

class Renderer;

class WidgetManager
{
public:
    WidgetManager()  = default;
    ~WidgetManager() = default;

    WidgetManager(const WidgetManager&)            = delete;
    WidgetManager& operator=(const WidgetManager&) = delete;

    // ── Lifecycle ─────────────────────────────────────────────────────────
    void    Add   (std::unique_ptr<Widget> widget);
    void    Remove(int id);
    void    Clear ();
    void    SpawnWidget(const std::string& type);
    Widget* Find  (int id);
    bool    Empty () const { return m_widgets.empty(); }
    size_t  Count () const { return m_widgets.size();  }

    const std::vector<std::unique_ptr<Widget>>& GetWidgets() const { return m_widgets; }

    // ── Rendering ─────────────────────────────────────────────────────────
    // Paints all visible widgets in ascending z-order.
    void Render(Renderer& r) const;

    // ── Mouse dispatch ────────────────────────────────────────────────────
    // hwnd is needed to call SetCapture / ReleaseCapture.
    // Returns true if any widget handled the event (so OverlayWindow knows
    // not to dismiss or do other default actions).
    bool OnDoubleClick(UINT flags, float x, float y, HWND hwnd);
    bool OnMouseDown(UINT flags, float x, float y, HWND hwnd);
    bool OnMouseMove(UINT flags, float x, float y);
    bool OnMouseUp  (UINT flags, float x, float y);

    // ── Timer dispatch ────────────────────────────────────────────────────
    // Returns true if any widget requires a redraw.
    bool OnTimer(UINT_PTR timerId);

    // Returns true if any visible widget's bounds contain (x, y).
    bool HitTest(float x, float y) const;

    // Returns the appropriate cursor for (x, y).
    HCURSOR CursorAt(float x, float y) const;

    // ── Z-order ───────────────────────────────────────────────────────────
    void BringToFront(int id);

private:
    // Returns the topmost visible widget at (px, py), or nullptr.
    Widget* TopAt(float px, float py) const;

    // Snap v to the nearest `grid` multiple if within `threshold` pixels.
    static float Snap(float v, float grid = 20.0f, float threshold = 8.0f);

    std::vector<std::unique_ptr<Widget>> m_widgets;

    // ── Drag state ────────────────────────────────────────────────────────
    int   m_dragId   = -1;
    float m_dragOffX = 0.f;   // cursor-to-widget-origin offset at drag start
    float m_dragOffY = 0.f;

    // ── Resize state ──────────────────────────────────────────────────────
    int                m_resizeId     = -1;
    int                m_activeWidgetId = -1;
    Widget::ResizeEdge m_resizeEdge   = Widget::ResizeEdge::None;
    float              m_resizeBaseW  = 0.f;  // widget size at resize start
    float              m_resizeBaseH  = 0.f;
    float              m_resizeCurX   = 0.f;  // cursor position at resize start
    float              m_resizeCurY   = 0.f;
};
