with open('c:/Users/SYang/Projects/Overlay/src/Widget.h', 'r', encoding='utf-8') as f:
    wh = f.read()

wh = wh.replace('virtual void OnMouseUp  (UINT /*flags*/, float /*x*/, float /*y*/) {}', 'virtual void OnMouseUp  (UINT /*flags*/, float /*x*/, float /*y*/) {}\n    virtual void OnDoubleClick(UINT /*flags*/, float /*x*/, float /*y*/) {}')

with open('c:/Users/SYang/Projects/Overlay/src/Widget.h', 'w', encoding='utf-8') as f:
    f.write(wh)
