with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

c = c.replace('bool WidgetManager::OnDoubleClick(UINT flags, float x, float y, HWND hwnd)', 'bool WidgetManager::OnDoubleClick(UINT /*flags*/, float x, float y, HWND hwnd)')

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'w', encoding='utf-8') as f:
    f.write(c)
