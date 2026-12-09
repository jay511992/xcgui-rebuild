#include "image_file_inputs_native.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
void need(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
}
std::string DescribeFilePixels(std::intptr_t gdiplus, std::intptr_t wic) {
    if (!gdiplus && !wic) return "empty";
    need((gdiplus != 0) != (wic != 0), "exactly one native backend");
    unsigned width = 0, height = 0;
    std::vector<std::uint32_t> pixels;
    std::ostringstream out;
    if (gdiplus) {
        auto* bitmap = reinterpret_cast<Gdiplus::Bitmap*>(gdiplus);
        width = bitmap->GetWidth(); height = bitmap->GetHeight();
        need(width && height && width <= 1000 && height <= 1000, "bounded real file dimensions");
        pixels.resize(static_cast<std::size_t>(width) * height);
        for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < width; ++x) {
            Gdiplus::Color color;
            need(bitmap->GetPixel(static_cast<int>(x), static_cast<int>(y), &color) == Gdiplus::Ok, "native file GetPixel");
            pixels[y * width + x] = color.GetValue();
        }
        out << "gdi;format=" << bitmap->GetPixelFormat();
    } else {
        auto* bitmap = reinterpret_cast<IWICBitmapSource*>(wic);
        need(SUCCEEDED(bitmap->GetSize(&width, &height)), "WIC file dimensions");
        need(width && height && width <= 1000 && height <= 1000, "bounded WIC file dimensions");
        GUID format{};
        need(SUCCEEDED(bitmap->GetPixelFormat(&format)) && format == GUID_WICPixelFormat32bppPBGRA, "file WIC PBGRA");
        Microsoft::WRL::ComPtr<IWICFormatConverter> converter;
        Microsoft::WRL::ComPtr<IWICBitmapClipper> clipper;
        Microsoft::WRL::ComPtr<IWICBitmap> materialized;
        out << "wic;converter=" << SUCCEEDED(bitmap->QueryInterface(IID_PPV_ARGS(converter.GetAddressOf())))
            << ";clipper=" << SUCCEEDED(bitmap->QueryInterface(IID_PPV_ARGS(clipper.GetAddressOf())))
            << ";bitmap=" << SUCCEEDED(bitmap->QueryInterface(IID_PPV_ARGS(materialized.GetAddressOf())));
        pixels.resize(static_cast<std::size_t>(width) * height);
        need(SUCCEEDED(bitmap->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size() * 4),
             reinterpret_cast<BYTE*>(pixels.data()))), "native file CopyPixels");
    }
    out << ";size=" << width << ',' << height << ";pixels=" << std::hex << std::setfill('0');
    for (auto value : pixels) out << std::setw(8) << value;
    return out.str();
}
void RetainFileWic(std::intptr_t wic) { reinterpret_cast<IWICBitmapSource*>(wic)->AddRef(); }
unsigned ReleaseFileWic(std::intptr_t wic) { return reinterpret_cast<IWICBitmapSource*>(wic)->Release(); }
bool InitializeFileConsumerCom() { return SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)); }
void UninitializeFileConsumerCom() { CoUninitialize(); }
