import re

# OverlayWindow.cpp
with open('c:/Users/SYang/Projects/Overlay/src/OverlayWindow.cpp', 'r', encoding='utf-8') as f:
    oc = f.read()

oc = oc.replace('wc.style         = CS_HREDRAW | CS_VREDRAW;', 'wc.style         = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;')

dblclk_case = '''    case WM_LBUTTONDBLCLK:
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
'''

if 'WM_LBUTTONDBLCLK' not in oc:
    oc = oc.replace('case WM_LBUTTONDOWN:', dblclk_case + '\n    case WM_LBUTTONDOWN:')

with open('c:/Users/SYang/Projects/Overlay/src/OverlayWindow.cpp', 'w', encoding='utf-8') as f:
    f.write(oc)

# WidgetManager.h
with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.h', 'r', encoding='utf-8') as f:
    wh = f.read()

if 'OnDoubleClick' not in wh:
    wh = wh.replace('bool OnMouseDown', 'bool OnDoubleClick(UINT flags, float x, float y, HWND hwnd);\n    bool OnMouseDown')

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.h', 'w', encoding='utf-8') as f:
    f.write(wh)

# WidgetManager.cpp
with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'r', encoding='utf-8') as f:
    wc = f.read()

dblclk_impl = '''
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
    
    return false;
}
'''
if 'WidgetManager::OnDoubleClick' not in wc:
    wc = wc.replace('bool WidgetManager::OnMouseDown', '#include "InputBox.h"\n#include "App.h"\n#include "Config.h"\n' + dblclk_impl + '\n\nbool WidgetManager::OnMouseDown')

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'w', encoding='utf-8') as f:
    f.write(wc)

