// One isolated process per backend/source/lifetime input. Build does not run it.
// The original variant always uses the existing pinned absolute-path gate.
#include "oracle_support.h"
#include <objidl.h>
#include <gdiplus.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <sstream>

using test_support::require;
namespace fs = std::filesystem;
static const char* stage = "entry";
static unsigned missing = 0;
static int query_mask = 3;
static std::map<std::string, unsigned> calls;
static void mark(const char* value) { stage = value; std::printf("STAGE|%s\n", value); }
static LONG WINAPI crash(EXCEPTION_POINTERS* info) {
    std::fprintf(stderr, "NATIVE_EXCEPTION|stage=%s|code=0x%08lX\n", stage, info->ExceptionRecord->ExceptionCode);
    std::fflush(stderr);
    return EXCEPTION_EXECUTE_HANDLER;
}
template<class F> struct Tracked {
    const char* name;
    F fn = nullptr;
    template<class... A> auto operator()(A... args) const -> decltype(fn(args...)) {
        ++calls[name]; return fn(args...);
    }
};
#define FONT_APIS(X) \
 X(XInitXCGUI) X(XExitXCGUI) X(XC_IsEnableD2D) X(XC_GetDWriteFactory) X(XC_GetHandleCount) \
 X(XFont_CreateEx) X(XFont_CreateFromFile) X(XFont_CreateFromMem) X(XFont_CreateFromRes) X(XFont_CreateFromFont) \
 X(XFont_GetFont) X(XFont_GetFontInfo) X(XFont_GetLOGFONTW) X(XFont_Destroy) \
 X(XFont_AddRef) X(XFont_Release) X(XFont_GetRefCount) X(XFont_EnableAutoDestroy) \
 X(XC_GetDefaultFont) X(XC_SetDefaultFont) X(XC_GetObjectType) X(XC_IsHXCGUI) \
 X(XC_GetTextSize) X(XC_GetTextShowSize) X(XC_GetTextShowSizeEx) X(XC_GetTextShowRect) \
 X(XWnd_Create) X(XWnd_GetHWND) X(XWnd_DestroyWindow) X(XWnd_ShowWindow) X(XWnd_SetDPI) X(XWnd_Redraw) \
 X(XShapeText_Create) X(XShapeText_SetTextColor)
struct Api {
#define DECLARE(name) Tracked<decltype(&::name)> name{#name};
    FONT_APIS(DECLARE)
#undef DECLARE
    void bind(HMODULE module) {
#ifdef FONT_PRIVATE_LINKED
        (void)module;
#define BIND(name) name.fn = &::name;
#else
#define BIND(name) \
        name.fn = reinterpret_cast<decltype(name.fn)>(GetProcAddress(module, #name)); \
        if (!name.fn) { std::printf("MISSING|%s\n", #name); ++missing; }
#endif
        FONT_APIS(BIND)
#undef BIND
        require(missing == 0, "all private-font and direct-consumer exports present");
    }
};
static Api api;
struct NativeFontAccess : Gdiplus::Font {
    static Gdiplus::GpFont* Get(const Gdiplus::Font& font) {
        return font.*(&NativeFontAccess::nativeFont);
    }
};
static int CALLBACK installed_family(const LOGFONTW* info, const TEXTMETRICW*, DWORD, LPARAM found) {
    if (_wcsicmp(info->lfFaceName, L"XCPriv_20261207_A") == 0) *reinterpret_cast<bool*>(found) = true;
    return 1;
}
static void check_uninstalled(bool dwrite) {
    HDC dc = CreateCompatibleDC(nullptr); require(dc != nullptr, "installed-family DC");
    LOGFONTW query{}; query.lfCharSet = DEFAULT_CHARSET;
    wcscpy_s(query.lfFaceName, L"XCPriv_20261207_A");
    bool found = false;
    EnumFontFamiliesExW(dc, &query, installed_family, reinterpret_cast<LPARAM>(&found), 0);
    DeleteDC(dc);
    require(!found, "private witness must not be installed in GDI");
    if (dwrite) {
        auto* factory = reinterpret_cast<IDWriteFactory*>(api.XC_GetDWriteFactory());
        require(factory != nullptr, "actual system-font query factory");
        Microsoft::WRL::ComPtr<IDWriteFontCollection> system;
        UINT32 index = 0; BOOL exists = TRUE;
        require(SUCCEEDED(factory->GetSystemFontCollection(&system, FALSE)) &&
                SUCCEEDED(system->FindFamilyName(L"XCPriv_20261207_A", &index, &exists)) && !exists,
                "private witness must not be in DirectWrite system collection");
    }
    std::printf("OBS|fixture.installed|0\n");
}
static bool exclusive_file(const fs::path& path) {
    const auto file = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    require(CloseHandle(file) != FALSE, "close exclusive file observation");
    return true;
}
static std::string utf8(const wchar_t* text) {
    const int count = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    require(count > 0, "UTF-8 name length");
    std::string result(static_cast<std::size_t>(count), '\0');
    require(WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), count, nullptr, nullptr) == count, "UTF-8 name");
    result.pop_back(); return result;
}
static fs::path allowed_output(const wchar_t* path) {
    const fs::path root = fs::weakly_canonical(fs::u8path(FONT_PRIVATE_TASK_ROOT));
    const fs::path result = fs::weakly_canonical(fs::absolute(path));
    const auto relative = result.lexically_relative(root);
    require(!relative.empty() && *relative.begin() != L".." && result != root, "output confined to owner write domain");
    require(!fs::exists(result), "preserve previous process evidence");
    fs::create_directories(result);
    return result;
}
struct Output { DWORD before = 0xcafe0123; SIZE size{123, 456}; DWORD after = 0xcafe3210; };
struct FormatOrder {
    bool present = false, rectangle = false, show = false;
    unsigned flags = 0;
};
static FormatOrder format_order_input(const std::wstring& lifetime) {
    const wchar_t* primers[] = {L"aligned", L"rectangle"};
    const wchar_t* targets[] = {L"plain", L"show"};
    const wchar_t* modes[] = {L"reset", L"nowrap", L"trim"};
    const unsigned flags[] = {0, 0x2a, 0x8005};
    for (int primer = 0; primer < 2; ++primer) {
        for (int target = 0; target < 2; ++target) {
            for (int mode = 0; mode < 3; ++mode) {
                if (lifetime == std::wstring(L"order-") + primers[primer] + L"-" + targets[target] + L"-" + modes[mode]) {
                    return {true, primer == 1, target == 1, flags[mode]};
                }
            }
        }
    }
    require(lifetime.rfind(L"order-", 0) != 0, "known format-order input");
    return {};
}
static void order_measure(const char* label, const char* text_label, const std::wstring& text,
                          HFONTX font, const FormatOrder& order, bool prime) {
    Output out;
    const int length = static_cast<int>(text.size());
    if (prime && order.rectangle) api.XC_GetTextShowRect(text.c_str(), length, font, static_cast<int>(order.flags), 37, &out.size);
    else if (prime) api.XC_GetTextShowSizeEx(text.c_str(), length, font, static_cast<int>(order.flags), &out.size);
    else if (order.show) api.XC_GetTextShowSize(text.c_str(), length, font, &out.size);
    else api.XC_GetTextSize(text.c_str(), length, font, &out.size);
    require(out.before == 0xcafe0123 && out.after == 0xcafe3210, "format-order output guards");
    std::printf("OBS|order.%s.%s|%ld,%ld\n", label, text_label, out.size.cx, out.size.cy);
}
static void order_family(const char* label, HFONTX font, int baseline) {
    require(font != nullptr && api.XFont_GetRefCount(font) == 0 && api.XC_GetHandleCount() == baseline + 1,
            "one fresh refs0 format-order font");
    font_info_ info{};
    api.XFont_GetFontInfo(font, &info);
    require(std::wcscmp(info.name, L"XCPriv_20261207_A") == 0, "format-order exact private family");
    std::printf("OBS|order.%s.info|%d,%d,%s\n", label, info.nSize, info.nStyle, utf8(info.name).c_str());
}
template<class CreateFont>
static void format_order(HFONTX& font, int baseline, const FormatOrder& order, CreateFont create_font) {
    std::wstring texts[] = {L"ABCD\tABCD  ", L"", L""};
    const char* names[] = {"short", "words", "unbroken"};
    for (int i = 0; i < 600; ++i) { texts[1] += L"ABCD "; texts[2] += L"ABCD"; }
    std::printf("OBS|order.spec|%s,%s,%u,%d\n", order.rectangle ? "rectangle" : "aligned",
                order.show ? "show" : "plain", order.flags, order.rectangle ? 37 : 10000);
    for (int t = 0; t < 3; ++t) std::printf("OBS|order.text.%s.length|%zu\n", names[t], texts[t].size());
    const auto destroy = [&]() {
        api.XFont_Destroy(font); font = nullptr;
        require(api.XC_GetHandleCount() == baseline, "format-order font/collection released");
    };
    // No query()/dimensions() before these calls: those helpers themselves
    // invoke aligned/rectangle and would contaminate the fresh control.
    mark("format-fresh-before");
    order_family("fresh-before", font, baseline);
    for (int t = 0; t < 3; ++t) order_measure("fresh-before", names[t], texts[t], font, order, false);
    destroy();
    font = create_font();
    mark("format-reuse-before");
    order_family("reuse", font, baseline);
    for (int t = 0; t < 3; ++t) order_measure("reuse-before", names[t], texts[t], font, order, false);
    mark("format-prime-reuse-after");
    for (int t = 0; t < 3; ++t) {
        order_measure("prime", names[t], texts[t], font, order, true);
        order_measure("reuse-after", names[t], texts[t], font, order, false);
    }
    destroy();
    font = create_font();
    mark("format-fresh-after");
    order_family("fresh-after", font, baseline);
    for (int t = 0; t < 3; ++t) order_measure("fresh-after", names[t], texts[t], font, order, false);
    mark("destroy-font");
    destroy();
}
static void dimensions(const char* label, HFONTX font) {
    font_info_ font_info{};
    api.XFont_GetFontInfo(font ? font : api.XC_GetDefaultFont(), &font_info);
    const wchar_t* texts[] = {L"ABCD", L"ABCD ABCD", L"A\tB  ", L"A\nB", L"ABCD\u4e2d\u6587"};
    for (int t = 0; t < 5; ++t) {
        for (int length : {static_cast<int>(std::wcslen(texts[t])), -1, 0}) {
            Output out[4];
            api.XC_GetTextSize(texts[t], length, font, &out[0].size);
            api.XC_GetTextShowSize(texts[t], length, font, &out[1].size);
            api.XC_GetTextShowSizeEx(texts[t], length, font, 0, &out[2].size);
            api.XC_GetTextShowRect(texts[t], length, font, 0, 37, &out[3].size);
            for (int k = 0; k < 4; ++k) {
                require(out[k].before == 0xcafe0123 && out[k].after == 0xcafe3210, "measurement output guards");
                std::printf("OBS|%s.measure.%d.%d.%d|%ld,%ld\n", label, t, length, k, out[k].size.cx, out[k].size.cy);
                if (font_info.nSize > 0 && t == 0 && length == 4 && (out[k].size.cx <= 0 || out[k].size.cy <= 0)) {
                    auto* native = static_cast<Gdiplus::Font*>(api.XFont_GetFont(font ? font : api.XC_GetDefaultFont()));
                    if (native) {
                        HDC dc = GetDC(nullptr);
                        {
                            Gdiplus::Graphics graphics(dc);
                            Gdiplus::StringFormat local(Gdiplus::StringFormatFlagsNoFitBlackBox |
                                                       Gdiplus::StringFormatFlagsLineLimit | Gdiplus::StringFormatFlagsNoClip);
                            Gdiplus::RectF rect(0, 0, 10000, 10000), bounds;
                            const auto result = graphics.MeasureString(texts[t], length, native, rect, &local, &bounds);
                            std::printf("TRACE|zero-measure|api=%d|native-local-status=%d|width=%.6f|height=%.6f\n", k, result, bounds.Width, bounds.Height);
                        }
                        ReleaseDC(nullptr, dc);
                    }
                    require(false, "private font really measured");
                }
            }
        }
    }
}
static void query(const char* label, HFONTX font) {
    font_info_ info{};
    api.XFont_GetFontInfo(font, &info);
    std::printf("OBS|%s.info|%d,%d,%s\n", label, info.nSize, info.nStyle, utf8(info.name).c_str());
    require(std::wcscmp(info.name, L"XCPriv_20261207_A") == 0, "exact private family, reject installed fallback");
    require(api.XC_GetObjectType(font) == 84 && api.XC_IsHXCGUI(font, static_cast<XC_OBJECT_TYPE>(84)), "font object type and chain");
    void* native = api.XFont_GetFont(font);
    std::printf("OBS|%s.getfont|%d\n", label, native != nullptr);
    if (query_mask & 1) {
    struct GuardedLF { DWORD before = 0xcafe0123; LOGFONTW lf{}; DWORD after = 0xcafe3210; } output;
    std::memset(&output.lf, 0x5a, sizeof(output.lf));
    const auto original_lf = output.lf;
    HDC dc = CreateCompatibleDC(nullptr);
    require(dc != nullptr, "query DC");
    const auto ok = api.XFont_GetLOGFONTW(font, dc, &output.lf);
    DeleteDC(dc);
    require(output.before == 0xcafe0123 && output.after == 0xcafe3210, "LOGFONT output guards");
    std::printf("OBS|%s.logfont|%d,%d\n", label, ok != FALSE, std::memcmp(&original_lf, &output.lf, sizeof(LOGFONTW)) == 0);
    if (ok) {
        std::printf("OBS|%s.logfont.value|%ld,%ld,%u,%u,%u,%s\n", label, output.lf.lfHeight, output.lf.lfWeight,
                    output.lf.lfItalic, output.lf.lfUnderline, output.lf.lfStrikeOut, utf8(output.lf.lfFaceName).c_str());
    }
    }
    if (native && (query_mask & 2)) {
        auto* gp = static_cast<Gdiplus::Font*>(native);
        Gdiplus::GpFontFamily* family = nullptr;
        wchar_t name[LF_FACESIZE]{};
        // GdipGetFamily returns the font-owned family (no AddRef); query the
        // borrowed handle without running FontFamily's owning destructor.
        const auto family_status = Gdiplus::DllExports::GdipGetFamily(NativeFontAccess::Get(*gp), &family);
        if (info.nSize <= 0) {
            std::printf("OBS|%s.native-invalid|%d\n", label, family_status);
            require(family_status == Gdiplus::InvalidParameter, "nonpositive native size is explicitly unusable");
        } else {
        require(family_status == Gdiplus::Ok &&
                Gdiplus::DllExports::GdipGetFamilyName(family, name, 0) == Gdiplus::Ok, "actual native family");
        std::printf("OBS|%s.native|%s,%.6f,%d,%d\n", label, utf8(name).c_str(), gp->GetSize(), gp->GetStyle(), gp->GetUnit());
        require(std::wcscmp(name, L"XCPriv_20261207_A") == 0, "native family is private");
        }
    }
    dimensions(label, font);
}
static std::vector<BYTE> bridge_canvas(const fs::path& output, const char* name, Gdiplus::Font* font) {
    require(font != nullptr && font->GetLastStatus() == Gdiplus::Ok, "usable bridge native Font");
    Gdiplus::Bitmap image(256, 96, PixelFormat32bppARGB);
    require(image.GetLastStatus() == Gdiplus::Ok && image.SetResolution(96.0f, 96.0f) == Gdiplus::Ok, "bridge 96-DPI canvas");
    {
        Gdiplus::Graphics graphics(&image);
        require(graphics.GetLastStatus() == Gdiplus::Ok &&
                graphics.Clear(Gdiplus::Color(255, 255, 255, 255)) == Gdiplus::Ok &&
                graphics.SetTextRenderingHint(Gdiplus::TextRenderingHintSingleBitPerPixelGridFit) == Gdiplus::Ok,
                "bridge controlled graphics");
        Gdiplus::SolidBrush brush(Gdiplus::Color(255, 0, 0, 0));
        require(graphics.DrawString(L"ABCD ABCD\nABCD", -1, font, Gdiplus::PointF(2, 2), &brush) == Gdiplus::Ok,
                "bridge draws actual private glyphs");
        graphics.Flush(Gdiplus::FlushIntentionSync);
        require(graphics.GetLastStatus() == Gdiplus::Ok, "bridge glyph flush");
    }
    Gdiplus::BitmapData data{};
    Gdiplus::Rect rect(0, 0, 256, 96);
    require(image.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) == Gdiplus::Ok, "bridge full canvas bytes");
    std::vector<BYTE> pixels(256 * 96 * 4);
    for (int y = 0; y < 96; ++y) {
        std::memcpy(pixels.data() + static_cast<std::size_t>(y) * 256 * 4,
                    static_cast<BYTE*>(data.Scan0) + static_cast<std::ptrdiff_t>(y) * data.Stride, 256 * 4);
    }
    require(image.UnlockBits(&data) == Gdiplus::Ok, "bridge release canvas lock");
    bool ink = false;
    for (std::size_t i = 0; i < pixels.size(); ++i) if (i % 4 != 3 && pixels[i] != 255) ink = true;
    require(ink, "bridge private glyphs are not blank");
    std::ofstream file(output / name, std::ios::binary);
    file.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
    require(bool(file), "save full bridge canvas");
    return pixels;
}
static void scene(HFONTX font, int dpi, const fs::path& output);
static void clone_bridge(HFONTX& font, int baseline, const std::wstring& source, const std::wstring& lifetime,
                         const fs::path& font_file, const fs::path& output) {
    require(font != nullptr && api.XFont_GetRefCount(font) == 0 && api.XC_GetHandleCount() == baseline + 1,
            "one bridge source font");
    mark("bridge-source-access");
    query("bridge.source", font);
    auto* original = static_cast<Gdiplus::Font*>(api.XFont_GetFont(font));
    std::vector<BYTE> reference;
    std::string images;
    if (original) {
        std::printf("OBS|bridge.canvas|256,96\n");
        reference = bridge_canvas(output, "source.bgra", original);
        images = "source.bgra";
    }
    std::printf("OBS|bridge.backing-retained|%d\n", source != L"file");
    mark("bridge-clone-create");
    HFONTX clone = api.XFont_CreateFromFont(original);
    std::printf("OBS|bridge.clone.present|%d\n", clone != nullptr);
    std::printf("OBS|bridge.outcome|%s\n", clone ? "cloned" : original ? "clone-rejected" : "no-native");
    std::printf("OBS|bridge.scene|%d\n", clone ? 96 : 0);
    require(api.XC_GetHandleCount() == baseline + (clone ? 2 : 1), "bridge publication handle count");
    const auto destroy_source = [&]() {
        mark("bridge-source-destroy");
        api.XFont_Destroy(font); font = nullptr;
        require(api.XC_GetHandleCount() == baseline + (clone ? 1 : 0), "source and collection destruction observed");
        if (source == L"file") std::printf("OBS|bridge.file.exclusive-after-source|%d\n", exclusive_file(font_file));
    };
    if (clone) {
        mark("bridge-clone-access");
        auto* copied = static_cast<Gdiplus::Font*>(api.XFont_GetFont(clone));
        std::printf("OBS|bridge.clone.distinct|%d\n", copied && copied != original);
        require(original && copied && copied != original && api.XFont_GetRefCount(clone) == 0, "distinct refs0 native clone");
        query("bridge.clone-before", clone);
        require(bridge_canvas(output, "clone-before.bgra", copied) == reference, "clone matches source full glyph canvas");
        images += ",clone-before.bgra";
        if (lifetime == L"clone-source-first") {
            destroy_source();
            mark("bridge-after-source-destroy");
            query("bridge.clone-after", clone);
            require(bridge_canvas(output, "clone-after.bgra", copied) == reference, "clone survives source Font and collection destruction");
            images += ",clone-after.bgra";
        }
        mark("bridge-type62-clone");
        // Keep one explicit reference while the scene temporarily publishes
        // the clone as default. Restoring the default must not destroy it.
        api.XFont_AddRef(clone);
        scene(clone, 96, output);
        mark("bridge-clone-destroy");
        api.XFont_Destroy(clone); clone = nullptr;
        require(api.XC_GetHandleCount() == baseline + (font ? 1 : 0), "clone destruction observed");
        if (font) {
            mark("bridge-after-clone-destroy");
            query("bridge.source-after", font);
            require(bridge_canvas(output, "source-after.bgra", original) == reference, "source survives clone destruction");
            images += ",source-after.bgra";
        }
    }
    if (font) destroy_source();
    mark("destroy-font");
    require(api.XC_GetHandleCount() == baseline, "bridge restores handle baseline");
    if (source == L"file") {
        std::printf("OBS|bridge.file.exclusive-after-both|%d\n", exclusive_file(font_file));
    }
    std::printf("OBS|bridge.images|%s\n", images.c_str());
}
static std::vector<BYTE> capture(HWND window, const fs::path& output) {
    RECT client{};
    require(GetClientRect(window, &client) != FALSE && client.right > 0 && client.bottom > 0, "real client dimensions");
    const int width = client.right, height = client.bottom;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width; info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32; info.bmiHeader.biCompression = BI_RGB;
    void* raw = nullptr;
    HDC target = GetDC(window), memory = CreateCompatibleDC(target);
    require(target && memory, "client DCs");
    HBITMAP bitmap = CreateDIBSection(target, &info, DIB_RGB_COLORS, &raw, nullptr, 0);
    require(bitmap && raw, "full client DIB");
    const auto old = SelectObject(memory, bitmap);
    require(BitBlt(memory, 0, 0, width, height, target, 0, 0, SRCCOPY) != FALSE, "capture painted full client");
    GdiFlush();
    std::vector<BYTE> bytes(static_cast<BYTE*>(raw), static_cast<BYTE*>(raw) + static_cast<std::size_t>(width) * height * 4);
    SelectObject(memory, old); DeleteObject(bitmap); DeleteDC(memory); ReleaseDC(window, target);
    std::ofstream file(output, std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    require(bool(file), "save full client bytes");
    return bytes;
}
static void pump(HWND window) {
    InvalidateRect(window, nullptr, FALSE); UpdateWindow(window);
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message); DispatchMessageW(&message);
    }
    GdiFlush();
}
static void scene(HFONTX font, int dpi, const fs::path& output) {
    const int before = api.XFont_GetRefCount(font);
    const auto previous = api.XC_GetDefaultFont();
    if (previous) api.XFont_AddRef(previous);
    const auto draw = [&](const wchar_t* name, bool observe) {
        mark("create-type62-window");
        HWINDOW window = api.XWnd_Create(50, 50, 360, 200, L"Private font witness", nullptr, 0);
        require(window != nullptr, "type62 host");
        api.XWnd_SetDPI(window, dpi);
        HWND native = api.XWnd_GetHWND(window);
        require(native != nullptr, "actual native window");
        const auto text = api.XShapeText_Create(10, 10, 260, 100, L"ABCD ABCD", window);
        require(text != nullptr, "type62 text shape");
        api.XShapeText_SetTextColor(text, 0xff000000);
        api.XWnd_ShowWindow(window, SW_SHOWNOACTIVATE);
        require(IsWindowVisible(native) != FALSE, "visible type62 witness");
        api.XWnd_Redraw(window, TRUE);
        pump(native);
        RECT client{};
        require(GetClientRect(native, &client) != FALSE, "scene client rectangle");
        if (observe) {
            std::printf("OBS|scene.canvas|%ld,%ld\n", client.right, client.bottom);
            std::printf("OBS|scene.font-extra-refs|%d\n", api.XFont_GetRefCount(font) - before - 1);
        }
        auto pixels = capture(native, output / name);
        mark("destroy-type62-window");
        api.XWnd_DestroyWindow(window);
        require(!IsWindow(native), "native window destroyed");
        return pixels;
    };
    HFONTX fallback = api.XFont_CreateEx(L"Arial", 12, 0);
    require(fallback != nullptr, "explicit installed-font control");
    api.XC_SetDefaultFont(fallback);
    const auto empty = draw(L"before-private.bgra", false);
    // Construct both controls after selecting their fonts, keeping geometry
    // and input equal and using an explicitly opaque text color.
    api.XC_SetDefaultFont(font);
    require(api.XC_GetDefaultFont() == font, "type62 selects actual private default");
    require(api.XFont_GetRefCount(font) == before + 1, "private default owns font reference");
    api.XC_SetDefaultFont(font);
    require(api.XFont_GetRefCount(font) == before + 1, "same private default no duplicate ref");
    const auto private_pixels = draw(L"private.bgra", true);
    require(private_pixels != empty, "private type62 glyphs differ from system fallback");
    api.XC_SetDefaultFont(previous);
    if (previous) api.XFont_Release(previous);
    require(api.XFont_GetRefCount(font) == before, "restored default releases private reference");
}

int wmain(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    SetUnhandledExceptionFilter(crash);
    try {
        // DLL is accepted only for rebuilt dynamic mode. Original ignores it and
        // always loads the exact pinned file after integrity and isolation checks.
        require(argc == 10 || argc == 11, "args: dll fixtures resource-module output backend source size style lifetime [diagnostic-query-mask]");
        if (argc == 11) query_mask = _wtoi(argv[10]);
        const fs::path fixtures = fs::absolute(argv[2]), resource = fs::absolute(argv[3]);
        const fs::path output = allowed_output(argv[4]);
        const bool dwrite = std::wcscmp(argv[5], L"dwrite") == 0;
        require(dwrite || std::wcscmp(argv[5], L"gdi") == 0, "backend");
        const std::wstring source = argv[6], lifetime = argv[9];
        const auto order = format_order_input(lifetime);
        const bool bridge = lifetime == L"clone-source-first" || lifetime == L"clone-copy-first";
        const int size = _wtoi(argv[7]), style = _wtoi(argv[8]);
        std::printf("OBS|input.backend|%s\n", dwrite ? "dwrite" : "gdi");
        std::printf("OBS|input.source|%s\n", utf8(source.c_str()).c_str());
        std::printf("OBS|input.lifetime|%s\n", utf8(lifetime.c_str()).c_str());
        std::printf("OBS|input.size|%d\n", size);
        std::printf("OBS|input.style|%d\n", style);
        const fs::path font_file = output / "private-witness.ttf";
        require(CopyFileW((fixtures / "private-witness.ttf").c_str(), font_file.c_str(), TRUE) != FALSE, "isolated caller file copy");
        HMODULE module = nullptr;
        mark("integrity-and-load");
#ifdef XCGUI_ORIGINAL_ORACLE
        require(test_support::absent(L"XCGUI_rebuilt.dll"), "original process excludes rebuilt");
        const fs::path original = L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll";
        require(test_support::digest_file(original) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "pinned original gate");
        module = LoadLibraryW(original.c_str());
        require(module != nullptr, "load gated original");
        wchar_t loaded[32768]{};
        require(GetModuleFileNameW(module, loaded, 32768) && fs::equivalent(loaded, original), "loaded exact original path");
#elif defined(FONT_PRIVATE_LINKED)
        require(test_support::absent(L"XCGUI.dll"), "linked consumer excludes original");
        const auto dll = fs::absolute(argv[1]);
        module = GetModuleHandleW(L"XCGUI_rebuilt.dll");
        require(module != nullptr, "fresh import-library consumer has rebuilt module");
        wchar_t loaded[32768]{};
        require(GetModuleFileNameW(module, loaded, 32768) && fs::equivalent(loaded, dll), "linked exact package DLL");
#else
        require(test_support::absent(L"XCGUI.dll"), "rebuilt process excludes original");
        const auto dll = fs::absolute(argv[1]);
        require(dll.filename() == L"XCGUI_rebuilt.dll", "only rebuilt DLL accepted");
        module = LoadLibraryExW(dll.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        require(module != nullptr, "load rebuilt candidate");
        wchar_t loaded[32768]{};
        require(GetModuleFileNameW(module, loaded, 32768) && fs::equivalent(loaded, dll), "loaded exact rebuilt candidate");
#endif
        mark("bind-exports");
        api.bind(module);
        mark("init");
        require(api.XInitXCGUI(dwrite ? TRUE : FALSE) != FALSE, "single initialization");
        require((api.XC_IsEnableD2D() != FALSE) == dwrite, "backend really selected");
        check_uninstalled(dwrite);
        const int baseline = api.XC_GetHandleCount();
        HFONTX saved = api.XC_GetDefaultFont();
        if (saved) api.XFont_AddRef(saved);
        HMODULE resource_module = nullptr;
        std::vector<BYTE> input;
        // Process-exit cases deliberately keep caller storage until Windows
        // tears down the process, after DLL detach. A local vector would free
        // borrowed GDI+ bytes before that boundary and invalidate this input.
        void* process_input = nullptr;
        const bool memory_source = source == L"memory" || source == L"bad-memory" || source == L"truncated-memory" || source == L"empty-memory";
        const bool file_source = source == L"file" || source == L"missing" || source == L"bad-file";
        if (memory_source) {
            const auto path = source == L"bad-memory" ? fixtures / "bad-font.bin" : source == L"truncated-memory" ? fixtures / "truncated-font.ttf" : font_file;
            std::ifstream file(path, std::ios::binary);
            require(bool(file), "read caller bytes");
            input.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
            if (source == L"empty-memory") input.clear();
            if (lifetime == L"exit-live" && !input.empty()) {
                process_input = VirtualAlloc(nullptr, input.size(), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
                require(process_input != nullptr, "caller bytes retained through process teardown");
                std::memcpy(process_input, input.data(), input.size());
            }
        } else if (!file_source) {
            require(source == L"res-int" || source == L"res-string" || source == L"res-null" || source == L"res-high-id" || source == L"res-missing" || source == L"res-bad", "known source scenario");
            if (source != L"res-null") {
                resource_module = LoadLibraryExW(resource.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE);
                require(resource_module != nullptr, "resource fixture module");
            }
        }
        const auto create_font = [&]() -> HFONTX {
            if (file_source) {
                const auto path = source == L"missing" ? fixtures / "absent.ttf" : source == L"bad-file" ? fixtures / "bad-font.bin" : font_file;
                return api.XFont_CreateFromFile(path.c_str(), size, style);
            }
            if (memory_source) return api.XFont_CreateFromMem(process_input ? process_input : input.data(), static_cast<UINT>(input.size()), size, style);
            const int id = source == L"res-string" ? 302 : source == L"res-high-id" ? 0x10000 + 301 : source == L"res-missing" ? 9099 : source == L"res-bad" ? 303 : 301;
            return api.XFont_CreateFromRes(id, source == L"res-string" ? L"XCFONT" : MAKEINTRESOURCEW(10), size, style, resource_module);
        };
        mark("create-private");
        HFONTX font = create_font();
        std::printf("OBS|create.present|%d\n", font != nullptr);
        if (order.present) {
            require(source == L"file" || source == L"memory" || source == L"res-int", "format-order normal source");
            format_order(font, baseline, order, create_font);
        } else if (bridge) {
            require(source == L"file" || source == L"memory" || source == L"res-int", "bridge normal source");
            clone_bridge(font, baseline, source, lifetime, font_file, output);
        } else if (!font) {
            require(api.XC_GetHandleCount() == baseline, "creation failure leaves no handles");
            require(size <= 0 || (source != L"file" && source != L"memory" && source != L"res-int" && source != L"res-string" && source != L"res-null" && source != L"res-high-id"), "normal input created real private font");
        } else {
            require(api.XFont_GetRefCount(font) == 0, "new private font refs0");
            require(api.XC_GetHandleCount() == baseline + 1, "one published font handle");
            query("initial", font);
            if (source == L"file") std::printf("OBS|file.exclusive-while-live|%d\n", exclusive_file(font_file));
            if (source == L"memory" && !dwrite) std::printf("OBS|memory.caller-retained|1\n");
            if (lifetime == L"copied-input") {
                require(dwrite && (source == L"memory" || source.rfind(L"res-", 0) == 0), "copied-input scenario only DWrite memory/resource");
                mark("release-caller-input");
                std::fill(input.begin(), input.end(), static_cast<BYTE>(0xcc)); input.clear(); input.shrink_to_fit();
                if (resource_module) { require(FreeLibrary(resource_module) != FALSE, "resource module unload"); resource_module = nullptr; }
                query("after-input-release", font);
            } else {
                require(lifetime == L"destroy" || lifetime == L"exit-live" || lifetime == L"after-xexit" || lifetime == L"unload-live" ||
                        lifetime == L"scene96" || lifetime == L"scene144" || lifetime == L"release" || lifetime == L"auto-disabled", "known lifetime scenario");
            }
            mark("default-hold");
            api.XFont_AddRef(font);
            api.XC_SetDefaultFont(font);
            require(api.XC_GetDefaultFont() == font && api.XFont_GetRefCount(font) == 2, "default owns private font");
            api.XC_SetDefaultFont(font);
            require(api.XFont_GetRefCount(font) == 2, "same default is idempotent");
            dimensions("default", nullptr);
            api.XC_SetDefaultFont(saved);
            require(api.XFont_GetRefCount(font) == 1, "restore default releases private reference");
            if (lifetime == L"scene96" || lifetime == L"scene144") scene(font, lifetime == L"scene96" ? 96 : 144, output);
            mark("last-private-access");
            query("last", font);
            if (lifetime == L"auto-disabled") {
                api.XFont_EnableAutoDestroy(font, FALSE);
                api.XFont_Release(font);
                require(api.XC_GetObjectType(font) == 84 && api.XFont_GetRefCount(font) == 0, "auto-destroy disabled retains refs0 font");
                api.XFont_Release(font);
                require(api.XFont_GetRefCount(font) == -1, "disabled auto-destroy keeps signed negative references");
                query("auto-disabled", font);
            }
            if (lifetime != L"exit-live" && lifetime != L"after-xexit" && lifetime != L"unload-live") {
                mark("destroy-font");
                if (lifetime == L"release") api.XFont_Release(font);
                else api.XFont_Destroy(font);
                font = nullptr;
                require(api.XC_GetHandleCount() == baseline, "font destruction restores handle baseline");
                if (source == L"file") {
                    std::printf("OBS|file.exclusive-after-destroy|%d\n", exclusive_file(font_file));
                }
            }
        }
        if (saved) api.XFont_Release(saved);
        if (lifetime != L"unload-live" && lifetime != L"exit-live") {
            mark("xexit");
            api.XExitXCGUI();
            std::printf("OBS|xexit.returned|1\n");
            if (source == L"file") std::printf("OBS|file.exclusive-after-xexit|%d\n", exclusive_file(font_file));
            std::printf("TRACE|xexit.handle-count|%d\n", api.XC_GetHandleCount());
            if (lifetime == L"after-xexit" && font) {
                mark("last-access-after-xexit");
                std::printf("OBS|xexit.font-present|%d\n", api.XC_GetObjectType(font) == 84);
                if (api.XC_GetObjectType(font) == 84) {
                    query("after-xexit", font);
                    mark("destroy-font-after-xexit");
                    api.XFont_Destroy(font); font = nullptr;
                } else font = nullptr;
            }
        }
#ifdef FONT_PRIVATE_LINKED
        mark("linked-process-module-retained");
        std::printf("OBS|linked.module-present|%d\n", !test_support::absent(L"XCGUI_rebuilt.dll"));
        require(test_support::absent(L"XCGUI.dll"), "linked process isolation after XExit");
#else
        if (lifetime == L"exit-live") {
            mark("process-module-retained");
            require(module != nullptr, "module reference retained through process teardown");
            std::printf("OBS|process.module-retained|1\n");
        } else {
        mark("true-library-unload");
        require(FreeLibrary(module) != FALSE, "free XCGUI module");
#ifdef XCGUI_ORIGINAL_ORACLE
        require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "actual original unload and isolation");
#else
        require(test_support::absent(L"XCGUI_rebuilt.dll") && test_support::absent(L"XCGUI.dll"), "actual rebuilt unload and isolation");
#endif
        std::printf("OBS|unload.absent|1\n");
        if (source == L"file") std::printf("OBS|file.exclusive-after-unload|%d\n", exclusive_file(font_file));
        }
#endif
        // A live GDI+ private collection may still borrow the caller's bytes
        // after XExit. Keep backing through the actual dynamic DLL destruction.
        // Linked exit-live is deliberately separate: its caller backing must
        // live until process termination, so do not release it early here.
        if (!font) {
            mark("resource-release");
            if (resource_module) { require(FreeLibrary(resource_module) != FALSE, "final resource module release"); resource_module = nullptr; }
            input.clear(); input.shrink_to_fit();
        }
#ifndef FONT_PRIVATE_LINKED
        if (resource_module && lifetime != L"exit-live") require(FreeLibrary(resource_module) != FALSE, "resource survives through live font unload");
        input.clear(); input.shrink_to_fit();
#else
        require(!font || lifetime == L"exit-live", "linked live font requires process-lifetime backing");
#endif
        if (process_input && !font) require(VirtualFree(process_input, 0, MEM_RELEASE) != FALSE, "release unused process backing");
        for (const auto& item : calls) std::printf("CALL|%s|%u\n", item.first.c_str(), item.second);
        mark("normal-process-exit");
        std::printf("RESULT=PASS checks=%d\n", test_support::checks);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL|stage=%s|missing=%u|message=%s\n", stage, missing, error.what());
        return missing ? 10 : 1;
    }
}
