#include "TimerWidget.h"
#include "../Renderer.h"
#include "../App.h"
#include "../Config.h"

#define NOMINMAX
#include <Windows.h>
#undef min
#undef max

#include <nlohmann/json.hpp>

using json = nlohmann::json;

TimerWidget::TimerWidget(int id, std::wstring title, float x, float y, float w, float h)
    : Widget(id, std::move(title), x, y, w, h)
{}

std::string TimerWidget::SaveState() const
{
    json j;
    j["running"] = m_running;
    j["total"] = m_totalSeconds;
    j["remaining"] = m_remainingSeconds;
    return j.dump();
}

void TimerWidget::LoadState(const std::string& stateStr)
{
    if (stateStr.empty() || stateStr == "{}") return;
    try
    {
        auto j = json::parse(stateStr);
        m_running          = j.value("running", false);
        m_totalSeconds     = j.value("total", 25 * 60);
        m_remainingSeconds = j.value("remaining", 25 * 60);

        if (m_running)
            m_lastTick = std::chrono::steady_clock::now();
    }
    catch (...) {}
}

bool TimerWidget::OnTimer(UINT_PTR /*timerId*/)
{
    if (!m_running || m_remainingSeconds <= 0) return false;

    auto now = std::chrono::steady_clock::now();
    auto ms  = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_lastTick).count();
    
    if (ms >= 1000)
    {
        int passed = static_cast<int>(ms / 1000);
        m_remainingSeconds -= passed;
        if (m_remainingSeconds <= 0)
        {
            m_remainingSeconds = 0;
            m_running = false;
        }
        m_lastTick += std::chrono::milliseconds(passed * 1000);
        return true; // request redraw
    }
    return false;
}

D2D1_RECT_F TimerWidget::CloseButtonRect() const
{
    constexpr float R = 7.0f;
    const float cx = x + w - 14.0f - R;
    const float cy = y + TITLE_H * 0.5f;
    return { cx - R, cy - R, cx + R, cy + R };
}

D2D1_RECT_F TimerWidget::ButtonRect() const
{
    const D2D1_RECT_F bodyRc = ContentRect();
    return {
        bodyRc.left + 14.f,
        bodyRc.bottom - 40.f,
        bodyRc.right - 14.f,
        bodyRc.bottom - 10.f
    };
}

D2D1_RECT_F TimerWidget::UpButtonRect(int index) const
{
    const D2D1_RECT_F bodyRc = ContentRect();
    const D2D1_RECT_F btnRc = ButtonRect();
    const float cx = bodyRc.left + (bodyRc.right - bodyRc.left) * (index == 0 ? 0.35f : 0.65f);
    const float timeCenterY = bodyRc.top + 20.f + (btnRc.top - (bodyRc.top + 20.f)) * 0.5f;
    const float cy = timeCenterY - 35.f;
    return { cx - 15.f, cy - 10.f, cx + 15.f, cy + 10.f };
}

D2D1_RECT_F TimerWidget::DownButtonRect(int index) const
{
    const D2D1_RECT_F bodyRc = ContentRect();
    const D2D1_RECT_F btnRc = ButtonRect();
    const float cx = bodyRc.left + (bodyRc.right - bodyRc.left) * (index == 0 ? 0.35f : 0.65f);
    const float timeCenterY = bodyRc.top + 20.f + (btnRc.top - (bodyRc.top + 20.f)) * 0.5f;
    const float cy = timeCenterY + 35.f;
    return { cx - 15.f, cy - 10.f, cx + 15.f, cy + 10.f };
}

void TimerWidget::Paint(Renderer& r)
{
    const D2D1_RECT_F bounds   = Bounds();
    const D2D1_RECT_F titleRc  = TitleBarRect();
    const D2D1_RECT_F bodyRc   = ContentRect();
    const D2D1_RECT_F closeRc  = CloseButtonRect();
    const D2D1_RECT_F btnRc    = ButtonRect();

    // ── Colour palette ──────────────────────────────────────────────────────
    const auto bg      = Renderer::ColorFromHex("#1E1E2E", 0.94f);
    const auto border  = Renderer::ColorFromHex("#A6E3A1", 0.32f);
    const auto titleBg = Renderer::ColorFromHex("#A6E3A1", 0.18f);
    const auto accent  = Renderer::ColorFromHex("#A6E3A1");
    const auto txtMain = Renderer::ColorFromHex("#CDD6F4");
    const auto closeBg = Renderer::ColorFromHex("#F38BA8", 0.70f);
    const auto closeX  = Renderer::ColorFromHex("#1E1E2E");

    // Shadow
    r.FillRoundedRect(
        { bounds.left + 5.f, bounds.top + 5.f, bounds.right + 5.f, bounds.bottom + 5.f },
        10.f, 10.f, Renderer::Rgba(0.f, 0.f, 0.f, 0.28f));

    // Body
    r.FillRoundedRect(bounds, 10.f, 10.f, bg);
    r.DrawRoundedRect(bounds, 10.f, 10.f, border, 1.0f);

    // Title bar
    r.FillRoundedRect(
        { titleRc.left, titleRc.top, titleRc.right, titleRc.bottom + 10.f },
        10.f, 10.f, titleBg);
    r.FillRect(
        { titleRc.left, titleRc.bottom - 10.f, titleRc.right, titleRc.bottom },
        titleBg);

    // Divider
    r.DrawLine(
        { titleRc.left + 1.f, titleRc.bottom },
        { titleRc.right - 1.f, titleRc.bottom },
        border, 1.0f);

    r.DrawText(title,
        { titleRc.left + 12.f, titleRc.top, closeRc.left - 6.f, titleRc.bottom },
        txtMain, 12.5f,
        DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

    // Close button
    r.FillRoundedRect(closeRc, 7.f, 7.f, closeBg);
    r.DrawText(L"\u00d7", closeRc, closeX, 12.0f,
               DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

    // Time text
    wchar_t buf[32];
    swprintf(buf, 32, L"%02d:%02d", m_remainingSeconds / 60, m_remainingSeconds % 60);

    const D2D1_RECT_F timeRc = { bodyRc.left, bodyRc.top + 20.f, bodyRc.right, btnRc.top };
    r.DrawText(buf, timeRc, txtMain, 42.0f,
               DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

    // Up / Down controls (only when not running)
    if (!m_running)
    {
        for (int i = 0; i < 2; ++i)
        {
            D2D1_RECT_F upRc = UpButtonRect(i);
            D2D1_RECT_F dnRc = DownButtonRect(i);
            r.DrawText(L"\u25B2", upRc, Renderer::ColorFromHex("#6C7086"), 12.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            r.DrawText(L"\u25BC", dnRc, Renderer::ColorFromHex("#6C7086"), 12.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
    }

    // Button
    r.FillRoundedRect(btnRc, 6.f, 6.f, Renderer::ColorFromHex("#313244", 0.8f));
    r.DrawRoundedRect(btnRc, 6.f, 6.f, accent, 1.0f);
    
    std::wstring btnText = m_running ? L"Pause" : (m_remainingSeconds <= 0 ? L"Reset" : L"Start");
    r.DrawText(btnText, btnRc, txtMain, 14.0f,
               DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

    // Resize chevrons
    constexpr float HL = 13.f;
    const float rx = bounds.right  - 4.f;
    const float ry = bounds.bottom - 4.f;
    for (int i = 0; i < 3; ++i)
    {
        const float off   = static_cast<float>(i) * 5.f;
        const float alpha = 0.35f - i * 0.10f;
        r.DrawLine({ rx - HL + off, ry }, { rx, ry - HL + off },
                   Renderer::ColorFromHex("#A6E3A1", alpha), 1.2f);
    }
}

void TimerWidget::OnMouseUp(UINT /*flags*/, float px, float py)
{
    const D2D1_RECT_F closeRc = CloseButtonRect();
    if (px >= closeRc.left && px <= closeRc.right && py >= closeRc.top && py <= closeRc.bottom)
    {
        visible = false;
        return;
    }

    if (!m_running)
    {
        for (int i = 0; i < 2; ++i)
        {
            D2D1_RECT_F upRc = UpButtonRect(i);
            if (px >= upRc.left && px <= upRc.right && py >= upRc.top && py <= upRc.bottom)
            {
                int adjust = (i == 0) ? 60 : 1;
                m_remainingSeconds += adjust;
                m_totalSeconds = m_remainingSeconds;
                App::Instance()->GetConfig().Save();
                return;
            }

            D2D1_RECT_F dnRc = DownButtonRect(i);
            if (px >= dnRc.left && px <= dnRc.right && py >= dnRc.top && py <= dnRc.bottom)
            {
                int adjust = (i == 0) ? 60 : 1;
                m_remainingSeconds = std::max(0, m_remainingSeconds - adjust);
                m_totalSeconds = m_remainingSeconds;
                App::Instance()->GetConfig().Save();
                return;
            }
        }
    }

    const D2D1_RECT_F btnRc = ButtonRect();
    if (px >= btnRc.left && px <= btnRc.right && py >= btnRc.top && py <= btnRc.bottom)
    {
        if (m_remainingSeconds <= 0)
        {
            m_remainingSeconds = m_totalSeconds;
            m_running = false;
        }
        else
        {
            m_running = !m_running;
            if (m_running)
                m_lastTick = std::chrono::steady_clock::now();
        }
        App::Instance()->GetConfig().Save();
    }
}
