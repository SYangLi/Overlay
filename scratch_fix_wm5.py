import re

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'r', encoding='utf-8') as f:
    c = f.read()

# I want the end of WidgetManager::OnDoubleClick to call w->OnDoubleClick
old_end = '''        DeleteObject(hFont);
        return true;
    }
    
    return false;
}


bool WidgetManager::OnMouseDown'''

new_end = '''        DeleteObject(hFont);
        return true;
    }
    
    w->OnDoubleClick(flags, x, y);
    return true;
}


bool WidgetManager::OnMouseDown'''

c = c.replace(old_end, new_end)

with open('c:/Users/SYang/Projects/Overlay/src/WidgetManager.cpp', 'w', encoding='utf-8') as f:
    f.write(c)
