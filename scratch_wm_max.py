import re

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

# Add NOMINMAX before Windows.h if it's there, but actually we can just put it at the very top of the file
if '#define NOMINMAX' not in c:
    c = '#define NOMINMAX\n' + c

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'w', encoding='utf-8') as f:
    f.write(c)

