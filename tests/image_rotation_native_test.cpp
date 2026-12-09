#include "images/natural_renderer.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <d2d1.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <array>
#include <algorithm>
#include <cstdio>

int main() {
    using Microsoft::WRL::ComPtr;
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 2;
    Gdiplus::GdiplusStartupInput startup(nullptr, TRUE, FALSE);
    Gdiplus::GdiplusStartupOutput output{};
    ULONG_PTR token = 0, notification = 0;
    if (Gdiplus::GdiplusStartup(&token, &startup, &output) != Gdiplus::Ok) return 3;
    if (output.NotificationHook(&notification) != Gdiplus::Ok) return 4;
    int failures = 0;
    {
        ComPtr<ID2D1Factory> factory;
        ComPtr<IWICImagingFactory> wic;
        ComPtr<IWICBitmap> wic_image;
        if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, factory.GetAddressOf())) ||
            FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                IID_PPV_ARGS(wic.GetAddressOf())))) return 5;
        std::array<unsigned, 33 * 21> source{};
        for (unsigned i = 0; i < source.size(); ++i) source[i] = 0xff000000u | ((i * 0x010307u + 0x604030u) & 0xffffffu);
        const auto original = source;
        Gdiplus::Bitmap image(33, 21, 33 * 4, PixelFormat32bppARGB, reinterpret_cast<BYTE*>(source.data()));
        if (FAILED(wic->CreateBitmapFromMemory(33, 21, GUID_WICPixelFormat32bppPBGRA, 33 * 4,
            static_cast<UINT>(source.size() * 4), reinterpret_cast<BYTE*>(source.data()), wic_image.GetAddressOf()))) return 6;
        constexpr int size = 256;
        constexpr unsigned background = 0xff123456;
        BITMAPINFO info{}; info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = size; info.bmiHeader.biHeight = -size;
        info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
        HDC dc = CreateCompatibleDC(nullptr); void* bits = nullptr;
        HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!dc || !bitmap || !bits) return 7;
        const auto previous = SelectObject(dc, bitmap);
        auto* pixels = static_cast<unsigned*>(bits);
        auto clip = CreateRectRgn(18, 22, 47, 53);
        // Beyond even GDI tile's second DPI conversion of its local clip.
        // Preserve that native reach; the following-draw check needs a region
        // whose backdrop cannot already contain the preceding tile.
        auto neighbor = CreateRectRgn(115, 28, 250, 100);
        auto hole = CreateRectRgn(30, 32, 34, 35);
        auto restored = CreateRectRgn(0, 0, 0, 0);
        CombineRgn(clip, clip, neighbor, RGN_OR); CombineRgn(clip, clip, hole, RGN_DIFF);
        const auto clear = [&]() { GdiFlush(); std::fill(pixels, pixels + size * size, background); };
        for (bool d2d : {false, true}) for (int dpi : {96, 144}) {
            SetMapMode(dc, MM_ANISOTROPIC);
            SetWindowExtEx(dc, 96, 96, nullptr); SetViewportExtEx(dc, dpi, dpi, nullptr);
            SetWindowOrgEx(dc, 3, 5, nullptr); SetViewportOrgEx(dc, 7, 9, nullptr);
            const auto native = d2d ? reinterpret_cast<std::intptr_t>(wic_image.Get()) : reinterpret_cast<std::intptr_t>(&image);
            const auto factory_value = reinterpret_cast<std::intptr_t>(factory.Get());
            const auto following = [&]() { return xcgui::images::DrawNaturalImage(
                reinterpret_cast<std::intptr_t>(dc), native, d2d, 120, 30, 33, 21, size, size, factory_value); };
            const auto state_restored = [&]() {
                SIZE window{}, viewport{}; POINT wo{}, vo{};
                GetWindowExtEx(dc, &window); GetViewportExtEx(dc, &viewport);
                GetWindowOrgEx(dc, &wo); GetViewportOrgEx(dc, &vo);
                return GetMapMode(dc) == MM_ANISOTROPIC && window.cx == 96 && window.cy == 96 &&
                    viewport.cx == dpi && viewport.cy == dpi && wo.x == 3 && wo.y == 5 && vo.x == 7 && vo.y == 9 &&
                    GetClipRgn(dc, restored) == 1 && EqualRgn(clip, restored);
            };
            SelectClipRgn(dc, clip); clear();
            const auto reference_status = following(); GdiFlush();
            std::array<unsigned, size * size> reference{};
            std::copy(pixels, pixels + size * size, reference.begin());
            for (int mode = -1; mode <= 5; ++mode) for (float angle : {90.0f, 22.5f, -45.0f}) {
                xcgui::images::ImageDrawState state;
                state.type = mode; state.angle = angle;
                state.left = state.top = state.right = state.bottom = 2;
                const auto draw = [&]() {
                    if (mode < 0) return xcgui::images::DrawNaturalImage(reinterpret_cast<std::intptr_t>(dc), native,
                        d2d, 10, 10, 33, 21, size, size, factory_value, 0.0f, angle);
                    return xcgui::images::DrawImageModes(reinterpret_cast<std::intptr_t>(dc), native, d2d, state,
                        33, 21, 10, 10, 40, 34, 8, 8, size, size, factory_value);
                };
                SelectClipRgn(dc, clip); clear();
                const auto result = draw(); GdiFlush();
                const bool mapping = state_restored();
                int outside = 0, inside = 0;
                for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x) {
                    const bool changed = (pixels[y * size + x] & 0xffffff) != (background & 0xffffff);
                    if (PtInRegion(clip, x, y)) inside += changed; else outside += changed;
                }
                const auto after = following(); GdiFlush();
                int neighbor_diff = 0, neighbor_visible = 0;
                for (int y = 28; y < 100; ++y) for (int x = 115; x < 250; ++x) {
                    neighbor_diff += (pixels[y * size + x] & 0xffffff) != (reference[y * size + x] & 0xffffff);
                    neighbor_visible += (reference[y * size + x] & 0xffffff) != (background & 0xffffff);
                }
                SelectClipRgn(dc, nullptr); clear();
                const auto control = draw(); GdiFlush();
                int rejected_pixels = 0;
                for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x)
                    rejected_pixels += !PtInRegion(clip, x, y) && (pixels[y * size + x] & 0xffffff) != (background & 0xffffff);
                const bool passed = SUCCEEDED(reference_status) && SUCCEEDED(result) && SUCCEEDED(after) &&
                    SUCCEEDED(control) && inside > 0 && outside == 0 && rejected_pixels > 0 &&
                    mapping && neighbor_diff == 0 && neighbor_visible > 0 && source == original;
                std::printf("ROTATION_NATIVE|backend=%s|dpi=%d|mode=%d|angle=%g|outside=%d|inside=%d|clip_rejects=%d|mapping_clip=%d|following_diff=%d|following_pixels=%d|source=%d|pass=%d\n",
                    d2d ? "d2d" : "gdi", dpi, mode, angle, outside, inside, rejected_pixels, mapping,
                    neighbor_diff, neighbor_visible, source == original, passed);
                failures += !passed;
            }
        }
        xcgui::images::ReleaseNaturalRenderer();
        SelectClipRgn(dc, nullptr);
        DeleteObject(restored); DeleteObject(hole); DeleteObject(neighbor); DeleteObject(clip);
        SelectObject(dc, previous); DeleteObject(bitmap); DeleteDC(dc);
    }
    output.NotificationUnhook(notification); Gdiplus::GdiplusShutdown(token); CoUninitialize();
    std::printf("ROTATION_NATIVE_RESULT|cases=84|failures=%d\n", failures);
    return failures ? 1 : 0;
}
