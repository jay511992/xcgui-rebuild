// Actual product code with the existing registry link seam. No product-only
// test switches: callback, codec failure and file locks use real local inputs.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "oracle_support.h"
#include "image_file_inputs_native.h"
#include "../src/object_model.h"
#include <cstdio>
#include <new>
#include <objidl.h>
#include <gdiplus.h>
#include <cstdlib>

using test_support::require;
namespace fs = std::filesystem;
namespace {
xcgui::Kind failing_kind = xcgui::Kind::none;
bool should_throw = false, injected = false;
int allocation_countdown = -1;
bool allocation_injected = false;
unsigned callback_count = 0;
BOOL CALLBACK reject(const wchar_t*) { ++callback_count; return FALSE; }
BOOL CALLBACK allow(const wchar_t*) { ++callback_count; return TRUE; }
struct Counts {
    DWORD handles, gdi, user;
    bool operator==(const Counts& other) const { return handles == other.handles && gdi == other.gdi && user == other.user; }
};
Counts counts() {
    GdiFlush();
    Counts value{}; require(GetProcessHandleCount(GetCurrentProcess(), &value.handles) != FALSE, "process handle count");
    value.gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS); value.user = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    return value;
}
HIMAGE load(int loader, const wchar_t* file) {
    if (loader == 0) return XImgSrc_LoadFile(file);
    if (loader == 1) return XImgSrc_LoadFileRect(file, 2, 1, 7, 5);
    if (loader == 2) return XImage_LoadFileAdaptive(file, 2, 1, 3, 2);
    return XImage_LoadFileRect(file, 2, 1, 7, 5);
}
void destroy(int loader, HIMAGE image) { if (loader < 2) XImgSrc_Destroy(image); else XImage_Destroy(image); }
void exclusive(const fs::path& path) {
    const auto file = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    require(file != INVALID_HANDLE_VALUE, "failed call released all file handles"); require(CloseHandle(file) != FALSE, "close exclusive file proof");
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
        failing_kind = Kind::none; injected = true;
        if (should_throw) throw std::bad_alloc();
        return 0;
    }
    return RegisterObjectActual(object);
}
}
int wmain(int argc, wchar_t** argv) {
    try {
        require(argc == 3, "fixtures and new private fault directory");
        const fs::path fixtures = fs::absolute(argv[1]), work = fs::absolute(argv[2]) / ("run-" + std::to_string(GetCurrentProcessId()));
        require(!fs::exists(work), "preserve prior fault evidence"); fs::create_directories(work);
        const auto good = work / "good.png", bad = work / "bad.png";
        require(CopyFileW((fixtures / "initial.png").c_str(), good.c_str(), FALSE) &&
                CopyFileW((fixtures / "corrupt.png").c_str(), bad.c_str(), FALSE), "private encoded inputs");
        require(test_support::absent(L"XCGUI.dll"), "failure executable is independent");
        const Gdiplus::GdiplusStartupInput notification_input(nullptr, TRUE, FALSE);
        Gdiplus::GdiplusStartupOutput notification_output{}; ULONG_PTR startup_token = 0, notification_token = 0;
        require(Gdiplus::GdiplusStartup(&startup_token, &notification_input, &notification_output) == Gdiplus::Ok,
                "fixture GDI+ startup");
        require(notification_output.NotificationHook(&notification_token) == Gdiplus::Ok, "synchronous native notifications");
        unsigned faults = 0, allocation_faults = 0;
        for (bool wic : {false, true}) {
            require(XInitXCGUI(wic) && (XC_IsEnableD2D() != FALSE) == wic, "real backend");
            const auto baseline = XC_GetHandleCount();
            for (int loader = 0; loader < 4; ++loader) for (BOOL delayed : {FALSE, TRUE}) {
                XRes_EnableDelayLoad(delayed); XRes_SetLoadFileCallback(allow);
                auto warm = load(loader, good.c_str()); require(warm != nullptr, "warm successful native path");
                const auto source = loader < 2 ? warm : XImage_GetImageSrc(warm);
                require(XImgSrc_GetWidth(source) > 0, "warm delayed decode");
                const auto expected_pixels = DescribeFilePixels(XImgSrc_GetGdiplusBitmap(source), XImgSrc_GetWicBitMap(source));
                destroy(loader, warm);
                for (auto kind : {xcgui::Kind::image_source, xcgui::Kind::image_frame}) {
                    if (loader < 2 && kind == xcgui::Kind::image_frame) continue;
                    for (bool throws : {false, true}) {
                        const auto before = counts();
                        for (int repeat = 0; repeat < 16; ++repeat) {
                            failing_kind = kind; should_throw = throws; injected = false;
                            require(load(loader, good.c_str()) == nullptr && injected, "real source/frame publication fault"); ++faults;
                            require(XC_GetHandleCount() == baseline, "fault rollback registry"); exclusive(good);
                        }
                        require(counts() == before, "fault rollback native resources exactly");
                    }
                }
                auto recovered = load(loader, good.c_str()); require(recovered != nullptr, "post-fault success"); destroy(loader, recovered);
                const auto before = counts(); bool complete = false; unsigned path_faults = 0;
                for (int nth = 0; nth < 64; ++nth) {
                    allocation_injected = false; allocation_countdown = nth;
                    const auto image = load(loader, good.c_str()); allocation_countdown = -1;
                    if (allocation_injected) {
                        ++path_faults; ++allocation_faults;
                        require(image == nullptr, "loader allocation failure returns null");
                    } else {
                        require(image != nullptr, "loader succeeds after all allocations");
                        const auto src = loader < 2 ? image : XImage_GetImageSrc(image);
                        require(XImgSrc_GetWidth(src) > 0, "allocation recovery decodes real file");
                        require(DescribeFilePixels(XImgSrc_GetGdiplusBitmap(src), XImgSrc_GetWicBitMap(src)) == expected_pixels,
                                "allocation recovery has actual native pixels");
                        destroy(loader, image); complete = true;
                    }
                    exclusive(good); const auto after = counts();
                    if (!(after == before) || XC_GetHandleCount() != baseline)
                        std::fprintf(stderr, "ALLOC_DELTA backend=%d loader=%d delay=%d nth=%d injected=%d handles=%lu->%lu gdi=%lu->%lu user=%lu->%lu objects=%d->%d\n",
                            wic, loader, delayed, nth, allocation_injected, before.handles, after.handles, before.gdi, after.gdi,
                            before.user, after.user, baseline, XC_GetHandleCount());
                    require(after == before && XC_GetHandleCount() == baseline, "allocation rollback restores counts exactly");
                    if (complete) break;
                }
                require(complete && path_faults > 0, "complete real allocation sweep");
                std::printf("ALLOC|backend=%s|loader=%d|delay=%d|failures=%u\n", wic ? "wic" : "gdi", loader, delayed, path_faults);
            }
            XRes_EnableDelayLoad(0); XRes_SetLoadFileCallback(nullptr);
            for (int loader = 0; loader < 4; ++loader) {
                require(load(loader, bad.c_str()) == nullptr, "real corrupt-file decode fails"); exclusive(bad);
                require(XC_GetHandleCount() == baseline, "codec failure rollback");
            }
            // Lazy GDI publication must survive failed consumption and failed
            // ModifyData, then permit a successful retry on that same source.
            if (!wic) {
                XRes_EnableDelayLoad(1); XRes_SetLoadFileCallback(reject);
                auto source = XImgSrc_LoadFile(good.c_str()); require(source != nullptr, "pending GDI source");
                require(!XImgSrc_GetGdiplusBitmap(source), "raw native is an observer");
                require(!XImgSrc_GetWidth(source) && callback_count > 0, "callback rejects real lazy decode");
                require(!XImgSrc_ModifyData(source, nullptr, 4, 3) && !XImgSrc_GetGdiplusBitmap(source), "failed ModifyData preserves pending source");
                XRes_SetLoadFileCallback(allow); require(XImgSrc_GetWidth(source) == 17, "same-source retry succeeds");
                const auto before = DescribeFilePixels(XImgSrc_GetGdiplusBitmap(source), 0);
                require(!XImgSrc_ModifyData(source, nullptr, 4, 3) &&
                        DescribeFilePixels(XImgSrc_GetGdiplusBitmap(source), 0) == before, "failed ModifyData preserves complete decoded pixels");
                XImgSrc_Destroy(source); exclusive(good);
                bool complete = false; unsigned consume_faults = 0;
                for (int nth = 0; nth < 64; ++nth) {
                    auto pending = XImgSrc_LoadFile(good.c_str()); require(pending != nullptr, "allocation pending source");
                    const auto before_counts = counts();
                    allocation_injected = false; allocation_countdown = nth;
                    const auto width = XImgSrc_GetWidth(pending); allocation_countdown = -1;
                    if (allocation_injected) {
                        ++allocation_faults; ++consume_faults;
                        require(width == 0 && !XImgSrc_GetGdiplusBitmap(pending), "failed consumption preserves pending state");
                        exclusive(good); require(counts() == before_counts, "failed consumption releases native handles");
                        require(XImgSrc_GetWidth(pending) == 17, "same pending source recovers after allocation fault");
                    } else { require(width == 17, "complete lazy decode allocation sweep"); complete = true; }
                    XImgSrc_Destroy(pending); exclusive(good); require(XC_GetHandleCount() == baseline, "lazy allocation recovery registry");
                    if (complete) break;
                }
                require(complete && consume_faults > 0, "lazy allocation failures exercised");
            }
            require(XC_GetHandleCount() == baseline, "all faults and retries recovered"); XExitXCGUI();
        }
        notification_output.NotificationUnhook(notification_token); Gdiplus::GdiplusShutdown(startup_token);
        require(DeleteFileW(good.c_str()) && DeleteFileW(bad.c_str()), "final file deletion");
        std::printf("RESULT=PASS checks=%d failures=0 faults=%u allocations=%u\n", test_support::checks, faults, allocation_faults); return 0;
    } catch (const std::exception& error) { allocation_countdown = -1; std::fprintf(stderr, "FAIL file input recovery: %s\n", error.what()); return 1; }
}
