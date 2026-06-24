import re

with open('c:/Users/SYang/Projects/Overlay/src/LauncherToolbar.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

hit_test = '''
bool LauncherToolbar::HitTest(float px, float py) const
{
    auto pos = App::Instance()->GetConfig().GetData().toolbarPosition;
    if (pos == "Hidden") return false;

    D2D1_RECT_F b = GetBounds();
    return (px >= b.left && px <= b.right && py >= b.top && py <= b.bottom);
}
'''
if 'LauncherToolbar::HitTest' not in c:
    c += hit_test

with open('c:/Users/SYang/Projects/Overlay/src/LauncherToolbar.cpp', 'w', encoding='utf-8') as f:
    f.write(c)


with open('c:/Users/SYang/Projects/Overlay/src/OverlayWindow.cpp', 'r', encoding='utf-8') as f:
    oc = f.read()

# Fix WM_NCHITTEST
nchit_old = '''        return self->m_widgets.HitTest(
                   static_cast<float>(pt.x), static_cast<float>(pt.y))
             ? HTCLIENT
             : HTTRANSPARENT;'''
nchit_new = '''        if (self->m_launcherToolbar.HitTest((float)pt.x, (float)pt.y)) return HTCLIENT;
        return self->m_widgets.HitTest((float)pt.x, (float)pt.y) ? HTCLIENT : HTTRANSPARENT;'''
oc = oc.replace(nchit_old, nchit_new)

# Fix WM_LBUTTONDOWN
lbtn_old = '''            self->m_widgets.OnMouseDown(
                static_cast<UINT>(wParam), mx, my, hwnd);
            InvalidateRect(hwnd, nullptr, FALSE); // redraw for z-order change'''
lbtn_new = '''            if (self->m_launcherToolbar.HitTest(mx, my)) {
                // Toolbar consumes click
            } else {
                self->m_widgets.OnMouseDown(static_cast<UINT>(wParam), mx, my, hwnd);
            }
            InvalidateRect(hwnd, nullptr, FALSE);'''
oc = oc.replace(lbtn_old, lbtn_new)

# Fix WM_LBUTTONUP
lbtnup_old = '''            self->m_widgets.OnMouseUp(
                static_cast<UINT>(wParam), mx, my);
            InvalidateRect(hwnd, nullptr, FALSE); // may have closed a widget'''
lbtnup_new = '''            if (self->m_launcherToolbar.OnMouseUp(mx, my)) {
                // Toolbar handled it
            } else {
                self->m_widgets.OnMouseUp(static_cast<UINT>(wParam), mx, my);
            }
            InvalidateRect(hwnd, nullptr, FALSE);'''
oc = oc.replace(lbtnup_old, lbtnup_new)

with open('c:/Users/SYang/Projects/Overlay/src/OverlayWindow.cpp', 'w', encoding='utf-8') as f:
    f.write(oc)

