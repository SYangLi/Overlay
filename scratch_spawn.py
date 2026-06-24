import re

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# I will add the SpawnWidget method at the end of the file, or near the lifecycle methods
spawn_logic = '''
#include "widgets/TimerWidget.h"
#include "widgets/TodoWidget.h"
#include "widgets/PanelWidget.h"
#include "widgets/CalculatorWidget.h"
#include "App.h"

void WidgetManager::SpawnWidget(const std::string& type)
{
    int nextId = 1;
    for (const auto& w : m_widgets) {
        if (w->id >= nextId) nextId = w->id + 1;
    }

    std::wstring title = L"Gadget";
    float w = 300.f, h = 300.f;

    if (type == "timer") { title = L"Pomodoro"; w = 260.f; h = 220.f; }
    else if (type == "todo") { title = L"Tasks"; w = 320.f; h = 260.f; }
    else if (type == "calculator") { title = L"Calculator"; w = 300.f; h = 420.f; }
    else if (type == "panel") { title = L"Note"; w = 300.f; h = 300.f; }

    float startX = 400.f;
    float startY = 400.f;
    // Just offset slightly based on ID so they don't exactly overlap
    startX += (nextId % 5) * 40.f;
    startY += (nextId % 5) * 40.f;

    std::unique_ptr<Widget> widget;
    if (type == "timer") widget = std::make_unique<TimerWidget>(nextId, title, startX, startY, w, h);
    else if (type == "todo") widget = std::make_unique<TodoWidget>(nextId, title, startX, startY, w, h);
    else if (type == "calculator") widget = std::make_unique<CalculatorWidget>(nextId, title, startX, startY, w, h);
    else widget = std::make_unique<PanelWidget>(nextId, title, startX, startY, w, h);

    if (widget) {
        widget->zIndex = nextId;
        Add(std::move(widget));
        BringToFront(nextId);
        App::Instance()->GetConfig().Save();
    }
}
'''

# Find a good place to insert it
content = content.replace('void WidgetManager::Clear()', spawn_logic + '\nvoid WidgetManager::Clear()')

# Add missing includes at the top
content = '#include "widgets/TimerWidget.h"\n#include "widgets/TodoWidget.h"\n#include "widgets/PanelWidget.h"\n#include "widgets/CalculatorWidget.h"\n' + content

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'w', encoding='utf-8') as f:
    f.write(content)
