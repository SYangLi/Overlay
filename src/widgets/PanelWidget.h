#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// PanelWidget.h — A draggable, resizable panel gadget (Phase 4 sample)
//
// Renders a dark card with:
//   - Title bar (drag handle) + close button (× hides the widget)
//   - Content area with optional body text
//   - Resize handle in the bottom-right corner
// ─────────────────────────────────────────────────────────────────────────────

#include "../Widget.h"

class PanelWidget : public Widget
{
public:
    PanelWidget(int id, std::wstring title,
                float x, float y, float w, float h);

    std::string GetType() const override { return "panel"; }

    void Paint    (Renderer& r) override;
    void OnMouseUp(UINT flags, float x, float y) override;
    void OnDoubleClick(UINT flags, float px, float py) override;

    std::wstring bodyText; // optional placeholder text in the content area

private:
    D2D1_RECT_F CloseButtonRect() const;
};
