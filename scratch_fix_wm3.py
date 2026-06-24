import re

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

# Remove the bad insertions
c = c.replace('    w->OnDoubleClick(flags, x, y);\n    return true;\n}\n\nbool WidgetManager::OnMouseUp', '    return false;\n}\n\nbool WidgetManager::OnMouseUp')
c = c.replace('    w->OnDoubleClick(flags, x, y);\n    return true;\n}\n\nvoid WidgetManager::BringToFront', '    return false;\n}\n\nvoid WidgetManager::BringToFront')

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'w', encoding='utf-8') as f:
    f.write(c)

