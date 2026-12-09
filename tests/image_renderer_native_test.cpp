#include "images/natural_renderer.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <d2d1.h>
#include <d3d11.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <array>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <new>

namespace {
int allocations_before_failure = -1;
}
void* operator new(std::size_t size) {
    if (allocations_before_failure == 0) {
        allocations_before_failure = -1;
        throw std::bad_alloc();
    }
    if (allocations_before_failure > 0) --allocations_before_failure;
    if (void* memory = std::malloc(size)) return memory;
    throw std::bad_alloc();
}
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }

namespace {
int CheckGdiNaturalCanvas(float angle) {
    // Keep process-wide GDI counts independent of the native notification
    // thread, as in image_adaptive_inputs_allocation_test. The system-only
    // control reproduces count changes without any renderer call otherwise.
    Gdiplus::GdiplusStartupInput startup(nullptr, TRUE, FALSE);
    Gdiplus::GdiplusStartupOutput output{};
    ULONG_PTR token = 0, notification = 0;
    if (Gdiplus::GdiplusStartup(&token, &startup, &output) != Gdiplus::Ok) return 1;
    if (output.NotificationHook(&notification) != Gdiplus::Ok) { Gdiplus::GdiplusShutdown(token); return 1; }
    constexpr int size = 128;
    constexpr unsigned background = 0xff123456;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = size; info.bmiHeader.biHeight = -size;
    info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
    HDC dc = CreateCompatibleDC(nullptr);
    void* bits = nullptr;
    HBITMAP surface = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!dc || !surface || !bits) {
        if (surface) DeleteObject(surface);
        if (dc) DeleteDC(dc);
        output.NotificationUnhook(notification);
        Gdiplus::GdiplusShutdown(token);
        return 1;
    }
    const auto previous = SelectObject(dc, surface);
    auto* pixels = static_cast<unsigned*>(bits);
    int failures = 0;
    {
        std::array<unsigned, 9 * 5> source{};
        for (unsigned i = 0; i < source.size(); ++i) source[i] = 0xff000000u | (i * 0x010307u + 0x604030u);
        const auto source_before = source;
        Gdiplus::Bitmap image(9, 5, 9 * 4, PixelFormat32bppARGB, reinterpret_cast<BYTE*>(source.data()));
        xcgui::images::ImageDrawState state;
        state.center = 0; state.split_count = 3; state.split_index = 1;
        state.angle = angle;
        const auto draw = [&](int canvas_width) {
            return xcgui::images::DrawImageModes(reinterpret_cast<std::intptr_t>(dc),
                reinterpret_cast<std::intptr_t>(&image), false, state, 9, 5,
                8, 10, 30, 20, 8, 10, canvas_width, size, 0);
        };
        const auto clear = [&]() {
            GdiFlush();
            for (int i = 0; i < size * size; ++i) pixels[i] = background;
        };
        for (int dpi : {96, 144}) {
            SetMapMode(dc, MM_ANISOTROPIC);
            SetWindowExtEx(dc, 96, 96, nullptr); SetViewportExtEx(dc, dpi, dpi, nullptr);
            SetWindowOrgEx(dc, 3, 5, nullptr); SetViewportOrgEx(dc, 7, 9, nullptr);
            auto clip = CreateRectRgn(13, 15, 80, 80);
            auto hole = CreateRectRgn(16, 18, 18, 20);
            auto restored = CreateRectRgn(0, 0, 0, 0);
            CombineRgn(clip, clip, hole, RGN_DIFF);
            SelectClipRgn(dc, clip);
            // The system-only compatible canvas control includes both the
            // complex GDI+ clip and BitBlt back through the caller's clip. Its
            // first native use retains GDI objects on this Windows build.
            // Initialize once at the same ownership boundary before measuring
            // product calls; never retry a product call to choose its baseline.
            clear();
            const auto control_before = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
            const int saved = SaveDC(dc);
            SetMapMode(dc, MM_TEXT); SetWindowOrgEx(dc, 0, 0, nullptr); SetViewportOrgEx(dc, 0, 0, nullptr);
            const int cx = 5 * dpi / 96 + 7, cy = 5 * dpi / 96 + 9;
            auto control_dc = CreateCompatibleDC(dc);
            auto control_bitmap = CreateCompatibleBitmap(dc, size, size);
            auto control_previous = SelectObject(control_dc, control_bitmap);
            RECT bounds{}; GetClipBox(dc, &bounds);
            BitBlt(control_dc, bounds.left - cx, bounds.top - cy, bounds.right - bounds.left,
                bounds.bottom - bounds.top, dc, bounds.left, bounds.top, SRCCOPY);
            auto control_region = CreateRectRgn(0, 0, 0, 0);
            GetClipRgn(dc, control_region); OffsetRgn(control_region, -cx, -cy);
            {
                Gdiplus::Graphics graphics(control_dc);
                const auto first = graphics.SetClip(control_region, Gdiplus::CombineModeIntersect);
                const auto second = graphics.SetClip(Gdiplus::Rect(0, 0, 30 * dpi / 96, 20 * dpi / 96),
                    Gdiplus::CombineModeIntersect);
                const auto painted = graphics.DrawImage(&image, Gdiplus::RectF(0, 0, 3.0f * dpi / 96, 5.0f * dpi / 96),
                    3, 0, 3, 5, Gdiplus::UnitPixel);
                graphics.Flush(Gdiplus::FlushIntentionSync);
                failures += first != Gdiplus::Ok || second != Gdiplus::Ok || painted != Gdiplus::Ok;
            }
            BitBlt(dc, bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top,
                control_dc, bounds.left - cx, bounds.top - cy, SRCCOPY);
            DeleteObject(control_region);
            SelectObject(control_dc, control_previous); DeleteObject(control_bitmap); DeleteDC(control_dc);
            RestoreDC(dc, saved); GdiFlush();
            std::printf("GDI_CANVAS_SYSTEM_CONTROL|dpi=%d|before=%lu|after=%lu\n", dpi, control_before,
                GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS));
            clear(); GdiFlush();
            const auto baseline = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
            auto retained = CreateCompatibleBitmap(dc, 8, 8);
            GdiFlush();
            const bool leak_rejected = retained && GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) != baseline;
            if (retained) DeleteObject(retained);
            // INT_MAX exceeds the native bitmap limit: the real GdiCanvas
            // acquires its DC, then CreateCompatibleBitmap fails. No test hook
            // or substituted Win32 function is used in production.
            SetLastError(0);
            const auto rejected = draw(INT_MAX);
            const auto native_error = GetLastError();
            GdiFlush();
            int failed_changed = 0;
            for (int i = 0; i < size * size; ++i) failed_changed += pixels[i] != background;
            const bool failed_resources = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == baseline;
            const auto mapping_restored = [&]() {
                SIZE window{}, viewport{}; POINT wo{}, vo{};
                GetWindowExtEx(dc, &window); GetViewportExtEx(dc, &viewport);
                GetWindowOrgEx(dc, &wo); GetViewportOrgEx(dc, &vo);
                return GetMapMode(dc) == MM_ANISOTROPIC && window.cx == 96 && window.cy == 96 &&
                    viewport.cx == dpi && viewport.cy == dpi && wo.x == 3 && wo.y == 5 && vo.x == 7 && vo.y == 9;
            };
            const bool failed_mapping = mapping_restored();
            const bool failed_clip = GetClipRgn(dc, restored) == 1 && EqualRgn(clip, restored);
            const auto after_failure_clip = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
            const auto recovered = draw(size);
            GdiFlush();
            const auto after_recovered = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
            int outside = 0, inside = 0;
            for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x) {
                const bool changed = (pixels[y * size + x] & 0xffffff) != (background & 0xffffff);
                if (PtInRegion(clip, x, y)) inside += changed;
                else outside += changed;
            }
            const bool mapping = mapping_restored();
            const bool region = GetClipRgn(dc, restored) == 1 && EqualRgn(clip, restored);
            const bool resources = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == baseline;
            std::printf("GDI_CANVAS_COUNTS|dpi=%d|baseline=%lu|after_failure_clip=%lu|after_recovered=%lu|after_recovered_clip=%lu\n",
                dpi, baseline, after_failure_clip, after_recovered, GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS));
            const bool source_intact = source == source_before && image.GetWidth() == 9 && image.GetHeight() == 5;
            const bool passed = leak_rejected && rejected == E_OUTOFMEMORY && failed_changed == 0 && failed_resources &&
                failed_mapping && failed_clip && SUCCEEDED(recovered) && outside == 0 && inside > 0 &&
                mapping && region && resources && source_intact;
            std::printf("GDI_NATURAL_CANVAS|dpi=%d|failure=0x%08lx|last_error=%lu|failure_changed=%d|failure_resources=%d|failure_mapping=%d|failure_clip=%d|recovered=0x%08lx|outside_changed=%d|inside_changed=%d|mapping=%d|clip=%d|resources=%d|source=%d|leak_rejected=%d|pass=%d\n",
                dpi, rejected, native_error, failed_changed, failed_resources, failed_mapping, failed_clip,
                recovered, outside, inside, mapping, region, resources, source_intact, leak_rejected, passed);
            failures += !passed;
            SelectClipRgn(dc, nullptr);
            DeleteObject(restored); DeleteObject(hole); DeleteObject(clip);
        }
    }
    SelectObject(dc, previous); DeleteObject(surface); DeleteDC(dc);
    output.NotificationUnhook(notification);
    Gdiplus::GdiplusShutdown(token);
    return failures;
}

int CheckScrollBarClip(bool compatible) {
    Gdiplus::GdiplusStartupInput startup(nullptr, TRUE, FALSE);
    Gdiplus::GdiplusStartupOutput output{};
    ULONG_PTR token = 0, notification = 0;
    if (Gdiplus::GdiplusStartup(&token, &startup, &output) != Gdiplus::Ok) return 1;
    if (output.NotificationHook(&notification) != Gdiplus::Ok) { Gdiplus::GdiplusShutdown(token); return 1; }
    constexpr int size = 128;
    constexpr unsigned background = 0xff123456;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = size; info.bmiHeader.biHeight = -size;
    info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
    HDC dc = CreateCompatibleDC(nullptr);
    void* bits = nullptr;
    std::array<unsigned, size * size> storage{};
    HDC screen = GetDC(nullptr);
    HBITMAP bitmap = compatible ? CreateCompatibleBitmap(screen, size, size)
                               : CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, screen);
    if (compatible) bits = storage.data();
    if (!dc || !bitmap || !bits) {
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
        output.NotificationUnhook(notification);
        Gdiplus::GdiplusShutdown(token);
        return 1;
    }
    const auto previous = SelectObject(dc, bitmap);
    // Initialize native drawing/region caches before exact ownership counts.
    // This control uses no product code and is cleared before every case.
    auto system_region = CreateRectRgn(0, 0, 1, 1);
    DeleteObject(system_region);
    GdiFlush();
    const auto native_before = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    const RECT sample{0, 0, 2, 2};
    for (auto color : {RGB(230, 230, 230), RGB(190, 190, 190)}) {
        const auto brush = CreateSolidBrush(color);
        FillRect(dc, &sample, brush);
        DeleteObject(brush);
    }
    {
        Gdiplus::Graphics control(dc);
        Gdiplus::SolidBrush brush(Gdiplus::Color(0xffaaaaaa));
        const Gdiplus::PointF triangle[] = {{0, 0}, {2, 0}, {1, 2}};
        control.FillPolygon(&brush, triangle, 3);
        control.Flush(Gdiplus::FlushIntentionSync);
    }
    GdiFlush();
    std::printf("SCROLLBAR_NATIVE_CONTROL|surface=%s|before=%lu|after=%lu\n", compatible ? "ddb" : "dib",
                native_before, GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS));
    int failures = 0;
    auto* pixels = static_cast<unsigned*>(bits);
    const auto clear = [&]() {
        GdiFlush();
        for (int i = 0; i < size * size; ++i) pixels[i] = background;
        int rows = size;
        if (compatible) {
            SelectObject(dc, previous);
            rows = SetDIBits(dc, bitmap, 0, size, bits, &info, DIB_RGB_COLORS);
            SelectObject(dc, bitmap);
        }
        return rows == size;
    };
    const auto read = [&]() {
        GdiFlush();
        int rows = size;
        if (compatible) {
            SelectObject(dc, previous);
            rows = GetDIBits(dc, bitmap, 0, size, bits, &info, DIB_RGB_COLORS);
            SelectObject(dc, bitmap);
        }
        return rows == size;
    };
    for (int dpi : {96, 144}) for (bool parent_clip : {false, true}) {
        bool pixels_ok = clear();
        SetMapMode(dc, MM_ANISOTROPIC);
        SetWindowExtEx(dc, 96, 96, nullptr); SetViewportExtEx(dc, dpi, dpi, nullptr);
        // Nonzero origins also exercise DeviceDC's complete state restoration.
        const POINT window_origin{parent_clip ? 3L : 0L, parent_clip ? 5L : 0L};
        const POINT viewport_origin{parent_clip ? 7L : 0L, parent_clip ? 9L : 0L};
        SetWindowOrgEx(dc, window_origin.x, window_origin.y, nullptr);
        SetViewportOrgEx(dc, viewport_origin.x, viewport_origin.y, nullptr);
        // The short case is the real 48x8 ListView inner viewport [17,17,63,23).
        // The parent case clips through the upper arrow and removes its center.
        RECT visible{17, parent_clip ? 23L : 17L, 63, parent_clip ? 50L : 23L};
        RECT hole{56, 23, 58, 27};
        LPtoDP(dc, reinterpret_cast<POINT*>(&visible), 2);
        LPtoDP(dc, reinterpret_cast<POINT*>(&hole), 2);
        auto clip = CreateRectRgn(visible.left, visible.top, visible.right, visible.bottom);
        auto cutout = CreateRectRgn(hole.left, hole.top, hole.right, hole.bottom);
        auto restored = CreateRectRgn(0, 0, 0, 0);
        if (parent_clip) CombineRgn(clip, clip, cutout, RGN_DIFF);
        SelectClipRgn(dc, clip);
        const auto draw = [&]() { return xcgui::images::DrawVerticalScrollBar(
            reinterpret_cast<std::intptr_t>(dc), false, 51, 17, 12, parent_clip ? 53 : 6,
            13, parent_clip ? 20 : 0, size, size, 0); };
        GdiFlush();
        const auto resources = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        const auto result = draw();
        pixels_ok = read() && pixels_ok;
        const auto resources_after = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        const bool resources_restored = resources_after == resources;
        int outside = 0, inside = 0, arrow = 0;
        for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x) {
            const unsigned rgb = pixels[y * size + x] & 0xffffff;
            if (!PtInRegion(clip, x, y)) outside += rgb != (background & 0xffffff);
            else {
                inside += rgb != (background & 0xffffff);
                arrow += rgb == 0xaaaaaa;
            }
        }
        SIZE window{}, viewport{}; POINT wo{}, vo{};
        GetWindowExtEx(dc, &window); GetViewportExtEx(dc, &viewport);
        GetWindowOrgEx(dc, &wo); GetViewportOrgEx(dc, &vo);
        const bool mapping = GetMapMode(dc) == MM_ANISOTROPIC &&
            window.cx == 96 && window.cy == 96 && viewport.cx == dpi && viewport.cy == dpi &&
            wo.x == window_origin.x && wo.y == window_origin.y &&
            vo.x == viewport_origin.x && vo.y == viewport_origin.y;
        const bool region = GetClipRgn(dc, restored) == 1 && EqualRgn(clip, restored);
        // Positive control: draw the same production primitive without the
        // application region. Each actual arrow must cover pixels outside it;
        // otherwise a passing clipped case would not test truncated arrows.
        SelectClipRgn(dc, nullptr);
        pixels_ok = clear() && pixels_ok;
        const auto control = draw();
        pixels_ok = read() && pixels_ok;
        POINT centers[] = {{57, 23}, {57, parent_clip ? 64L : 17L}};
        LPtoDP(dc, centers, 2);
        int unclipped[2] = {};
        for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x) {
            if ((pixels[y * size + x] & 0xffffff) != 0xaaaaaa || PtInRegion(clip, x, y)) continue;
            for (int index = 0; index < 2; ++index)
                if (y >= centers[index].y - 3 && y <= centers[index].y + 3) ++unclipped[index];
        }
        const bool passed = SUCCEEDED(result) && SUCCEEDED(control) && pixels_ok &&
            outside == 0 && inside > 0 && arrow > 0 && mapping && region && resources_restored &&
            unclipped[0] > 0 && unclipped[1] > 0;
        std::printf("SCROLLBAR_CLIP|surface=%s|dpi=%d|case=%s|outside_changed=%d|inside_changed=%d|arrow_pixels=%d|mapping=%d|clip=%d|resources=%d|gdi_before=%lu|gdi_after=%lu|unclipped_up=%d|unclipped_down=%d|hr=0x%08lx|pass=%d\n",
                    compatible ? "ddb" : "dib", dpi, parent_clip ? "parent-complex" : "height8", outside, inside, arrow,
                    mapping, region, resources_restored, resources, resources_after, unclipped[0], unclipped[1], result, passed);
        failures += !passed;
        SelectClipRgn(dc, nullptr);
        DeleteObject(restored); DeleteObject(cutout); DeleteObject(clip);
    }
    SelectObject(dc, previous); DeleteObject(bitmap); DeleteDC(dc);
    output.NotificationUnhook(notification);
    Gdiplus::GdiplusShutdown(token);
    return failures;
}
} // namespace

int main() {
    // The Windows MUI loader owns a process-lifetime ETW registration. A
    // system-only FormatMessage control reproduces the same OPEN stack as the
    // late registration in a failing renderer cycle (see EVIDENCE-XIMAGE-RENDERER).
    // Establish that native resource-loader lifetime before renderer ownership
    // is measured. Every later handle, GDI and USER assertion remains exact.
    wchar_t system_message[512]{};
    DWORD before_message=0,after_message=0;
    if(!GetProcessHandleCount(GetCurrentProcess(),&before_message)) return 2;
    const DWORD message_length=FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,ERROR_INVALID_PARAMETER,0,system_message,512,nullptr);
    if(!message_length || !GetProcessHandleCount(GetCurrentProcess(),&after_message)) return 2;
    std::printf("MUI_RESOURCE_SYSTEM_CONTROL|characters=%lu|handles_before=%lu|handles_after=%lu\n",
                message_length,before_message,after_message);
    using Microsoft::WRL::ComPtr;
    if (FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 2;
    int failures=CheckScrollBarClip(false);
    failures+=CheckScrollBarClip(true);
    failures+=CheckGdiNaturalCanvas(0.0f);
    failures+=CheckGdiNaturalCanvas(22.5f);
    const auto check=[&](bool value,const char* name) { if(!value) {++failures;std::printf("FAIL|%s\n",name);} };
    {
        ComPtr<ID2D1Factory> factory;
        ComPtr<IWICImagingFactory> wic;
        ComPtr<IWICBitmap> image;
        if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf())) ||
            FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(wic.GetAddressOf())))) return 3;
        std::array<unsigned,16> data{}; data.fill(0xff123456);
        if (FAILED(wic->CreateBitmapFromMemory(4,4,GUID_WICPixelFormat32bppPBGRA,16,64,
            reinterpret_cast<BYTE*>(data.data()),image.GetAddressOf()))) return 4;
        BITMAPINFO info{}; info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth=32; info.bmiHeader.biHeight=-32;
        info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
        // Windows caches the first freed region slot. A pure system
        // CreateRectRgn/DeleteObject control retains it even without a DC or
        // renderer. Initialize that cache before measuring caller ownership;
        // all cleanup assertions below still require exact zero growth.
        auto system_region=CreateRectRgn(0,0,1,1);
        if(!system_region || !DeleteObject(system_region)) return 6;
        GdiFlush();
        const DWORD caller_baseline=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        HDC dc=CreateCompatibleDC(nullptr); void* bits=nullptr;
        HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if(!dc||!bitmap||!bits) return 5;
        HGDIOBJ old=SelectObject(dc,bitmap);
        const auto draw=[&](int width,int height) {return xcgui::images::DrawNaturalImage(
            reinterpret_cast<std::intptr_t>(dc),reinterpret_cast<std::intptr_t>(image.Get()),true,
            4,4,4,4,width,height,reinterpret_cast<std::intptr_t>(factory.Get()));};
        // Exercise both owned C++ allocations. A failure must return to the
        // PaintPicture caller so its enclosing clip can be restored.
        for (float angle : {0.0f, 22.5f}) for (int mode = 0; mode <= 5; ++mode) for (int allocation = 0; allocation < 2; ++allocation) {
            xcgui::images::ReleaseNaturalRenderer();
            SetMapMode(dc, MM_ANISOTROPIC);
            SetWindowExtEx(dc, 96, 96, nullptr);
            SetViewportExtEx(dc, 144, 144, nullptr);
            RECT before{}, after{};
            GetClipBox(dc, &before);
            const int saved = SaveDC(dc);
            IntersectClipRect(dc, 2, 2, 8, 8);
            bool escaped = false;
            long failure = S_OK;
            allocations_before_failure = allocation;
            try {
                xcgui::images::ImageDrawState state;
                state.type = mode;
                state.angle = angle;
                state.left = state.top = state.right = state.bottom = 1;
                failure = xcgui::images::DrawImageModes(reinterpret_cast<std::intptr_t>(dc),
                    reinterpret_cast<std::intptr_t>(image.Get()), true, state, 4, 4,
                    4, 4, 12, 12, 0, 0, 32, 32, reinterpret_cast<std::intptr_t>(factory.Get()));
                RestoreDC(dc, saved);
            } catch (const std::bad_alloc&) {
                escaped = true;
            }
            allocations_before_failure = -1;
            GetClipBox(dc, &after);
            check(!escaped, "allocation failure returns HRESULT");
            check(failure == E_OUTOFMEMORY, "allocation failure is E_OUTOFMEMORY");
            check(EqualRect(&before, &after) != FALSE, "allocation failure preserves caller clip");
            check(GetMapMode(dc) == MM_ANISOTROPIC, "allocation failure preserves mapping");
            if (escaped) RestoreDC(dc, saved);
        }
        xcgui::images::ReleaseNaturalRenderer();
        SetMapMode(dc, MM_TEXT);
        // A real failed native surface creation must clean up and remain
        // recoverable; no mocked D3D calls or product-only fault switches.
        const DWORD baseline=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        const auto failed=draw(0,0);
        check(FAILED(failed),"surface creation rejected");
        check(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==baseline,"failed surface GDI cleanup");
        // A small valid DIB with an over-limit width reaches the real D3D11
        // texture failure after GDI resources have already been acquired.
        const auto failed_texture=draw(D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION+1,1);
        check(FAILED(failed_texture),"hardware texture dimension rejected");
        check(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==baseline,"failed texture GDI cleanup");
        SetMapMode(dc,MM_ANISOTROPIC);SetWindowExtEx(dc,96,96,nullptr);SetViewportExtEx(dc,144,144,nullptr);
        auto clip=CreateRectRgn(5,5,12,12);SelectClipRgn(dc,clip);DeleteObject(clip);
        const DWORD clipped_resources=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        const auto valid=draw(32,32);
        check(SUCCEEDED(valid),"draw recovered");
        GdiFlush();
        check(static_cast<unsigned*>(bits)[7*32+7]==0xff123456,"hardware pixel output");
        check(GetMapMode(dc)==MM_ANISOTROPIC,"mapping restored");
        SIZE viewport{};GetViewportExtEx(dc,&viewport);
        check(viewport.cx==144&&viewport.cy==144,"viewport restored");
        auto actual=CreateRectRgn(0,0,0,0);
        check(GetClipRgn(dc,actual)==1,"clip restored");
        RECT bounds{};GetRgnBox(actual,&bounds);DeleteObject(actual);
        check(bounds.left==5&&bounds.top==5&&bounds.right==12&&bounds.bottom==12,"clip region unchanged");
        xcgui::images::ReleaseNaturalRenderer();
        std::printf("gdi_resources baseline=%lu clipped=%lu released=%lu\n",baseline,clipped_resources,
                    GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS));
        check(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==clipped_resources,"renderer GDI cleanup preserves caller clip");
        // Process handle counts include native driver initialization retained
        // beyond GPU completion. Compare complete renderer ownership cycles
        // with the first released renderer, keeping the caller DC/image alive.
        GdiFlush();
        const DWORD released_gdi=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        const DWORD released_user=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS);
        DWORD released_handles=0;
        check(GetProcessHandleCount(GetCurrentProcess(),&released_handles)!=FALSE,"released renderer handle count");
        std::printf("NATIVE_RENDERER_RELEASE_BASELINE|gdi=%lu|user=%lu|handles=%lu\n",
                    released_gdi,released_user,released_handles);
        for(int cycle=1;cycle<=2;++cycle) {
            bool painted=true;
            for(int i=0;i<128;++i) painted=SUCCEEDED(draw(32,32))&&painted;
            GdiFlush();
            check(painted,"renderer lifecycle 128 paints succeeded");
            check(static_cast<unsigned*>(bits)[7*32+7]==0xff123456,"renderer lifecycle pixel output");
            DWORD active_handles=0;
            check(GetProcessHandleCount(GetCurrentProcess(),&active_handles)!=FALSE,"active renderer handle count");
            xcgui::images::ReleaseNaturalRenderer();
            GdiFlush();
            const DWORD after_gdi=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
            const DWORD after_user=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS);
            DWORD after_handles=0;
            check(GetProcessHandleCount(GetCurrentProcess(),&after_handles)!=FALSE,"renderer lifecycle handle count");
            std::printf("NATIVE_RENDERER_RELEASE|cycle=%d|paints=128|active_handles=%lu|gdi=%lu|user=%lu|handles=%lu\n",
                        cycle,active_handles,after_gdi,after_user,after_handles);
            check(after_gdi==released_gdi&&after_user==released_user&&after_handles==released_handles,
                  "renderer lifecycle resources recovered exactly");
        }
        SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);
        GdiFlush();
        std::printf("caller_resources before=%lu after_delete_flush=%lu\n",caller_baseline,GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS));
        check(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==caller_baseline,"caller DC and clip cleanup restore baseline");
        std::printf("native_failure_hresult=0x%08lx texture_failure_hresult=0x%08lx recovered_hresult=0x%08lx failures=%d\n",
                    failed,failed_texture,valid,failures);
    }
    std::printf("after_native_release=%lu\n",GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS));
    CoUninitialize();
    return failures ? 1 : 0;
}
