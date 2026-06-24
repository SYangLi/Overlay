#include "LauncherToolbar.h"
#include "Renderer.h"
#include "App.h"
#include "Config.h"
#include "OverlayWindow.h"
#include "WidgetManager.h"

D2D1_RECT_F LauncherToolbar::GetBounds() const
{
    auto pos = App::Instance()->GetConfig().GetData().toolbarPosition;
    if (pos == "Hidden") return { 0, 0, 0, 0 };

    float sw = App::Instance()->GetOverlayWindow()->GetScreenWidth();
    float sh = App::Instance()->GetOverlayWindow()->GetScreenHeight();

    float tbWidth = 60.f;
    float tbLength = m_icons.size() * 50.f + 20.f;
    
    if (pos == "Left") return { 10.f, (sh - tbLength) / 2.f, 10.f + tbWidth, (sh + tbLength) / 2.f };
    if (pos == "Right") return { sw - 10.f - tbWidth, (sh - tbLength) / 2.f, sw - 10.f, (sh + tbLength) / 2.f };
    if (pos == "Top") return { (sw - tbLength) / 2.f, 10.f, (sw + tbLength) / 2.f, 10.f + tbWidth };
    if (pos == "Bottom") return { (sw - tbLength) / 2.f, sh - 10.f - tbWidth, (sw + tbLength) / 2.f, sh - 10.f };

    return { 0, 0, 0, 0 };
}

D2D1_RECT_F LauncherToolbar::GetIconRect(int index) const
{
    D2D1_RECT_F b = GetBounds();
    auto pos = App::Instance()->GetConfig().GetData().toolbarPosition;
    
    if (pos == "Left" || pos == "Right") {
        float y = b.top + 10.f + index * 50.f;
        return { b.left + 10.f, y, b.left + 50.f, y + 40.f };
    } else {
        float x = b.left + 10.f + index * 50.f;
        return { x, b.top + 10.f, x + 40.f, b.top + 50.f };
    }
}

void LauncherToolbar::Paint(Renderer& r)
{
    auto pos = App::Instance()->GetConfig().GetData().toolbarPosition;
    if (pos == "Hidden") return;

    D2D1_RECT_F b = GetBounds();
    auto bg = Renderer::ColorFromHex("#1E1E2E", 0.85f);
    auto border = Renderer::ColorFromHex("#89B4FA", 0.4f);

    r.FillRoundedRect({ b.left + 3.f, b.top + 3.f, b.right + 3.f, b.bottom + 3.f }, 20.f, 20.f, Renderer::Rgba(0.f, 0.f, 0.f, 0.3f));
    r.FillRoundedRect(b, 20.f, 20.f, bg);
    r.DrawRoundedRect(b, 20.f, 20.f, border, 1.5f);

    auto txtCol = Renderer::ColorFromHex("#CDD6F4");
    for (size_t i = 0; i < m_icons.size(); ++i) {
        D2D1_RECT_F iRc = GetIconRect((int)i);
        r.DrawText(m_icons[i].symbol, iRc, txtCol, 22.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
    }
}

bool LauncherToolbar::OnMouseUp(float px, float py)
{
    auto pos = App::Instance()->GetConfig().GetData().toolbarPosition;
    if (pos == "Hidden") return false;

    D2D1_RECT_F b = GetBounds();
    if (px >= b.left && px <= b.right && py >= b.top && py <= b.bottom) {
        for (size_t i = 0; i < m_icons.size(); ++i) {
            D2D1_RECT_F iRc = GetIconRect((int)i);
            if (px >= iRc.left && px <= iRc.right && py >= iRc.top && py <= iRc.bottom) {
                App::Instance()->GetOverlayWindow()->GetWidgetManager().SpawnWidget(m_icons[i].type);
                return true;
            }
        }
        return true; // Clicked toolbar background
    }
    return false;
}

bool LauncherToolbar::HitTest(float px, float py) const
{
    auto pos = App::Instance()->GetConfig().GetData().toolbarPosition;
    if (pos == "Hidden") return false;

    D2D1_RECT_F b = GetBounds();
    return (px >= b.left && px <= b.right && py >= b.top && py <= b.bottom);
}
