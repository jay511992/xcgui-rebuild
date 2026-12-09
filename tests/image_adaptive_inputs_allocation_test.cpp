// Sweep the real loaders' C++ allocations; production has no testing hooks.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "oracle_support.h"
#include "image_native_test.h"
#include "../src/object_model.h"
#include "../src/images/natural_renderer.h"
#include <objidl.h>
#include <gdiplus.h>
#include <cstdlib>
#include <new>

using test_support::require;
namespace {
int allocation_countdown = -1;
bool injected = false;
struct Counts {
    int objects;
    DWORD handles, gdi, user;
    bool operator==(const Counts& other) const {
        return objects == other.objects && handles == other.handles && gdi == other.gdi && user == other.user;
    }
};
Counts counts() {
    GdiFlush(); DWORD handles = 0;
    require(GetProcessHandleCount(GetCurrentProcess(), &handles) != FALSE, "sample handles");
    return {XC_GetHandleCount(), handles, GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS),
            GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS)};
}
}
void* operator new(std::size_t size) {
    if (allocation_countdown == 0) {
        allocation_countdown = -1; injected = true; throw std::bad_alloc();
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
std::uint32_t RegisterObject(ObjectHeader* object) { return RegisterObjectActual(object); }
}
int main() {
    try {
        require(test_support::absent(L"XCGUI.dll"), "independent failure subject");
        const auto resource = FindResourceW(nullptr, MAKEINTRESOURCEW(101), L"PNG");
        require(resource != nullptr, "real encoded PNG resource");
        const auto encoded = LockResource(LoadResource(nullptr, resource));
        const auto size = static_cast<int>(SizeofResource(nullptr, resource));
        const Gdiplus::GdiplusStartupInput input(nullptr, TRUE, FALSE);
        Gdiplus::GdiplusStartupOutput output{}; ULONG_PTR token = 0, notification = 0;
        require(Gdiplus::GdiplusStartup(&token, &input, &output) == Gdiplus::Ok, "fixture startup");
        require(output.NotificationHook(&notification) == Gdiplus::Ok, "synchronous native notifications");
        unsigned faults = 0;
        for (bool d2d : {false, true}) {
            require(XInitXCGUI(d2d) != FALSE, "real backend");
            for (bool from_resource : {false, true}) {
                const auto load = [&]() {
                    return from_resource ? XImage_LoadResAdaptive(101, L"PNG", -1, 0, 7, 3, nullptr) :
                        XImage_LoadMemoryAdaptive(encoded, size, -1, 0, 7, 3);
                };
                auto warm = load(); require(warm != nullptr, "warm codec");
                const auto expected = ReadImagePixels(XImage_GetGdiplusBitmap(warm), XImage_GetWicBitMap(warm)).pixels;
                XImage_Destroy(warm); const auto baseline = counts();
                const char corrupt[] = "not an image";
                for (int attempt = 0; attempt < 128; ++attempt) {
                    const auto rejected = from_resource ? XImage_LoadResAdaptive(106, L"PNG", -1, 0, 7, 3, nullptr) :
                        XImage_LoadMemoryAdaptive(corrupt, static_cast<int>(sizeof(corrupt)), -1, 0, 7, 3);
                    require(rejected == nullptr, "real corrupt encoding returns NULL");
                    require(counts() == baseline, "each decode failure restores registry/native counts exactly");
                }
                std::printf("DECODE|backend=%s|input=%s|failures=128|counts-restored=1\n",
                            d2d ? "wic" : "gdi", from_resource ? "resource" : "memory");
                bool reached_success = false;
                unsigned path_faults = 0;
                for (int nth = 0; nth < 64; ++nth) {
                    injected = false; allocation_countdown = nth;
                    HIMAGE image = nullptr;
                    try { image = load(); }
                    catch (...) { allocation_countdown = -1; throw; }
                    allocation_countdown = -1;
                    if (injected) {
                        ++faults; ++path_faults;
                        require(image == nullptr, "allocation failure returns NULL");
                    } else {
                        require(image != nullptr, "load succeeds after the last allocation");
                        const auto state = xcgui::images::GetImageDrawState(reinterpret_cast<std::intptr_t>(image));
                        require(state.type == 2 && state.center == TRUE && state.left == -1 && state.top == 0 &&
                                state.right == 7 && state.bottom == 3, "all signed margins retained after recovery");
                        require(XImage_GetRefCount(image) == 0 && XImgSrc_GetRefCount(XImage_GetImageSrc(image)) == 1,
                                "frame and source ownership after recovery");
                        require(ReadImagePixels(XImage_GetGdiplusBitmap(image), XImage_GetWicBitMap(image)).pixels == expected,
                                "real native pixels after recovery");
                        XImage_Destroy(image); reached_success = true;
                    }
                    require(counts() == baseline, "every allocation failure and success restores registry/native counts");
                    if (reached_success) break;
                }
                require(reached_success && path_faults > 0, "complete allocation sweep for each new API");
                std::printf("ALLOC|backend=%s|input=%s|failures=%u\n", d2d ? "wic" : "gdi",
                            from_resource ? "resource" : "memory", path_faults);
            }
            XExitXCGUI();
        }
        output.NotificationUnhook(notification); Gdiplus::GdiplusShutdown(token);
        std::printf("RESULT=PASS checks=%d failures=0 allocations=%u\n", test_support::checks, faults);
        return 0;
    } catch (const std::exception& error) {
        allocation_countdown = -1;
        std::fprintf(stderr, "FAIL adaptive input allocations: %s\n", error.what()); return 1;
    }
}
