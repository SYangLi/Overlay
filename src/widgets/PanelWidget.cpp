// ─────────────────────────────────────────────────────────────────────────────
// PanelWidget.cpp
// ─────────────────────────────────────────────────────────────────────────────

#include "PanelWidget.h"
#include "../Renderer.h"

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

PanelWidget::PanelWidget(int id, std::wstring title,
                         float x, float y, float w, float h)
    : Widget(id, std::move(title), x, y, w, h)
{}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

D2D1_RECT_F PanelWidget::CloseButtonRect() const
{
    // Small circle centred in the right portion of the title bar
    constexpr float R    = 7.0f;
    const float     cx   = x + w - 14.0f - R;
    const float     cy   = y + TITLE_H * 0.5f;
    return { cx - R, cy - R, cx + R, cy + R };
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------

void PanelWidget::Paint(Renderer& r)
{
    const D2D1_RECT_F bounds   = Bounds();
    const D2D1_RECT_F titleRc  = TitleBarRect();
    const D2D1_RECT_F bodyRc   = ContentRect();
    const D2D1_RECT_F closeRc  = CloseButtonRect();

    // ── Colour palette ──────────────────────────────────────────────────────
    const auto bg      = Renderer::ColorFromHex("#1E1E2E", 0.94f);
    const auto border  = Renderer::ColorFromHex("#89B4FA", 0.22f);
    const auto titleBg = Renderer::ColorFromHex("#89B4FA", 0.14f);
    const auto divider = Renderer::ColorFromHex("#89B4FA", 0.28f);
    const auto accent  = Renderer::ColorFromHex("#89B4FA");
    const auto txtMain = Renderer::ColorFromHex("#CDD6F4");
    const auto txtMute = Renderer::ColorFromHex("#585B70");
    const auto closeBg = Renderer::ColorFromHex("#F38BA8", 0.70f);
    const auto closeX  = Renderer::ColorFromHex("#1E1E2E");

    // ── Drop shadow ─────────────────────────────────────────────────────────
    r.FillRoundedRect(
        { bounds.left + 5.f, bounds.top + 5.f,
          bounds.right + 5.f, bounds.bottom + 5.f },
        10.f, 10.f, Renderer::Rgba(0.f, 0.f, 0.f, 0.28f));

    // ── Body ────────────────────────────────────────────────────────────────
    r.FillRoundedRect(bounds, 10.f, 10.f, bg);
    r.DrawRoundedRect(bounds, 10.f, 10.f, border, 1.0f);

    // ── Title bar ───────────────────────────────────────────────────────────
    // Fill the title bar — use a slightly larger rect + square bottom so the
    // rounded top corners of the card show through.
    r.FillRoundedRect(
        { titleRc.left, titleRc.top, titleRc.right, titleRc.bottom + 10.f },
        10.f, 10.f, titleBg);
    // Patch the bottom square corners of the title-bar fill
    r.FillRect(
        { titleRc.left, titleRc.bottom - 10.f, titleRc.right, titleRc.bottom },
        titleBg);

    // Thin divider between title and body
    r.DrawLine(
        { titleRc.left  + 1.f, titleRc.bottom },
        { titleRc.right - 1.f, titleRc.bottom },
        divider, 1.0f);

    // Title text (leave room for the close button on the right)
    r.DrawText(title,
        { titleRc.left + 12.f, titleRc.top,
          closeRc.left - 6.f,  titleRc.bottom },
        txtMain, 12.5f,
        DWRITE_TEXT_ALIGNMENT_LEADING,
        DWRITE_PARAGRAPH_ALIGNMENT_CENTER,
        /*bold=*/true);

    // ── Close button ────────────────────────────────────────────────────────
    r.FillRoundedRect(closeRc, 7.f, 7.f, closeBg);
    r.DrawText(L"\u00d7",          // ×
        closeRc, closeX, 12.0f,
        DWRITE_TEXT_ALIGNMENT_CENTER,
        DWRITE_PARAGRAPH_ALIGNMENT_CENTER,
        /*bold=*/true);

    // ── Content area ────────────────────────────────────────────────────────
    const D2D1_RECT_F inner = {
        bodyRc.left  + 14.f,
        bodyRc.top   +  8.f,
        bodyRc.right - 14.f,
        bodyRc.bottom - 18.f  // leave room for resize handle label
    };

    if (!bodyText.empty())
    {
        r.DrawText(bodyText, inner, txtMain, 12.5f);
    }
    else
    {
        r.DrawText(L"Drag the title bar to move\nPull the corner to resize",
                   inner, txtMute, 11.5f);
    }

    // ── Resize handle (bottom-right chevrons) ────────────────────────────
    constexpr float HL = 13.f;
    const float rx = bounds.right  - 4.f;
    const float ry = bounds.bottom - 4.f;
    // Three diagonal lines of decreasing opacity
    for (int i = 0; i < 3; ++i)
    {
        const float off   = static_cast<float>(i) * 5.f;
        const float alpha = 0.35f - i * 0.10f;
        r.DrawLine({ rx - HL + off, ry },
                   { rx, ry - HL + off },
                   Renderer::ColorFromHex("#89B4FA", alpha), 1.2f);
    }
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

#include "../InputBox.h"
#include "../App.h"
#include "../Config.h"

void PanelWidget::OnDoubleClick(UINT /*flags*/, float px, float py)
{
    const D2D1_RECT_F bodyRc = ContentRect();
    const D2D1_RECT_F inner = {
        bodyRc.left  + 14.f,
        bodyRc.top   +  8.f,
        bodyRc.right - 14.f,
        bodyRc.bottom - 18.f
    };

    if (px >= inner.left && px <= inner.right && py >= inner.top && py <= inner.bottom)
    {
        HWND overlayHwnd = App::Instance()->GetOverlayHwnd();
        RECT winRect;
        GetWindowRect(overlayHwnd, &winRect);
        
        RECT bounds;
        bounds.left = winRect.left + static_cast<LONG>(inner.left);
        bounds.top = winRect.top + static_cast<LONG>(inner.top);
        bounds.right = winRect.left + static_cast<LONG>(inner.right);
        bounds.bottom = winRect.top + static_cast<LONG>(inner.bottom);

        HFONT hFont = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        
        std::wstring outText = bodyText;
        if (InputBox::ShowInline(overlayHwnd, bounds, hFont, RGB(30, 30, 46), RGB(205, 214, 244), outText, true))
        {
            bodyText = outText;
            App::Instance()->GetConfig().Save();
        }
        DeleteObject(hFont);
    }
}

void PanelWidget::OnMouseUp(UINT /*flags*/, float px, float py)
{
    // Click on the × button hides the widget
    const D2D1_RECT_F closeRc = CloseButtonRect();
    if (px >= closeRc.left && px <= closeRc.right &&
        py >= closeRc.top  && py <= closeRc.bottom)
    {
        visible = false;
    }
}
