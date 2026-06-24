#include "CalculatorWidget.h"
#include "../Renderer.h"
#include "../Config.h"
#include "../App.h"
#include <nlohmann/json.hpp>
#include <cmath>
#include <sstream>
#include <iomanip>

using json = nlohmann::json;

CalculatorWidget::CalculatorWidget(int id, std::wstring title, float x, float y, float w, float h)
    : Widget(id, std::move(title), x, y, w, h)
{
}

std::string CalculatorWidget::SaveState() const
{
    json j = {
        {"mode", static_cast<int>(m_mode)},
        {"base", static_cast<int>(m_base)}
    };
    return j.dump();
}

void CalculatorWidget::LoadState(const std::string& stateStr)
{
    if (stateStr.empty() || stateStr == "{}") return;
    try {
        auto j = json::parse(stateStr);
        m_mode = static_cast<CalcMode>(j.value("mode", 0));
        m_base = static_cast<CalcBase>(j.value("base", 10));
    } catch (...) {}
}

void CalculatorWidget::CycleMode()
{
    if (m_mode == CalcMode::Standard) m_mode = CalcMode::Scientific;
    else if (m_mode == CalcMode::Scientific) m_mode = CalcMode::Programmer;
    else m_mode = CalcMode::Standard;
    
    m_display = L"0";
    m_accumulator = 0;
    m_progAccumulator = 0;
    m_lastOp = L'\0';
    m_newInput = true;
    
    // Auto-resize depending on mode
    if (m_mode == CalcMode::Standard) {
        w = 300.f;
        h = 420.f;
    } else if (m_mode == CalcMode::Scientific) {
        w = 380.f;
        h = 480.f;
    } else if (m_mode == CalcMode::Programmer) {
        w = 420.f;
        h = 500.f;
    }
}

D2D1_RECT_F CalculatorWidget::CloseButtonRect() const
{
    constexpr float R = 7.0f;
    const float cx = x + w - 14.0f - R;
    const float cy = y + TITLE_H * 0.5f;
    return { cx - R, cy - R, cx + R, cy + R };
}

D2D1_RECT_F CalculatorWidget::ModeButtonRect() const
{
    constexpr float R = 9.0f;
    const float cx = x + 14.0f + R;
    const float cy = y + TITLE_H * 0.5f;
    return { cx - R, cy - R, cx + R, cy + R };
}

D2D1_RECT_F CalculatorWidget::BaseRect(CalcBase base) const
{
    const D2D1_RECT_F bodyRc = ContentRect();
    const float pad = 8.f;
    const float startY = bodyRc.top + 65.f; // Below display
    int idx = 0;
    if (base == CalcBase::Hex) idx = 0;
    else if (base == CalcBase::Dec) idx = 1;
    else if (base == CalcBase::Oct) idx = 2;
    else if (base == CalcBase::Bin) idx = 3;
    
    return { bodyRc.left + pad, startY + idx * 22.f, bodyRc.left + 50.f, startY + (idx + 1) * 22.f };
}

D2D1_RECT_F CalculatorWidget::ButtonRect(int col, int row, int totalCols, int totalRows, bool hasSidebar) const
{
    const D2D1_RECT_F bodyRc = ContentRect();
    const float pad = 6.f;
    float startY = bodyRc.top + 65.f;
    float startX = bodyRc.left + pad;
    float gridW = (bodyRc.right - bodyRc.left) - pad * 2.f;
    
    if (hasSidebar)
    {
        startY += 90.f; // Space for the base sidebar
        float gridH = (bodyRc.bottom - startY) - pad;
        float btnW = (gridW - pad * (totalCols - 1)) / totalCols;
        float btnH = (gridH - pad * (totalRows - 1)) / totalRows;
        return { startX + col * (btnW + pad), startY + row * (btnH + pad), startX + col * (btnW + pad) + btnW, startY + row * (btnH + pad) + btnH };
    }
    else
    {
        float gridH = (bodyRc.bottom - startY) - pad;
        float btnW = (gridW - pad * (totalCols - 1)) / totalCols;
        float btnH = (gridH - pad * (totalRows - 1)) / totalRows;
        return { startX + col * (btnW + pad), startY + row * (btnH + pad), startX + col * (btnW + pad) + btnW, startY + row * (btnH + pad) + btnH };
    }
}

void CalculatorWidget::Paint(Renderer& r)
{
    const D2D1_RECT_F bounds   = Bounds();
    const D2D1_RECT_F titleRc  = TitleBarRect();
    const D2D1_RECT_F bodyRc   = ContentRect();
    const D2D1_RECT_F closeRc  = CloseButtonRect();
    const D2D1_RECT_F modeRc   = ModeButtonRect();

    const auto bg      = Renderer::ColorFromHex("#1E1E2E", 0.94f);
    const auto border  = Renderer::ColorFromHex("#89B4FA", 0.32f);
    const auto titleBg = Renderer::ColorFromHex("#89B4FA", 0.18f);
    const auto txtMain = Renderer::ColorFromHex("#CDD6F4");
    const auto closeBg = Renderer::ColorFromHex("#F38BA8", 0.70f);

    r.FillRoundedRect({ bounds.left + 5.f, bounds.top + 5.f, bounds.right + 5.f, bounds.bottom + 5.f }, 10.f, 10.f, Renderer::Rgba(0.f, 0.f, 0.f, 0.28f));
    r.FillRoundedRect(bounds, 10.f, 10.f, bg);
    r.DrawRoundedRect(bounds, 10.f, 10.f, border, 1.0f);

    r.FillRoundedRect({ titleRc.left, titleRc.top, titleRc.right, titleRc.bottom + 10.f }, 10.f, 10.f, titleBg);
    r.FillRect({ titleRc.left, titleRc.bottom - 10.f, titleRc.right, titleRc.bottom }, titleBg);
    r.DrawLine({ titleRc.left, titleRc.bottom }, { titleRc.right, titleRc.bottom }, border, 1.0f);

    r.DrawText(m_mode == CalcMode::Standard ? L"Standard" : (m_mode == CalcMode::Scientific ? L"Scientific" : L"Programmer"), 
               { modeRc.right + 8.f, titleRc.top, closeRc.left - 6.f, titleRc.bottom },
               txtMain, 14.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

    r.FillRoundedRect(closeRc, 7.f, 7.f, closeBg);
    r.DrawText(L"\u00d7", closeRc, Renderer::ColorFromHex("#1E1E2E"), 12.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

    r.DrawText(L"\u2261", modeRc, txtMain, 18.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

    D2D1_RECT_F dispRc = { bodyRc.left + 8.f, bodyRc.top + 8.f, bodyRc.right - 8.f, bodyRc.top + 55.f };
    r.FillRoundedRect(dispRc, 4.f, 4.f, Renderer::ColorFromHex("#313244", 0.8f));
    r.DrawText(m_display, { dispRc.left, dispRc.top, dispRc.right - 12.f, dispRc.bottom }, txtMain, 28.f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

    int rows = 6, cols = 4;
    bool hasSidebar = false;
    std::vector<std::wstring> btns;

    if (m_mode == CalcMode::Standard)
    {
        rows = 6; cols = 4;
        btns = {
            L"%", L"CE", L"C", L"DEL",
            L"1/x", L"x\u00b2", L"\u221ax", L"/",
            L"7", L"8", L"9", L"*",
            L"4", L"5", L"6", L"-",
            L"1", L"2", L"3", L"+",
            L"+/-", L"0", L".", L"="
        };
    }
    else if (m_mode == CalcMode::Scientific)
    {
        rows = 7; cols = 5;
        btns = {
            L"2nd", L"\u03c0", L"e", L"C", L"DEL",
            L"x\u00b2", L"1/x", L"|x|", L"exp", L"mod",
            L"\u221ax", L"(", L")", L"n!", L"/",
            L"x\u02b8", L"7", L"8", L"9", L"*",
            L"10\u02e3", L"4", L"5", L"6", L"-",
            L"log", L"1", L"2", L"3", L"+",
            L"ln", L"+/-", L"0", L".", L"="
        };
    }
    else if (m_mode == CalcMode::Programmer)
    {
        rows = 6; cols = 5; hasSidebar = true;
        btns = {
            L"A", L"<<", L">>", L"C", L"DEL",
            L"B", L"(", L")", L"%", L"/",
            L"C", L"7", L"8", L"9", L"*",
            L"D", L"4", L"5", L"6", L"-",
            L"E", L"1", L"2", L"3", L"+",
            L"F", L"+/-", L"0", L".", L"="
        };

        const CalcBase bases[] = { CalcBase::Hex, CalcBase::Dec, CalcBase::Oct, CalcBase::Bin };
        const std::wstring baseNames[] = { L"HEX", L"DEC", L"OCT", L"BIN" };
        for (int i = 0; i < 4; i++)
        {
            D2D1_RECT_F bRc = BaseRect(bases[i]);
            auto col = (m_base == bases[i]) ? Renderer::ColorFromHex("#89B4FA") : Renderer::ColorFromHex("#6C7086");
            r.DrawText(baseNames[i], bRc, col, 12.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            
            std::wstring valStr = L"0";
            if (m_display != L"Error") {
                uint64_t val = m_progAccumulator;
                if (m_newInput == false) {
                    try { val = std::stoull(m_display, nullptr, (int)m_base); } catch(...) {}
                }
                wchar_t buf[128];
                if (bases[i] == CalcBase::Hex) swprintf(buf, 128, L"%llX", val);
                else if (bases[i] == CalcBase::Dec) swprintf(buf, 128, L"%llu", val);
                else if (bases[i] == CalcBase::Oct) swprintf(buf, 128, L"%llo", val);
                else if (bases[i] == CalcBase::Bin) {
                    std::wstring binStr = L"";
                    if (val == 0) binStr = L"0";
                    else {
                        uint64_t t = val;
                        while(t > 0) { binStr = ((t % 2 == 0) ? L"0" : L"1") + binStr; t /= 2; }
                    }
                    swprintf(buf, 128, L"%ls", binStr.c_str());
                }
                valStr = buf;
            }
            D2D1_RECT_F vRc = { bRc.left + 35.f, bRc.top, bodyRc.right - 8.f, bRc.bottom };
            r.DrawText(valStr, vRc, col, 13.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
        }
    }

    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
        {
            std::wstring btn = btns[row * cols + col];
            if (btn == L" ") continue;
            
            D2D1_RECT_F btnRc = ButtonRect(col, row, cols, rows, hasSidebar);
            
            bool isHexLetter = (m_mode == CalcMode::Programmer && col == 0);
            auto btnBg = Renderer::ColorFromHex("#45475A", 0.6f);
            if (!isHexLetter && (btn == L"=" || btn == L"C" || btn == L"DEL" || btn == L"CE"))
                btnBg = Renderer::ColorFromHex("#89B4FA", 0.4f);
            else if (btn == L"+" || btn == L"-" || btn == L"*" || btn == L"/" || btn == L"%" || btn == L"<<" || btn == L">>")
                btnBg = Renderer::ColorFromHex("#313244", 0.7f);

            auto textCol = txtMain;
            if (m_mode == CalcMode::Programmer && (btn == L"A" || btn == L"B" || btn == L"C" || btn == L"D" || btn == L"E" || btn == L"F")) {
                if (m_base != CalcBase::Hex) textCol = Renderer::ColorFromHex("#6C7086");
            }

            r.FillRoundedRect(btnRc, 4.f, 4.f, btnBg);
            r.DrawText(btn, btnRc, textCol, 15.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
        }
    }
}

void CalculatorWidget::Calculate()
{
    if (m_display == L"Error") return;

    if (m_mode == CalcMode::Programmer)
    {
        uint64_t current = 0;
        try { current = std::stoull(m_display, nullptr, (int)m_base); } catch (...) {}

        if (m_lastOp == L'+') m_progAccumulator += current;
        else if (m_lastOp == L'-') m_progAccumulator -= current;
        else if (m_lastOp == L'*') m_progAccumulator *= current;
        else if (m_lastOp == L'/') m_progAccumulator = (current != 0) ? (m_progAccumulator / current) : 0;
        else if (m_lastOp == L'&') m_progAccumulator &= current;
        else if (m_lastOp == L'|') m_progAccumulator |= current;
        else if (m_lastOp == L'^') m_progAccumulator ^= current;
        else if (m_lastOp == L'<') m_progAccumulator <<= current;
        else if (m_lastOp == L'>') m_progAccumulator >>= current;
        else if (m_lastOp == L'%') m_progAccumulator = (current != 0) ? (m_progAccumulator % current) : 0;
        else if (m_lastOp == L'\0') m_progAccumulator = current;

        wchar_t buf[128];
        if (m_base == CalcBase::Hex) swprintf(buf, 128, L"%llX", m_progAccumulator);
        else if (m_base == CalcBase::Dec) swprintf(buf, 128, L"%llu", m_progAccumulator);
        else if (m_base == CalcBase::Oct) swprintf(buf, 128, L"%llo", m_progAccumulator);
        else if (m_base == CalcBase::Bin) {
            std::wstring binStr = L"";
            if (m_progAccumulator == 0) binStr = L"0";
            else {
                uint64_t t = m_progAccumulator;
                while(t > 0) { binStr = ((t % 2 == 0) ? L"0" : L"1") + binStr; t /= 2; }
            }
            swprintf(buf, 128, L"%ls", binStr.c_str());
        }
        m_display = buf;
        m_newInput = true;
        m_lastOp = L'\0';
    }
    else
    {
        if (m_lastOp == L'\0')
        {
            try { m_accumulator = std::stod(m_display); } catch (...) {}
            return;
        }

        double current = 0.0;
        try { current = std::stod(m_display); } catch (...) {}

        if (m_lastOp == L'+') m_accumulator += current;
        else if (m_lastOp == L'-') m_accumulator -= current;
        else if (m_lastOp == L'*') m_accumulator *= current;
        else if (m_lastOp == L'/') m_accumulator = (current != 0) ? (m_accumulator / current) : 0;
        else if (m_lastOp == L'^') m_accumulator = std::pow(m_accumulator, current);
        else if (m_lastOp == L'%') m_accumulator = std::fmod(m_accumulator, current);

        wchar_t buf[64];
        swprintf(buf, 64, L"%g", m_accumulator);
        m_display = buf;
        m_newInput = true;
        m_lastOp = L'\0';
    }
}

void CalculatorWidget::HandleButton(const std::wstring& btn, bool isHexAlpha)
{
    if (!isHexAlpha && (btn == L"C" || btn == L"CE"))
    {
        m_display = L"0";
        m_accumulator = 0;
        m_progAccumulator = 0;
        m_lastOp = L'\0';
        m_newInput = true;
    }
    else if (btn == L"DEL")
    {
        if (!m_newInput && m_display.length() > 0) {
            m_display.pop_back();
            if (m_display.empty() || m_display == L"-") {
                m_display = L"0";
                m_newInput = true;
            }
        }
    }
    else if (btn == L"=" || btn == L"+" || btn == L"-" || btn == L"*" || btn == L"/" || btn == L"mod" || btn == L"x\u02b8" || btn == L"<<" || btn == L">>" || btn == L"%" || btn == L"&" || btn == L"|" || btn == L"^")
    {
        if (m_lastOp != L'\0' && !m_newInput)
        {
            Calculate();
        }
        else
        {
            if (m_mode == CalcMode::Programmer) try { m_progAccumulator = std::stoull(m_display, nullptr, (int)m_base); } catch (...) {}
            else try { m_accumulator = std::stod(m_display); } catch (...) {}
        }
        
        if (btn == L"=") m_lastOp = L'\0';
        else if (btn == L"mod" || btn == L"%") m_lastOp = L'%';
        else if (btn == L"x\u02b8") m_lastOp = L'^';
        else if (btn == L"<<") m_lastOp = L'<';
        else if (btn == L">>") m_lastOp = L'>';
        else m_lastOp = btn[0];
        m_newInput = true;
    }
    else if (btn == L"1/x")
    {
        try { double v = std::stod(m_display); m_display = (v != 0) ? std::to_wstring(1.0 / v) : L"Error"; } catch(...) {}
        m_newInput = true;
    }
    else if (btn == L"x\u00b2")
    {
        try { double v = std::stod(m_display); m_display = std::to_wstring(v * v); } catch(...) {}
        m_newInput = true;
    }
    else if (btn == L"\u221ax")
    {
        try { double v = std::stod(m_display); m_display = (v >= 0) ? std::to_wstring(std::sqrt(v)) : L"Error"; } catch(...) {}
        m_newInput = true;
    }
    else if (btn == L"\u03c0") { m_display = std::to_wstring(3.14159265358979323846); m_newInput = true; }
    else if (btn == L"e") { m_display = std::to_wstring(2.71828182845904523536); m_newInput = true; }
    else if (btn == L"|x|")
    {
        try { double v = std::stod(m_display); m_display = std::to_wstring(std::abs(v)); } catch(...) {}
        m_newInput = true;
    }
    else if (btn == L"exp")
    {
        try { double v = std::stod(m_display); m_display = std::to_wstring(std::exp(v)); } catch(...) {}
        m_newInput = true;
    }
    else if (btn == L"n!")
    {
        try { 
            double v = std::stod(m_display); 
            if (v < 0 || v != std::floor(v)) m_display = L"Error";
            else {
                double res = 1;
                for (int i = 2; i <= (int)v; i++) res *= i;
                m_display = std::to_wstring(res);
            }
        } catch(...) {}
        m_newInput = true;
    }
    else if (btn == L"10\u02e3")
    {
        try { double v = std::stod(m_display); m_display = std::to_wstring(std::pow(10.0, v)); } catch(...) {}
        m_newInput = true;
    }
    else if (btn == L"log")
    {
        try { double v = std::stod(m_display); m_display = (v > 0) ? std::to_wstring(std::log10(v)) : L"Error"; } catch(...) {}
        m_newInput = true;
    }
    else if (btn == L"ln")
    {
        try { double v = std::stod(m_display); m_display = (v > 0) ? std::to_wstring(std::log(v)) : L"Error"; } catch(...) {}
        m_newInput = true;
    }
    else if (btn == L"+/-")
    {
        if (m_display != L"0" && m_display != L"Error") {
            if (m_display[0] == L'-') m_display = m_display.substr(1);
            else m_display = L"-" + m_display;
        }
    }
    else 
    {
        if (m_mode == CalcMode::Programmer && (btn == L"A" || btn == L"B" || btn == L"C" || btn == L"D" || btn == L"E" || btn == L"F")) {
            if (m_base != CalcBase::Hex) return;
        }

        if (m_newInput)
        {
            m_display = btn;
            m_newInput = false;
        }
        else
        {
            if (btn == L"." && m_display.find(L".") != std::wstring::npos) return;
            m_display += btn;
        }
    }
}


bool CalculatorWidget::TitleBarHit(float px, float py) const
{
    const D2D1_RECT_F modeRc = ModeButtonRect();
    if (px >= modeRc.left && px <= modeRc.right && py >= modeRc.top && py <= modeRc.bottom)
        return false;
    return Widget::TitleBarHit(px, py);
}

void CalculatorWidget::OnMouseUp(UINT /*flags*/, float px, float py)
{
    const D2D1_RECT_F closeRc = CloseButtonRect();
    if (px >= closeRc.left && px <= closeRc.right && py >= closeRc.top && py <= closeRc.bottom)
    {
        visible = false;
        return;
    }

    const D2D1_RECT_F modeRc = ModeButtonRect();
    if (px >= modeRc.left && px <= modeRc.right && py >= modeRc.top && py <= modeRc.bottom)
    {
        CycleMode();
        App::Instance()->GetConfig().Save();
        return;
    }

    int rows = 6, cols = 4;
    bool hasSidebar = false;
    std::vector<std::wstring> btns;

    if (m_mode == CalcMode::Standard) {
        rows = 6; cols = 4;
        btns = {
            L"%", L"CE", L"C", L"DEL",
            L"1/x", L"x\u00b2", L"\u221ax", L"/",
            L"7", L"8", L"9", L"*",
            L"4", L"5", L"6", L"-",
            L"1", L"2", L"3", L"+",
            L"+/-", L"0", L".", L"="
        };
    } else if (m_mode == CalcMode::Scientific) {
        rows = 7; cols = 5;
        btns = {
            L"2nd", L"\u03c0", L"e", L"C", L"DEL",
            L"x\u00b2", L"1/x", L"|x|", L"exp", L"mod",
            L"\u221ax", L"(", L")", L"n!", L"/",
            L"x\u02b8", L"7", L"8", L"9", L"*",
            L"10\u02e3", L"4", L"5", L"6", L"-",
            L"log", L"1", L"2", L"3", L"+",
            L"ln", L"+/-", L"0", L".", L"="
        };
    } else if (m_mode == CalcMode::Programmer) {
        rows = 6; cols = 5; hasSidebar = true;
        btns = {
            L"A", L"<<", L">>", L"C", L"DEL",
            L"B", L"(", L")", L"%", L"/",
            L"C", L"7", L"8", L"9", L"*",
            L"D", L"4", L"5", L"6", L"-",
            L"E", L"1", L"2", L"3", L"+",
            L"F", L"+/-", L"0", L".", L"="
        };
        
        const CalcBase bases[] = { CalcBase::Hex, CalcBase::Dec, CalcBase::Oct, CalcBase::Bin };
        const D2D1_RECT_F bodyRc = ContentRect();
        for (int i = 0; i < 4; i++) {
            D2D1_RECT_F bRc = BaseRect(bases[i]);
            if (px >= bRc.left && px <= bodyRc.right && py >= bRc.top && py <= bRc.bottom) {
                uint64_t val = 0;
                try { val = std::stoull(m_display, nullptr, (int)m_base); } catch(...) {}
                m_base = bases[i];
                
                wchar_t buf[128];
                if (m_base == CalcBase::Hex) swprintf(buf, 128, L"%llX", val);
                else if (m_base == CalcBase::Dec) swprintf(buf, 128, L"%llu", val);
                else if (m_base == CalcBase::Oct) swprintf(buf, 128, L"%llo", val);
                else if (m_base == CalcBase::Bin) {
                    std::wstring binStr = L"";
                    if (val == 0) binStr = L"0";
                    else {
                        uint64_t t = val;
                        while(t > 0) { binStr = ((t % 2 == 0) ? L"0" : L"1") + binStr; t /= 2; }
                    }
                    swprintf(buf, 128, L"%ls", binStr.c_str());
                }
                m_display = buf;
                m_newInput = true;
                App::Instance()->GetConfig().Save();
                return;
            }
        }
    }

    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
        {
            if (btns[row * cols + col] == L" ") continue;

            D2D1_RECT_F btnRc = ButtonRect(col, row, cols, rows, hasSidebar);
            if (px >= btnRc.left && px <= btnRc.right && py >= btnRc.top && py <= btnRc.bottom)
            {
                bool isHexLetter = (m_mode == CalcMode::Programmer && col == 0);
                HandleButton(btns[row * cols + col], isHexLetter);
                return;
            }
        }
    }
}
