#pragma once

#include "../Widget.h"

#include <string>
#include <vector>

struct TodoItem {
    bool done = false;
    std::wstring text;
};

class TodoWidget : public Widget
{
public:
    TodoWidget(int id, std::wstring title,
               float x, float y, float w, float h);

    std::string GetType() const override { return "todo"; }
    std::string SaveState() const override;
    void        LoadState(const std::string& json) override;

    void Paint(Renderer& r) override;
    void OnMouseDown(UINT flags, float px, float py) override;
    void OnMouseMove(UINT flags, float px, float py) override;
    void OnMouseUp(UINT flags, float px, float py) override;

private:
    D2D1_RECT_F CloseButtonRect() const;
    D2D1_RECT_F AddButtonRect() const;
    D2D1_RECT_F DeleteButtonRect(size_t index) const;
    D2D1_RECT_F ItemRect(size_t index) const;

    std::vector<TodoItem> m_items;
    
    int m_draggingItemIndex = -1;
    int m_dragInsertIndex = -1;
};
