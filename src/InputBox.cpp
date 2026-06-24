#include "InputBox.h"
#include <vector>

struct InputBoxContext
{
    std::wstring prompt;
    std::wstring result;
    bool ok = false;
    HWND hwndEdit = nullptr;
};

static LRESULT CALLBACK InputBoxProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    auto ctx = reinterpret_cast<InputBoxContext*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg)
    {
    case WM_CREATE:
    {
        auto cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        ctx = reinterpret_cast<InputBoxContext*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));

        HFONT hFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, 
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

        HWND hLabel = CreateWindowExW(0, L"STATIC", ctx->prompt.c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT,
                                      15, 15, 260, 20, hwnd, nullptr, cs->hInstance, nullptr);
        SendMessageW(hLabel, WM_SETFONT, (WPARAM)hFont, FALSE);

        ctx->hwndEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                        15, 40, 260, 24, hwnd, nullptr, cs->hInstance, nullptr);
        SendMessageW(ctx->hwndEdit, WM_SETFONT, (WPARAM)hFont, FALSE);

        HWND hBtnOk = CreateWindowExW(0, L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                      115, 80, 75, 25, hwnd, reinterpret_cast<HMENU>(1), cs->hInstance, nullptr);
        SendMessageW(hBtnOk, WM_SETFONT, (WPARAM)hFont, FALSE);

        HWND hBtnCancel = CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                          200, 80, 75, 25, hwnd, reinterpret_cast<HMENU>(2), cs->hInstance, nullptr);
        SendMessageW(hBtnCancel, WM_SETFONT, (WPARAM)hFont, FALSE);

        SetFocus(ctx->hwndEdit);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == 1 || LOWORD(wParam) == 2) // OK or Cancel
        {
            if (LOWORD(wParam) == 1)
            {
                ctx->ok = true;
                int len = GetWindowTextLengthW(ctx->hwndEdit);
                std::vector<wchar_t> buf(len + 1);
                GetWindowTextW(ctx->hwndEdit, buf.data(), len + 1);
                ctx->result = buf.data();
            }
            DestroyWindow(hwnd);
        }
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool InputBox::Show(HWND parent, const std::wstring& title, const std::wstring& prompt, std::wstring& outText)
{
    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = InputBoxProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"InputBoxClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);

    InputBoxContext ctx;
    ctx.prompt = prompt;

    RECT rc = { 0, 0, 290, 120 };
    AdjustWindowRectEx(&rc, WS_CAPTION | WS_SYSMENU | WS_POPUP, FALSE, 0);

    // Center on parent if available
    int x = CW_USEDEFAULT, y = CW_USEDEFAULT;
    if (parent)
    {
        RECT prc;
        GetWindowRect(parent, &prc);
        x = prc.left + (prc.right - prc.left) / 2 - (rc.right - rc.left) / 2;
        y = prc.top + (prc.bottom - prc.top) / 2 - (rc.bottom - rc.top) / 2;
    }

    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"InputBoxClass", title.c_str(),
                                WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_VISIBLE,
                                x, y, rc.right - rc.left, rc.bottom - rc.top,
                                parent, nullptr, wc.hInstance, &ctx);

    if (!hwnd) return false;
    if (parent) EnableWindow(parent, FALSE);

    MSG msg;
    while (IsWindow(hwnd) && GetMessageW(&msg, nullptr, 0, 0))
    {
        if (!IsDialogMessageW(hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (parent) EnableWindow(parent, TRUE);
    UnregisterClassW(L"InputBoxClass", wc.hInstance);

    if (ctx.ok) outText = ctx.result;
    return ctx.ok;
}

struct InlineBoxContext
{
    bool multiline = false;

    std::wstring result;
    bool ok = false;
    HWND hwndEdit = nullptr;
    HBRUSH hbrBg = nullptr;
    COLORREF fg = 0;
    WNDPROC oldEditProc = nullptr;
};

static LRESULT CALLBACK InlineEditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    auto ctx = reinterpret_cast<InlineBoxContext*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_KEYDOWN)
    {
        if (wParam == VK_RETURN && !ctx->multiline)
        {
            ctx->ok = true;
            int len = GetWindowTextLengthW(hwnd);
            std::vector<wchar_t> buf(len + 1);
            GetWindowTextW(hwnd, buf.data(), len + 1);
            ctx->result = buf.data();
            PostMessageW(GetParent(hwnd), WM_CLOSE, 0, 0);
            return 0;
        }
        else if (wParam == VK_ESCAPE)
        {
            PostMessageW(GetParent(hwnd), WM_CLOSE, 0, 0);
            return 0;
        }
    }
    return CallWindowProcW(ctx->oldEditProc, hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK InlineBoxProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    auto ctx = reinterpret_cast<InlineBoxContext*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg)
    {
    case WM_CREATE:
    {
        auto cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        ctx = reinterpret_cast<InlineBoxContext*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));

        DWORD style = WS_CHILD | WS_VISIBLE;
        if (ctx->multiline) style |= ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL;
        else style |= ES_AUTOHSCROLL;
        ctx->hwndEdit = CreateWindowExW(0, L"EDIT", L"", style,
                                        2, 2, cs->cx - 4, cs->cy - 4, hwnd, nullptr, cs->hInstance, nullptr);
        SetWindowLongPtrW(ctx->hwndEdit, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));
        ctx->oldEditProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(ctx->hwndEdit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(InlineEditSubclassProc)));
        
        SetFocus(ctx->hwndEdit);
        return 0;
    }
    case WM_CTLCOLOREDIT:
    {
        HDC hdc = reinterpret_cast<HDC>(wParam);
        SetTextColor(hdc, ctx->fg);
        SetBkColor(hdc, RGB(30, 30, 46)); // #1E1E2E
        return reinterpret_cast<LRESULT>(ctx->hbrBg);
    }
    case WM_SIZE:
        if (ctx && ctx->hwndEdit)
            SetWindowPos(ctx->hwndEdit, nullptr, 2, 2, LOWORD(lParam) - 4, HIWORD(lParam) - 4, SWP_NOZORDER);
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE)
        {
            ctx->ok = true;
            if (ctx->hwndEdit) {
                int len = GetWindowTextLengthW(ctx->hwndEdit);
                std::vector<wchar_t> buf(len + 1);
                GetWindowTextW(ctx->hwndEdit, buf.data(), len + 1);
                ctx->result = buf.data();
            }
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
        }
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool InputBox::ShowInline(HWND parent, RECT bounds, HFONT hFont, COLORREF bg, COLORREF fg, std::wstring& outText, bool multiline)
{
    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = InlineBoxProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"InlineBoxClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);

    InlineBoxContext ctx;
    ctx.hbrBg = CreateSolidBrush(bg);
    ctx.fg = fg;
    ctx.multiline = multiline;

    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"InlineBoxClass", L"",
                                WS_POPUP | WS_VISIBLE | WS_BORDER,
                                bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top,
                                parent, nullptr, wc.hInstance, &ctx);

    if (!hwnd)
    {
        DeleteObject(ctx.hbrBg);
        return false;
    }

    if (hFont)
        SendMessageW(ctx.hwndEdit, WM_SETFONT, (WPARAM)hFont, FALSE);

    MSG msg;
    while (IsWindow(hwnd) && GetMessageW(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    DeleteObject(ctx.hbrBg);
    UnregisterClassW(L"InlineBoxClass", wc.hInstance);

    if (ctx.ok) outText = ctx.result;
    return ctx.ok;
}
