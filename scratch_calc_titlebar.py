import re

with open('c:/Users/SYang/Projects/Overlay/src/widgets/CalculatorWidget.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

impl = '''
bool CalculatorWidget::TitleBarHit(float px, float py) const
{
    const D2D1_RECT_F modeRc = ModeButtonRect();
    if (px >= modeRc.left && px <= modeRc.right && py >= modeRc.top && py <= modeRc.bottom)
        return false;
    return Widget::TitleBarHit(px, py);
}
'''

if 'CalculatorWidget::TitleBarHit' not in c:
    c = c.replace('void CalculatorWidget::OnMouseUp', impl + '\nvoid CalculatorWidget::OnMouseUp')

with open('c:/Users/SYang/Projects/Overlay/src/widgets/CalculatorWidget.cpp', 'w', encoding='utf-8') as f:
    f.write(c)

