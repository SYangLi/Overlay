import re

with open('c:/Users/SYang/Projects/Overlay/src/Widget.h', 'r', encoding='utf-8') as f:
    c = f.read()

c = c.replace('bool       TitleBarHit   (float px, float py) const;', 'virtual bool TitleBarHit(float px, float py) const;')

with open('c:/Users/SYang/Projects/Overlay/src/Widget.h', 'w', encoding='utf-8') as f:
    f.write(c)

