import re

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

# Fix the OnDoubleClick signature
c = c.replace('bool WidgetManager::OnDoubleClick(UINT /*flags*/, float x, float y, HWND hwnd)', 'bool WidgetManager::OnDoubleClick(UINT flags, float x, float y, HWND hwnd)')

# Remove w->OnDoubleClick from OnMouseUp
c = c.replace('    w->OnDoubleClick(flags, x, y);\n    return true;\n}', '    return false;\n}')

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'w', encoding='utf-8') as f:
    f.write(c)
