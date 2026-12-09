// Real public-API checks. Dynamic probes load one explicitly named DLL only.
// IMAGE_LINKED_CONSUMER compiles the same behavior against the packaged header/LIB.
#include "oracle_support.h"
#include "image_native_test.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <cstdint>

using test_support::require;
namespace fs = std::filesystem;
#define IMAGE_APIS(X) \
 X(XImgSrc_LoadFromData,999) X(XImgSrc_ModifyData,1011) X(XImgSrc_GetWidth,996) \
 X(XImgSrc_GetHeight,993) X(XImgSrc_GetGdiplusBitmap,992) X(XImgSrc_GetWicBitMap,995) \
 X(XImgSrc_AddRef,988) X(XImgSrc_GetRefCount,994) X(XImgSrc_Release,1012) \
 X(XImgSrc_Destroy,989) X(XImgSrc_EnableAutoDestroy,990) \
 X(XImage_LoadFromData,958) X(XImage_LoadSrc,968) X(XImage_ModifyData,979) \
 X(XImage_GetWidth,950) X(XImage_GetHeight,945) X(XImage_GetImageSrc,946) \
 X(XImage_GetGdiplusBitmap,944) X(XImage_GetWicBitMap,949) X(XImage_AddRef,938) \
 X(XImage_GetRefCount,947) X(XImage_Release,980) X(XImage_Destroy,939) \
 X(XImage_EnableAutoDestroy,940)
#define SUPPORT_APIS(X) X(XInitXCGUI) X(XExitXCGUI) X(XC_IsEnableD2D) \
 X(XC_GetHandleCount) X(XObj_GetType) X(XObj_GetTypeBase) X(XC_IsHXCGUI)
struct Api {
#define DECLARE_IMAGE(name, ordinal) decltype(&::name) name = nullptr;
    IMAGE_APIS(DECLARE_IMAGE)
#undef DECLARE_IMAGE
#define DECLARE_SUPPORT(name) decltype(&::name) name = nullptr;
    SUPPORT_APIS(DECLARE_SUPPORT)
#undef DECLARE_SUPPORT
};
static Api api;
static bool d2d = false;
static const std::vector<std::uint32_t> bgra = {
    0xff123456u, 0x8000ff00u, 0x400000ffu, 0x00112233u, 0xffffa500u, 0x80402010u};
static const std::vector<std::uint32_t> pbgra = {
    0xff123456u, 0x80008000u, 0x40000040u, 0x00000000u, 0xffffa500u, 0x80201008u};
static const std::vector<std::uint32_t> replacement = {
    0xff102030u, 0xff405060u, 0xff708090u, 0xffa0b0c0u};

static void observe(const char* key, long long value) { std::printf("OBS|%s=%lld\n", key, value); }
static ImagePixels pixels(HIMAGE source) {
    return ReadImagePixels(api.XImgSrc_GetGdiplusBitmap(source), api.XImgSrc_GetWicBitMap(source));
}
static void assert_pixels(HIMAGE source, unsigned width, unsigned height,
                          const std::vector<std::uint32_t>& expected, const char* key) {
    auto actual = pixels(source);
    require(actual.width == width && actual.height == height, "native size equals source dimensions");
    require(actual.premultiplied == d2d, "backend selects expected alpha representation");
    require(actual.pixels == expected, key);
    std::printf("OBS|%s=%u,%u", key, actual.width, actual.height);
    for (const auto pixel : actual.pixels) { std::printf(",%08x", pixel); }
    std::printf("\n");
}
static void identity(HIMAGE handle, int type) {
    require(static_cast<int>(api.XObj_GetType(handle)) == type, "exact object type");
    require(static_cast<int>(api.XObj_GetTypeBase(handle)) == type, "exact object base type");
    require(api.XC_IsHXCGUI(handle, static_cast<XC_OBJECT_TYPE>(type)) != FALSE, "registered type chain");
}
static void gone(HIMAGE handle) { require(api.XObj_GetType(handle) == XC_ERROR, "object really unregistered"); }

// A guarded read-only caller buffer catches borrowing, writes, and overreads.
struct Input {
    BYTE* allocation = nullptr;
    void* data = nullptr;
    DWORD page = 0;
    Input() {
        SYSTEM_INFO info{}; GetSystemInfo(&info); page = info.dwPageSize;
        allocation = static_cast<BYTE*>(VirtualAlloc(nullptr, page * 2, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
        require(allocation != nullptr, "guarded input allocation");
        data = allocation + page - bgra.size() * sizeof(std::uint32_t);
        std::memcpy(data, bgra.data(), bgra.size() * sizeof(std::uint32_t));
        DWORD old = 0;
        require(VirtualProtect(allocation, page, PAGE_READONLY, &old) != FALSE, "read-only input page");
        require(VirtualProtect(allocation + page, page, PAGE_NOACCESS, &old) != FALSE, "input end guard");
    }
    void discard() {
        if (allocation) {
            require(VirtualFree(allocation, 0, MEM_RELEASE) != FALSE, "free caller input immediately");
            allocation = nullptr; data = nullptr;
        }
    }
    ~Input() { if (allocation) { VirtualFree(allocation, 0, MEM_RELEASE); } }
};

static void data_contract() {
    const int baseline = api.XC_GetHandleCount();
    for (bool frame : {false, true}) {
        auto load = frame ? api.XImage_LoadFromData : api.XImgSrc_LoadFromData;
        require(!load(nullptr, 3, 2), "null input rejected");
        require(!load(bgra.data(), 0, 2), "zero width rejected");
        require(!load(bgra.data(), 3, 0), "zero height rejected");
        require(!load(bgra.data(), -1, 2), "negative width rejected");
        require(!load(bgra.data(), 3, -1), "negative height rejected");
    }
    require(!api.XImage_LoadSrc(nullptr), "null LoadSrc rejected");
    require(api.XC_GetHandleCount() == baseline, "failed creation allocates no handles");
    observe("invalid_creation_delta", api.XC_GetHandleCount() - baseline);
    Input input;
    HIMAGE source = api.XImgSrc_LoadFromData(input.data, 3, 2);
    require(source != nullptr, "create 3x2 source"); input.discard();
    identity(source, 82);
    require(api.XImgSrc_GetRefCount(source) == 0, "source initial refcount zero");
    require(api.XImgSrc_GetWidth(source) == 3 && api.XImgSrc_GetHeight(source) == 2, "source dimensions");
    require(api.XC_GetHandleCount() == baseline + 1, "source occupies one registry slot");
    const auto gp = api.XImgSrc_GetGdiplusBitmap(source), wic = api.XImgSrc_GetWicBitMap(source);
    require((gp != 0) == !d2d && (wic != 0) == d2d, "backend native pointers");
    assert_pixels(source, 3, 2, d2d ? pbgra : bgra, "copied_3x2");
    HIMAGE frame = api.XImage_LoadSrc(source), second = api.XImage_LoadSrc(source);
    require(frame && second && frame != second, "two distinct frames");
    identity(frame, 88); identity(second, 88);
    require(api.XImage_GetImageSrc(frame) == source && api.XImage_GetImageSrc(second) == source, "frames share source identity");
    require(api.XImgSrc_GetRefCount(source) == 2 && api.XImage_GetRefCount(frame) == 0, "each frame holds one source ref");
    require(api.XImage_GetGdiplusBitmap(frame) == gp && api.XImage_GetWicBitMap(frame) == wic, "frame returns borrowed real source pointer");
    require(api.XImgSrc_GetRefCount(source) == 2, "queries do not acquire source references");
    if (!d2d) {
        SetImagePixel(api.XImage_GetGdiplusBitmap(second), 2, 1, 0xffabcdefu);
        auto changed = bgra; changed[5] = 0xffabcdefu;
        assert_pixels(source, 3, 2, changed, "native_write_visible");
    }
    for (const auto modify : {api.XImgSrc_ModifyData, api.XImage_ModifyData}) {
        const HIMAGE object = modify == api.XImgSrc_ModifyData ? source : frame;
        const auto old_pixels = pixels(source).pixels;
        require(!modify(object, nullptr, 2, 2), "null modify rejected");
        require(!modify(object, replacement.data(), 0, 2), "zero-width modify rejected");
        require(!modify(object, replacement.data(), -1, 2), "negative-width modify rejected");
        require(!modify(object, replacement.data(), 2, 0), "zero-height modify rejected");
        require(!modify(object, replacement.data(), 2, -1), "negative-height modify rejected");
        require(api.XImgSrc_GetGdiplusBitmap(source) == gp && api.XImgSrc_GetWicBitMap(source) == wic,
                "failed modification preserves native identity");
        require(pixels(source).pixels == old_pixels && api.XImgSrc_GetWidth(source) == 3 &&
                api.XImgSrc_GetHeight(source) == 2 && api.XImgSrc_GetRefCount(source) == 2,
                "failed modification preserves pixels, dimensions and references");
    }
    observe("failed_modify_atomic", 1);
    if (wic) { RetainImageWic(wic); }
    auto changed = replacement;
    require(api.XImage_ModifyData(frame, changed.data(), 2, 2) != FALSE, "frame replaces shared source");
    std::fill(changed.begin(), changed.end(), 0u);
    require(api.XImage_GetWidth(frame) == 2 && api.XImage_GetHeight(frame) == 2 &&
            api.XImage_GetWidth(second) == 2 && api.XImage_GetHeight(second) == 2, "all frames see replacement size");
    require(api.XImage_GetImageSrc(frame) == source && api.XImgSrc_GetRefCount(source) == 2,
            "ModifyData retains source handle and refs");
    assert_pixels(source, 2, 2, replacement, "shared_replacement");
    if (wic) {
        require(ReadImagePixels(0, wic).pixels == pbgra, "consumer-retained old WIC remains valid after replacement");
        require(ReleaseImageWic(wic) == 0, "replacement releases old WIC owner reference");
        observe("retained_wic_replacement", 1);
    }
    Input more;
    require(api.XImgSrc_ModifyData(source, more.data, 3, 2) != FALSE, "source modifies both frames"); more.discard();
    require(api.XImage_GetWidth(second) == 3 && api.XImage_GetHeight(second) == 2, "source modification reflected in frames");
    assert_pixels(source, 3, 2, d2d ? pbgra : bgra, "source_replacement");
    api.XImage_Release(second); gone(second);
    require(api.XImgSrc_GetRefCount(source) == 1, "releasing zero-ref frame drops source once");
    const auto current_wic = api.XImgSrc_GetWicBitMap(source);
    if (current_wic) { RetainImageWic(current_wic); }
    api.XImage_Destroy(frame); gone(frame); gone(source);
    if (current_wic) {
        require(ReadImagePixels(0, current_wic).pixels == pbgra, "retained WIC survives source destroy");
        require(ReleaseImageWic(current_wic) == 0, "source destruction releases WIC reference exactly once");
    }
    Input direct_input;
    frame = api.XImage_LoadFromData(direct_input.data, 3, 2); direct_input.discard();
    require(frame != nullptr, "direct frame LoadFromData");
    source = api.XImage_GetImageSrc(frame); identity(frame, 88); identity(source, 82);
    require(api.XImage_GetRefCount(frame) == 0 && api.XImgSrc_GetRefCount(source) == 1,
            "direct frame owns its copied source");
    assert_pixels(source, 3, 2, d2d ? pbgra : bgra, "direct_frame_pixels");
    api.XImage_Release(frame); gone(frame); gone(source);
    require(api.XC_GetHandleCount() == baseline, "data tests restore registry");
    observe("data_cleanup_delta", api.XC_GetHandleCount() - baseline);
}

static void lifetime_contract() {
    const int baseline = api.XC_GetHandleCount();
    HIMAGE source = api.XImgSrc_LoadFromData(bgra.data(), 3, 2);
    api.XImgSrc_AddRef(source); api.XImgSrc_AddRef(source);
    require(api.XImgSrc_GetRefCount(source) == 2, "source add twice");
    api.XImgSrc_Release(source); require(api.XImgSrc_GetRefCount(source) == 1, "source release to one");
    api.XImgSrc_Release(source); gone(source);
    source = api.XImgSrc_LoadFromData(bgra.data(), 3, 2);
    api.XImgSrc_Release(source); gone(source);
    source = api.XImgSrc_LoadFromData(bgra.data(), 3, 2);
    api.XImgSrc_EnableAutoDestroy(source, FALSE);
    api.XImgSrc_Release(source); api.XImgSrc_Release(source);
    require(api.XImgSrc_GetRefCount(source) == -2 && api.XImgSrc_GetWidth(source) == 3, "source negative refs remain usable");
    observe("manual_source_refs", api.XImgSrc_GetRefCount(source));
    api.XImgSrc_EnableAutoDestroy(source, TRUE);
    require(api.XImgSrc_GetRefCount(source) == -2, "enabling source auto destroy is not immediate destruction");
    api.XImgSrc_Release(source); gone(source);
    source = api.XImgSrc_LoadFromData(bgra.data(), 3, 2);
    api.XImgSrc_AddRef(source); api.XImgSrc_AddRef(source);
    api.XImgSrc_Destroy(source); gone(source);

    HIMAGE frame = api.XImage_LoadFromData(bgra.data(), 3, 2);
    source = api.XImage_GetImageSrc(frame);
    api.XImage_AddRef(frame); api.XImage_AddRef(frame);
    require(api.XImage_GetRefCount(frame) == 2 && api.XImgSrc_GetRefCount(source) == 1, "frame refs do not duplicate source hold");
    api.XImage_Release(frame); require(api.XImage_GetRefCount(frame) == 1, "frame release to one");
    api.XImage_Release(frame); gone(frame); gone(source);
    frame = api.XImage_LoadFromData(bgra.data(), 3, 2); source = api.XImage_GetImageSrc(frame);
    api.XImage_EnableAutoDestroy(frame, FALSE);
    api.XImage_Release(frame); api.XImage_Release(frame);
    require(api.XImage_GetRefCount(frame) == -2 && api.XImage_GetWidth(frame) == 3, "frame negative refs remain usable");
    require(api.XImgSrc_GetRefCount(source) == 1, "manual frame retains source despite negative refs");
    observe("manual_frame_refs", api.XImage_GetRefCount(frame));
    api.XImage_EnableAutoDestroy(frame, TRUE);
    require(api.XImage_GetRefCount(frame) == -2, "enabling frame auto destroy is not immediate destruction");
    api.XImage_Release(frame); gone(frame); gone(source);
    frame = api.XImage_LoadFromData(bgra.data(), 3, 2); source = api.XImage_GetImageSrc(frame);
    api.XImage_AddRef(frame); api.XImage_AddRef(frame);
    api.XImgSrc_EnableAutoDestroy(source, FALSE);
    api.XImage_Destroy(frame); gone(frame);
    require(api.XImgSrc_GetRefCount(source) == 0, "explicit frame destroy ignores own refs and releases source once");
    assert_pixels(source, 3, 2, d2d ? pbgra : bgra, "manual_source_after_frame_destroy");
    api.XImgSrc_Release(source); require(api.XImgSrc_GetRefCount(source) == -1, "continuous manual source release");
    api.XImgSrc_Destroy(source); gone(source);
    require(api.XC_GetHandleCount() == baseline, "lifetime tests restore registry");
    observe("lifetime_cleanup_delta", api.XC_GetHandleCount() - baseline);
}

static void destroyed_source_probe() {
    const int baseline = api.XC_GetHandleCount();
    HIMAGE frame = api.XImage_LoadFromData(bgra.data(), 3, 2), source = api.XImage_GetImageSrc(frame);
    api.XImgSrc_AddRef(source);
    api.XImgSrc_Destroy(source);
    observe("destroy_referenced_source_type", api.XObj_GetType(source));
    observe("surviving_frame_type", api.XObj_GetType(frame));
    observe("surviving_frame_keeps_source_handle", api.XImage_GetImageSrc(frame) == source);
    observe("destroy_referenced_delta", api.XC_GetHandleCount() - baseline);
    std::printf("CHECKPOINT|before-dangling-frame-destroy\n");
    api.XImage_Destroy(frame);
    std::printf("CHECKPOINT|after-dangling-frame-destroy\n");
}

static void empty_source_probe() {
    const int baseline = api.XC_GetHandleCount();
    HIMAGE frame = api.XImage_LoadSrc(reinterpret_cast<HIMAGE>(static_cast<std::uintptr_t>(999999)));
    observe("non_source_load_creates_frame", frame != nullptr);
    if (frame) {
        observe("empty_source_is_null", api.XImage_GetImageSrc(frame) == nullptr);
        observe("empty_width", api.XImage_GetWidth(frame)); observe("empty_height", api.XImage_GetHeight(frame));
        api.XImage_Destroy(frame);
    }
    observe("empty_cleanup_delta", api.XC_GetHandleCount() - baseline);
}

static void resource_cycles() {
    const int baseline = api.XC_GetHandleCount();
    SIZE_T warm_private = 0; DWORD warm_handles = 0, warm_gdi = 0;
    // 256 KiB native allocations make a missing bitmap release observable;
    // tiny 3x2 fixtures alone could leak thousands of buffers below this bound.
    const std::vector<std::uint32_t> large(256 * 256, 0xff123456u);
    const std::vector<std::uint32_t> changed(256 * 128, 0xffabcdefu);
    for (int batch = 0; batch < 5; ++batch) {
        for (int i = 0; i < 400; ++i) {
            HIMAGE frame = api.XImage_LoadFromData(large.data(), 256, 256);
            require(frame != nullptr, "repeat source/frame allocation");
            HIMAGE source = api.XImage_GetImageSrc(frame), second = api.XImage_LoadSrc(source);
            require(second != nullptr, "repeat shared allocation");
            require(api.XImage_ModifyData(second, changed.data(), 256, 128) != FALSE, "repeat shared replacement");
            if (i == 399) { require(pixels(source).pixels == changed, "large native image contents"); }
            api.XImage_Release(frame); api.XImage_Release(second);
        }
        require(api.XC_GetHandleCount() == baseline, "all repeat handles released");
        PROCESS_MEMORY_COUNTERS_EX memory{}; memory.cb = sizeof(memory);
        require(GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory), sizeof(memory)) != FALSE,
                "native process memory sample");
        DWORD handles = 0; require(GetProcessHandleCount(GetCurrentProcess(), &handles) != FALSE, "OS handle sample");
        const DWORD gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        if (batch == 0) { warm_private = memory.PrivateUsage; warm_handles = handles; warm_gdi = gdi; }
        else {
            require(gdi == warm_gdi && handles <= warm_handles + 2, "no accumulated OS/GDI handles");
            require(memory.PrivateUsage <= warm_private + 4 * 1024 * 1024, "native memory bounded after warmup");
        }
        std::printf("RESOURCE|batch=%d|private=%zu|handles=%lu|gdi=%lu\n", batch, memory.PrivateUsage, handles, gdi);
    }
    observe("resource_cycles", 2000);
}

int wmain(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    try {
        HMODULE module = nullptr;
        bool original = false;
        std::wstring mode = L"data";
#ifdef IMAGE_LINKED_CONSUMER
        require(argc == 2, "consumer backend argument"); d2d = std::wstring(argv[1]) == L"d2d";
        require(test_support::absent(L"XCGUI.dll"), "no original dependency in packaged consumer");
#define BIND_IMAGE(name, ordinal) api.name = &::name;
        IMAGE_APIS(BIND_IMAGE)
#undef BIND_IMAGE
#define BIND_SUPPORT(name) api.name = &::name;
        SUPPORT_APIS(BIND_SUPPORT)
#undef BIND_SUPPORT
#else
        require(argc == 5, "--original/--rebuilt absolute-dll gdi/d2d mode");
        original = std::wstring(argv[1]) == L"--original";
        require(original || std::wstring(argv[1]) == L"--rebuilt", "explicit DLL role");
        const fs::path path(argv[2]); d2d = std::wstring(argv[3]) == L"d2d"; mode = argv[4];
        require(path.is_absolute() && fs::is_regular_file(path), "absolute real DLL path");
        require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "no implicit test imports");
        if (original) {
            require(test_support::digest_file(path) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d",
                    "SHA256 pinned original before LoadLibrary");
        } else { require(_wcsicmp(path.filename().c_str(), L"XCGUI_rebuilt.dll") == 0, "rebuilt DLL basename"); }
        module = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        require(module != nullptr, "load selected DLL");
        wchar_t loaded[32768]{};
        require(GetModuleFileNameW(module, loaded, 32768) && fs::equivalent(loaded, path), "loaded exact requested DLL");
        int missing = 0;
#define LOAD_IMAGE(name, ordinal) \
        api.name = reinterpret_cast<decltype(api.name)>(GetProcAddress(module, #name)); \
        if (!api.name) { ++missing; std::printf("MISSING|%s|ordinal=%d\n", #name, ordinal); } \
        else { require(reinterpret_cast<FARPROC>(api.name) == GetProcAddress(module, MAKEINTRESOURCEA(ordinal)), "original image ordinal preserved"); }
        IMAGE_APIS(LOAD_IMAGE)
#undef LOAD_IMAGE
        std::printf("EXPORTS|present=%d|missing=%d\n", 24 - missing, missing);
        if (mode == L"exports") { FreeLibrary(module); return missing ? 3 : 0; }
        require(missing == 0, "all 24 image exports available");
#define LOAD_SUPPORT(name) api.name = reinterpret_cast<decltype(api.name)>(GetProcAddress(module, #name)); require(api.name != nullptr, #name);
        SUPPORT_APIS(LOAD_SUPPORT)
#undef LOAD_SUPPORT
#endif
        require(api.XInitXCGUI(d2d ? TRUE : FALSE) != FALSE, "initialize selected backend");
        require((api.XC_IsEnableD2D() != FALSE) == d2d, "requested backend active without fallback");
        if (original && mode == L"destroyed-source") {
            auto errors = reinterpret_cast<decltype(&XC_EnableErrorMessageBox)>(GetProcAddress(module, "XC_EnableErrorMessageBox"));
            require(errors != nullptr, "disable original modal error UI for isolated fatal probe");
            errors(FALSE);
        }
        observe("backend", d2d);
        if (mode == L"data") { data_contract(); lifetime_contract(); }
        else if (mode == L"resources") { resource_cycles(); }
        else if (mode == L"destroyed-source") { destroyed_source_probe(); }
        else if (mode == L"empty-source") { empty_source_probe(); }
        else { require(false, "known test mode"); }
        api.XExitXCGUI();
#ifndef IMAGE_LINKED_CONSUMER
        require(FreeLibrary(module) != FALSE, "FreeLibrary");
        require(GetModuleHandleW(original ? L"XCGUI.dll" : L"XCGUI_rebuilt.dll") == nullptr, "module really unloaded");
        require(test_support::absent(L"XCGUI.dll"), "original absent after unload");
#else
        (void)module; (void)original;
        require(test_support::absent(L"XCGUI.dll"), "packaged consumer stays independent");
#endif
        std::printf("RESULT=PASS checks=%d failures=0\n", test_support::checks);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL image data: %s\n", error.what()); return 1;
    }
}
