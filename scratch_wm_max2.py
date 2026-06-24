import re

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

c = c.replace('std::min(', '(std::min)(')
c = c.replace('std::max(', '(std::max)(')

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'w', encoding='utf-8') as f:
    f.write(c)

