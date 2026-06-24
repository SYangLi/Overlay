// ─────────────────────────────────────────────────────────────────────────────
// Renderer.cpp
// ─────────────────────────────────────────────────────────────────────────────

#include "Renderer.h"

#include "App.h"
#include "Logger.h"

#pragma comment(lib, "d2d1")
#pragma comment(lib, "dwrite")

#include <algorithm>
#include <cctype>
#include <string>

// ---------------------------------------------------------------------------
// Init / Shutdown
// ---------------------------------------------------------------------------

bool Renderer::Init(HWND hwnd)
{
    Logger& log = App::Instance()->GetLogger();

    // ── D2D factory (device-independent, created once) ────────────────────
    if (!m_factory)
    {
        HRESULT hr = D2D1CreateFactory(
            D2D1_FACTORY_TYPE_SINGLE_THREADED, &m_factory);
        if (FAILED(hr))
        {
            log.Error("D2D1CreateFactory failed: " + std::to_string(hr));
            return false;
        }
    }

    // ── DWrite factory (device-independent, created once) ─────────────────
    if (!m_dwrite)
    {
        HRESULT hr = DWriteCreateFactory(
            DWRITE_FACTORY_TYPE_SHARED,
            __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown**>(&m_dwrite));
        if (FAILED(hr))
        {
            log.Error("DWriteCreateFactory failed: " + std::to_string(hr));
            return false;
        }
    }

    // ── HWND render target (device-dependent) ─────────────────────────────
    RECT rc{};
    GetClientRect(hwnd, &rc);

    D2D1_RENDER_TARGET_PROPERTIES rtProps = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));

    D2D1_HWND_RENDER_TARGET_PROPERTIES hwndProps = D2D1::HwndRenderTargetProperties(
        hwnd,
        D2D1::SizeU(static_cast<UINT32>(rc.right), static_cast<UINT32>(rc.bottom)));

    HRESULT hr = m_factory->CreateHwndRenderTarget(rtProps, hwndProps, &m_target);
    if (FAILED(hr))
    {
        log.Error("CreateHwndRenderTarget failed: " + std::to_string(hr));
        return false;
    }

    // Anti-aliasing: per-primitive for geometry, ClearType for text
    m_target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    m_target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);

    // Shared solid-colour brush
    hr = m_target->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), &m_brush);
    if (FAILED(hr))
    {
        log.Error("CreateSolidColorBrush failed: " + std::to_string(hr));
        return false;
    }

    log.Info("Renderer::Init complete ("
           + std::to_string(rc.right) + "x" + std::to_string(rc.bottom) + ").");
    return true;
}

void Renderer::ReleaseDevice()
{
    if (m_brush)  { m_brush->Release();  m_brush  = nullptr; }
    if (m_target) { m_target->Release(); m_target = nullptr; }
}

void Renderer::Shutdown()
{
    ReleaseDevice();

    for (auto& [key, fmt] : m_textFormats)
        if (fmt) fmt->Release();
    m_textFormats.clear();

    if (m_dwrite)  { m_dwrite->Release();  m_dwrite  = nullptr; }
    if (m_factory) { m_factory->Release(); m_factory = nullptr; }
}

// ---------------------------------------------------------------------------
// Resize
// ---------------------------------------------------------------------------

void Renderer::OnResize(UINT width, UINT height)
{
    if (m_target)
        m_target->Resize(D2D1::SizeU(width, height));
}

// ---------------------------------------------------------------------------
// Frame
// ---------------------------------------------------------------------------

void Renderer::BeginDraw()
{
    if (m_target) m_target->BeginDraw();
}

bool Renderer::EndDraw()
{
    if (!m_target) return true;
    HRESULT hr = m_target->EndDraw();
    if (hr == D2DERR_RECREATE_TARGET)
    {
        App::Instance()->GetLogger().Warn("D2D device lost — render target must be recreated.");
        ReleaseDevice();
        return false;
    }
    return SUCCEEDED(hr);
}

D2D1_SIZE_F Renderer::Size() const
{
    if (!m_target) return D2D1::SizeF(0.f, 0.f);
    return m_target->GetSize();
}

// ---------------------------------------------------------------------------
// Colour helpers
// ---------------------------------------------------------------------------

D2D1_COLOR_F Renderer::ColorFromHex(const std::string& hex, float alpha)
{
    std::string s = hex;
    if (!s.empty() && s[0] == '#') s.erase(0, 1);

    // Pad or trim to 6 characters
    while (s.size() < 6) s += "0";
    s = s.substr(0, 6);

    unsigned int rgb = 0;
    try { rgb = std::stoul(s, nullptr, 16); }
    catch (...) { return D2D1::ColorF(0.f, 0.f, 0.f, alpha); }

    float r = ((rgb >> 16) & 0xFF) / 255.0f;
    float g = ((rgb >>  8) & 0xFF) / 255.0f;
    float b = ( rgb        & 0xFF) / 255.0f;
    return D2D1::ColorF(r, g, b, alpha);
}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

ID2D1SolidColorBrush* Renderer::Brush(D2D1_COLOR_F color)
{
    if (!m_brush) return nullptr;
    m_brush->SetColor(color);
    return m_brush;
}

IDWriteTextFormat* Renderer::TextFormat(float fontSize, bool bold)
{
    const int key = static_cast<int>(fontSize * 10.0f) * 2 + (bold ? 1 : 0);

    auto it = m_textFormats.find(key);
    if (it != m_textFormats.end()) return it->second;

    IDWriteTextFormat* fmt = nullptr;
    HRESULT hr = m_dwrite->CreateTextFormat(
        L"Segoe UI",
        nullptr,
        bold ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_LIGHT,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        fontSize,
        L"en-US",
        &fmt);

    if (FAILED(hr)) return nullptr;

    // Enable ClearType-quality hinting
    fmt->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_DEFAULT, 0.f, 0.f);
    m_textFormats[key] = fmt;
    return fmt;
}

// ---------------------------------------------------------------------------
// Primitives
// ---------------------------------------------------------------------------

void Renderer::Clear(D2D1_COLOR_F color)
{
    if (m_target) m_target->Clear(color);
}

void Renderer::FillRect(D2D1_RECT_F rect, D2D1_COLOR_F color)
{
    if (m_target) m_target->FillRectangle(rect, Brush(color));
}

void Renderer::DrawRect(D2D1_RECT_F rect, D2D1_COLOR_F color, float stroke)
{
    if (m_target) m_target->DrawRectangle(rect, Brush(color), stroke);
}

void Renderer::FillRoundedRect(D2D1_RECT_F rect, float rx, float ry, D2D1_COLOR_F color)
{
    if (m_target)
        m_target->FillRoundedRectangle(D2D1::RoundedRect(rect, rx, ry), Brush(color));
}

void Renderer::DrawRoundedRect(D2D1_RECT_F rect, float rx, float ry,
                                D2D1_COLOR_F color, float stroke)
{
    if (m_target)
        m_target->DrawRoundedRectangle(D2D1::RoundedRect(rect, rx, ry),
                                       Brush(color), stroke);
}

void Renderer::DrawLine(D2D1_POINT_2F a, D2D1_POINT_2F b,
                         D2D1_COLOR_F color, float stroke)
{
    if (m_target) m_target->DrawLine(a, b, Brush(color), stroke);
}

void Renderer::DrawText(const std::wstring&        text,
                         D2D1_RECT_F                rect,
                         D2D1_COLOR_F               color,
                         float                      fontSize,
                         DWRITE_TEXT_ALIGNMENT      halign,
                         DWRITE_PARAGRAPH_ALIGNMENT valign,
                         bool                       bold)
{
    if (!m_target || text.empty()) return;

    IDWriteTextFormat* fmt = TextFormat(fontSize, bold);
    if (!fmt) return;

    fmt->SetTextAlignment(halign);
    fmt->SetParagraphAlignment(valign);

    m_target->DrawText(
        text.c_str(),
        static_cast<UINT32>(text.length()),
        fmt,
        rect,
        Brush(color),
        D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT | D2D1_DRAW_TEXT_OPTIONS_CLIP);
}
