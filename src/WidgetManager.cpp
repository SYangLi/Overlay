#include "widgets/TimerWidget.h"
#include "widgets/TodoWidget.h"
#include "widgets/PanelWidget.h"
#include "widgets/CalculatorWidget.h"
// ─────────────────────────────────────────────────────────────────────────────
// WidgetManager.cpp
// ─────────────────────────────────────────────────────────────────────────────

// Prevent Windows.h min/max macros from conflicting with <algorithm>
#define NOMINMAX

#include "WidgetManager.h"
#include "Renderer.h"

#include <algorithm>
#include <cmath>

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

float WidgetManager::Snap(float v, float grid, float threshold)
{
    const float snapped = std::round(v / grid) * grid;
    return std::abs(v - snapped) <= threshold ? snapped : v;
}

Widget* WidgetManager::TopAt(float px, float py) const
{
    Widget* best = nullptr;
    for (const auto& w : m_widgets)
    {
        if (!w->visible) continue;
        if (!w->HitTest(px, py)) continue;
        if (!best || w->zIndex > best->zIndex)
            best = w.get();
    }
    return best;
}

// ---------------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------------

void WidgetManager::Add(std::unique_ptr<Widget> widget)
{
    m_widgets.push_back(std::move(widget));
}

void WidgetManager::Remove(int id)
{
    m_widgets.erase(
        std::remove_if(m_widgets.begin(), m_widgets.end(),
                       [id](const auto& w) { return w->id == id; }),
        m_widgets.end());
}


#include "widgets/TimerWidget.h"
#include "widgets/TodoWidget.h"
#include "widgets/PanelWidget.h"
#include "widgets/CalculatorWidget.h"
#include "App.h"
#include "Config.h"

void WidgetManager::SpawnWidget(const std::string& type)
{
    int nextId = 1;
    for (const auto& w : m_widgets) {
        if (w->id >= nextId) nextId = w->id + 1;
    }

    std::wstring title = L"Gadget";
    float w = 300.f, h = 300.f;

    if (type == "timer") { title = L"Pomodoro"; w = 260.f; h = 220.f; }
    else if (type == "todo") { title = L"Tasks"; w = 320.f; h = 260.f; }
    else if (type == "calculator") { title = L"Calculator"; w = 300.f; h = 420.f; }
    else if (type == "panel") { title = L"Note"; w = 300.f; h = 300.f; }

    float startX = 400.f;
    float startY = 400.f;
    // Just offset slightly based on ID so they don't exactly overlap
    startX += (nextId % 5) * 40.f;
    startY += (nextId % 5) * 40.f;

    std::unique_ptr<Widget> widget;
    if (type == "timer") widget = std::make_unique<TimerWidget>(nextId, title, startX, startY, w, h);
    else if (type == "todo") widget = std::make_unique<TodoWidget>(nextId, title, startX, startY, w, h);
    else if (type == "calculator") widget = std::make_unique<CalculatorWidget>(nextId, title, startX, startY, w, h);
    else widget = std::make_unique<PanelWidget>(nextId, title, startX, startY, w, h);

    if (widget) {
        widget->zIndex = nextId;
        Add(std::move(widget));
        BringToFront(nextId);
        App::Instance()->GetConfig().Save();
    }
}

void WidgetManager::Clear()
{
    m_widgets.clear();
    m_dragId         = -1;
    m_resizeId       = -1;
    m_activeWidgetId = -1;
    m_resizeEdge     = Widget::ResizeEdge::None;
}

Widget* WidgetManager::Find(int id)
{
    for (auto& w : m_widgets)
        if (w->id == id) return w.get();
    return nullptr;
}

void WidgetManager::BringToFront(int id)
{
    int maxZ = 0;
    for (const auto& w : m_widgets)
        maxZ = (std::max)(maxZ, w->zIndex);
    if (Widget* wgt = Find(id))
        wgt->zIndex = maxZ + 1;
}

// ---------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------

void WidgetManager::Render(Renderer& r) const
{
    // Build a sorted view (ascending z-index = back → front)
    std::vector<Widget*> sorted;
    sorted.reserve(m_widgets.size());
    for (const auto& w : m_widgets)
        if (w->visible) sorted.push_back(w.get());

    std::stable_sort(sorted.begin(), sorted.end(),
                     [](const Widget* a, const Widget* b) {
                         return a->zIndex < b->zIndex;
                     });

    for (Widget* w : sorted)
        w->Paint(r);
}

// ---------------------------------------------------------------------------
// Hit testing
// ---------------------------------------------------------------------------

bool WidgetManager::HitTest(float x, float y) const
{
    return TopAt(x, y) != nullptr;
}

HCURSOR WidgetManager::CursorAt(float x, float y) const
{
    const Widget* w = TopAt(x, y);
    if (!w) return LoadCursorW(nullptr, IDC_ARROW);

    switch (w->ResizeHitTest(x, y))
    {
    case Widget::ResizeEdge::Right:       return LoadCursorW(nullptr, IDC_SIZEWE);
    case Widget::ResizeEdge::Bottom:      return LoadCursorW(nullptr, IDC_SIZENS);
    case Widget::ResizeEdge::BottomRight: return LoadCursorW(nullptr, IDC_SIZENWSE);
    default:
        return w->TitleBarHit(x, y)
             ? LoadCursorW(nullptr, IDC_SIZEALL)
             : LoadCursorW(nullptr, IDC_ARROW);
    }
}

// ---------------------------------------------------------------------------
// Timer dispatch
// ---------------------------------------------------------------------------

bool WidgetManager::OnTimer(UINT_PTR timerId)
{
    bool needsRedraw = false;
    for (auto& w : m_widgets)
    {
        if (w->visible && w->OnTimer(timerId))
            needsRedraw = true;
    }
    return needsRedraw;
}

// ---------------------------------------------------------------------------
// Mouse dispatch
// ---------------------------------------------------------------------------

#include "InputBox.h"
#include "App.h"
#include "Config.h"

bool WidgetManager::OnDoubleClick(UINT flags, float x, float y, HWND hwnd)
{
    Widget* w = TopAt(x, y);
    if (!w) return false;

    // Check if double click happened on the title bar
    if (w->TitleBarHit(x, y))
    {
        D2D1_RECT_F titleRc = w->TitleBarRect();
        
        RECT winRect;
        GetWindowRect(hwnd, &winRect);
        
        RECT bounds;
        bounds.left = winRect.left + static_cast<LONG>(titleRc.left + 10.f);
        bounds.top = winRect.top + static_cast<LONG>(titleRc.top);
        bounds.right = winRect.left + static_cast<LONG>(titleRc.right - 70.f);
        bounds.bottom = winRect.top + static_cast<LONG>(titleRc.bottom);

        HFONT hFont = CreateFontW(-14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        
        std::wstring outText = w->title;
        if (InputBox::ShowInline(hwnd, bounds, hFont, RGB(30, 30, 46), RGB(205, 214, 244), outText))
        {
            if (!outText.empty())
            {
                w->title = outText;
                App::Instance()->GetConfig().Save();
            }
        }
        DeleteObject(hFont);
        return true;
    }
    
    w->OnDoubleClick(flags, x, y);
    return true;
}


bool WidgetManager::OnMouseDown(UINT flags, float x, float y, HWND hwnd)
{
    Widget* w = TopAt(x, y);
    if (!w) return false;

    // Bring clicked widget in front of others
    BringToFront(w->id);

    if (!w->locked)
    {
        // Resize takes priority over drag
        const auto edge = w->ResizeHitTest(x, y);
        if (edge != Widget::ResizeEdge::None)
        {
            m_resizeId    = w->id;
            m_resizeEdge  = edge;
            m_resizeBaseW = w->w;
            m_resizeBaseH = w->h;
            m_resizeCurX  = x;
            m_resizeCurY  = y;
            SetCapture(hwnd);
            return true;
        }

        // Drag from title bar
        if (w->TitleBarHit(x, y))
        {
            m_dragId   = w->id;
            m_dragOffX = x - w->x;
            m_dragOffY = y - w->y;
            SetCapture(hwnd);
            return true;
        }
    }

    // Forward to widget for custom handling (e.g. close button, drag items)
    w->OnMouseDown(flags, x, y);
    m_activeWidgetId = w->id;
    SetCapture(hwnd);
    return true;
}

bool WidgetManager::OnMouseMove(UINT flags, float x, float y)
{
    // Active drag
    if (m_dragId != -1)
    {
        if (Widget* w = Find(m_dragId))
        {
            w->x = Snap(x - m_dragOffX);
            w->y = Snap(y - m_dragOffY);
        }
        return true;
    }

    // Active resize
    if (m_resizeId != -1)
    {
        if (Widget* w = Find(m_resizeId))
        {
            const float dx = x - m_resizeCurX;
            const float dy = y - m_resizeCurY;
            if (m_resizeEdge == Widget::ResizeEdge::Right ||
                m_resizeEdge == Widget::ResizeEdge::BottomRight)
                w->w = (std::max)(Widget::MIN_W, Snap(m_resizeBaseW + dx));
            if (m_resizeEdge == Widget::ResizeEdge::Bottom ||
                m_resizeEdge == Widget::ResizeEdge::BottomRight)
                w->h = (std::max)(Widget::MIN_H, Snap(m_resizeBaseH + dy));
        }
        return true;
    }

    // Active custom widget drag (e.g. reordering items)
    if (m_activeWidgetId != -1)
    {
        if (Widget* w = Find(m_activeWidgetId))
            w->OnMouseMove(flags, x, y);
        return true;
    }

    // Hover forwarding
    if (Widget* w = TopAt(x, y))
    {
        w->OnMouseMove(flags, x, y);
        return true;
    }
    return false;
}

bool WidgetManager::OnMouseUp(UINT flags, float x, float y)
{
    const bool wasDragging = m_dragId   != -1;
    const bool wasResizing = m_resizeId != -1;
    const int  oldActiveId = m_activeWidgetId;

    m_dragId         = -1;
    m_resizeId       = -1;
    m_activeWidgetId = -1;
    m_resizeEdge     = Widget::ResizeEdge::None;

    if (wasDragging || wasResizing || oldActiveId != -1)
    {
        ReleaseCapture();
        if (oldActiveId != -1)
        {
            if (Widget* w = Find(oldActiveId))
                w->OnMouseUp(flags, x, y);
        }
        return true;
    }

    if (Widget* w = TopAt(x, y))
    {
        w->OnMouseUp(flags, x, y);
        return true;
    }
    return false;
}
