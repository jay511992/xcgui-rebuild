#include "image_copy_native.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <wincodec.h>
#include <stdexcept>
namespace {
ULONG_PTR token = 0;
void need(bool value, const char* text) { if (!value) throw std::runtime_error(text); }
}
void start_native() {
    need(SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)), "native consumer COM");
    Gdiplus::GdiplusStartupInput options;
    need(Gdiplus::GdiplusStartup(&token, &options, nullptr) == Gdiplus::Ok, "native GDI startup");
}
void stop_native() { Gdiplus::GdiplusShutdown(token); token = 0; CoUninitialize(); }
void* create_native(int format) {
    const int formats[] = {PixelFormat32bppARGB, PixelFormat32bppRGB, PixelFormat24bppRGB};
    auto* bitmap = new Gdiplus::Bitmap(3, 2, formats[format]);
    need(bitmap->GetLastStatus() == Gdiplus::Ok, "native bitmap allocation");
    const std::uint32_t values[] = {0xff123456, 0x8000ff00, 0x400000ff, 0x00112233, 0xffffa500, 0x80402010};
    for (int y=0; y<2; ++y) for (int x=0; x<3; ++x)
        need(bitmap->SetPixel(x, y, Gdiplus::Color(values[y*3+x])) == Gdiplus::Ok, "set native fixture pixels");
    return bitmap;
}
void* create_invalid_native() {
    auto* bitmap = new Gdiplus::Bitmap(0, 2, PixelFormat32bppARGB);
    need(bitmap != nullptr, "invalid-state fixture allocation");
    return bitmap;
}
void change_native(void* image) {
    need(static_cast<Gdiplus::Bitmap*>(image)->SetPixel(1, 0, Gdiplus::Color(0xff998877)) == Gdiplus::Ok,
         "caller native remains writable");
}
void destroy_native(void* image) { delete static_cast<Gdiplus::Bitmap*>(image); }
Pixels read_pixels(std::intptr_t gdi, std::intptr_t wic) {
    need((gdi!=0)!=(wic!=0), "exactly one native image");
    Pixels out;
    if (gdi) {
        auto* bitmap = reinterpret_cast<Gdiplus::Bitmap*>(gdi);
        out.width = bitmap->GetWidth(); out.height = bitmap->GetHeight(); out.format = bitmap->GetPixelFormat();
        need(out.width<=32 && out.height<=32, "small image fixture");
        for (unsigned y=0; y<out.height; ++y) for (unsigned x=0; x<out.width; ++x) {
            Gdiplus::Color color;
            need(bitmap->GetPixel(static_cast<INT>(x), static_cast<INT>(y), &color) == Gdiplus::Ok, "GDI native pixel");
            out.values.push_back(color.GetValue());
        }
    } else {
        auto* bitmap = reinterpret_cast<IWICBitmapSource*>(wic);
        IWICBitmap* native_bitmap = nullptr;
        IWICFormatConverter* native_converter = nullptr;
        out.bitmap = SUCCEEDED(bitmap->QueryInterface(IID_PPV_ARGS(&native_bitmap)));
        out.converter = SUCCEEDED(bitmap->QueryInterface(IID_PPV_ARGS(&native_converter)));
        if (native_bitmap) native_bitmap->Release();
        if (native_converter) native_converter->Release();
        GUID format{};
        need(SUCCEEDED(bitmap->GetSize(&out.width,&out.height)), "WIC dimensions");
        need(out.width<=32 && out.height<=32, "small WIC fixture");
        need(SUCCEEDED(bitmap->GetPixelFormat(&format)), "WIC format");
        out.format = format == GUID_WICPixelFormat32bppPBGRA ? 1 : 0;
        need(out.format==1, "PBGRA pixels");
        out.values.resize(static_cast<std::size_t>(out.width)*out.height);
        need(SUCCEEDED(bitmap->CopyPixels(nullptr,out.width*4,static_cast<UINT>(out.values.size()*4),
            reinterpret_cast<BYTE*>(out.values.data()))), "WIC pixels");
    }
    return out;
}

void retain_wic(std::intptr_t image) { reinterpret_cast<IWICBitmapSource*>(image)->AddRef(); }
unsigned release_wic(std::intptr_t image) { return reinterpret_cast<IWICBitmapSource*>(image)->Release(); }
