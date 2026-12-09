// The native ImageAttributes entrypoints are interposed only in this test EXE.
// Normal calls reach gdiplus.dll; each injected failure must hit the real renderer.
#include "images/natural_renderer.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>

namespace {
enum class Failure { none, create, remap };
Failure injected = Failure::none;
unsigned hits = 0, created = 0, disposed = 0, remaps = 0;
template<class Function> Function native(const char* name) {
    auto pointer = GetProcAddress(GetModuleHandleW(L"gdiplus.dll"), name);
    if (!pointer) std::abort();
    return reinterpret_cast<Function>(pointer);
}
}
namespace Gdiplus::DllExports {
extern "C" GpStatus WINGDIPAPI GdipCreateImageAttributes(GpImageAttributes** output) {
    if (injected == Failure::create) {
        injected = Failure::none; ++hits; *output = nullptr; return OutOfMemory;
    }
    const auto result = native<decltype(&GdipCreateImageAttributes)>("GdipCreateImageAttributes")(output);
    if (result == Ok && *output) ++created;
    return result;
}
extern "C" GpStatus WINGDIPAPI GdipDisposeImageAttributes(GpImageAttributes* attributes) {
    const auto result = native<decltype(&GdipDisposeImageAttributes)>("GdipDisposeImageAttributes")(attributes);
    if (result == Ok && attributes) ++disposed;
    return result;
}
extern "C" GpStatus WINGDIPAPI GdipSetImageAttributesRemapTable(GpImageAttributes* attributes,
    ColorAdjustType type, BOOL enable, UINT size, const ColorMap* map) {
    ++remaps;
    if (injected == Failure::remap) {
        injected = Failure::none; ++hits; return OutOfMemory;
    }
    return native<decltype(&GdipSetImageAttributesRemapTable)>("GdipSetImageAttributesRemapTable")(
        attributes, type, enable, size, map);
}
}

int main() {
    Gdiplus::GdiplusStartupInput startup(nullptr, TRUE, FALSE);
    Gdiplus::GdiplusStartupOutput output{};
    ULONG_PTR token = 0, notification = 0;
    if (Gdiplus::GdiplusStartup(&token, &startup, &output) != Gdiplus::Ok) return 2;
    if (output.NotificationHook(&notification) != Gdiplus::Ok) return 3;
    int failures = 0, cases = 0;
    {
        // A deliberately retained REAL attributes object proves that this
        // lifetime measurement rejects a missing disposal.
        Gdiplus::GpImageAttributes* retained = nullptr;
        const auto positive_before = created - disposed;
        const bool control_created = Gdiplus::DllExports::GdipCreateImageAttributes(&retained) == Gdiplus::Ok;
        const bool leak_rejected = control_created && created - disposed == positive_before + 1;
        if (retained) Gdiplus::DllExports::GdipDisposeImageAttributes(retained);
        std::printf("ATTRIBUTES_LEAK_CONTROL|retained_rejected=%d|restored=%d\n", leak_rejected, created == disposed);
        failures += !leak_rejected || created != disposed;

        constexpr int size = 128;
        constexpr unsigned background = 0xffa0b0c0;
        std::array<unsigned, 33 * 21> source{};
        for (int y = 0; y < 21; ++y) for (int x = 0; x < 33; ++x)
            source[y * 33 + x] = (x + y) % 2 ? 0xff123456 : 0xff563412;
        const auto source_before = source;
        Gdiplus::Bitmap image(33, 21, 33 * 4, PixelFormat32bppARGB, reinterpret_cast<BYTE*>(source.data()));
        BITMAPINFO info{}; info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = size; info.bmiHeader.biHeight = -size;
        info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
        HDC dc = CreateCompatibleDC(nullptr); void* storage = nullptr;
        HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &storage, nullptr, 0);
        if (!dc || !bitmap || !storage) return 4;
        const auto previous = SelectObject(dc, bitmap);
        auto* pixels = static_cast<unsigned*>(storage);
        auto clip = CreateRectRgn(18, 22, 100, 100);
        auto hole = CreateRectRgn(32, 36, 39, 41);
        auto restored = CreateRectRgn(0, 0, 0, 0);
        if (!clip || !hole || !restored) return 5;
        CombineRgn(clip, clip, hole, RGN_DIFF);
        SelectClipRgn(dc, clip);
        for (int dpi : {96,144}) for (int mode = -1; mode <= 5; ++mode) {
            SetMapMode(dc, MM_ANISOTROPIC);
            SetWindowExtEx(dc, 96, 96, nullptr); SetViewportExtEx(dc, dpi, dpi, nullptr);
            SetWindowOrgEx(dc, 3, 5, nullptr); SetViewportOrgEx(dc, 7, 9, nullptr);
            xcgui::images::ImageDrawState state;
            state.type = mode; state.center = 0; state.angle = 22.5f;
            state.left = state.top = 3; state.right = state.bottom = 4;
            state.transparent_color_enabled = 2; state.transparent_color = 0xff123456;
            const auto clear = [&]() { GdiFlush(); std::fill(pixels, pixels + size * size, background); };
            const auto draw = [&](bool enabled) {
                state.transparent_color_enabled = enabled ? 2 : 0;
                if (mode < 0) return xcgui::images::DrawNaturalImage(reinterpret_cast<std::intptr_t>(dc),
                    reinterpret_cast<std::intptr_t>(&image), false, 10, 12, 33, 21, size, size, 0,
                    0.0f, state.angle, enabled, state.transparent_color);
                return xcgui::images::DrawImageModes(reinterpret_cast<std::intptr_t>(dc),
                    reinterpret_cast<std::intptr_t>(&image), false, state, 33, 21,
                    10, 12, 65, 49, 8, 8, size, size, 0);
            };
            const auto same_state = [&]() {
                SIZE w{}, v{}; POINT wo{}, vo{};
                GetWindowExtEx(dc, &w); GetViewportExtEx(dc, &v);
                GetWindowOrgEx(dc, &wo); GetViewportOrgEx(dc, &vo);
                return GetMapMode(dc) == MM_ANISOTROPIC && w.cx == 96 && w.cy == 96 &&
                    v.cx == dpi && v.cy == dpi && wo.x == 3 && wo.y == 5 && vo.x == 7 && vo.y == 9 &&
                    GetClipRgn(dc, restored) == 1 && EqualRgn(clip, restored);
            };
            clear(); const auto baseline_result = draw(false); GdiFlush();
            std::array<unsigned, size * size> disabled{};
            std::copy(pixels, pixels + size * size, disabled.begin());
            clear(); const auto normal_result = draw(true); GdiFlush();
            std::array<unsigned, size * size> filtered{};
            std::copy(pixels, pixels + size * size, filtered.begin());
            int filter_changes = 0;
            for (int i = 0; i < size * size; ++i)
                filter_changes += (filtered[i] & 0xffffff) != (disabled[i] & 0xffffff);
            for (Failure point : {Failure::create, Failure::remap}) {
                clear(); const auto old_hits = hits, old_live = created - disposed, old_remaps = remaps;
                injected = point;
                const auto rejected = draw(true); GdiFlush();
                const bool failed_state = same_state();
                const bool resources = created - disposed == old_live;
                int failed_changed = 0;
                for (int i = 0; i < size * size; ++i) failed_changed += pixels[i] != background;
                const bool hit = injected == Failure::none && hits == old_hits + 1 &&
                    remaps - old_remaps == (point == Failure::remap ? 1u : 0u);
                injected = Failure::none;
                clear(); const auto recovered = draw(true); GdiFlush();
                int rgb_diff = 0, outside = 0;
                for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x) {
                    const auto at = y * size + x;
                    rgb_diff += (pixels[at] & 0xffffff) != (filtered[at] & 0xffffff);
                    outside += !PtInRegion(clip, x, y) && (pixels[at] & 0xffffff) != (background & 0xffffff);
                }
                const bool passed = SUCCEEDED(baseline_result) && SUCCEEDED(normal_result) &&
                    filter_changes > 0 && hit && FAILED(rejected) && failed_changed == 0 && failed_state &&
                    resources && SUCCEEDED(recovered) && rgb_diff == 0 && outside == 0 && same_state() &&
                    source == source_before && created == disposed;
                std::printf("TRANCOLOR_NATIVE|dpi=%d|mode=%d|failure=%s|hit=%d|hr=0x%08lx|changed=%d|mapping_clip=%d|attributes_balanced=%d|recovery_diff=%d|outside=%d|filter_changes=%d|pass=%d\n",
                    dpi, mode, point == Failure::create ? "create" : "remap", hit, rejected, failed_changed,
                    failed_state, resources, rgb_diff, outside, filter_changes, passed);
                ++cases; failures += !passed;
            }
        }
        SelectClipRgn(dc, nullptr); DeleteObject(restored); DeleteObject(hole); DeleteObject(clip);
        SelectObject(dc, previous); DeleteObject(bitmap); DeleteDC(dc);
    }
    output.NotificationUnhook(notification); Gdiplus::GdiplusShutdown(token);
    std::printf("TRANCOLOR_NATIVE_RESULT|cases=%d|created=%u|disposed=%u|failures=%d\n", cases, created, disposed, failures);
    return failures ? 1 : 0;
}
