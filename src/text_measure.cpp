// Independent GDI+ text measurement. Never loads/calls original XCGUI.
// Evidence: decompiled/0001/19650,19b70,19e00,1a0b0; 0008/8bd30;
// 0002/21840. PE 2e7090 is {0,0,10000,10000}; tabs are {offset0,step20}.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include "font_native.h"
#include <objidl.h>
#include <gdiplus.h>
#include <dwrite.h>
#include <wrl/client.h>
#include "font_text_format.h"
#include <cwchar>
#include <limits>

namespace {
struct ScreenDC {
    HDC value=GetDC(nullptr);
    ~ScreenDC() { if(value) { ReleaseDC(nullptr,value); } }
};
enum class Kind { plain,show,aligned,rectangle };
void tabs(Gdiplus::StringFormat& format) {
    const float interval=20.0f;
    format.SetTabStops(0.0f,1,&interval);
}
void measure_write(const xcgui::fonts::NativeView& font, const wchar_t* text, int length,
                   unsigned flags, int width, SIZE* output, Kind kind) {
    if (!font.factory || !font.format) return;
    if ((kind == Kind::aligned || kind == Kind::rectangle) && !xcgui::fonts::SetWriteTextAlignment(font.factory, font.format, flags)) return;
    Microsoft::WRL::ComPtr<IDWriteTextLayout> layout;
    if (FAILED(font.factory->CreateTextLayout(text, static_cast<UINT32>(length), font.format,
               kind == Kind::rectangle ? static_cast<float>(width) : 10000.0f, 10000.0f, &layout))) return;
    DWRITE_TEXT_METRICS metrics{};
    if (FAILED(layout->GetMetrics(&metrics))) return;
    if (kind == Kind::plain) {
        output->cx = static_cast<LONG>(metrics.widthIncludingTrailingWhitespace);
        output->cy = static_cast<LONG>(metrics.height);
    } else if (kind == Kind::show) {
        output->cx = static_cast<LONG>(metrics.widthIncludingTrailingWhitespace + 6.0f);
        output->cy = static_cast<LONG>(metrics.height + 4.0f);
    } else {
        output->cx = static_cast<LONG>(metrics.widthIncludingTrailingWhitespace + 1.0f);
        output->cy = static_cast<LONG>(metrics.height + 1.0f);
    }
}
void measure(const wchar_t* text,int length,HFONTX handle,unsigned flags,int width,SIZE* out,Kind kind) {
    if(!out) { return; } // explicit rebuilt-only invalid-output safety extension
    *out={};
    if(!text) { return; }
    if((kind==Kind::show || kind==Kind::aligned) && length<1) {
        const auto n=std::wcslen(text);
        if(n>static_cast<std::size_t>((std::numeric_limits<int>::max)())) { return; }
        length=static_cast<int>(n);
    } else if(kind==Kind::rectangle && length==-1) {
        const auto n=std::wcslen(text);
        if(n>static_cast<std::size_t>((std::numeric_limits<int>::max)())) { return; }
        length=static_cast<int>(n);
    }
    if(length<1) { return; }
    if(!handle) { handle=XC_GetDefaultFont(); }
    const auto view = xcgui::fonts::GetNativeView(handle);
    if (view.format) {
        measure_write(view, text, length, flags, width, out, kind);
        return;
    }
    auto font=view.gdiplus;
    if(!font) { return; }
    ScreenDC dc; if(!dc.value) { return; }
    Gdiplus::Graphics graphics(dc.value);
    if(graphics.GetLastStatus()!=Gdiplus::Ok) { return; }
    Gdiplus::StringFormat format;
    const Gdiplus::StringFormat* selected=&format;
    if(kind==Kind::plain) { selected=Gdiplus::StringFormat::GenericTypographic(); }
    else if(kind==Kind::aligned) { xcgui::fonts::SetGdiTextAlignment(format,flags); }
    else { tabs(format); }
    const Gdiplus::RectF layout(0.0f,0.0f,kind==Kind::rectangle ? static_cast<float>(width) : 10000.0f,10000.0f);
    Gdiplus::RectF bounds{};
    // Failed native measurement retains zero bounds, then follows original rounding.
    Gdiplus::RectF measured{};
    const bool measured_ok = graphics.MeasureString(text,length,font,layout,selected,&measured)==Gdiplus::Ok;
    if(measured_ok) { bounds=measured; }
    if(kind==Kind::plain) {
        // Query size independently of layout success. The C++ GetSize wrapper
        // returns unwritten storage on failure; only that path uses padding 1.
        float size=0.0f;
        const bool size_ok=xcgui::fonts::GetNativeSize(*font,size);
        const float padding=size_ok && size>=9.0f ? 0.5f : 1.0f;
        out->cx=static_cast<LONG>(bounds.Width+padding);
        out->cy=static_cast<LONG>(bounds.Height);
    } else {
        out->cx=static_cast<LONG>(bounds.Width+1.0f);
        out->cy=static_cast<LONG>(bounds.Height+1.0f);
    }
}
} // namespace
extern "C" void WINAPI XC_GetTextSize(const wchar_t* pString,int length,HFONTX hFontX,SIZE* pOutSize) {
    measure(pString,length,hFontX,0,10000,pOutSize,Kind::plain);
}
extern "C" void WINAPI XC_GetTextShowSize(const wchar_t* pString,int length,HFONTX hFontX,SIZE* pOutSize) {
    measure(pString,length,hFontX,0,10000,pOutSize,Kind::show);
}
extern "C" void WINAPI XC_GetTextShowSizeEx(const wchar_t* pString,int length,HFONTX hFontX,int nTextAlign,SIZE* pOutSize) {
    measure(pString,length,hFontX,static_cast<unsigned>(nTextAlign),10000,pOutSize,Kind::aligned);
}
extern "C" void WINAPI XC_GetTextShowRect(const wchar_t* pString,int length,HFONTX hFontX,int nTextAlign,int width,SIZE* pOutSize) {
    // GDI+ ignores rectangle alignment; the private DirectWrite branch uses it.
    measure(pString,length,hFontX,static_cast<unsigned>(nTextAlign),width,pOutSize,Kind::rectangle);
}
