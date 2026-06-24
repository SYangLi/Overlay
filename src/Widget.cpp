// ─────────────────────────────────────────────────────────────────────────────
// Widget.cpp
// ─────────────────────────────────────────────────────────────────────────────

#include "Widget.h"

Widget::Widget(int id, std::wstring title,
               float x, float y, float w, float h)
    : id(id), title(std::move(title))
    , x(x), y(y), w(w), h(h)
{}

bool Widget::HitTest(float px, float py) const
{
    return px >= x && px <= x + w
        && py >= y && py <= y + h;
}

bool Widget::TitleBarHit(float px, float py) const
{
    // Exclude the rightmost 70 pixels so that clicks on title bar buttons 
    // (like Close and Add) do not initiate window dragging.
    return px >= x && px <= x + w - 70.f
        && py >= y && py <= y + TITLE_H;
}

Widget::ResizeEdge Widget::ResizeHitTest(float px, float py) const
{
    if (!HitTest(px, py)) return ResizeEdge::None;

    const bool nearRight  = px >= x + w - RESIZE_MARGIN;
    const bool nearBottom = py >= y + h - RESIZE_MARGIN;

    if (nearRight && nearBottom) return ResizeEdge::BottomRight;
    if (nearRight)               return ResizeEdge::Right;
    if (nearBottom)              return ResizeEdge::Bottom;
    return ResizeEdge::None;
}
