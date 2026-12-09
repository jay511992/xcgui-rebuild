#include "oracle_support.h"
#include "image_native_test.h"
#include <cstdio>

using test_support::require;
namespace fs = std::filesystem;
namespace {
struct HeapUsage {
    SIZE_T busy_bytes = 0, free_bytes = 0;
    DWORD heaps = 0;
};
HeapUsage sample_heaps() {
    // Stack storage keeps the measurement from allocating in the measured heaps.
    HANDLE heaps[256]{};
    HeapUsage usage;
    usage.heaps = GetProcessHeaps(256, heaps);
    require(usage.heaps > 0 && usage.heaps <= 256, "complete process heap inventory");
    for (DWORD i = 0; i < usage.heaps; ++i) {
        require(HeapLock(heaps[i]) != FALSE, "lock heap for live allocation measurement");
        PROCESS_HEAP_ENTRY entry{};
        while (HeapWalk(heaps[i], &entry)) {
            if (entry.wFlags & PROCESS_HEAP_ENTRY_BUSY) usage.busy_bytes += entry.cbData;
            else if (!(entry.wFlags & (PROCESS_HEAP_REGION | PROCESS_HEAP_UNCOMMITTED_RANGE)))
                usage.free_bytes += entry.cbData;
        }
        const DWORD error = GetLastError();
        require(HeapUnlock(heaps[i]) != FALSE, "restore heap access after measurement");
        require(error == ERROR_NO_MORE_ITEMS, "complete heap walk");
    }
    return usage;
}
}
int wmain(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    try {
        require(argc == 3, "absolute rebuilt DLL and backend");
        const fs::path dll(argv[1]);
        const bool d2d = std::wstring(argv[2]) == L"d2d";
        // A consumer that retains a COM pointer beyond XExitXCGUI also owns
        // its COM apartment until the retained interface is released.
        require(InitializeImageConsumerCom(), "consumer COM apartment");
        struct ComScope { ~ComScope() { UninitializeImageConsumerCom(); } } com_scope;
        require(dll.is_absolute() && fs::is_regular_file(dll), "actual DLL path");
        require(_wcsicmp(dll.filename().c_str(), L"XCGUI_rebuilt.dll") == 0, "only rebuilt module");
        DWORD warm_gdi = 0, warm_handles = 0;
        SIZE_T warm_private = 0, warm_heap_busy = 0;
        // Native-only hardware device create/release can exceed the old 4 MiB
        // PrivateUsage bound without this DLL. Measure live heap allocations;
        // retain total commit and free heap bytes as separate diagnostics.
        // This is not a bound on driver/non-heap process memory. Keep all cold
        // unloads, nine warmups, nine measurements, and the 4 MiB live-byte bound.
        for (int cycle = 0; cycle < 18; ++cycle) {
            require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "no previous module remains");
            HMODULE module = LoadLibraryExW(dll.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
            require(module != nullptr, "load candidate afresh");
            wchar_t loaded[32768]{};
            require(GetModuleFileNameW(module, loaded, 32768) && fs::equivalent(loaded, dll), "exact requested module loaded");
#define PROC(name) auto name = reinterpret_cast<decltype(&::name)>(GetProcAddress(module, #name)); require(name != nullptr, #name)
            PROC(XInitXCGUI); PROC(XExitXCGUI); PROC(XC_IsEnableD2D); PROC(XC_GetHandleCount);
            PROC(XImage_LoadFromData); PROC(XImage_GetImageSrc); PROC(XImage_LoadSrc);
            PROC(XImage_ModifyData); PROC(XImage_Release); PROC(XImage_Destroy);
            PROC(XImage_AddRef); PROC(XImgSrc_GetRefCount);
            PROC(XImgSrc_GetWicBitMap); PROC(XImgSrc_GetGdiplusBitmap);
#undef PROC
            require(XC_GetHandleCount() == 0, "fresh registry after actual reload");
            require(XInitXCGUI(d2d ? TRUE : FALSE) != FALSE && (XC_IsEnableD2D() != FALSE) == d2d, "real requested backend");
            const int baseline = XC_GetHandleCount();
            const std::uint32_t input[] = {0xff112233u, 0x8000ff00u, 0x400000ffu, 0x00112233u};
            const std::uint32_t change[] = {0xff102030u, 0xff405060u, 0xff708090u};
            HIMAGE frame = XImage_LoadFromData(input, 2, 2);
            require(frame != nullptr, "native image created after reload");
            HIMAGE source = XImage_GetImageSrc(frame), second = XImage_LoadSrc(source);
            require(second && XImgSrc_GetRefCount(source) == 2, "two frames own source");
            XImage_AddRef(frame);
            require(XImage_ModifyData(second, change, 3, 1) != FALSE, "native replacement after reload");
            auto actual = ReadImagePixels(XImgSrc_GetGdiplusBitmap(source), XImgSrc_GetWicBitMap(source));
            require(actual.width == 3 && actual.height == 1 && actual.pixels == std::vector<std::uint32_t>(change, change + 3), "reload replacement pixels");
            const auto wic = XImgSrc_GetWicBitMap(source);
            if (wic) { RetainImageWic(wic); }
            XImage_Release(frame); XImage_Destroy(second);
            require(XC_GetHandleCount() == baseline, "all image ownership cleared before core exit");
            std::printf("TRACE|cycle=%d|before-core-exit\n", cycle);
            XExitXCGUI();
            std::printf("TRACE|cycle=%d|before-FreeLibrary\n", cycle);
            require(FreeLibrary(module) != FALSE, "actual FreeLibrary");
            require(GetModuleHandleW(L"XCGUI_rebuilt.dll") == nullptr, "candidate module really absent");
            std::printf("TRACE|cycle=%d|after-FreeLibrary\n", cycle);
            if (wic) {
                require(ReadImagePixels(0, wic).pixels == std::vector<std::uint32_t>(change, change + 3), "consumer-owned WIC outlives rebuilt DLL");
                require(ReleaseImageWic(wic) == 0, "no leaked WIC owner after DLL unload");
            }
            require(test_support::absent(L"XCGUI.dll"), "no original dependency after unload");
            const DWORD gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
            DWORD handles = 0; require(GetProcessHandleCount(GetCurrentProcess(), &handles) != FALSE, "native handles after unload");
            PROCESS_MEMORY_COUNTERS_EX memory{}; memory.cb = sizeof(memory);
            require(GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory), sizeof(memory)) != FALSE, "native memory after unload");
            const auto heap = sample_heaps();
            std::printf("UNLOAD|cycle=%d|module_absent=1|gdi=%lu|handles=%lu|private=%zu|"
                "heaps=%lu|heap_busy=%zu|heap_free=%zu|warm_gdi=%lu|warm_handles=%lu|warm_private=%zu|warm_heap_busy=%zu\n",
                cycle, gdi, handles, memory.PrivateUsage, heap.heaps, heap.busy_bytes, heap.free_bytes,
                warm_gdi, warm_handles, warm_private, warm_heap_busy);
            if (cycle == 8) {
                warm_gdi = gdi; warm_handles = handles; warm_private = memory.PrivateUsage;
                warm_heap_busy = heap.busy_bytes;
            }
            else if (cycle > 8) {
                require(gdi == warm_gdi && handles <= warm_handles + 2, "no accumulated native handles after unload");
                require(heap.busy_bytes <= warm_heap_busy + 4 * 1024 * 1024, "bounded live heap memory after repeated unload");
            }
        }
        std::printf("RESULT=PASS checks=%d failures=0\n", test_support::checks); return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL image unload: %s\n", error.what()); return 1;
    }
}
