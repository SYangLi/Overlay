import re

with open('c:/Users/SYang/Projects/Overlay/src/widgets/CalculatorWidget.h', 'r', encoding='utf-8') as f:
    h = f.read()

h = h.replace('void HandleButton(const std::wstring& btn);', 'void HandleButton(const std::wstring& btn, bool isHexAlpha = false);')

with open('c:/Users/SYang/Projects/Overlay/src/widgets/CalculatorWidget.h', 'w', encoding='utf-8') as f:
    f.write(h)

with open('c:/Users/SYang/Projects/Overlay/src/widgets/CalculatorWidget.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

c = c.replace('void CalculatorWidget::HandleButton(const std::wstring& btn)', 'void CalculatorWidget::HandleButton(const std::wstring& btn, bool isHexAlpha)')
c = c.replace('if (btn == L"C" || btn == L"CE")', 'if (!isHexAlpha && (btn == L"C" || btn == L"CE"))')

# Replace color logic in Paint
color_old = '''            auto btnBg = Renderer::ColorFromHex("#45475A", 0.6f);
            if (btn == L"=" || btn == L"C" || btn == L"DEL" || btn == L"CE")
                btnBg = Renderer::ColorFromHex("#89B4FA", 0.4f);'''

color_new = '''            bool isHexLetter = (m_mode == CalcMode::Programmer && col == 0);
            auto btnBg = Renderer::ColorFromHex("#45475A", 0.6f);
            if (!isHexLetter && (btn == L"=" || btn == L"C" || btn == L"DEL" || btn == L"CE"))
                btnBg = Renderer::ColorFromHex("#89B4FA", 0.4f);'''

c = c.replace(color_old, color_new)

# Replace click logic in OnMouseUp
click_old = '''                HandleButton(btns[row * cols + col]);
                return;'''
click_new = '''                bool isHexLetter = (m_mode == CalcMode::Programmer && col == 0);
                HandleButton(btns[row * cols + col], isHexLetter);
                return;'''

c = c.replace(click_old, click_new)

with open('c:/Users/SYang/Projects/Overlay/src/widgets/CalculatorWidget.cpp', 'w', encoding='utf-8') as f:
    f.write(c)

