#pragma once

#include "../Widget.h"

#include <chrono>

class TimerWidget : public Widget
{
public:
    TimerWidget(int id, std::wstring title,
                float x, float y, float w, float h);

    std::string GetType() const override { return "timer"; }
    std::string SaveState() const override;
    void        LoadState(const std::string& json) override;

    bool OnTimer(UINT_PTR timerId) override;
    void Paint(Renderer& r) override;
    void OnMouseUp(UINT flags, float px, float py) override;

private:
    D2D1_RECT_F CloseButtonRect() const;
    D2D1_RECT_F ButtonRect() const;
    
    D2D1_RECT_F UpButtonRect(int index) const;   // 0 = mins, 1 = secs
    D2D1_RECT_F DownButtonRect(int index) const; // 0 = mins, 1 = secs

    bool m_running = false;
    int  m_totalSeconds = 25 * 60; // 25 mins
    int  m_remainingSeconds = 25 * 60;

    std::chrono::steady_clock::time_point m_lastTick;
};
