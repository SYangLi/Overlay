import re

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'r', encoding='utf-8') as f:
    wc = f.read()

wc = wc.replace('    return false;\n}', '    w->OnDoubleClick(flags, x, y);\n    return true;\n}')

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'w', encoding='utf-8') as f:
    f.write(wc)

