#pragma once

#include "../Widget.h"
#include <string>

enum class CalcMode { Standard, Scientific, Programmer };
enum class CalcBase { Hex = 16, Dec = 10, Oct = 8, Bin = 2 };

class CalculatorWidget : public Widget
{
public:
    CalculatorWidget(int id, std::wstring title, float x, float y, float w, float h);

    std::string GetType() const override { return "calculator"; }
    std::string SaveState() const override;
    void        LoadState(const std::string& json) override;

    void Paint(Renderer& r) override;
    bool TitleBarHit(float px, float py) const override;
    void OnMouseUp(UINT flags, float px, float py) override;

private:
    D2D1_RECT_F CloseButtonRect() const;
    D2D1_RECT_F ModeButtonRect() const;
    D2D1_RECT_F ButtonRect(int col, int row, int totalCols, int totalRows, bool hasSidebar) const;
    D2D1_RECT_F BaseRect(CalcBase base) const;

    void HandleButton(const std::wstring& btn, bool isHexAlpha = false);
    void Calculate();
    void CycleMode();

    CalcMode m_mode = CalcMode::Standard;
    CalcBase m_base = CalcBase::Dec;

    std::wstring m_display = L"0";
    double m_accumulator = 0.0;
    uint64_t m_progAccumulator = 0; // For programmer mode
    wchar_t m_lastOp = L'\0';
    bool m_newInput = true;
};
