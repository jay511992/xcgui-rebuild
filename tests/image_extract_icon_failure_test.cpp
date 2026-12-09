// Real source/frame/native code; only C++ allocation and registry publication fail.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "oracle_support.h"
#include "image_native_test.h"
#include "../src/object_model.h"
#include <shellapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstdlib>
#include <new>

using test_support::require;
namespace {
int allocation_countdown = -1;
bool allocation_injected = false;
xcgui::Kind failing_kind = xcgui::Kind::none;
bool throw_publication = false, publication_injected = false;

struct Counts {
    int objects;
    DWORD handles, gdi, user;
    bool operator==(const Counts& other) const {
        return objects == other.objects && handles == other.handles && gdi == other.gdi && user == other.user;
    }
};
Counts counts() {
    require(GdiFlush() != FALSE, "flush native work before resource sample");
    DWORD handles = 0;
    require(GetProcessHandleCount(GetCurrentProcess(), &handles) != FALSE, "sample process handles");
    return {XC_GetHandleCount(), handles, GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS),
            GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS)};
}
void destroy(HIMAGE value, bool frame) {
    if (frame) XImage_Destroy(value); else XImgSrc_Destroy(value);
}
ImagePixels pixels(HIMAGE value, bool frame) {
    const auto source = frame ? XImage_GetImageSrc(value) : value;
    return ReadImagePixels(XImgSrc_GetGdiplusBitmap(source), XImgSrc_GetWicBitMap(source));
}
void verify(HIMAGE value, bool frame, const ImagePixels& expected) {
    require(value != nullptr, "successful recovery");
    const auto source = frame ? XImage_GetImageSrc(value) : value;
    require(XImgSrc_GetRefCount(source) == (frame ? 1 : 0), "source ownership after recovery");
    if (frame) {
        require(XImage_GetRefCount(value) == 0 && XImage_GetDrawType(value) == 0 && XImage_IsCenter(value),
                "frame refs and default draw state after recovery");
    }
    const auto actual = pixels(value, frame);
    require(actual.width == expected.width && actual.height == expected.height &&
            actual.premultiplied == expected.premultiplied && actual.pixels == expected.pixels,
            "complete native pixels after failure recovery");
}
}
void* operator new(std::size_t size) {
    if (allocation_countdown == 0) {
        allocation_countdown = -1; allocation_injected = true; throw std::bad_alloc();
    }
    if (allocation_countdown > 0) --allocation_countdown;
    if (auto* value = std::malloc(size ? size : 1)) return value;
    throw std::bad_alloc();
}
void operator delete(void* value) noexcept { std::free(value); }
void operator delete(void* value, std::size_t) noexcept { std::free(value); }
void* operator new[](std::size_t size) { return ::operator new(size); }
void operator delete[](void* value) noexcept { ::operator delete(value); }
void operator delete[](void* value, std::size_t) noexcept { ::operator delete(value); }
namespace xcgui {
std::uint32_t RegisterObjectActual(ObjectHeader* object);
std::uint32_t RegisterObject(ObjectHeader* object) {
    if (object && object->kind == failing_kind) {
        failing_kind = Kind::none; publication_injected = true;
        if (throw_publication) throw std::bad_alloc();
        return 0;
    }
    return RegisterObjectActual(object);
}
}
int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 2;
    try {
        require(test_support::absent(L"XCGUI.dll"), "independent failure subject");
        const auto path = std::filesystem::absolute(argv[1]);
        const auto missing = path.parent_path() / L"missing-icon-file.ico";
        const auto invalid = path.parent_path() / L"invalid.ico";
        const auto text = path.parent_path() / L"not-an-icon.txt";
        require(std::filesystem::is_regular_file(path) && !std::filesystem::exists(missing), "controlled fixture paths");
        const Gdiplus::GdiplusStartupInput input(nullptr, TRUE, FALSE);
        Gdiplus::GdiplusStartupOutput output{}; ULONG_PTR token = 0, notification = 0;
        require(Gdiplus::GdiplusStartup(&token, &input, &output) == Gdiplus::Ok, "fixture startup");
        require(output.NotificationHook(&notification) == Gdiplus::Ok, "synchronous native notifications");
        unsigned allocations = 0, publications = 0, rejected_inputs = 0;
        for (bool wic : {false, true}) {
            require(XInitXCGUI(wic) != FALSE && (XC_IsEnableD2D() != FALSE) == wic, "actual backend");
            const int empty_registry = XC_GetHandleCount();
            HICON caller_icon = ExtractIconW(nullptr, path.c_str(), 0);
            require(reinterpret_cast<std::uintptr_t>(caller_icon) > 1, "real caller-owned icon");
            HIMAGE caller_source = XImgSrc_LoadFromHICON(caller_icon);
            require(caller_source != nullptr, "existing borrowed HICON route");
            const auto caller_pixels = pixels(caller_source, false);
            for (bool frame : {false, true}) {
                const auto load = [&](const wchar_t* name) {
                    return frame ? XImage_LoadFromExtractIcon(name) : XImgSrc_LoadFromExtractIcon(name);
                };
                auto warm = load(path.c_str());
                verify(warm, frame, caller_pixels);
                destroy(warm, frame);
                // Warm rejection paths before measuring the shell's lazy native caches.
                const wchar_t* rejected[] = {nullptr, L"", missing.c_str(), invalid.c_str(), text.c_str()};
                for (const auto name : rejected) require(load(name) == nullptr, "invalid path rejects before measurement");
                const auto baseline = counts();
                for (const auto name : rejected) {
                    for (int repeat = 0; repeat < 32; ++repeat) {
                        require(load(name) == nullptr, "invalid path returns NULL");
                        ++rejected_inputs;
                    }
                    require(counts() == baseline, "invalid path restores all native and registry counts");
                }
                unsigned path_allocations = 0;
                bool reached_success = false;
                for (int nth = 0; nth < 64; ++nth) {
                    allocation_injected = false; allocation_countdown = nth;
                    HIMAGE value = load(path.c_str());
                    allocation_countdown = -1;
                    if (allocation_injected) {
                        require(value == nullptr, "allocation failure returns NULL");
                        ++allocations; ++path_allocations;
                    } else {
                        verify(value, frame, caller_pixels); destroy(value, frame); reached_success = true;
                    }
                    require(counts() == baseline, "each allocation failure/success reclaims temporary HICON and native storage");
                    if (reached_success) break;
                }
                require(reached_success && path_allocations > 0, "complete per-loader allocation sweep");
                for (auto kind : {xcgui::Kind::image_source, xcgui::Kind::image_frame}) {
                    if (!frame && kind == xcgui::Kind::image_frame) continue;
                    for (bool throws : {false, true}) {
                        for (int repeat = 0; repeat < 32; ++repeat) {
                            failing_kind = kind; throw_publication = throws; publication_injected = false;
                            require(load(path.c_str()) == nullptr && publication_injected,
                                    "source/frame publication failure returns NULL");
                            ++publications;
                        }
                        require(counts() == baseline, "publication faults reclaim temporary HICON and native storage");
                        auto recovered = load(path.c_str()); verify(recovered, frame, caller_pixels); destroy(recovered, frame);
                        require(counts() == baseline, "publication recovery restores resources");
                    }
                }
                require(XImgSrc_GetRefCount(caller_source) == 0 && pixels(caller_source, false).pixels == caller_pixels.pixels,
                        "failures preserve existing caller source");
                ICONINFO query{};
                require(GetIconInfo(caller_icon, &query) != FALSE, "failures preserve caller icon");
                if (query.hbmColor) require(DeleteObject(query.hbmColor) != FALSE, "free queried color bitmap");
                if (query.hbmMask) require(DeleteObject(query.hbmMask) != FALSE, "free queried mask bitmap");
                require(counts() == baseline, "caller icon query cleans up");
                std::printf("PATH|backend=%s|entry=%s|allocations=%u|resource-restored=1|objects=%d|handles=%lu|gdi=%lu|user=%lu\n",
                            wic ? "wic" : "gdi", frame ? "frame" : "source", path_allocations,
                            baseline.objects, baseline.handles, baseline.gdi, baseline.user);
            }
            XImgSrc_Destroy(caller_source);
            require(DestroyIcon(caller_icon) != FALSE, "caller frees its own icon");
            require(XC_GetHandleCount() == empty_registry, "all test images released");
            const auto stable = counts();
            HICON retained = ExtractIconW(nullptr, path.c_str(), 0);
            require(reinterpret_cast<std::uintptr_t>(retained) > 1, "count positive control icon");
            require(!(counts() == stable), "exact resource predicate detects retained HICON");
            require(DestroyIcon(retained) != FALSE, "free count control icon");
            require(counts() == stable, "count control returns to exact baseline");
            XExitXCGUI();
        }
        output.NotificationUnhook(notification); Gdiplus::GdiplusShutdown(token);
        // A stopped real backend makes FromIcon fail after successful extraction:
        // GDI+ is unstarted, or WIC has no factory. This is a cleanup fault probe,
        // not an oracle claim that loading after XExitXCGUI is public supported use.
        unsigned native_failures = 0;
        for (bool wic : {false, true}) {
            require(XInitXCGUI(wic) != FALSE && (XC_IsEnableD2D() != FALSE) == wic, "select fault backend");
            XExitXCGUI();
            require(!XC_IsInit() && !XC_GetWicFactory(), "native backend unavailable for failure probe");
            HICON valid = ExtractIconW(nullptr, path.c_str(), 0);
            require(reinterpret_cast<std::uintptr_t>(valid) > 1, "extraction succeeds without native converter");
            require(DestroyIcon(valid) != FALSE, "release native-failure control icon");
            for (bool frame : {false, true}) {
                const auto load = [&] { return frame ? XImage_LoadFromExtractIcon(path.c_str()) : XImgSrc_LoadFromExtractIcon(path.c_str()); };
                require(load() == nullptr, "native conversion failure warmup");
                const auto baseline = counts();
                for (int repeat = 0; repeat < 32; ++repeat) {
                    require(load() == nullptr, "native conversion failure returns NULL"); ++native_failures;
                }
                require(counts() == baseline, "native failure reclaims extracted HICON and unpublished native storage");
                std::printf("NATIVE_FAILURE|backend=%s|entry=%s|repeats=32|objects=%d|handles=%lu|gdi=%lu|user=%lu\n",
                    wic ? "wic" : "gdi", frame ? "frame" : "source",
                    baseline.objects, baseline.handles, baseline.gdi, baseline.user);
            }
        }
        std::printf("RESULT=PASS checks=%d failures=0 allocations=%u publications=%u rejected-inputs=%u native-failures=%u\n",
                    test_support::checks, allocations, publications, rejected_inputs, native_failures);
        return 0;
    } catch (const std::exception& error) {
        allocation_countdown = -1;
        std::fprintf(stderr, "FAIL extract icon cleanup: %s\n", error.what()); return 1;
    }
}
