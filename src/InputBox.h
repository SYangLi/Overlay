#pragma once

#include <string>
#include <Windows.h>

class InputBox
{
public:
    // Shows a simple modal dialog to get a string from the user.
    // Returns true if the user clicked OK, false if cancelled.
    static bool Show(HWND parent, const std::wstring& title, const std::wstring& prompt, std::wstring& outText);

    // Shows an inline borderless edit control matching the specified bounds.
    // Blocks until the user presses Enter or the control loses focus.
    static bool ShowInline(HWND parent, RECT bounds, HFONT hFont, COLORREF bg, COLORREF fg, std::wstring& outText, bool multiline = false);
};
