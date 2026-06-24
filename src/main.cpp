// ─────────────────────────────────────────────────────────────────────────────
// main.cpp — Entry point
// ─────────────────────────────────────────────────────────────────────────────

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include "App.h"

#include <objbase.h>
#include <stdexcept>
#include <sstream>

int APIENTRY wWinMain(
    _In_     HINSTANCE hInstance,
    _In_opt_ HINSTANCE /*hPrevInstance*/,
    _In_     LPWSTR    /*lpCmdLine*/,
    _In_     int       /*nCmdShow*/)
{
    // Initialize COM for Shell APIs
    HRESULT hrCoInit = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(hrCoInit))
    {
        MessageBoxW(nullptr, L"CoInitializeEx failed!", L"Overlay Error", MB_ICONERROR | MB_OK);
        return 4;
    }

    try
    {
        App app(hInstance);

        if (!app.Init())
        {
            MessageBoxW(nullptr, L"app.Init() failed! Check if directory creation or window registration failed.", L"Overlay Error", MB_ICONERROR | MB_OK);
            CoUninitialize();
            return 1;
        }

        int exitCode = app.Run();
        CoUninitialize();
        return exitCode;
    }
    catch (const std::exception& e)
    {
        std::string what = e.what();
        std::wstring msg = L"Exception caught in wWinMain: " + std::wstring(what.begin(), what.end());
        MessageBoxW(nullptr, msg.c_str(), L"Overlay Crash", MB_ICONERROR | MB_OK);
        CoUninitialize();
        return 2;
    }
    catch (...)
    {
        MessageBoxW(nullptr, L"Unknown exception caught in wWinMain.", L"Overlay Crash", MB_ICONERROR | MB_OK);
        CoUninitialize();
        return 3;
    }
}
