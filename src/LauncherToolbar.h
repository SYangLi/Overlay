#pragma once

#include <string>
#include <vector>
#include <Windows.h>
#include <d2d1.h>

class Renderer;

class LauncherToolbar
{
public:
    LauncherToolbar() = default;
    ~LauncherToolbar() = default;

    void Paint(Renderer& r);
    bool OnMouseUp(float px, float py);
    bool HitTest(float px, float py) const;

private:
    struct ToolbarIcon {
        std::wstring symbol;
        std::string type;
    };

    D2D1_RECT_F GetBounds() const;
    D2D1_RECT_F GetIconRect(int index) const;

    std::vector<ToolbarIcon> m_icons = {
        { L"\U0001f4dd", "todo" },
        { L"\u23f2", "timer" },
        { L"\U0001f522", "calculator" },
        { L"\U0001f4c4", "panel" }
    };
};
