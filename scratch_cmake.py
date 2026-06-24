import re

with open('c:/Users/SYang/Projects/Overlay/CMakeLists.txt', 'r', encoding='utf-8') as f:
    c = f.read()

c = c.replace('src/SettingsWindow.cpp', 'src/SettingsWindow.cpp\n    src/LauncherToolbar.cpp')

with open('c:/Users/SYang/Projects/Overlay/CMakeLists.txt', 'w', encoding='utf-8') as f:
    f.write(c)

