import re

with open('c:/Users/SYang/Projects/Overlay/src/LauncherToolbar.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

c = c.replace('#include "App.h"', '#include "App.h"\n#include "Config.h"')

with open('c:/Users/SYang/Projects/Overlay/src/LauncherToolbar.cpp', 'w', encoding='utf-8') as f:
    f.write(c)

