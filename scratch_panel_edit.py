import re

# InputBox.h
with open('c:/Users/SYang/Projects/Overlay/src/InputBox.h', 'r', encoding='utf-8') as f:
    h = f.read()

h = h.replace('std::wstring& outText);', 'std::wstring& outText, bool multiline = false);')
with open('c:/Users/SYang/Projects/Overlay/src/InputBox.h', 'w', encoding='utf-8') as f:
    f.write(h)

# InputBox.cpp
with open('c:/Users/SYang/Projects/Overlay/src/InputBox.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

# Add multiline to context
c = c.replace('struct InlineBoxContext\n{', 'struct InlineBoxContext\n{\n    bool multiline = false;\n')

# Subclass proc logic
subclass_old = '''    if (msg == WM_KEYDOWN)
    {
        if (wParam == VK_RETURN)
        {
            ctx->ok = true;
            int len = GetWindowTextLengthW(hwnd);
            std::vector<wchar_t> buf(len + 1);
            GetWindowTextW(hwnd, buf.data(), len + 1);
            ctx->result = buf.data();
            PostMessageW(GetParent(hwnd), WM_CLOSE, 0, 0);
            return 0;
        }
        else if (wParam == VK_ESCAPE)
        {
            PostMessageW(GetParent(hwnd), WM_CLOSE, 0, 0);
            return 0;
        }
    }'''

subclass_new = '''    if (msg == WM_KEYDOWN)
    {
        if (wParam == VK_RETURN && !ctx->multiline)
        {
            ctx->ok = true;
            int len = GetWindowTextLengthW(hwnd);
            std::vector<wchar_t> buf(len + 1);
            GetWindowTextW(hwnd, buf.data(), len + 1);
            ctx->result = buf.data();
            PostMessageW(GetParent(hwnd), WM_CLOSE, 0, 0);
            return 0;
        }
        else if (wParam == VK_ESCAPE)
        {
            PostMessageW(GetParent(hwnd), WM_CLOSE, 0, 0);
            return 0;
        }
    }'''
c = c.replace(subclass_old, subclass_new)

# Creation style
creation_old = '''        ctx->hwndEdit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,'''
creation_new = '''        DWORD style = WS_CHILD | WS_VISIBLE;
        if (ctx->multiline) style |= ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL;
        else style |= ES_AUTOHSCROLL;
        ctx->hwndEdit = CreateWindowExW(0, L"EDIT", L"", style,'''
c = c.replace(creation_old, creation_new)

# WA_INACTIVE to save text
inactive_old = '''    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE)
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
        return 0;'''
inactive_new = '''    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE)
        {
            ctx->ok = true;
            if (ctx->hwndEdit) {
                int len = GetWindowTextLengthW(ctx->hwndEdit);
                std::vector<wchar_t> buf(len + 1);
                GetWindowTextW(ctx->hwndEdit, buf.data(), len + 1);
                ctx->result = buf.data();
            }
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
        }
        return 0;'''
c = c.replace(inactive_old, inactive_new)

# Signature update
c = c.replace('bool InputBox::ShowInline(HWND parent, RECT bounds, HFONT hFont, COLORREF bg, COLORREF fg, std::wstring& outText)', 
              'bool InputBox::ShowInline(HWND parent, RECT bounds, HFONT hFont, COLORREF bg, COLORREF fg, std::wstring& outText, bool multiline)')

c = c.replace('ctx.fg = fg;', 'ctx.fg = fg;\n    ctx.multiline = multiline;')

with open('c:/Users/SYang/Projects/Overlay/src/InputBox.cpp', 'w', encoding='utf-8') as f:
    f.write(c)

# PanelWidget.h
with open('c:/Users/SYang/Projects/Overlay/src/widgets/PanelWidget.h', 'r', encoding='utf-8') as f:
    ph = f.read()

ph = ph.replace('void OnMouseUp(UINT flags, float px, float py) override;', 'void OnMouseUp(UINT flags, float px, float py) override;\n    void OnDoubleClick(UINT flags, float px, float py) override;')

with open('c:/Users/SYang/Projects/Overlay/src/widgets/PanelWidget.h', 'w', encoding='utf-8') as f:
    f.write(ph)

# PanelWidget.cpp
with open('c:/Users/SYang/Projects/Overlay/src/widgets/PanelWidget.cpp', 'r', encoding='utf-8') as f:
    pc = f.read()

impl = '''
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
'''

if 'PanelWidget::OnDoubleClick' not in pc:
    pc = pc.replace('void PanelWidget::OnMouseUp', '#include "../InputBox.h"\n#include "../App.h"\n#include "../Config.h"\n' + impl + '\nvoid PanelWidget::OnMouseUp')

with open('c:/Users/SYang/Projects/Overlay/src/widgets/PanelWidget.cpp', 'w', encoding='utf-8') as f:
    f.write(pc)

