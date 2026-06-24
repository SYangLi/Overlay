#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// Renderer.h — Direct2D + DirectWrite rendering layer
//
// Wraps the D2D1 HWND render target and a DWrite factory.
// Provides drawing primitives used by OverlayWindow and future gadgets.
//
// Usage:
//   Renderer r;
//   r.Init(hwnd);           // call once after window is created
//   r.OnResize(w, h);       // call from WM_SIZE
//   r.BeginDraw();
//   r.Clear(...);
//   r.FillRoundedRect(...);
//   r.DrawText(...);
//   r.EndDraw();            // returns false on device loss — re-call Init()
// ─────────────────────────────────────────────────────────────────────────────

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <d2d1.h>
#include <dwrite.h>

#include <string>
#include <unordered_map>

class Renderer
{
public:
    Renderer()  = default;
    ~Renderer() { Shutdown(); }

    // Non-copyable
    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Creates D2D factory, DWrite factory, and an HWND render target.
    bool Init(HWND hwnd);

    // Releases all device resources.
    void Shutdown();

    bool IsReady() const { return m_target != nullptr; }

    // Call on WM_SIZE to resize the render target.
    void OnResize(UINT width, UINT height);

    // ── Frame ───────────────────────────────────────────────────────────────
    void BeginDraw();

    // Returns false if the device was lost (D2DERR_RECREATE_TARGET).
    // Caller should re-call Init() and redraw.
    bool EndDraw();

    // ── Colour helpers ──────────────────────────────────────────────────────
    // Parse "#RRGGBB" or "#AARRGGBB" hex strings → D2D1_COLOR_F.
    static D2D1_COLOR_F ColorFromHex(const std::string& hex, float alpha = 1.0f);

    static D2D1_COLOR_F Rgba(float r, float g, float b, float a = 1.0f)
    {
        return D2D1::ColorF(r, g, b, a);
    }

    // ── Primitives ──────────────────────────────────────────────────────────
    void Clear(D2D1_COLOR_F color);

    void FillRect(D2D1_RECT_F rect, D2D1_COLOR_F color);
    void DrawRect(D2D1_RECT_F rect, D2D1_COLOR_F color, float stroke = 1.0f);

    void FillRoundedRect(D2D1_RECT_F rect, float rx, float ry, D2D1_COLOR_F color);
    void DrawRoundedRect(D2D1_RECT_F rect, float rx, float ry,
                         D2D1_COLOR_F color, float stroke = 1.0f);

    void DrawLine(D2D1_POINT_2F a, D2D1_POINT_2F b,
                  D2D1_COLOR_F color, float stroke = 1.0f);

    // Draw text inside `rect`.
    //   halign: DWRITE_TEXT_ALIGNMENT_LEADING / _CENTER / _TRAILING
    //   valign: DWRITE_PARAGRAPH_ALIGNMENT_NEAR / _CENTER / _FAR
    void DrawText(const std::wstring&        text,
                  D2D1_RECT_F                rect,
                  D2D1_COLOR_F               color,
                  float                      fontSize = 14.0f,
                  DWRITE_TEXT_ALIGNMENT      halign   = DWRITE_TEXT_ALIGNMENT_LEADING,
                  DWRITE_PARAGRAPH_ALIGNMENT valign   = DWRITE_PARAGRAPH_ALIGNMENT_NEAR,
                  bool                       bold     = false);

    // Size of the current render target in DIPs.
    D2D1_SIZE_F Size() const;

private:
    // Lazily set colour on the shared brush and return it.
    ID2D1SolidColorBrush* Brush(D2D1_COLOR_F color);

    // Retrieve (or create) a cached text format for (fontSize, bold).
    IDWriteTextFormat* TextFormat(float fontSize, bool bold);

    // Release only device-dependent resources (render target + brush).
    void ReleaseDevice();

    // ── D2D / DWrite interfaces ─────────────────────────────────────────────
    ID2D1Factory*           m_factory  = nullptr;  // device-independent
    ID2D1HwndRenderTarget*  m_target   = nullptr;  // device-dependent
    IDWriteFactory*         m_dwrite   = nullptr;  // device-independent
    ID2D1SolidColorBrush*   m_brush    = nullptr;  // shared, recoloured per draw

    // Cache: key = (int)(fontSize * 10) * 2 + bold
    std::unordered_map<int, IDWriteTextFormat*> m_textFormats;
};
