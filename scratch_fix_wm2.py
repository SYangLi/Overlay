with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

# Fix the flags parameter in OnDoubleClick
c = c.replace('bool WidgetManager::OnDoubleClick(UINT /*flags*/, float x, float y, HWND hwnd)', 'bool WidgetManager::OnDoubleClick(UINT flags, float x, float y, HWND hwnd)')

# Fix the w->OnDoubleClick that were wrongly inserted
# Let's revert the file and apply it properly
