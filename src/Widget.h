#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// Widget.h — Abstract base class for all overlay gadgets
//
// Derived classes implement Paint() and optionally override mouse events.
// Drag, resize, and z-order are managed by WidgetManager.
// ─────────────────────────────────────────────────────────────────────────────

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <d2d1.h>

#include <string>

class Renderer;

class Widget
{
public:
    // Which part of the widget border the cursor is over
    enum class ResizeEdge { None, Right, Bottom, BottomRight };

    Widget(int id, std::wstring title,
           float x, float y, float w, float h);
    virtual ~Widget() = default;

    Widget(const Widget&)            = delete;
    Widget& operator=(const Widget&) = delete;

    // ── Rendering ─────────────────────────────────────────────────────────
    virtual void Paint(Renderer& r) = 0;

    // ── Input events (overlay-window client coordinates) ──────────────────
    // Note: drag and resize are handled by WidgetManager before these are called.
    virtual void OnMouseDown(UINT /*flags*/, float /*x*/, float /*y*/) {}
    virtual void OnMouseMove(UINT /*flags*/, float /*x*/, float /*y*/) {}
    virtual void OnMouseUp  (UINT /*flags*/, float /*x*/, float /*y*/) {}
    virtual void OnDoubleClick(UINT /*flags*/, float /*x*/, float /*y*/) {}

    // ── Persistence ───────────────────────────────────────────────────────
    // Identifies the widget type for layout serialisation ("timer", "todo", "panel").
    virtual std::string GetType() const = 0;
    // Returns a JSON string containing widget-specific state.
    virtual std::string SaveState() const { return "{}"; }
    // Restores widget-specific state from a JSON string.
    virtual void LoadState(const std::string& /*json*/) {}

    // ── Tick events ───────────────────────────────────────────────────────
    // Called from OverlayWindow WM_TIMER. Return true if a repaint is needed.
    virtual bool OnTimer(UINT_PTR /*timerId*/) { return false; }

    // ── Hit testing ───────────────────────────────────────────────────────
    bool       HitTest       (float px, float py) const;
    virtual bool TitleBarHit(float px, float py) const;
    ResizeEdge ResizeHitTest (float px, float py) const;

    // ── Geometry ──────────────────────────────────────────────────────────
    D2D1_RECT_F Bounds()      const { return { x, y, x + w, y + h }; }
    D2D1_RECT_F TitleBarRect() const { return { x, y, x + w, y + TITLE_H }; }
    D2D1_RECT_F ContentRect() const { return { x, y + TITLE_H, x + w, y + h }; }

    // ── Properties ────────────────────────────────────────────────────────
    int          id;
    std::wstring title;
    float        x, y;           // top-left position in overlay coords
    float        w, h;           // size
    bool         visible = true;
    bool         locked  = false;
    int          zIndex  = 0;

    static constexpr float RESIZE_MARGIN = 10.0f;
    static constexpr float TITLE_H       = 30.0f;
    static constexpr float MIN_W         = 140.0f;
    static constexpr float MIN_H         = 90.0f;
};
