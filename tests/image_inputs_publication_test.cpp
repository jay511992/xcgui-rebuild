// Actual product registry + source/frame/native code. Only publication is fault-injected.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "oracle_support.h"
#include "../src/object_model.h"
#include "../src/images/natural_renderer.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstdio>
#include <new>

using test_support::require;
namespace {
xcgui::Kind failing_kind = xcgui::Kind::none;
bool throw_failure = false;
bool injected = false;

struct ResourceCounts {
    DWORD process_handles = 0;
    DWORD gdi_objects = 0;
    DWORD user_objects = 0;

    bool operator==(const ResourceCounts& other) const {
        return process_handles == other.process_handles &&
            gdi_objects == other.gdi_objects && user_objects == other.user_objects;
    }
};

ResourceCounts sample_resources() {
    ResourceCounts counts{};
    require(GdiFlush() != FALSE, "flush pending GDI operations before resource sample");
    require(GetProcessHandleCount(GetCurrentProcess(), &counts.process_handles) != FALSE,
            "sample process handles");
    counts.gdi_objects = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    counts.user_objects = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    return counts;
}

bool resources_restored(const ResourceCounts& before, const ResourceCounts& after) {
    return after == before;
}

const char* fault_stage(xcgui::Kind kind, bool throws) {
    if (kind == xcgui::Kind::image_source)
        return throws ? "source-register-throw" : "source-register-null";
    return throws ? "frame-register-throw" : "frame-register-null";
}

void report_resource_delta(bool d2d, bool frame, int input, xcgui::Kind kind,
                           bool throws, const ResourceCounts& before,
                           const ResourceCounts& after, int object_count, int baseline) {
    std::fprintf(stderr,
        "RESOURCE_DELTA d2d=%d frame=%d input=%d stage=%s faults=32 objects=%d->%d "
        "process_handles=%lu->%lu gdi=%lu->%lu user=%lu->%lu\n",
        d2d, frame, input, fault_stage(kind, throws), baseline, object_count,
        before.process_handles, after.process_handles, before.gdi_objects, after.gdi_objects,
        before.user_objects, after.user_objects);
    std::fflush(stderr);
}
}
namespace xcgui {
std::uint32_t RegisterObjectActual(ObjectHeader* object);
std::uint32_t RegisterObject(ObjectHeader* object) {
    if (object && object->kind == failing_kind) {
        failing_kind = Kind::none; injected = true;
        if (throw_failure) throw std::bad_alloc();
        return 0;
    }
    return RegisterObjectActual(object);
}
}
int main() {
    try {
        bool resource_mismatch = false;
        unsigned fault_count = 0;
        const HRSRC resource = FindResourceW(nullptr, MAKEINTRESOURCEW(101), L"PNG");
        require(resource != nullptr, "PNG test resource");
        const void* encoded = LockResource(LoadResource(nullptr, resource));
        const int size = static_cast<int>(SizeofResource(nullptr, resource));
        const DWORD pixels[] = {0xff123456, 0x8000ff00, 0xff112233, 0xff445566};
        HBITMAP bitmap = CreateBitmap(2, 2, 1, 32, pixels);
        const BYTE maskbits[4]{};
        HBITMAP mask = CreateBitmap(2, 2, 1, 1, maskbits);
        require(bitmap && mask, "real native fixture handles");
        ICONINFO info{}; info.fIcon = TRUE; info.hbmColor = bitmap; info.hbmMask = mask;
        HICON icon = CreateIconIndirect(&info); require(icon != nullptr, "real icon");
        // The default GDI+ notification worker can acquire and release a
        // palette/window DC after Startup returns. Synchronize it on an
        // independent token before measuring resource stability around the
        // library's own Init/Exit and publication-failure paths.
        const Gdiplus::GdiplusStartupInput notification_input(nullptr, TRUE, FALSE);
        Gdiplus::GdiplusStartupOutput notification_output{};
        ULONG_PTR notification_startup_token = 0, notification_token = 0;
        require(Gdiplus::GdiplusStartup(&notification_startup_token, &notification_input,
                    &notification_output) == Gdiplus::Ok,
                "start fixture GDI+ with synchronous notifications");
        require(notification_output.NotificationHook(&notification_token) == Gdiplus::Ok,
                "complete fixture GDI+ notification initialization");
        for (bool d2d : {false, true}) {
            require(XInitXCGUI(d2d) != FALSE && (XC_IsEnableD2D() != FALSE) == d2d, "actual backend");
            const int baseline = XC_GetHandleCount();
            for (bool frame : {false, true}) for (int input = 0; input < 6; ++input) {
                if (!frame && input >= 4) continue;
                auto load = [&]() -> HIMAGE {
                    switch (input) {
                    case 0: return frame ? XImage_LoadMemory(encoded, size) : XImgSrc_LoadMemory(encoded, size);
                    case 1: return frame ? XImage_LoadRes(101, L"PNG", nullptr) : XImgSrc_LoadRes(101, L"PNG", nullptr);
                    case 2: return frame ? XImage_LoadFromHBITMAP(bitmap) : XImgSrc_LoadFromHBITMAP(bitmap);
                    case 3: return frame ? XImage_LoadFromHICON(icon) : XImgSrc_LoadFromHICON(icon);
                    case 4: return XImage_LoadMemoryAdaptive(encoded, size, -1, 2, 7, 0);
                    default: return XImage_LoadResAdaptive(101, L"PNG", -1, 2, 7, 0, nullptr);
                    }
                };
                // Warm actual codec and handle paths before measuring repeated failures.
                HIMAGE warm = load(); require(warm != nullptr, "successful input before failure");
                if (frame) XImage_Destroy(warm); else XImgSrc_Destroy(warm);
                for (auto kind : {xcgui::Kind::image_source, xcgui::Kind::image_frame}) {
                    if (!frame && kind == xcgui::Kind::image_frame) continue;
                    for (bool throws : {false, true}) {
                        const ResourceCounts before = sample_resources();
                        for (int repeat = 0; repeat < 32; ++repeat) {
                            failing_kind = kind; throw_failure = throws; injected = false;
                            const HIMAGE failed = load();
                            const int object_count = XC_GetHandleCount();
                            require(failed == nullptr && injected, "publication failure returns NULL");
                            ++fault_count;
                            require(object_count == baseline, "source/frame registry rollback");
                        }
                        const ResourceCounts after = sample_resources();
                        const int object_count = XC_GetHandleCount();
                        if (!resources_restored(before, after) || object_count != baseline) {
                            resource_mismatch = true;
                            report_resource_delta(d2d, frame, input, kind, throws,
                                                  before, after, object_count, baseline);
                        }
                    }
                }
                HIMAGE good = load(); require(good != nullptr, "successful recovery after faults");
                HIMAGE source = frame ? XImage_GetImageSrc(good) : good;
                require(XImgSrc_GetWidth(source) == (input < 2 || input >= 4 ? 3 : 2) && XImgSrc_GetRefCount(source) == (frame ? 1 : 0), "recovery pixels and refs");
                require((XImgSrc_GetFile(source) != nullptr) == (input < 2 || input >= 4), "recovery source provenance");
                if (input >= 4) {
                    const auto draw = xcgui::images::GetImageDrawState(reinterpret_cast<std::intptr_t>(good));
                    require(draw.type == 2 && draw.center == TRUE && draw.left == -1 && draw.top == 2 &&
                            draw.right == 7 && draw.bottom == 0, "adaptive loader recovery preserves all signed margins");
                }
                if (frame) XImage_Destroy(good); else XImgSrc_Destroy(good);
                require(XC_GetHandleCount() == baseline, "recovery cleanup");
            }
            XExitXCGUI();
        }
        // Verify the exact same counter predicate detects both live native
        // resources and a drop from the baseline; no tolerance is permitted.
        const auto stable_resources = sample_resources();
        auto* unexpected_dc = CreateCompatibleDC(nullptr);
        require(unexpected_dc != nullptr, "real count-positive control DC");
        const auto extra_resource = sample_resources();
        require(!resources_restored(stable_resources, extra_resource), "count predicate catches a leaked native resource");
        require(DeleteDC(unexpected_dc) != FALSE, "delete count control DC");
        const auto restored_resources = sample_resources();
        require(resources_restored(stable_resources, restored_resources), "control DC native resources restored");
        require(!resources_restored(extra_resource, restored_resources), "count predicate catches a negative count difference");
        notification_output.NotificationUnhook(notification_token);
        Gdiplus::GdiplusShutdown(notification_startup_token);
        require(!resource_mismatch, "every failed publication restores native resources exactly");
        BITMAP query{}; ICONINFO icon_query{};
        require(GetObjectW(bitmap, sizeof(query), &query) != 0 && GetIconInfo(icon, &icon_query), "faults never consume caller handles");
        if (icon_query.hbmColor) DeleteObject(icon_query.hbmColor);
        if (icon_query.hbmMask) DeleteObject(icon_query.hbmMask);
        require(DestroyIcon(icon) && DeleteObject(bitmap) && DeleteObject(mask), "caller cleanup");
        require(test_support::absent(L"XCGUI.dll"), "independent failure subject");
        std::printf("RESULT=PASS checks=%d failures=0 injections=%u\n", test_support::checks, fault_count); return 0;
    } catch (const std::exception& error) { std::fprintf(stderr, "FAIL inputs publication: %s\n", error.what()); return 1; }
}
