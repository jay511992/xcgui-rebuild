// Separate original/rebuilt processes; linked mode recompiles against staged headers/LIB.
// Catches borrowed encoded buffers/handles, wrong alpha, stale provenance, and leaked failures.
#include "oracle_support.h"
#include "image_native_test.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>

using test_support::require;
namespace fs = std::filesystem;
int ReadInputFormat(std::intptr_t gp);
#define INPUT_APIS(X) \
 X(XImgSrc_LoadMemory,1004) X(XImage_LoadMemory,963) \
 X(XImgSrc_LoadRes,1006) X(XImage_LoadRes,966) \
 X(XImgSrc_LoadFromHBITMAP,1001) X(XImage_LoadFromHBITMAP,960) \
 X(XImgSrc_LoadFromHICON,1002) X(XImage_LoadFromHICON,961) X(XImgSrc_GetFile,991)
#define SUPPORT_APIS(X) X(XInitXCGUI) X(XExitXCGUI) X(XC_IsEnableD2D) \
 X(XC_GetHandleCount) X(XImgSrc_GetGdiplusBitmap) X(XImgSrc_GetWicBitMap) X(XImgSrc_Destroy) \
 X(XImage_Destroy) X(XImage_GetImageSrc) X(XImgSrc_GetRefCount) X(XImage_GetRefCount) \
 X(XImgSrc_GetWidth) X(XImgSrc_GetHeight) X(XImgSrc_ModifyData) X(XImage_ModifyData) \
 X(XImgSrc_LoadFromData) X(XImage_LoadFromData) X(XImage_LoadSrc) X(XObj_GetType)
struct Api {
#define FIELD(name, ordinal) decltype(&::name) name{};
    INPUT_APIS(FIELD)
#undef FIELD
#define FIELD(name) decltype(&::name) name{};
    SUPPORT_APIS(FIELD)
#undef FIELD
} api;
static std::map<std::string, int> calls;
#define CALL(name, ...) (++calls[#name], api.name(__VA_ARGS__))
static const std::vector<std::uint32_t> bgra = {0xff123456,0x8000ff00,0x400000ff,0x00112233,0xffffa500,0x80402010};
static const std::vector<std::uint32_t> opaque = {0xff123456,0xff00ff00,0xff0000ff,0xff112233,0xffffa500,0xff402010};
static const std::vector<std::uint32_t> premul = {0xff123456,0x80008000,0x40000040,0,0xffffa500,0x80201008};
static bool d2d = false;
static bool emit = true;
static bool early_resource_unload = false;
static bool retain_native = false;
static std::vector<char> read(const fs::path& path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    require(bool(f), "fixture open"); const auto size = f.tellg(); f.seekg(0);
    std::vector<char> result(static_cast<std::size_t>(size)); f.read(result.data(), size);
    require(bool(f), "fixture read"); return result;
}
static std::string label(const wchar_t* text) {
    if (!text) { return "NULL"; }
    std::string result;
    for (; *text; ++text) { char out[8]{}; sprintf_s(out, "%04x,", static_cast<unsigned>(*text)); result += out; }
    return result.empty() ? "EMPTY" : result;
}
static void observation(const std::string& name, const std::string& value) {
    if (emit) { std::printf("OBS|%s=%s\n", name.c_str(), value.c_str()); }
}
static HIMAGE source_of(HIMAGE image, bool frame) { return frame ? api.XImage_GetImageSrc(image) : image; }
static void destroy(HIMAGE image, bool frame) { if (frame) api.XImage_Destroy(image); else api.XImgSrc_Destroy(image); }
static void inspect(const std::string& name, HIMAGE image, bool frame, const std::vector<std::uint32_t>& expected) {
    require(image != nullptr, name.c_str());
    HIMAGE source = source_of(image, frame);
    require(static_cast<int>(api.XObj_GetType(source)) == 82, "real source type");
    require(api.XImgSrc_GetRefCount(source) == (frame ? 1 : 0), "source/frame hold count");
    if (frame) { require(static_cast<int>(api.XObj_GetType(image)) == 88 && api.XImage_GetRefCount(image) == 0, "real zero-ref frame"); }
    const auto gp = api.XImgSrc_GetGdiplusBitmap(source), wic = api.XImgSrc_GetWicBitMap(source);
    require((gp != 0) == !d2d && (wic != 0) == d2d, "real selected backend pointer");
    const auto pixels = ReadImagePixels(gp, wic);
    require(pixels.width == 3 && pixels.height == 2 && api.XImgSrc_GetWidth(source) == 3 && api.XImgSrc_GetHeight(source) == 2, "3x2 native and public size");
    require(pixels.pixels == expected && pixels.premultiplied == d2d, "complete native pixels and alpha");
    std::string value = "3,2;refs=" + std::to_string(api.XImgSrc_GetRefCount(source)) + ";format=" + std::to_string(ReadInputFormat(gp)) + ";file=" + label(CALL(XImgSrc_GetFile, source)) + ";pixels=";
    for (auto p : pixels.pixels) { char out[12]{}; sprintf_s(out, "%08x,", p); value += out; }
    observation(name, value);
}
struct Input {
    BYTE* allocation = nullptr;
    void* data = nullptr;
    explicit Input(const std::vector<char>& bytes) {
        SYSTEM_INFO info{}; GetSystemInfo(&info);
        const std::size_t pages = (bytes.size() + info.dwPageSize - 1) / info.dwPageSize * info.dwPageSize;
        allocation = static_cast<BYTE*>(VirtualAlloc(nullptr, pages + info.dwPageSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        require(allocation != nullptr, "guarded encoded input allocation");
        data = allocation + pages - bytes.size(); std::memcpy(data, bytes.data(), bytes.size());
        DWORD old = 0;
        require(VirtualProtect(allocation, pages, PAGE_READONLY, &old) != FALSE, "encoded input readonly");
        require(VirtualProtect(allocation + pages, info.dwPageSize, PAGE_NOACCESS, &old) != FALSE, "encoded input end guard");
    }
    void discard() { require(VirtualFree(allocation, 0, MEM_RELEASE) != FALSE, "release encoded input before any native read"); allocation = nullptr; data = nullptr; }
    ~Input() { if (allocation) VirtualFree(allocation, 0, MEM_RELEASE); }
};
static HIMAGE memory(bool frame, const void* data, int size) {
    return frame ? CALL(XImage_LoadMemory, data, size) : CALL(XImgSrc_LoadMemory, data, size);
}
static HIMAGE resource(bool frame, int id, const wchar_t* type, HMODULE module) {
    return frame ? CALL(XImage_LoadRes, id, type, module) : CALL(XImgSrc_LoadRes, id, type, module);
}
static HBITMAP bitmap(int bits) {
    BITMAPINFO info{}; info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = 3; info.bmiHeader.biHeight = -2; info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = static_cast<WORD>(bits); void* data = nullptr;
    HBITMAP result = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &data, nullptr, 0);
    require(result && data, "real DIB input");
    const int stride = ((3 * bits + 31) / 32) * 4;
    for (int y = 0; y < 2; ++y) for (int x = 0; x < 3; ++x)
        std::memcpy(static_cast<BYTE*>(data) + y * stride + x * (bits / 8), &bgra[y * 3 + x], bits / 8);
    return result;
}
static HICON icon() {
    HBITMAP color = bitmap(32);
    const BYTE maskbits[8]{};
    HBITMAP mask = CreateBitmap(3, 2, 1, 1, maskbits); require(mask != nullptr, "icon mask");
    ICONINFO info{}; info.fIcon = TRUE; info.hbmColor = color; info.hbmMask = mask;
    HICON result = CreateIconIndirect(&info); require(result != nullptr, "real icon input");
    require(DeleteObject(color) && DeleteObject(mask), "icon owns copied bitmap inputs"); return result;
}
static void provenance(const std::string& name, HIMAGE image, bool frame) {
    const HIMAGE source = source_of(image, frame);
    const wchar_t* borrowed = CALL(XImgSrc_GetFile, source);
    const std::string before = label(borrowed);
    const auto gp = api.XImgSrc_GetGdiplusBitmap(source), wic = api.XImgSrc_GetWicBitMap(source);
    const auto before_pixels = ReadImagePixels(gp, wic).pixels;
    auto modify = frame ? api.XImage_ModifyData : api.XImgSrc_ModifyData;
    require(!modify(image, nullptr, 3, 2), "failed ModifyData");
    require(api.XImgSrc_GetGdiplusBitmap(source) == gp && api.XImgSrc_GetWicBitMap(source) == wic &&
            ReadImagePixels(gp, wic).pixels == before_pixels && CALL(XImgSrc_GetFile, source) == borrowed, "failed replacement atomic for native and provenance");
    require(modify(image, opaque.data(), 3, 2) != FALSE, "successful ModifyData");
    require(ReadImagePixels(api.XImgSrc_GetGdiplusBitmap(source), api.XImgSrc_GetWicBitMap(source)).pixels == opaque, "replacement really changes pixels");
    // Reading this borrowed string after a successful replacement detects premature provenance free.
    require(label(borrowed) == before && label(CALL(XImgSrc_GetFile, source)) == before, "source text survives successful ModifyData");
    observation(name, before + ";stable=" + std::to_string(CALL(XImgSrc_GetFile, source) == borrowed));
}
static void finish(const std::string& name, HIMAGE image, bool frame) {
    const auto wic = retain_native ? api.XImgSrc_GetWicBitMap(source_of(image, frame)) : 0;
    std::vector<std::uint32_t> old_pixels;
    if (wic) { RetainImageWic(wic); old_pixels = ReadImagePixels(0, wic).pixels; }
    provenance(name + "-modify", image, frame);
    destroy(image, frame);
    if (wic) {
        require(ReadImagePixels(0, wic).pixels == old_pixels, "retained encoded/native WIC survives replacement and Source destruction");
        require(ReleaseImageWic(wic) == 0, "retained WIC final release has no leaked owner");
    }
}
static void contract(const fs::path& fixtures, const fs::path& resource_dll) {
    const int baseline = api.XC_GetHandleCount();
    auto png = read(fixtures / "pixels.png");
    for (bool frame : {false, true}) {
        const std::string prefix = frame ? "frame-" : "source-";
        for (const char* file : {"pixels.png", "pixels8.bmp", "pixels24.bmp", "pixels32.bmp"}) {
            auto bytes = read(fixtures / file); Input input(bytes);
            HIMAGE image = memory(frame, input.data, static_cast<int>(bytes.size())); input.discard();
            inspect(prefix + file, image, frame, std::string(file) == "pixels.png" ? (d2d ? premul : bgra) : opaque);
            finish(prefix + file, image, frame);
        }
        const char bad[16] = "bad image";
        require(!memory(frame, nullptr, 16), "NULL memory rejected");
        require(!memory(frame, png.data(), 0), "zero size rejected");
        require(!memory(frame, bad, sizeof(bad)), "corrupt bytes rejected");
        require(!memory(frame, png.data(), 12), "truncated header rejected");
        require(!resource(frame, 9999, L"PNG", nullptr), "missing resource rejected");
        require(!resource(frame, 101, nullptr, nullptr), "NULL type rejected");
        require(!resource(frame, 101, L"MISSING", nullptr), "wrong type rejected");
        require(!resource(frame, 106, L"PNG", nullptr), "corrupt resource rejected");
        require(!resource(frame, 201, L"PNG", nullptr), "NULL module must not select resource DLL");
        HMODULE wrong_module = LoadLibraryExW(resource_dll.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE);
        require(wrong_module != nullptr, "resource module for missing-ID test");
        require(!resource(frame, 101, L"PNG", wrong_module), "explicit module must not fall back to EXE");
        require(FreeLibrary(wrong_module) != FALSE, "release wrong-ID module");
        require(!(frame ? CALL(XImage_LoadFromHBITMAP, nullptr) : CALL(XImgSrc_LoadFromHBITMAP, nullptr)), "NULL bitmap rejected");
        require(!(frame ? CALL(XImage_LoadFromHICON, nullptr) : CALL(XImgSrc_LoadFromHICON, nullptr)), "NULL icon rejected");
        observation(prefix + "failures", "12;delta=" + std::to_string(api.XC_GetHandleCount() - baseline));
        for (bool external : {false, true}) for (int index = 1; index <= 5; ++index) {
            const int id = (external ? 200 : 100) + index;
            HMODULE mod = external ? LoadLibraryExW(resource_dll.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE) : nullptr;
            require(!external || mod != nullptr, "explicit resource-only DLL");
            std::wstring mutable_type = index == 1 ? L"PNG" : L"CUSTOM_IMAGE";
            const wchar_t* type = index <= 2 ? mutable_type.c_str() : MAKEINTRESOURCEW(index == 3 ? 10 : index == 4 ? 250 : 2);
            HIMAGE image = resource(frame, id, type, mod);
            std::fill(mutable_type.begin(), mutable_type.end(), L'!');
            if (external && early_resource_unload) { require(FreeLibrary(mod) != FALSE, "resource DLL freed before native read"); }
            const std::string name = prefix + "resource-" + std::to_string(id);
            observation(name + "-created", std::to_string(image != nullptr));
            if (image) {
                inspect(name, image, frame, index == 5 ? opaque : (d2d ? premul : bgra));
                finish(name, image, frame);
            }
            if (external && !early_resource_unload) { require(FreeLibrary(mod) != FALSE, "resource DLL released after source destruction"); }
        }
        for (int bits : {24, 32}) {
            HBITMAP input = bitmap(bits);
            HIMAGE image = frame ? CALL(XImage_LoadFromHBITMAP, input) : CALL(XImgSrc_LoadFromHBITMAP, input);
            BITMAP query{}; require(GetObjectW(input, sizeof(query), &query) != 0, "caller retains bitmap ownership");
            require(DeleteObject(input) != FALSE, "caller bitmap deleted before pixel read");
            const std::string name = prefix + "hbitmap" + std::to_string(bits);
            inspect(name, image, frame, opaque); finish(name, image, frame);
        }
        HICON input = icon();
        HIMAGE image = frame ? CALL(XImage_LoadFromHICON, input) : CALL(XImgSrc_LoadFromHICON, input);
        ICONINFO query{}; require(GetIconInfo(input, &query) != FALSE, "caller retains icon ownership");
        if (query.hbmColor) DeleteObject(query.hbmColor); if (query.hbmMask) DeleteObject(query.hbmMask);
        require(DestroyIcon(input) != FALSE, "caller icon deleted before read");
        inspect(prefix + "hicon", image, frame, d2d ? premul : opaque);
        finish(prefix + "hicon", image, frame);
        HIMAGE raw = frame ? api.XImage_LoadFromData(bgra.data(), 3, 2) : api.XImgSrc_LoadFromData(bgra.data(), 3, 2);
        inspect(prefix + "raw", raw, frame, d2d ? premul : bgra);
        finish(prefix + "raw", raw, frame);
    }
    require(api.XC_GetHandleCount() == baseline, "all source/frame and failures cleaned");
    observation("cleanup", "0");
}
static int run_once(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    try {
        HMODULE module = nullptr; bool original = false;
        fs::path fixtures, resource_dll; std::wstring mode = L"contract";
#ifdef IMAGE_INPUTS_LINKED
        require(argc == 4 || argc == 5, "backend fixtures resource-DLL [mode]"); d2d = std::wstring(argv[1]) == L"d2d"; fixtures = argv[2]; resource_dll = argv[3];
        if (argc == 5) mode = argv[4];
        require(test_support::absent(L"XCGUI.dll"), "packaged consumer independent");
#define BIND(name, ordinal) api.name = &::name;
        INPUT_APIS(BIND)
#undef BIND
#define BIND(name) api.name = &::name;
        SUPPORT_APIS(BIND)
#undef BIND
#else
        require(argc >= 6, "--original/--rebuilt DLL backend fixtures resource-DLL [mode]");
        original = std::wstring(argv[1]) == L"--original"; fs::path dll(argv[2]); d2d = std::wstring(argv[3]) == L"d2d";
        fixtures = argv[4]; resource_dll = argv[5]; if (argc == 7) mode = argv[6];
        require(dll.is_absolute(), "absolute DLL path");
        require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "isolated process");
        if (original) require(test_support::digest_file(dll) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "pinned original SHA256");
        else require(_wcsicmp(dll.filename().c_str(), L"XCGUI_rebuilt.dll") == 0, "candidate filename");
        module = LoadLibraryExW(dll.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        require(module != nullptr, "load selected DLL");
        wchar_t loaded[32768]{};
        require(GetModuleFileNameW(module, loaded, 32768) && fs::equivalent(loaded, dll), "exact selected module");
        int missing = 0;
#define BIND(name, ordinal) api.name = reinterpret_cast<decltype(api.name)>(GetProcAddress(module, #name)); \
        if (!api.name) { ++missing; std::printf("MISSING|%s|ordinal=%d\n", #name, ordinal); } \
        else require(reinterpret_cast<FARPROC>(api.name) == GetProcAddress(module, MAKEINTRESOURCEA(ordinal)), "original ordinal");
        INPUT_APIS(BIND)
#undef BIND
        if (mode == L"exports") { FreeLibrary(module); return missing ? 3 : 0; }
        require(missing == 0, "all nine real exports available");
#define BIND(name) api.name = reinterpret_cast<decltype(api.name)>(GetProcAddress(module, #name)); require(api.name != nullptr, #name);
        SUPPORT_APIS(BIND)
#undef BIND
#endif
        struct ConsumerCom {
            bool active = false;
            ~ConsumerCom() { if (active) UninitializeImageConsumerCom(); }
        } consumer_com;
        if (d2d && mode == L"retained-unload") {
            require(InitializeImageConsumerCom(), "consumer owns COM beyond DLL unload"); consumer_com.active = true;
        }
        std::printf("EXPORTS|present=9|missing=0\n");
        require(api.XInitXCGUI(d2d) != FALSE && (api.XC_IsEnableD2D() != FALSE) == d2d, "requested backend active");
        if (original) {
            auto errors = reinterpret_cast<decltype(&XC_EnableErrorMessageBox)>(GetProcAddress(module, "XC_EnableErrorMessageBox"));
            require(errors != nullptr, "original error UI control"); errors(FALSE);
        }
        observation("backend", d2d ? "1" : "0");
        early_resource_unload = mode == L"resource-unload";
        retain_native = mode == L"retained";
        contract(fixtures, resource_dll);
        if (mode == L"cycles") {
            emit = false;
            const DWORD gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS), user = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
            DWORD handles = 0; require(GetProcessHandleCount(GetCurrentProcess(), &handles) != FALSE, "process handles before cycles");
            PROCESS_MEMORY_COUNTERS_EX warm{}; warm.cb = sizeof(warm);
            require(GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&warm), sizeof(warm)) != FALSE, "private bytes before cycles");
            for (int i = 0; i < 40; ++i) contract(fixtures, resource_dll);
            DWORD after = 0; require(GetProcessHandleCount(GetCurrentProcess(), &after) != FALSE, "process handles after cycles");
            require(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == gdi && GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS) == user && after == handles, "repeated native resources and process handles stable");
            PROCESS_MEMORY_COUNTERS_EX final_memory{}; final_memory.cb = sizeof(final_memory);
            require(GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&final_memory), sizeof(final_memory)) != FALSE, "private bytes after cycles");
            require(final_memory.PrivateUsage <= warm.PrivateUsage + 4 * 1024 * 1024, "bounded decoded stream/native memory over 40 cycles");
            emit = true; observation("cycles", "40;gdi=0;user=0;handles=0");
        }
        std::vector<std::intptr_t> retained;
        if (d2d && mode == L"retained-unload") {
            auto encoded = read(fixtures / "pixels.png"); Input input(encoded);
            HIMAGE source = memory(false, input.data, static_cast<int>(encoded.size())); input.discard();
            HMODULE resmod = LoadLibraryExW(resource_dll.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE);
            require(resmod != nullptr, "resource DLL for retained unload");
            HIMAGE res = resource(false, 201, L"PNG", resmod);
            require(source && res, "encoded sources for retained native unload");
            for (HIMAGE item : {source, res}) {
                const auto wic = api.XImgSrc_GetWicBitMap(item); require(wic != 0, "native retained converter");
                RetainImageWic(wic); retained.push_back(wic); api.XImgSrc_Destroy(item);
            }
            require(FreeLibrary(resmod) != FALSE, "resource module released before delayed native read");
        }
#define RECORD(name, ordinal) require(calls[#name] > 0, "positive actual API call"); std::printf("CALL|%s|ordinal=%d|count=%d\n", #name, ordinal, calls[#name]);
        INPUT_APIS(RECORD)
#undef RECORD
        api.XExitXCGUI();
#ifndef IMAGE_INPUTS_LINKED
        require(FreeLibrary(module) != FALSE, "FreeLibrary");
        require(test_support::absent(original ? L"XCGUI.dll" : L"XCGUI_rebuilt.dll"), "actual DLL unload");
#else
        (void)module; (void)original;
        require(test_support::absent(L"XCGUI.dll"), "packaged consumer remains independent");
#endif
        for (auto wic : retained) {
            require(ReadImagePixels(0, wic).pixels == premul, "retained encoded native pixels after source/core/resource/DLL unload");
            require(ReleaseImageWic(wic) == 0, "final native release after DLL unload");
        }
        if (mode == L"retained-unload") observation("retained_unload", d2d ? "2" : "0");
        std::printf("RESULT=PASS checks=%d failures=0\n", test_support::checks); return 0;
    } catch (const std::exception& error) { std::fprintf(stderr, "FAIL image inputs: %s\n", error.what()); return 1; }
}
int wmain(int argc, wchar_t** argv) {
    const int rounds = argc == 7 && (std::wstring(argv[6]) == L"unload" || std::wstring(argv[6]) == L"retained-unload") ? 9 : 1;
    for (int i = 0; i < rounds; ++i) {
        calls.clear(); test_support::checks = 0;
        const int result = run_once(argc, argv);
        if (result) { return result; }
    }
    return 0;
}
