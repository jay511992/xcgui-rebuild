#pragma once
#include "xcgui_rebuild.h"

namespace Gdiplus { class Font; }
struct IDWriteFactory;
struct IDWriteTextFormat;
struct IDWriteFontFace;

namespace xcgui::fonts {
// Borrowed native state for an existing font handle. The owning font must stay
// alive for the complete measure/paint call, just as for public GetFont.
struct NativeView {
    Gdiplus::Font* gdiplus = nullptr;
    IDWriteFactory* factory = nullptr;
    IDWriteTextFormat* format = nullptr;
    IDWriteFontFace* face = nullptr;
    bool private_source = false;
    int style = 0;
};
NativeView GetNativeView(HFONTX font);
bool GetNativeSize(const Gdiplus::Font& font, float& size);
HRESULT DrawNativeText(const NativeView& font, HDC dc, const wchar_t* text, int length,
                        const RECT& rect, unsigned align, COLORREF color, float dpi);
} // namespace xcgui::fonts
