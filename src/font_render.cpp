#define XCGUI_REBUILD_IMPLEMENTATION
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>
// Let the SDK's existing __IOleControlSite_INTERFACE_DEFINED__ guard select
// the Windows POINTF declaration after the native D2D headers.
#include "font_native.h"
#include "font_text_format.h"

namespace xcgui::fonts {
using Microsoft::WRL::ComPtr;
HRESULT DrawNativeText(const NativeView& font, HDC dc, const wchar_t* text, int length,
                        const RECT& rect, unsigned align, COLORREF color, float dpi) {
    if (!dc || !text || length < 0 || dpi <= 0) return E_INVALIDARG;
    if (length == 0 || rect.right <= rect.left || rect.bottom <= rect.top) return S_OK;
    // The window painter already applies logical 96-DPI coordinates on its DC.
    // Convert once, then bind native renderers in device coordinates.
    POINT corners[2]{{rect.left, rect.top}, {rect.right, rect.bottom}};
    if (!LPtoDP(dc, corners, 2)) return E_FAIL;
    const RECT device{corners[0].x, corners[0].y, corners[1].x, corners[1].y};
    const int saved = SaveDC(dc);
    if (!saved) return E_FAIL;
    struct DcState {
        HDC dc; int saved;
        ~DcState() { RestoreDC(dc, saved); }
    } dc_state{dc, saved};
    SetMapMode(dc, MM_TEXT); SetWindowOrgEx(dc, 0, 0, nullptr); SetViewportOrgEx(dc, 0, 0, nullptr);
    if (font.gdiplus && (!XC_IsEnableD2D() || font.private_source)) {
        Gdiplus::Graphics graphics(dc);
        if (graphics.GetLastStatus() != Gdiplus::Ok) return E_FAIL;
        const float scale = dpi / 96.0f;
        if (graphics.TranslateTransform(static_cast<float>(device.left), static_cast<float>(device.top)) != Gdiplus::Ok ||
            graphics.ScaleTransform(scale, scale) != Gdiplus::Ok) return E_FAIL;
        Gdiplus::StringFormat format;
        SetGdiTextAlignment(format, align);
        const Gdiplus::RectF area(0, 0, static_cast<float>(device.right - device.left) / scale,
                                  static_cast<float>(device.bottom - device.top) / scale);
        Gdiplus::SolidBrush brush(Gdiplus::Color(255, GetRValue(color), GetGValue(color), GetBValue(color)));
        return graphics.DrawString(text, length, font.gdiplus, area, &format, &brush) == Gdiplus::Ok ? S_OK : E_FAIL;
    }
    auto* factory = font.factory;
    auto* format = font.format;
    ComPtr<IDWriteTextFormat> system_format;
    if (!format && font.gdiplus && !font.private_source) {
        // Ordinary fonts retain their existing public native object. The D2D
        // shape painter uses the corresponding system family and pixel size.
        factory = reinterpret_cast<IDWriteFactory*>(XC_GetDWriteFactory());
        Gdiplus::Graphics graphics(dc);
        LOGFONTW info{};
        if (!factory || font.gdiplus->GetLogFontW(&graphics, &info) != Gdiplus::Ok) return E_FAIL;
        float pixels = font.gdiplus->GetSize();
        switch (font.gdiplus->GetUnit()) {
        case Gdiplus::UnitPoint: pixels *= 96.0f / 72.0f; break;
        case Gdiplus::UnitInch: pixels *= 96.0f; break;
        case Gdiplus::UnitDocument: pixels *= 96.0f / 300.0f; break;
        case Gdiplus::UnitMillimeter: pixels *= 96.0f / 25.4f; break;
        default: break;
        }
        const HRESULT created = factory->CreateTextFormat(info.lfFaceName, nullptr,
            (font.style & 1) ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
            (font.style & 2) ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL, pixels, L"", &system_format);
        if (FAILED(created)) return created;
        format = system_format.Get();
    }
    if (!factory || !format) return E_FAIL;
    auto* d2d = reinterpret_cast<ID2D1Factory*>(XC_GetD2dFactory());
    if (!d2d) return E_FAIL;
    ComPtr<ID2D1DCRenderTarget> target;
    const auto properties = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), dpi, dpi,
        D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE);
    HRESULT result = d2d->CreateDCRenderTarget(&properties, &target);
    if (FAILED(result)) return result;
    if (FAILED(result = target->BindDC(dc, &device))) return result;
    const float scale = dpi / 96.0f;
    ComPtr<IDWriteTextLayout> layout;
    result = factory->CreateTextLayout(text, static_cast<UINT32>(length), format,
        static_cast<float>(device.right - device.left) / scale, static_cast<float>(device.bottom - device.top) / scale, &layout);
    if (FAILED(result)) return result;
    // Apply shape state on the layout rather than changing the font's shared format.
    if (!SetWriteTextAlignment(factory, layout.Get(), align)) return E_FAIL;
    const DWRITE_TEXT_RANGE range{0, static_cast<UINT32>(length)};
    if ((font.style & 4) && FAILED(result = layout->SetUnderline(TRUE, range))) return result;
    if ((font.style & 8) && FAILED(result = layout->SetStrikethrough(TRUE, range))) return result;
    ComPtr<ID2D1SolidColorBrush> brush;
    result = target->CreateSolidColorBrush(D2D1::ColorF(GetRValue(color) / 255.0f, GetGValue(color) / 255.0f,
                                                       GetBValue(color) / 255.0f), &brush);
    if (FAILED(result)) return result;
    target->BeginDraw();
    target->DrawTextLayout(D2D1::Point2F(0, 0), layout.Get(), brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
    return target->EndDraw();
}
} // namespace xcgui::fonts
