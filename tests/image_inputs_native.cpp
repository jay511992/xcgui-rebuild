#include "image_native_test.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <wincodec.h>
#include <stdexcept>

namespace {
void check(bool value, const char* reason) {
    if (!value) { throw std::runtime_error(reason); }
}
}
ImagePixels ReadImagePixels(std::intptr_t gdiplus, std::intptr_t wic) {
    check((gdiplus != 0) != (wic != 0), "exactly one genuine native image");
    ImagePixels result;
    if (gdiplus) {
        auto* bitmap = reinterpret_cast<Gdiplus::Bitmap*>(gdiplus);
        result.width = bitmap->GetWidth(); result.height = bitmap->GetHeight();
        result.pixels.resize(static_cast<std::size_t>(result.width) * result.height);
        for (unsigned y = 0; y < result.height; ++y) {
            for (unsigned x = 0; x < result.width; ++x) {
                Gdiplus::Color color;
                check(bitmap->GetPixel(static_cast<int>(x), static_cast<int>(y), &color) == Gdiplus::Ok,
                      "GDI+ native pixel access");
                result.pixels[y * result.width + x] = color.GetValue();
            }
        }
    } else {
        auto* bitmap = reinterpret_cast<IWICBitmapSource*>(wic);
        IWICFormatConverter* converter = nullptr;
        check(SUCCEEDED(bitmap->QueryInterface(IID_PPV_ARGS(&converter))), "genuine WIC format converter");
        converter->Release();
        GUID format{};
        check(SUCCEEDED(bitmap->GetSize(&result.width, &result.height)), "WIC native dimensions");
        check(SUCCEEDED(bitmap->GetPixelFormat(&format)), "WIC native format");
        result.premultiplied = format == GUID_WICPixelFormat32bppPBGRA;
        check(result.premultiplied, "WIC native pixels must be PBGRA");
        result.pixels.resize(static_cast<std::size_t>(result.width) * result.height);
        check(SUCCEEDED(bitmap->CopyPixels(nullptr, result.width * 4,
              static_cast<UINT>(result.pixels.size() * 4), reinterpret_cast<BYTE*>(result.pixels.data()))),
              "WIC native CopyPixels");
    }
    return result;
}
void SetImagePixel(std::intptr_t gdiplus, unsigned x, unsigned y, std::uint32_t pixel) {
    auto* bitmap = reinterpret_cast<Gdiplus::Bitmap*>(gdiplus);
    check(bitmap && bitmap->SetPixel(static_cast<int>(x), static_cast<int>(y), Gdiplus::Color(pixel)) == Gdiplus::Ok,
          "writable real GDI+ bitmap");
}
void RetainImageWic(std::intptr_t wic) { reinterpret_cast<IWICBitmapSource*>(wic)->AddRef(); }
unsigned ReleaseImageWic(std::intptr_t wic) { return reinterpret_cast<IWICBitmapSource*>(wic)->Release(); }
bool InitializeImageConsumerCom() { return SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)); }
void UninitializeImageConsumerCom() { CoUninitialize(); }

int ReadInputFormat(std::intptr_t gp) { return gp ? reinterpret_cast<Gdiplus::Bitmap*>(gp)->GetPixelFormat() : 0; }
