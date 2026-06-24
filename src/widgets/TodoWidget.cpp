#include "TodoWidget.h"
#include "../Renderer.h"
#include "../InputBox.h"
#include "../App.h"
#include "../Config.h"

#include <nlohmann/json.hpp>
#define NOMINMAX
#include <Windows.h>
#include <algorithm>

using json = nlohmann::json;

static std::string W2U8(const std::wstring& wstr) {
    if(wstr.empty()) return "";
    int sz = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), (int)wstr.size(), nullptr, 0, nullptr, nullptr);
    std::string res(sz, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.data(), (int)wstr.size(), res.data(), sz, nullptr, nullptr);
    return res;
}

static std::wstring U82W(const std::string& str) {
    if(str.empty()) return L"";
    int sz = MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), nullptr, 0);
    std::wstring res(sz, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), res.data(), sz);
    return res;
}

TodoWidget::TodoWidget(int id, std::wstring title, float x, float y, float w, float h)
    : Widget(id, std::move(title), x, y, w, h)
{
}

std::string TodoWidget::SaveState() const
{
    json j = json::array();
    for (const auto& item : m_items) {
        j.push_back({
            {"done", item.done},
            {"text", W2U8(item.text)}
        });
    }
    return j.dump();
}

void TodoWidget::LoadState(const std::string& stateStr)
{
    if (stateStr.empty() || stateStr == "{}") return;
    try {
        auto j = json::parse(stateStr);
        if (j.is_array()) {
            m_items.clear();
            for (const auto& e : j) {
                m_items.push_back({
                    e.value("done", false),
                    U82W(e.value("text", ""))
                });
            }
        }
    } catch (...) {}
}

D2D1_RECT_F TodoWidget::CloseButtonRect() const
{
    constexpr float R = 7.0f;
    const float cx = x + w - 14.0f - R;
    const float cy = y + TITLE_H * 0.5f;
    return { cx - R, cy - R, cx + R, cy + R };
}

D2D1_RECT_F TodoWidget::AddButtonRect() const
{
    constexpr float R = 7.0f;
    // Positioned to the left of the close button
    const float cx = x + w - 14.0f - R - 24.0f;
    const float cy = y + TITLE_H * 0.5f;
    return { cx - R, cy - R, cx + R, cy + R };
}

D2D1_RECT_F TodoWidget::ItemRect(size_t index) const
{
    const D2D1_RECT_F bodyRc = ContentRect();
    const float itemH = 26.f;
    const float top = bodyRc.top + 8.f + (index * itemH);
    return { bodyRc.left + 14.f, top, bodyRc.right - 14.f, top + itemH };
}

D2D1_RECT_F TodoWidget::DeleteButtonRect(size_t index) const
{
    D2D1_RECT_F itemRc = ItemRect(index);
    constexpr float R = 6.0f;
    const float cx = itemRc.right - R;
    const float cy = itemRc.top + (itemRc.bottom - itemRc.top) * 0.5f;
    return { cx - R, cy - R, cx + R, cy + R };
}

void TodoWidget::Paint(Renderer& r)
{
    const D2D1_RECT_F bounds   = Bounds();
    const D2D1_RECT_F titleRc  = TitleBarRect();
    const D2D1_RECT_F closeRc  = CloseButtonRect();

    // ── Colour palette ──────────────────────────────────────────────────────
    const auto bg      = Renderer::ColorFromHex("#1E1E2E", 0.94f);
    const auto border  = Renderer::ColorFromHex("#F9E2AF", 0.32f);
    const auto titleBg = Renderer::ColorFromHex("#F9E2AF", 0.18f);
    const auto accent  = Renderer::ColorFromHex("#F9E2AF");
    const auto txtMain = Renderer::ColorFromHex("#CDD6F4");
    const auto txtMute = Renderer::ColorFromHex("#6C7086");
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

    // Add button
    D2D1_RECT_F addRc = AddButtonRect();
    r.FillRoundedRect(addRc, 7.f, 7.f, Renderer::ColorFromHex("#A6E3A1", 0.70f));
    r.DrawText(L"+", addRc, closeX, 14.0f,
               DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

    // Items
    for (size_t i = 0; i < m_items.size(); ++i)
    {
        D2D1_RECT_F itemRc = ItemRect(i);
        if (itemRc.bottom > bounds.bottom - 16.f) break; // Don't draw outside

        // If dragging, draw this item slightly faded
        float alpha = (m_draggingItemIndex == static_cast<int>(i)) ? 0.3f : 1.0f;
        auto itemAccent = Renderer::ColorFromHex("#F9E2AF", alpha);
        auto itemTxtMain = Renderer::ColorFromHex("#CDD6F4", alpha);
        auto itemTxtMute = Renderer::ColorFromHex("#6C7086", alpha);

        // Checkbox box
        D2D1_RECT_F boxRc = { itemRc.left, itemRc.top + 7.f, itemRc.left + 12.f, itemRc.top + 19.f };
        r.DrawRoundedRect(boxRc, 2.f, 2.f, m_items[i].done ? itemTxtMute : itemAccent, 1.5f);
        
        if (m_items[i].done)
        {
            // Simple checkmark
            r.DrawLine({ boxRc.left + 3.f, boxRc.top + 7.f }, { boxRc.left + 6.f, boxRc.bottom - 3.f }, itemTxtMute, 1.5f);
            r.DrawLine({ boxRc.left + 6.f, boxRc.bottom - 3.f }, { boxRc.right - 2.f, boxRc.top + 2.f }, itemTxtMute, 1.5f);
        }

        // Text
        D2D1_RECT_F textRc = { itemRc.left + 22.f, itemRc.top, itemRc.right, itemRc.bottom };
        r.DrawText(m_items[i].text, textRc, m_items[i].done ? itemTxtMute : itemTxtMain, 12.0f,
                   DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                   
        if (m_items[i].done)
        {
            // Strikethrough
            r.DrawLine({ textRc.left, textRc.top + 13.f }, { textRc.left + m_items[i].text.length() * 6.5f, textRc.top + 13.f }, itemTxtMute, 1.0f);
        }

        // Delete button (-)
        D2D1_RECT_F delRc = DeleteButtonRect(i);
        r.FillRoundedRect(delRc, 6.f, 6.f, Renderer::ColorFromHex("#313244", 0.70f * alpha));
        r.DrawText(L"\u2212", delRc, Renderer::ColorFromHex("#F38BA8", alpha), 12.0f,
                   DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
    }

    // Draw insert line if dragging
    if (m_draggingItemIndex != -1 && m_dragInsertIndex != -1)
    {
        D2D1_RECT_F bodyRc = ContentRect();
        float lineY = bodyRc.top + 8.f + (m_dragInsertIndex * 26.f);
        r.DrawLine({ bodyRc.left + 14.f, lineY }, { bodyRc.right - 14.f, lineY }, Renderer::ColorFromHex("#A6E3A1", 0.8f), 2.0f);
    }

    // Resize chevrons
    constexpr float HL = 13.f;
    const float rx = bounds.right  - 4.f;
    const float ry = bounds.bottom - 4.f;
    for (int i = 0; i < 3; ++i)
    {
        const float off   = static_cast<float>(i) * 5.f;
        const float alpha = 0.35f - i * 0.10f;
        r.DrawLine({ rx - HL + off, ry }, { rx, ry - HL + off },
                   Renderer::ColorFromHex("#F9E2AF", alpha), 1.2f);
    }
}

void TodoWidget::OnMouseDown(UINT /*flags*/, float px, float py)
{
    for (size_t i = 0; i < m_items.size(); ++i)
    {
        D2D1_RECT_F itemRc = ItemRect(i);
        if (px >= itemRc.left && px <= itemRc.right && py >= itemRc.top && py <= itemRc.bottom)
        {
            D2D1_RECT_F delRc = DeleteButtonRect(i);
            D2D1_RECT_F boxRc = { itemRc.left, itemRc.top + 7.f, itemRc.left + 12.f, itemRc.top + 19.f };
            
            bool hitDel = (px >= delRc.left && px <= delRc.right && py >= delRc.top && py <= delRc.bottom);
            bool hitBox = (px >= boxRc.left && px <= boxRc.right && py >= boxRc.top && py <= boxRc.bottom);
            
            // If they clicked the text area (not delete, not checkbox), initiate drag
            if (!hitDel && !hitBox)
            {
                m_draggingItemIndex = static_cast<int>(i);
                m_dragInsertIndex = static_cast<int>(i);
            }
            return;
        }
    }
}

void TodoWidget::OnMouseMove(UINT /*flags*/, float /*px*/, float py)
{
    if (m_draggingItemIndex != -1)
    {
        const D2D1_RECT_F bodyRc = ContentRect();
        float relativeY = py - (bodyRc.top + 8.f);
        int idx = static_cast<int>(std::round(relativeY / 26.f));
        idx = (std::max)(0, (std::min)(idx, static_cast<int>(m_items.size())));
        m_dragInsertIndex = idx;
    }
}

void TodoWidget::OnMouseUp(UINT /*flags*/, float px, float py)
{
    if (m_draggingItemIndex != -1)
    {
        if (m_dragInsertIndex != -1 && m_dragInsertIndex != m_draggingItemIndex && m_dragInsertIndex != m_draggingItemIndex + 1)
        {
            TodoItem item = m_items[m_draggingItemIndex];
            m_items.erase(m_items.begin() + m_draggingItemIndex);
            
            int insertAt = m_dragInsertIndex;
            if (m_draggingItemIndex < m_dragInsertIndex)
                insertAt--; // Shifted
                
            m_items.insert(m_items.begin() + insertAt, item);
            App::Instance()->GetConfig().Save();
        }
        m_draggingItemIndex = -1;
        m_dragInsertIndex = -1;
        return; // Click consumed by drag
    }

    const D2D1_RECT_F closeRc = CloseButtonRect();
    if (px >= closeRc.left && px <= closeRc.right && py >= closeRc.top && py <= closeRc.bottom)
    {
        visible = false;
        return;
    }

    const D2D1_RECT_F addRc = AddButtonRect();
    if (px >= addRc.left && px <= addRc.right && py >= addRc.top && py <= addRc.bottom)
    {
        std::wstring outText;
        D2D1_RECT_F itemRc = ItemRect(m_items.size()); // Bottom of the list
        
        HWND overlayHwnd = App::Instance()->GetOverlayHwnd();
        RECT winRect;
        GetWindowRect(overlayHwnd, &winRect);
        
        RECT bounds;
        bounds.left = winRect.left + static_cast<LONG>(itemRc.left + 22.f);
        bounds.top = winRect.top + static_cast<LONG>(itemRc.top);
        bounds.right = winRect.left + static_cast<LONG>(itemRc.right - 28.f);
        bounds.bottom = winRect.top + static_cast<LONG>(itemRc.bottom);

        HFONT hFont = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        
        if (InputBox::ShowInline(overlayHwnd, bounds, hFont, RGB(30, 30, 46), RGB(205, 214, 244), outText))
        {
            if (!outText.empty())
            {
                m_items.push_back({ false, outText });
                App::Instance()->GetConfig().Save();
            }
        }
        DeleteObject(hFont);
        return;
    }

    for (size_t i = 0; i < m_items.size(); ++i)
    {
        D2D1_RECT_F delRc = DeleteButtonRect(i);
        if (px >= delRc.left && px <= delRc.right && py >= delRc.top && py <= delRc.bottom)
        {
            m_items.erase(m_items.begin() + i);
            App::Instance()->GetConfig().Save();
            return;
        }

        D2D1_RECT_F itemRc = ItemRect(i);
        if (px >= itemRc.left && px <= itemRc.right && py >= itemRc.top && py <= itemRc.bottom)
        {
            m_items[i].done = !m_items[i].done;
            App::Instance()->GetConfig().Save();
            return;
        }
    }
}
