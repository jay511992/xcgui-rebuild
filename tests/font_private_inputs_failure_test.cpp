// Same product sources, existing RegisterObject link seam and allocation faults.
// No native execution is part of compiling this target.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "oracle_support.h"
#include "../src/element_model.h"
#include "../src/font_native.h"
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

using test_support::require;
namespace fs = std::filesystem;
namespace {
bool fail_publish = false, throw_publish = false, publish_injected = false;
int allocation_countdown = -1;
bool allocation_injected = false;
struct Counts {
    DWORD handles = 0, gdi = 0, user = 0;
    bool operator==(const Counts& other) const { return handles == other.handles && gdi == other.gdi && user == other.user; }
};
Counts counts() {
    GdiFlush(); Counts value{};
    require(GetProcessHandleCount(GetCurrentProcess(), &value.handles) != FALSE, "process handles");
    value.gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    value.user = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    return value;
}
bool exclusive(const fs::path& path) {
    const auto file = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        require(GetLastError() == ERROR_SHARING_VIOLATION, "only observed native font cache lock permitted");
        return false;
    }
    require(CloseHandle(file) != FALSE, "exclusive file check close");
    return true;
}
HFONTX create(int loader, const fs::path& path, const std::vector<BYTE>& bytes) {
    if (loader == 0) return XFont_CreateFromFile(path.c_str(), 12, 0);
    if (loader == 1) return XFont_CreateFromMem(bytes.data(), static_cast<UINT>(bytes.size()), 12, 0);
    return XFont_CreateFromRes(301, RT_RCDATA, 12, 0, nullptr);
}
std::vector<BYTE> paint(HFONTX font, bool use_default) {
    constexpr int width = 360, height = 160;
    BITMAPINFO info{}; info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width; info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32; info.bmiHeader.biCompression = BI_RGB;
    HDC dc = CreateCompatibleDC(nullptr); require(dc != nullptr, "recovery DIB DC");
    void* bits = nullptr;
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    require(bitmap && bits, "recovery full canvas");
    const auto old = SelectObject(dc, bitmap);
    std::memset(bits, 255, width * height * 4);
    const auto text = XShapeText_Create(10, 10, 260, 100, L"ABCD ABCD", nullptr);
    require(text != nullptr, "real type62 model");
    auto* widget = xcgui::ui::LookupWidget(text); require(widget != nullptr, "type62 internal consumer");
    widget->text_color = RGB(0, 0, 0); widget->text_align = 0;
    const int refs = XFont_GetRefCount(font);
    const auto saved = XC_GetDefaultFont();
    if (saved) XFont_AddRef(saved);
    if (use_default) XC_SetDefaultFont(font);
    else {
        xcgui::ui::SetWidgetFont(*widget, font);
        xcgui::ui::SetWidgetFont(*widget, font);
        require(widget->font == font && XFont_GetRefCount(font) == refs + 1, "element holds exactly one private font reference");
    }
    xcgui::ui::PaintWidget(text, dc, {});
    GdiFlush();
    auto* raw = static_cast<BYTE*>(bits);
    std::vector<BYTE> result(raw, raw + width * height * 4);
    require(std::any_of(result.begin(), result.end(), [](BYTE byte) { return byte != 255; }), "recovery really drew private glyphs");
    xcgui::ui::DestroyWidget(text);
    if (use_default) XC_SetDefaultFont(saved);
    if (saved) XFont_Release(saved);
    require(XFont_GetRefCount(font) == refs, "element/default destruction balances private reference");
    SelectObject(dc, old); DeleteObject(bitmap); DeleteDC(dc);
    return result;
}
void verify(HFONTX font, const std::vector<BYTE>& expected) {
    require(font != nullptr, "private font recovery succeeds");
    XFont_AddRef(font);
    font_info_ info{}; XFont_GetFontInfo(font, &info);
    require(std::wcscmp(info.name, L"XCPriv_20261207_A") == 0, "recovery private family");
    SIZE size[4]{};
    XC_GetTextSize(L"ABCD", 4, font, &size[0]); XC_GetTextShowSize(L"ABCD", 4, font, &size[1]);
    XC_GetTextShowSizeEx(L"ABCD", 4, font, 0, &size[2]); XC_GetTextShowRect(L"ABCD", 4, font, 0, 37, &size[3]);
    for (const auto& item : size) require(item.cx > 0 && item.cy > 0, "all four consumers recover");
    const auto pixels = paint(font, false);
    require(pixels == paint(font, true), "explicit element and default font consume same private glyphs");
    if (!expected.empty()) require(pixels == expected, "post-fault full canvas equals warmed private output");
    XFont_Destroy(font);
}
}
void* operator new(std::size_t size) {
    if (allocation_countdown == 0) { allocation_countdown = -1; allocation_injected = true; throw std::bad_alloc(); }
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
    if (fail_publish && object && object->kind == Kind::font) {
        fail_publish = false; publish_injected = true;
        if (throw_publish) throw std::bad_alloc();
        return 0;
    }
    return RegisterObjectActual(object);
}
}
int wmain(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    try {
        require(argc == 4, "fixtures, fresh fault directory and backend required");
        require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "fault subject isolation");
        const fs::path fixtures = fs::absolute(argv[1]), work = fs::absolute(argv[2]);
        require(!fs::exists(work), "fresh evidence directory"); fs::create_directories(work);
        const bool dwrite = std::wcscmp(argv[3], L"dwrite") == 0;
        require(dwrite || std::wcscmp(argv[3], L"gdi") == 0, "known backend");
        const auto good = work / "private-witness.ttf", bad = work / "bad-font.bin";
        require(CopyFileW((fixtures / good.filename()).c_str(), good.c_str(), TRUE) &&
                CopyFileW((fixtures / bad.filename()).c_str(), bad.c_str(), TRUE), "private input copies");
        std::ifstream input(good, std::ios::binary);
        std::vector<BYTE> bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        require(!bytes.empty(), "caller-owned fixture bytes");
        input.close();
        require(XInitXCGUI(dwrite) && (XC_IsEnableD2D() != FALSE) == dwrite, "real fault-test backend");
        // Initialize all lazy defaults before taking the stable count baseline.
        XC_GetDefaultFont();
        const auto baseline = XC_GetHandleCount();
        unsigned publications = 0, allocations = 0;
        for (int loader = 0; loader < 3; ++loader) {
            auto warm = create(loader, good, bytes); require(warm != nullptr, "warm private path"); XFont_AddRef(warm);
            const auto expected = paint(warm, false); require(expected == paint(warm, true), "warm direct consumers agree");
            XFont_Destroy(warm);
            // Both original backends retain their system font cache file lock
            // after glyph rendering. Require rollback to this warmed state;
            // the parent runner checks exclusive access after process exit.
            const bool writable = exclusive(good);
            std::printf("WARM|source=%d|file-exclusive=%d\n", loader, writable);
            for (bool throws : {false, true}) {
                const auto before = counts();
                for (int repeat = 0; repeat < 8; ++repeat) {
                    fail_publish = true; throw_publish = throws; publish_injected = false;
                    require(!create(loader, good, bytes) && publish_injected, "real private font publication failure");
                    ++publications; require(exclusive(good) == writable, "publication rollback file state");
                    require(XC_GetHandleCount() == baseline && counts() == before, "publication rollback registry/native counts");
                }
                verify(create(loader, good, bytes), expected);
            }
            const auto before = counts(); bool complete = false; unsigned path_faults = 0;
            for (int nth = 0; nth < 128; ++nth) {
                allocation_injected = false; allocation_countdown = nth;
                const auto font = create(loader, good, bytes); allocation_countdown = -1;
                if (allocation_injected) {
                    ++allocations; ++path_faults; require(font == nullptr, "failed owning allocation returns null");
                } else { verify(font, expected); complete = true; }
                require(exclusive(good) == writable, "allocation rollback file state");
                const auto after = counts();
                if (!(before == after)) std::fprintf(stderr, "RESOURCE_DELTA loader=%d nth=%d handles=%lu->%lu gdi=%lu->%lu user=%lu->%lu\n",
                    loader, nth, before.handles, after.handles, before.gdi, after.gdi, before.user, after.user);
                require(before == after && XC_GetHandleCount() == baseline, "allocation rollback counts");
                if (complete) break;
            }
            require(complete && path_faults > 0, "complete actual allocation sweep");
            verify(create(loader, good, bytes), expected);
            std::printf("RECOVERY|backend=%s|source=%d|allocation-failures=%u|full-canvas=1\n", dwrite ? "dwrite" : "gdi", loader, path_faults);
        }
        require(!XFont_CreateFromFile(bad.c_str(), 12, 0), "real native bad-font rejection");
        require(exclusive(bad), "bad input file released");
        const auto bad_resource = FindResourceW(nullptr, MAKEINTRESOURCEW(303), RT_RCDATA);
        require(bad_resource != nullptr, "bad resource exists");
        const auto bad_data = LockResource(LoadResource(nullptr, bad_resource));
        const auto bad_size = SizeofResource(nullptr, bad_resource);
        require(bad_size == 22 && std::memcmp(bad_data, "XC_PRIVATE_FONT_BAD", 19) == 0, "exact malformed resource bytes");
        const auto rejected = XFont_CreateFromRes(303, RT_RCDATA, 12, 0, nullptr);
        if (rejected) {
            font_info_ info{}; XFont_GetFontInfo(rejected, &info);
            std::printf("BAD_RESOURCE_CREATED|size=%d|style=%d|name=%ls\n", info.nSize, info.nStyle, info.name);
            Gdiplus::PrivateFontCollection system;
            const auto added = system.AddMemoryFont(bad_data, static_cast<INT>(bad_size));
            std::printf("SYSTEM_BAD_RESOURCE|added=%d|families=%d\n", added, system.GetFamilyCount());
            XFont_Destroy(rejected);
        }
        require(!rejected, "bad native resource rollback");
        require(XC_GetHandleCount() == baseline, "all private failures restored registry");
        XExitXCGUI();
        std::printf("FILE_AFTER_XEXIT|exclusive=%d\n", exclusive(good));
        std::printf("RESULT=PASS checks=%d publications=%u allocations=%u\n", test_support::checks, publications, allocations);
        return 0;
    } catch (const std::exception& error) {
        allocation_countdown = -1; std::fprintf(stderr, "FAIL private font failure/recovery: %s\n", error.what()); return 1;
    }
}
