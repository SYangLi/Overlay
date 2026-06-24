import re

# PanelWidget.h
with open('c:/Users/SYang/Projects/Overlay/src/widgets/PanelWidget.h', 'r', encoding='utf-8') as f:
    ph = f.read()

ph = ph.replace('void OnMouseUp(UINT flags, float x, float y) override;', 'void OnMouseUp(UINT flags, float x, float y) override;\n    void OnDoubleClick(UINT flags, float px, float py) override;')

with open('c:/Users/SYang/Projects/Overlay/src/widgets/PanelWidget.h', 'w', encoding='utf-8') as f:
    f.write(ph)

# InputBox.h
with open('c:/Users/SYang/Projects/Overlay/src/InputBox.h', 'r', encoding='utf-8') as f:
    ih = f.read()

# Revert Show
ih = ih.replace('static bool Show(HWND parent, const std::wstring& title, const std::wstring& prompt, std::wstring& outText, bool multiline = false);', 
                'static bool Show(HWND parent, const std::wstring& title, const std::wstring& prompt, std::wstring& outText);')

with open('c:/Users/SYang/Projects/Overlay/src/InputBox.h', 'w', encoding='utf-8') as f:
    f.write(ih)

