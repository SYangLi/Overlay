import re

with open('c:/Users/SYang/Projects/Overlay/src/OverlayWindow.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Paint
content = content.replace('m_widgets.Render(*m_renderer);', 'm_widgets.Render(*m_renderer);\n            m_launcherToolbar.Paint(*m_renderer);')

# OnMouseUp
mouse_up = '''    case WM_LBUTTONUP:
        {
            float px = (float)GET_X_LPARAM(lParam);
            float py = (float)GET_Y_LPARAM(lParam);

            if (m_launcherToolbar.OnMouseUp(px, py)) {
                // Toolbar handled it
            } else {
                m_widgets.OnMouseUp(msg, px, py);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }'''

content = re.sub(r'    case WM_LBUTTONUP:[\s\S]*?return 0;\n        \}', mouse_up, content)

with open('c:/Users/SYang/Projects/Overlay/src/OverlayWindow.cpp', 'w', encoding='utf-8') as f:
    f.write(content)
