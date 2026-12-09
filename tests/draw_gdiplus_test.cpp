// Public SDK / new import LIB, isolated SHA-gated original, and native GDI+
// controls share the same finite input matrix. Every checkpoint preserves all
// 16,384 BGRA bytes; basic pixels also have independent literal expectations.
#include <windows.h>
#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include <objidl.h>
#include <gdiplus.h>

#include <array>
#include <climits>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#ifndef XCGUI_ORIGINAL_DLL_PATH
#error CMake must supply the absolute approved original path
#endif

#define GDIPLUS_APIS(X) \
    X(XDraw_SetBrushColor) X(XDraw_SetLineWidth) X(XDraw_SetLineWidthF) \
    X(XDraw_SetClipRect) X(XDraw_ClearClip) X(XDraw_EnableSmoothingMode) \
    X(XDraw_EnableWndTransparent) X(XDraw_FillRect) X(XDraw_FillRectF) \
    X(XDraw_DrawRect) X(XDraw_DrawRectF) X(XDraw_DrawLine) X(XDraw_DrawLineF) \
    X(XDraw_FillEllipse) X(XDraw_FillEllipseF) X(XDraw_DrawEllipse) X(XDraw_DrawEllipseF)
#define SUPPORT_APIS(X) \
    X(XInitXCGUI) X(XExitXCGUI) X(XC_IsEnableD2D) X(XWnd_Create) \
    X(XWnd_GetHWND) X(XWnd_DestroyWindow) X(XDraw_CreateGDI) X(XDraw_Destroy) \
    X(XDraw_GetHDC) X(XDraw_SetOffset) X(XDraw_GetOffset) X(XC_GetHandleCount) \
    X(XObj_GetType) X(XDraw_GDI_CreateSolidBrush) X(XDraw_GDI_CreatePen) \
    X(XDraw_GDI_CreateRectRgn) X(XDraw_GDI_RestoreGDIOBJ) \
    X(XDraw_GDI_Rectangle) X(XDraw_GDI_SetPixel)
#define DECLARE(name) decltype(&::name) p_##name = nullptr;
GDIPLUS_APIS(DECLARE)
SUPPORT_APIS(DECLARE)
#undef DECLARE
#define COUNT(name) unsigned calls_##name = 0;
GDIPLUS_APIS(COUNT)
#undef COUNT
#define CALL(name, ...) (++calls_##name, p_##name(__VA_ARGS__))

namespace {
namespace fs = std::filesystem;
using namespace Gdiplus;
using namespace Gdiplus::DllExports;
using test_support::require;
using test_support::absent;
constexpr int side = 64;
constexpr std::size_t bytes = side * side * 4;
constexpr std::uint32_t gray = 0xff808080u;
using Buffer = std::array<std::uint32_t, side * side>;
static_assert(sizeof(Buffer) == bytes && sizeof(RECTF) == 16 && sizeof(RECT) == 16,
              "complete top-down BGRA and exact SDK rectangle layouts");
fs::path evidence;
unsigned checks = 0, failures = 0, snapshots = 0;
void check(bool value, const char* message) {
    ++checks;
    if (!value) { ++failures; std::fprintf(stderr, "FAIL %s\n", message); }
}
void status_ok(Status status, const char* message) { check(status == Ok, message); }

void images(const char* phase) {
#if defined(XCGUI_ORIGINAL_ORACLE)
    require(absent(L"XCGUI_rebuilt.dll"), "oracle excludes rebuilt image");
#elif defined(XCGUI_NATIVE_GDIPLUS)
    require(absent(L"XCGUI.dll") && absent(L"XCGUI_rebuilt.dll"), "native excludes both XCGUI images");
#else
    require(absent(L"XCGUI.dll"), "rebuilt process excludes original image");
#endif
    DWORD session = 0;
    require(ProcessIdToSessionId(GetCurrentProcessId(), &session) != FALSE, "real Windows session id");
    std::printf("IMAGE|phase=%s|pid=%lu|session=%lu|original=%d|rebuilt=%d\n", phase,
        GetCurrentProcessId(), session, !absent(L"XCGUI.dll"), !absent(L"XCGUI_rebuilt.dll"));
    if (HMODULE module = GetModuleHandleW(L"gdiplus.dll")) {
        wchar_t path[32768]{};
        require(GetModuleFileNameW(module, path, 32768) != 0, "actual GDI+ image path");
        std::printf("GDIPLUS_IMAGE|sha256=%s|path=%s\n",
            test_support::digest_file(path).c_str(), fs::path(path).u8string().c_str());
    }
}

[[maybe_unused]] HMODULE load_original() {
    const fs::path path = XCGUI_ORIGINAL_DLL_PATH;
    require(path.is_absolute(), "absolute original DLL path");
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    require(file != INVALID_HANDLE_VALUE, "original read-only replacement-denied pin");
    const auto hash = test_support::digest_file(path);
    if (hash != "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d") {
        CloseHandle(file);
        require(false, "approved original SHA256 before load");
    }
    HMODULE module = LoadLibraryExW(path.c_str(), nullptr,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    wchar_t loaded[32768]{};
    const bool exact = module && GetModuleFileNameW(module, loaded, 32768) && fs::equivalent(path, loaded);
    CloseHandle(file);
    require(exact, "original mapped from the exact approved absolute path");
    std::printf("ORIGINAL_LOAD|sha256=%s|path=%s\n", hash.c_str(), fs::path(loaded).u8string().c_str());
    return module;
}

[[maybe_unused]] void bind_dynamic(HMODULE module) {
#define BIND(name) p_##name = reinterpret_cast<decltype(&::name)>(GetProcAddress(module, #name)); \
    require(p_##name != nullptr, "resolve " #name);
    GDIPLUS_APIS(BIND)
    SUPPORT_APIS(BIND)
#undef BIND
}
[[maybe_unused]] void bind_linked() {
#if !defined(XCGUI_ORIGINAL_ORACLE) && !defined(XCGUI_NATIVE_GDIPLUS) && !defined(XCGUI_DYNAMIC_GDIPLUS)
#define BIND(name) p_##name = &::name;
    GDIPLUS_APIS(BIND)
    SUPPORT_APIS(BIND)
#undef BIND
#endif
}

void setup_evidence(int argc, wchar_t** argv) {
    wchar_t scratch[32768]{};
    const DWORD length = GetEnvironmentVariableW(L"PI_SCRATCH_DIR", scratch, 32768);
    require(length > 0 && length < 32768 && fs::path(scratch).is_absolute(), "absolute PI_SCRATCH_DIR");
#if defined(XCGUI_ORIGINAL_ORACLE)
    evidence = fs::path(scratch) / "draw-gdiplus-oracle";
#elif defined(XCGUI_NATIVE_GDIPLUS)
    evidence = fs::path(scratch) / "draw-gdiplus-native";
#elif defined(XCGUI_DYNAMIC_GDIPLUS)
    evidence = fs::path(scratch) / "draw-gdiplus-unload";
#else
    evidence = fs::path(scratch) / "draw-gdiplus-rebuilt";
#endif
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::wcscmp(argv[i], L"--evidence-dir") == 0) evidence = argv[++i];
    }
    require(evidence.is_absolute(), "absolute requested evidence directory");
    // Public builds may put evidence below a deeply nested session directory.
    // Use the Win32 extended path form for both full-buffer writes and hashes.
    std::wstring native = evidence.lexically_normal().native();
    if (native.rfind(L"\\\\?\\", 0) != 0) {
        native = native.rfind(L"\\\\", 0) == 0
            ? L"\\\\?\\UNC\\" + native.substr(2) : L"\\\\?\\" + native;
    }
    evidence = fs::path(native);
    fs::create_directories(evidence);
}
[[maybe_unused]] bool option(int argc, wchar_t** argv, const wchar_t* name) {
    for (int i = 1; i < argc; ++i) if (std::wcscmp(argv[i], name) == 0) return true;
    return false;
}
void save(const std::string& name, const void* data) {
    const fs::path path = evidence / fs::u8path(name);
    FILE* file = nullptr;
    require(_wfopen_s(&file, path.c_str(), L"wb") == 0 && file, "open full-buffer artifact");
    const auto size = std::fwrite(data, 1, bytes, file);
    const int closed = std::fclose(file);
    require(size == bytes && closed == 0, "save every BGRA byte");
}

struct Surface {
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ previous = nullptr;
    std::uint32_t* pixels = nullptr;
    Surface() {
        BITMAPINFO info{};
        info.bmiHeader = {sizeof(BITMAPINFOHEADER), side, -side, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
        dc = CreateCompatibleDC(nullptr);
        void* data = nullptr;
        bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &data, nullptr, 0);
        require(dc && bitmap && data, "64x64 top-down 32bpp BGRA DIB/DC");
        previous = SelectObject(dc, bitmap);
        require(previous && previous != HGDI_ERROR, "caller selects DIB");
        pixels = static_cast<std::uint32_t*>(data);
        require(SetPixelV(dc, 0, 0, RGB(0x33, 0x22, 0x11)) &&
                SetPixelV(dc, 0, side - 1, RGB(0x66, 0x55, 0x44)) && GdiFlush(), "physical row markers");
        require(pixels[0] == 0x00332211u && pixels[(side - 1) * side] == 0x00665544u,
                "actual physical top-down row order");
        clear();
    }
    void clear() {
        require(GdiFlush() != FALSE, "flush before writing caller DIB");
        for (int i = 0; i < side * side; ++i) pixels[i] = gray;
    }
    ~Surface() {
        check(SelectObject(dc, previous) == bitmap, "caller withdraws its DIB");
        check(DeleteObject(bitmap) != FALSE, "caller deletes its DIB");
        check(DeleteDC(dc) != FALSE, "caller deletes its HDC");
    }
    Surface(const Surface&) = delete;
    Surface& operator=(const Surface&) = delete;
};

enum class Primitive { fill_rect, fill_rect_f, draw_rect, draw_rect_f,
    fill_ellipse, fill_ellipse_f, draw_ellipse, draw_ellipse_f, line, line_f };
const char* primitive_name(Primitive p) {
    constexpr const char* names[]{"fill-rect", "fill-rect-f", "draw-rect", "draw-rect-f",
        "fill-ellipse", "fill-ellipse-f", "draw-ellipse", "draw-ellipse-f", "line", "line-f"};
    return names[static_cast<unsigned>(p)];
}
bool floating(Primitive p) { return static_cast<unsigned>(p) % 2 == 1; }

// Independent native control, derived from the saved instruction arguments.
// It has no dependency on any private rebuilt implementation or object layout.
struct NativeCanvas {
    GpGraphics* graphics = nullptr;
    GpSolidFill* brush = nullptr;
    float width = 1.0f;
    int ox = 0, oy = 0;
    bool transparent = false;
    explicit NativeCanvas(HDC dc) {
        require(GdipCreateFromHDC(dc, &graphics) == Ok && graphics, "native Graphics creation");
        require(GdipCreateSolidFill(0, &brush) == Ok && brush, "native transparent black brush");
        require(GdipSetPageUnit(graphics, UnitPixel) == Ok &&
                GdipSetSmoothingMode(graphics, SmoothingModeDefault) == Ok, "native pixel/default smoothing");
    }
    ~NativeCanvas() {
        status_ok(GdipDeleteGraphics(graphics), "native Graphics deleted before Shutdown");
        status_ok(GdipDeleteBrush(brush), "native brush deleted before Shutdown");
    }
    void color(COLORREF rgba) {
        unsigned a = rgba >> 24;
        if (transparent && a == 255) a = 254;
        const ARGB argb = (a << 24) | ((rgba & 255u) << 16) | (rgba & 0xff00u) | ((rgba >> 16) & 255u);
        status_ok(GdipSetSolidFillColor(brush, argb), "native RGBA to ARGB");
    }
    void smoothing(BOOL enabled) {
        status_ok(GdipSetSmoothingMode(graphics, enabled ? SmoothingModeHighQuality : SmoothingModeDefault),
                  "native explicit smoothing 2/0");
    }
    void clip(const RECT& r) {
        if (r.left > r.right || r.top > r.bottom) return;
        const auto sub = [](int a, int b) { return static_cast<int>(static_cast<unsigned>(a) - static_cast<unsigned>(b)); };
        const int l = sub(r.left, ox), t = sub(r.top, oy);
        const int w = sub(r.right, r.left), h = sub(r.bottom, r.top);
        status_ok(GdipSetClipRectI(graphics, l, t, w, h, CombineModeReplace), "native replace integer clip");
    }
    void rectangle(Primitive p, double l, double t, double r, double b) {
        if (l > r || t > b) return;
        l -= ox; r -= ox; t -= oy; b -= oy;
        const float x = static_cast<float>(l), y = static_cast<float>(t);
        float w = static_cast<float>(r - l), h = static_cast<float>(b - t);
        if (p == Primitive::fill_rect || p == Primitive::fill_rect_f) {
            status_ok(GdipFillRectangle(graphics, brush, x - 0.5f, y - 0.5f, w, h), "native FillRect");
            return;
        }
        if (p == Primitive::fill_ellipse || p == Primitive::fill_ellipse_f) {
            // Equal/small extents intentionally pass nonpositive native sizes.
            GdipFillEllipse(graphics, brush, x, y, w - 1.0f, h - 1.0f);
            return;
        }
        ARGB c = 0;
        status_ok(GdipGetSolidFillColor(brush, &c), "native current brush color for Pen");
        GpPen* pen = nullptr;
        const Status created = GdipCreatePen1(c, width, UnitWorld, &pen);
        std::printf("PEN|width=%.9g|status=%d|nonnull=%d\n", width, created, pen != nullptr);
        if (!pen) return;
        if (p == Primitive::draw_rect || p == Primitive::draw_rect_f) {
            status_ok(GdipSetPenMode(pen, PenAlignmentInset), "native outline Rect inset Pen");
            if (width == 1.0f) { if (w > 1.0f) w -= 1.0f; if (h > 1.0f) h -= 1.0f; }
            GdipDrawRectangle(graphics, pen, x, y, w, h);
        } else {
            const float half = width * 0.5f;
            GdipDrawEllipse(graphics, pen, x + half, y + half, (w - 1.0f) - width, (h - 1.0f) - width);
        }
        status_ok(GdipDeletePen(pen), "native temporary Pen deletion");
    }
    void line(double ax, double ay, double bx, double by) {
        const float x1 = static_cast<float>(ax - ox), y1 = static_cast<float>(ay - oy);
        float x2 = static_cast<float>(bx - ox), y2 = static_cast<float>(by - oy);
        ARGB c = 0;
        status_ok(GdipGetSolidFillColor(brush, &c), "native line brush color");
        GpPen* pen = nullptr;
        GdipCreatePen1(c, width, UnitWorld, &pen);
        if (x1 != x2 && y1 != y2) smoothing(TRUE);
        if (y1 == y2) { if (x2 > x1) x2 -= 1.0f; }
        else if (x1 == x2 && y2 > y1) y2 -= 1.0f;
        if (pen) GdipDrawLine(graphics, pen, x1, y1, x2, y2);
        if (x1 != x2 && y1 != y2) smoothing(FALSE);
        if (pen) status_ok(GdipDeletePen(pen), "native line Pen deletion");
    }
};

struct Pair {
    Surface actual, expected;
    std::unique_ptr<NativeCanvas> reference;
    std::unique_ptr<NativeCanvas> native_actual;
    HDRAW draw = nullptr;
    bool alive = true;
    explicit Pair(HWINDOW window) {
        reference = std::make_unique<NativeCanvas>(expected.dc);
#ifdef XCGUI_NATIVE_GDIPLUS
        (void)window;
        native_actual = std::make_unique<NativeCanvas>(actual.dc);
#else
        draw = p_XDraw_CreateGDI(window, actual.dc);
        require(draw && p_XDraw_GetHDC(draw) == actual.dc &&
            p_XObj_GetType(reinterpret_cast<HXCGUI>(draw)) == 83, "real public canvas and borrowed HDC");
#endif
    }
    void destroy() {
        if (!alive) return;
#ifdef XCGUI_NATIVE_GDIPLUS
        native_actual.reset();
#else
        p_XDraw_Destroy(draw);
#endif
        reference.reset();
        alive = false;
        check(GetObjectType(actual.dc) == OBJ_MEMDC && GetCurrentObject(actual.dc, OBJ_BITMAP) == actual.bitmap,
              "Destroy preserves borrowed caller DC and selected DIB");
    }
    ~Pair() { destroy(); }
    void offset(int x, int y) {
        reference->ox = x; reference->oy = y;
#ifdef XCGUI_NATIVE_GDIPLUS
        native_actual->ox = x; native_actual->oy = y;
#else
        p_XDraw_SetOffset(draw, x, y);
        int ax = 77, ay = 88;
        p_XDraw_GetOffset(draw, &ax, &ay);
        check(ax == x && ay == y, "canvas offset roundtrip");
#endif
    }
    void color(COLORREF value) {
        reference->color(value);
#ifdef XCGUI_NATIVE_GDIPLUS
        native_actual->color(value);
        ++calls_XDraw_SetBrushColor;
#else
        CALL(XDraw_SetBrushColor, draw, value);
#endif
    }
    void width(float value, bool integer) {
        reference->width = integer ? static_cast<float>(static_cast<int>(value)) : value;
#ifdef XCGUI_NATIVE_GDIPLUS
        native_actual->width = reference->width;
        if (integer) ++calls_XDraw_SetLineWidth; else ++calls_XDraw_SetLineWidthF;
#else
        if (integer) CALL(XDraw_SetLineWidth, draw, static_cast<int>(value));
        else CALL(XDraw_SetLineWidthF, draw, value);
#endif
    }
    void smoothing(BOOL value) {
        reference->smoothing(value);
#ifdef XCGUI_NATIVE_GDIPLUS
        native_actual->smoothing(value); ++calls_XDraw_EnableSmoothingMode;
#else
        CALL(XDraw_EnableSmoothingMode, draw, value);
#endif
    }
    void transparent(BOOL value) {
        reference->transparent = value != FALSE;
#ifdef XCGUI_NATIVE_GDIPLUS
        native_actual->transparent = value != FALSE; ++calls_XDraw_EnableWndTransparent;
#else
        CALL(XDraw_EnableWndTransparent, draw, value);
#endif
    }
    void clip(const RECT& r) {
        reference->clip(r);
        struct { DWORD before; RECT r; DWORD after; } input{0x12345678u, r, 0xabcdef01u};
#ifdef XCGUI_NATIVE_GDIPLUS
        native_actual->clip(input.r); ++calls_XDraw_SetClipRect;
#else
        CALL(XDraw_SetClipRect, draw, &input.r);
#endif
        check(input.before == 0x12345678u && input.after == 0xabcdef01u &&
              std::memcmp(&input.r, &r, sizeof(r)) == 0, "clip input and canaries unchanged");
    }
    void clear_clip() {
        status_ok(GdipResetClip(reference->graphics), "native clear clip");
#ifdef XCGUI_NATIVE_GDIPLUS
        status_ok(GdipResetClip(native_actual->graphics), "native actual clear clip"); ++calls_XDraw_ClearClip;
#else
        CALL(XDraw_ClearClip, draw);
#endif
    }
    void primitive(Primitive p, double l, double t, double r, double b) {
        RECT ri{static_cast<LONG>(l), static_cast<LONG>(t), static_cast<LONG>(r), static_cast<LONG>(b)};
        RECTF rf{static_cast<float>(l), static_cast<float>(t), static_cast<float>(r), static_cast<float>(b)};
        if (floating(p)) { l = rf.left; t = rf.top; r = rf.right; b = rf.bottom; }
        else { l = ri.left; t = ri.top; r = ri.right; b = ri.bottom; }
        const RECT saved_i = ri;
        const RECTF saved_f = rf;
        if (p == Primitive::line || p == Primitive::line_f) reference->line(l, t, r, b);
        else reference->rectangle(p, l, t, r, b);
#ifdef XCGUI_NATIVE_GDIPLUS
        if (p == Primitive::line || p == Primitive::line_f) native_actual->line(l, t, r, b);
        else native_actual->rectangle(p, l, t, r, b);
#define INVOKE_RECT(name, arg) (++calls_##name)
#define INVOKE_LINE(name, ...) (++calls_##name)
#else
#define INVOKE_RECT(name, arg) CALL(name, draw, arg)
#define INVOKE_LINE(name, ...) CALL(name, draw, __VA_ARGS__)
#endif
        switch (p) {
        case Primitive::fill_rect: INVOKE_RECT(XDraw_FillRect, &ri); break;
        case Primitive::fill_rect_f: INVOKE_RECT(XDraw_FillRectF, &rf); break;
        case Primitive::draw_rect: INVOKE_RECT(XDraw_DrawRect, &ri); break;
        case Primitive::draw_rect_f: INVOKE_RECT(XDraw_DrawRectF, &rf); break;
        case Primitive::fill_ellipse: INVOKE_RECT(XDraw_FillEllipse, &ri); break;
        case Primitive::fill_ellipse_f: INVOKE_RECT(XDraw_FillEllipseF, &rf); break;
        case Primitive::draw_ellipse: INVOKE_RECT(XDraw_DrawEllipse, &ri); break;
        case Primitive::draw_ellipse_f: INVOKE_RECT(XDraw_DrawEllipseF, &rf); break;
        case Primitive::line: INVOKE_LINE(XDraw_DrawLine, ri.left, ri.top, ri.right, ri.bottom); break;
        case Primitive::line_f: INVOKE_LINE(XDraw_DrawLineF, rf.left, rf.top, rf.right, rf.bottom); break;
        }
#undef INVOKE_RECT
#undef INVOKE_LINE
        check(std::memcmp(&saved_i, &ri, sizeof(ri)) == 0 && std::memcmp(&saved_f, &rf, sizeof(rf)) == 0,
              "integer/float primitive input remains unchanged");
    }
    void capture(const std::string& id, const char* stage) {
        // Deliberately no implicit GdiFlush here: draw is observed before flush.
        const bool equal = std::memcmp(actual.pixels, expected.pixels, bytes) == 0;
        check(equal, (id + "." + stage + " full-buffer native equality").c_str());
        unsigned changed = 0;
        for (int i = 0; i < side * side; ++i) changed += actual.pixels[i] != gray;
        save(id + "." + stage + ".bgra", actual.pixels);
        save(id + "." + stage + ".native.bgra", expected.pixels);
        const auto hash = test_support::digest_file(evidence / fs::u8path(id + "." + stage + ".bgra"));
        std::printf("PIXEL|%s|%s|sha256=%s|changed=%u|native=%d\n", id.c_str(), stage, hash.c_str(), changed, equal);
        ++snapshots;
    }
    void finish(const std::string& id) {
        capture(id, "draw");
        require(GdiFlush() != FALSE, "explicit post-draw GdiFlush");
        capture(id, "gdi-flush");
        destroy();
        capture(id, "destroy");
    }
};

[[maybe_unused]] void basic_rows(HWINDOW window) {
    struct Basic { const char* id; COLORREF rgba; int ox, oy; std::uint32_t interior; };
    const Basic rows[]{
        {"basic-alpha0-red", 0x000000ffu, 0, 0, gray},
        {"basic-alpha255-red", 0xff0000ffu, 0, 0, 0xffff0000u},
        {"basic-alpha128-red", 0x800000ffu, 0, 0, 0xffc04040u},
        {"basic-alpha255-blue", 0xffff0000u, 0, 0, 0xff0000ffu},
        {"basic-alpha255-red-offset", 0xff0000ffu, 3, 4, 0xffff0000u},
    };
    for (const auto& row : rows) {
        Pair pair(window);
        pair.capture(row.id, "baseline");
        pair.offset(row.ox, row.oy); pair.color(row.rgba);
        pair.primitive(Primitive::fill_rect, 12, 16, 28, 30);
        Buffer literal{};
        for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) {
            const bool inside = x >= 12 - row.ox && x < 28 - row.ox && y >= 16 - row.oy && y < 30 - row.oy;
            literal[y * side + x] = inside ? row.interior : gray;
        }
        check(std::memcmp(pair.actual.pixels, literal.data(), bytes) == 0,
              "prescribed five rows match independent literal BGRA at every pixel");
        pair.finish(row.id);
        check(std::memcmp(pair.actual.pixels, literal.data(), bytes) == 0,
              "prescribed full pixels persist through flush and Destroy");
    }
}

[[maybe_unused]] void primitive_matrix(HWINDOW window) {
    struct Case { const char* id; double l, t, r, b; int ox, oy; float width; int width_kind; int smooth; COLORREF color; };
    const Case cases[]{
        {"default", 12,16,28,30, 0,0, 1,0,-1,0xff0000ffu},
        {"alpha128-blue", 12,16,28,30, 0,0, 1,0,-1,0x80ff0000u},
        {"positive-offset", 12,16,28,30, 3,4, 1,0,-1,0xff0000ffu},
        {"negative-offset", 12,16,28,30, -3,-2, 1,0,-1,0xff0000ffu},
        {"negative-coordinates", -4,-3,18,15, 0,0, 1,0,-1,0xff0000ffu},
        {"reversed-x", 28,16,12,30, 0,0, 1,0,-1,0xff0000ffu},
        {"reversed-y", 12,30,28,16, 0,0, 1,0,-1,0xff0000ffu},
        {"zero-width", 12,16,12,30, 0,0, 1,0,-1,0xff0000ffu},
        {"zero-height", 12,16,28,16, 0,0, 1,0,-1,0xff0000ffu},
        {"integer-width2", 12,16,28,30, 0,0, 2,1,-1,0xff0000ffu},
        {"float-width2p5", 12,16,28,30, 0,0, 2.5f,2,-1,0xff0000ffu},
        {"integer-width0", 12,16,28,30, 0,0, 0,1,-1,0xff0000ffu},
        {"integer-width-negative", 12,16,28,30, 0,0, -2,1,-1,0xff0000ffu},
        {"float-width-negative", 12,16,28,30, 0,0, -0.75f,2,-1,0xff0000ffu},
        {"smooth-on", 12,16,28,30, 0,0, 1,0,1,0xff0000ffu},
        {"smooth-off", 12,16,28,30, 0,0, 1,0,0,0xff0000ffu},
        {"clip-offset", 12,16,28,30, 3,4, 1,0,-1,0xff0000ffu},
        {"fractional", 12.25,16.75,28.625,30.125, 0,0, 1,0,-1,0xff0000ffu},
        {"fractional-smooth", 12.25,16.75,28.625,30.125, -3,2, 2.5f,2,1,0x80ff0000u},
        {"subpixel-extents", 12.25,16.75,12.75,17.25, 0,0, 1,0,1,0xff0000ffu},
    };
    for (unsigned op = 0; op < 8; ++op) for (const auto& c : cases) {
        const auto p = static_cast<Primitive>(op);
        if (!floating(p) && (std::strstr(c.id, "fractional") || std::strcmp(c.id, "subpixel-extents") == 0)) continue;
        const std::string id = std::string(primitive_name(p)) + "-" + c.id;
        Pair pair(window); pair.capture(id, "baseline"); pair.offset(c.ox, c.oy);
        pair.color(c.color);
        if (c.width_kind) pair.width(c.width, c.width_kind == 1);
        if (c.smooth >= 0) pair.smoothing(c.smooth);
        if (std::strcmp(c.id, "clip-offset") == 0) pair.clip(RECT{15,18,26,27});
        pair.primitive(p, c.l,c.t,c.r,c.b); pair.finish(id);
    }
    // Integer coordinates must subtract in double before conversion to float.
    for (unsigned op = 0; op < 8; op += 2) {
        const auto p = static_cast<Primitive>(op);
        const std::string id = std::string(primitive_name(p)) + "-large-integer-offset";
        Pair pair(window); pair.capture(id, "baseline"); pair.offset(INT_MAX - 40, INT_MAX - 48);
        pair.color(0xff0000ffu);
        pair.primitive(p, INT_MAX - 28, INT_MAX - 32, INT_MAX - 12, INT_MAX - 18); pair.finish(id);
    }
}

[[maybe_unused]] void line_matrix(HWINDOW window) {
    struct Case { const char* id; double x1,y1,x2,y2; int ox,oy; float width; int kind; };
    const Case cases[]{
        {"horizontal-forward",12,16,28,16,0,0,1,0}, {"horizontal-reverse",28,16,12,16,0,0,1,0},
        {"vertical-forward",12,16,12,30,0,0,1,0}, {"vertical-reverse",12,30,12,16,0,0,1,0},
        {"diagonal-forward",12,16,28,30,0,0,1,0}, {"diagonal-reverse",28,30,12,16,0,0,1,0},
        {"point",12,16,12,16,0,0,1,0}, {"positive-offset",12,16,28,30,3,4,1,0},
        {"negative-offset",12,16,28,30,-3,-2,1,0}, {"negative-coordinates",-4,-3,18,15,0,0,1,0},
        {"integer-width2",12,16,28,16,0,0,2,1}, {"float-width2p5",12,16,28,30,0,0,2.5f,2},
        {"integer-width0",12,16,28,16,0,0,0,1}, {"integer-width-negative",12,16,28,30,0,0,-2,1},
        {"float-width-negative",12,16,28,30,0,0,-0.75f,2},
        {"fractional-axis-short",12.25,16.5,12.75,16.5,0,0,1,0},
        {"fractional-diagonal",12.25,16.75,28.625,30.125,-3,2,2.5f,2},
    };
    for (unsigned op = 8; op < 10; ++op) for (const auto& c : cases) {
        const auto p = static_cast<Primitive>(op);
        if (!floating(p) && std::strstr(c.id, "fractional")) continue;
        const std::string id = std::string(primitive_name(p)) + "-" + c.id;
        Pair pair(window); pair.capture(id, "baseline"); pair.offset(c.ox,c.oy); pair.color(0xff0000ffu);
        if (c.kind) pair.width(c.width,c.kind == 1);
        pair.primitive(p,c.x1,c.y1,c.x2,c.y2); pair.finish(id);
    }
}

[[maybe_unused]] void state_sequences(HWINDOW window) {
    {
        const std::string id = "clip-replace-clear-sequence";
        Pair pair(window); pair.capture(id, "baseline"); pair.offset(3,4); pair.color(0xff0000ffu);
        pair.clip(RECT{7,8,21,22}); pair.primitive(Primitive::fill_rect,0,0,64,64);
        pair.capture(id, "step-first-clip");
        pair.clip(RECT{33,32,49,47}); pair.color(0xffff0000u); pair.primitive(Primitive::fill_rect,0,0,64,64);
        pair.capture(id, "step-replace");
        check(pair.actual.pixels[30 * side + 32] == 0xff0000ffu && pair.actual.pixels[6 * side + 6] == 0xffff0000u,
              "second disjoint clip replaces first rather than intersecting it");
        pair.clip(RECT{49,32,33,47}); pair.color(0xff00ff00u); pair.primitive(Primitive::fill_rect,0,0,64,64);
        pair.capture(id, "step-invalid-preserves-clip");
        pair.clip(RECT{33,32,33,47}); pair.color(0xff0000ffu); pair.primitive(Primitive::fill_rect,0,0,64,64);
        pair.capture(id, "step-empty-clip");
        pair.clear_clip(); pair.primitive(Primitive::fill_rect,0,0,64,64); pair.finish(id);
    }
    {
        const std::string id = "transparent-toggle-recolor-sequence";
        Pair pair(window); pair.capture(id,"baseline"); pair.color(0xff0000ffu);
        pair.transparent(TRUE); pair.primitive(Primitive::fill_rect,4,4,12,12);
        pair.capture(id,"step-toggle-keeps-current-brush");
        pair.color(0xff0000ffu); pair.primitive(Primitive::fill_rect,16,4,24,12);
        pair.capture(id,"step-recolor-alpha254");
        check(pair.actual.pixels[6 * side + 6] != pair.actual.pixels[6 * side + 18],
              "enabling transparency only changes alpha on subsequent SetBrushColor");
        pair.transparent(FALSE); pair.primitive(Primitive::fill_rect,28,4,36,12);
        check(pair.actual.pixels[6 * side + 18] == pair.actual.pixels[6 * side + 30],
              "disabling transparency preserves already adjusted brush until recolor");
        pair.capture(id,"step-disable-keeps-alpha254");
        pair.color(0xff0000ffu); pair.primitive(Primitive::fill_rect,40,4,48,12);
        check(pair.actual.pixels[6 * side + 6] == pair.actual.pixels[6 * side + 42], "recolor restores alpha255");
        pair.transparent(-7); pair.color(0x800000ffu); pair.primitive(Primitive::fill_rect,4,20,12,28);
        check(pair.actual.pixels[22 * side + 6] == 0xffc04040u, "nonzero BOOL does not adjust alpha128");
        pair.color(0x000000ffu); pair.primitive(Primitive::fill_rect,16,20,24,28); pair.finish(id);
    }
    for (bool use_float : {false,true}) {
        const std::string id = use_float ? "smoothing-line-f-resets-zero" : "smoothing-line-resets-zero";
        Pair pair(window); pair.capture(id,"baseline"); pair.color(0xff0000ffu); pair.smoothing(-7);
        pair.primitive(Primitive::fill_ellipse_f,4.25,4.75,22.625,22.125);
        pair.capture(id,"step-enabled-ellipse");
        pair.primitive(use_float ? Primitive::line_f : Primitive::line,24,4,39,19);
        pair.capture(id,"step-diagonal");
        pair.primitive(Primitive::fill_ellipse_f,4.25,30.75,22.625,48.125);
        pair.capture(id,"step-after-diagonal-default");
        SmoothingMode mode = SmoothingModeInvalid;
        require(GdipGetSmoothingMode(pair.reference->graphics,&mode) == Ok && mode == SmoothingModeNone,
                "native getter confirms diagonal resets default (getter None=3)");
        pair.smoothing(TRUE); pair.primitive(Primitive::line_f,28,30,45,30);
        require(GdipGetSmoothingMode(pair.reference->graphics,&mode) == Ok && mode == SmoothingModeAntiAlias,
                "native getter confirms axis line retains enabled smoothing");
        pair.primitive(Primitive::fill_ellipse_f,30.25,36.75,48.625,54.125);
        pair.smoothing(FALSE); pair.finish(id);
    }
    // No setter before these consumers: initial brush must be transparent black.
    Pair initial(window); initial.capture("initial-transparent-black", "baseline");
    initial.primitive(Primitive::fill_rect,12,16,28,30); initial.primitive(Primitive::draw_rect,12,16,28,30);
    initial.finish("initial-transparent-black");
    Buffer background{}; background.fill(gray);
    check(std::memcmp(initial.actual.pixels,background.data(),bytes) == 0,"default brush paints no pixels");
}

#ifndef XCGUI_NATIVE_GDIPLUS
bool retired(HGDIOBJ object) {
    const DWORD type = GetObjectType(object);
    if (!type) return true;
    if (type == OBJ_REGION) { RECT r{}; return GetRgnBox(static_cast<HRGN>(object),&r) == ERROR; }
    unsigned char data[128]{};
    return GetObjectW(object,sizeof(data),data) == 0;
}
[[maybe_unused]] void mixed_ownership(HWINDOW window) {
    Pair pair(window); const std::string id = "mixed-gdi-gdiplus-caller-ownership";
    pair.capture(id,"baseline"); pair.offset(3,4);
    HBRUSH external_brush = CreateSolidBrush(RGB(25,100,180));
    HPEN external_pen = CreatePen(PS_SOLID,2,RGB(200,30,80));
    HRGN external_region = CreateRectRgn(0,0,64,64);
    require(external_brush && external_pen && external_region,"caller native objects");
    HGDIOBJ ab=SelectObject(pair.actual.dc,external_brush), ap=SelectObject(pair.actual.dc,external_pen);
    HGDIOBJ eb=SelectObject(pair.expected.dc,external_brush), ep=SelectObject(pair.expected.dc,external_pen);
    const HGDIOBJ owned[]{p_XDraw_GDI_CreateSolidBrush(pair.draw,RGB(1,2,3)),
        p_XDraw_GDI_CreatePen(pair.draw,PS_SOLID,1,RGB(4,5,6)),p_XDraw_GDI_CreateRectRgn(pair.draw,1,2,8,9)};
    for (auto object : owned) require(object != nullptr,"canvas-owned GDI object coexistence");
    check(GetCurrentObject(pair.actual.dc,OBJ_BRUSH)==external_brush && GetCurrentObject(pair.actual.dc,OBJ_PEN)==external_pen,
          "GDI+ and owned GDI creators preserve caller selections");
    check(p_XDraw_GDI_Rectangle(pair.draw,5,6,27,24)==Rectangle(pair.expected.dc,2,2,24,20),"mixed native GDI result");
    require(GdiFlush()!=FALSE,"flush preceding GDI before GDI+"); pair.capture(id,"step-gdi");
    pair.color(0x800000ffu); pair.primitive(Primitive::fill_rect_f,12.25,16.75,35.625,35.125);
    pair.capture(id,"step-gdiplus-over-gdi");
    check(p_XDraw_GDI_SetPixel(pair.draw,50,51,RGB(7,80,200))==SetPixel(pair.expected.dc,47,47,RGB(7,80,200)),
          "mixed GDI after GDI+ result");
    pair.width(2.5f,false); pair.primitive(Primitive::draw_ellipse_f,30.25,30.75,51.625,54.125); pair.finish(id);
    require(GdiFlush()!=FALSE,"flush caller and owned cleanup");
    for (auto object : owned) check(retired(object),"Destroy retires only canvas-created GDI objects");
    check(GetObjectType(external_brush)==OBJ_BRUSH && GetObjectType(external_pen)==OBJ_PEN &&
        GetObjectType(external_region)==OBJ_REGION && GetCurrentObject(pair.actual.dc,OBJ_BRUSH)==external_brush &&
        GetCurrentObject(pair.actual.dc,OBJ_PEN)==external_pen,"caller selections/objects survive GDI+ Destroy");
    check(FillRgn(pair.actual.dc,external_region,external_brush)!=FALSE &&
          FillRgn(pair.expected.dc,external_region,external_brush)!=FALSE,"borrowed caller HDC/region usable after Destroy");
    require(GdiFlush()!=FALSE,"flush post-Destroy caller native draw"); pair.capture(id,"caller-after-destroy");
    SelectObject(pair.actual.dc,ab); SelectObject(pair.actual.dc,ap);
    SelectObject(pair.expected.dc,eb); SelectObject(pair.expected.dc,ep);
    check(DeleteObject(external_brush)&&DeleteObject(external_pen)&&DeleteObject(external_region),"caller deletes external objects once");
    std::printf("OWNERSHIP|mixed=1|owned-retired=1|caller-dc-dib-objects-alive=1\n");
}

[[maybe_unused]] void lifecycle(HWINDOW window) {
    Surface surface;
    const int slots=p_XC_GetHandleCount();
    DWORD warmed=0;
    for (int cycle=0;cycle<144;++cycle) {
        HDRAW first=p_XDraw_CreateGDI(window,surface.dc), second=p_XDraw_CreateGDI(window,surface.dc);
        require(first&&second&&first!=second,"independent simultaneous canvases");
        check(p_XC_GetHandleCount()==slots+2,"two canvas handle slots registered");
        CALL(XDraw_SetBrushColor,first,0xff0000ffu); CALL(XDraw_SetBrushColor,second,0xffff0000u);
        p_XDraw_SetOffset(first,3,4); p_XDraw_SetOffset(second,-3,-2);
        int x=0,y=0; p_XDraw_GetOffset(first,&x,&y); check(x==3&&y==4,"independent first offset");
        p_XDraw_GetOffset(second,&x,&y); check(x==-3&&y==-2,"independent second offset");
        p_XDraw_Destroy(first); p_XDraw_Destroy(second);
        require(GdiFlush()!=FALSE,"lifecycle native flush");
        check(p_XC_GetHandleCount()==slots && GetCurrentObject(surface.dc,OBJ_BITMAP)==surface.bitmap,
              "create/destroy returns exact slots and caller DIB");
        const DWORD current=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        if(cycle==15) warmed=current;
        if(cycle>=16) check(current==warmed,"128 repeated canvas cycles have exact stable GDI resources");
    }
    std::printf("LIFECYCLE|cycles=144|measured-cycles=128|handle-delta=%d|gdi-delta=%ld\n",
        p_XC_GetHandleCount()-slots,static_cast<long>(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS))-warmed);
}

#if !defined(XCGUI_ORIGINAL_ORACLE)
[[maybe_unused]] void safety_only(HWINDOW window) {
    Pair pair(window); Buffer before{}; std::memcpy(before.data(),pair.actual.pixels,bytes);
    const int slots=p_XC_GetHandleCount();
    const HDRAW invalids[]{nullptr,reinterpret_cast<HDRAW>(static_cast<std::uintptr_t>(0xffffffffu)),reinterpret_cast<HDRAW>(window)};
    const RECT r{12,16,28,30}; const RECTF f{12.25f,16.75f,28.625f,30.125f};
    for(auto invalid:invalids) {
        p_XDraw_SetBrushColor(invalid,0xff0000ffu); p_XDraw_SetLineWidth(invalid,-2); p_XDraw_SetLineWidthF(invalid,-0.75f);
        p_XDraw_SetClipRect(invalid,&r); p_XDraw_ClearClip(invalid); p_XDraw_EnableSmoothingMode(invalid,TRUE);
        p_XDraw_EnableWndTransparent(invalid,TRUE); p_XDraw_FillRect(invalid,&r); p_XDraw_FillRectF(invalid,&f);
        p_XDraw_DrawRect(invalid,&r); p_XDraw_DrawRectF(invalid,&f); p_XDraw_DrawLine(invalid,1,2,3,4);
        p_XDraw_DrawLineF(invalid,1.25f,2.5f,3.75f,4.25f); p_XDraw_FillEllipse(invalid,&r); p_XDraw_FillEllipseF(invalid,&f);
        p_XDraw_DrawEllipse(invalid,&r); p_XDraw_DrawEllipseF(invalid,&f);
    }
    p_XDraw_SetClipRect(pair.draw,nullptr); p_XDraw_FillRect(pair.draw,nullptr); p_XDraw_FillRectF(pair.draw,nullptr);
    p_XDraw_DrawRect(pair.draw,nullptr); p_XDraw_DrawRectF(pair.draw,nullptr); p_XDraw_FillEllipse(pair.draw,nullptr);
    p_XDraw_FillEllipseF(pair.draw,nullptr); p_XDraw_DrawEllipse(pair.draw,nullptr); p_XDraw_DrawEllipseF(pair.draw,nullptr);
    require(GdiFlush()!=FALSE,"rebuilt-only safety flush");
    check(std::memcmp(pair.actual.pixels,before.data(),bytes)==0&&p_XC_GetHandleCount()==slots,
          "NULL/invalid/wrong-type safety extensions preserve full DIB and handle count");
    pair.destroy(); p_XDraw_SetBrushColor(pair.draw,0xff0000ffu); p_XDraw_FillRect(pair.draw,&r);
    check(std::memcmp(pair.actual.pixels,before.data(),bytes)==0,"stale handle safely rejected");
    std::printf("SAFETY|rebuilt-only=1|oracle-equivalence=0|invalid-pointer-handle-matrix=1\n");
}
#endif
#endif

#if !defined(XCGUI_NATIVE_GDIPLUS) && !defined(XCGUI_DYNAMIC_GDIPLUS)
void d2d_canvas(bool caller_startup) {
    ULONG_PTR token = 0;
    if (caller_startup) {
        const GdiplusStartupInput input;
        require(GdiplusStartup(&token, &input, nullptr) == Ok && token,
                "caller owns independent GDI+ startup during D2D session");
    }
    require(p_XInitXCGUI(TRUE) != FALSE && p_XC_IsEnableD2D() != FALSE,
            "focused test has real D2D backend active");
    HWINDOW window = p_XWnd_Create(0, 0, side, side, L"gdiplus-d2d-probe", nullptr, 0);
    require(window && IsWindow(p_XWnd_GetHWND(window)), "valid D2D probe window");
    {
        Surface surface;
        const int handles = p_XC_GetHandleCount();
        save("d2d.baseline.bgra", surface.pixels);
        HDRAW draw = p_XDraw_CreateGDI(window, surface.dc);
        check((draw != nullptr) == caller_startup,
              "D2D caller canvas needs a caller-owned GDI+ startup");
        if (draw) {
            check(p_XDraw_GetHDC(draw) == surface.dc, "D2D canvas borrows caller DC");
            const RECT rect{12, 16, 28, 30};
            CALL(XDraw_SetBrushColor, draw, 0xff0000ffu);
            CALL(XDraw_FillRect, draw, &rect);
        }
        Buffer expected{};
        for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) {
            expected[y * side + x] = caller_startup && x >= 12 && x < 28 && y >= 16 && y < 30
                ? 0xffff0000u : gray;
        }
        check(std::memcmp(surface.pixels, expected.data(), bytes) == 0,
              "D2D focused caller canvas matches all literal pixels");
        save("d2d.draw.bgra", surface.pixels);
        require(GdiFlush() != FALSE, "D2D probe GDI flush");
        save("d2d.gdi-flush.bgra", surface.pixels);
        if (draw) p_XDraw_Destroy(draw);
        save("d2d.destroy.bgra", surface.pixels);
        check(p_XC_GetHandleCount() == handles, "D2D probe releases all canvas handles");
        check(SetPixelV(surface.dc, 1, 1, RGB(1, 2, 3)) != FALSE,
              "D2D probe caller HDC survives canvas destruction");
        std::printf("D2D_CANVAS|caller-startup=%d|canvas=%d|handle-delta=%d\n",
                    caller_startup, draw != nullptr, p_XC_GetHandleCount() - handles);
    }
    p_XWnd_DestroyWindow(window);
    p_XExitXCGUI();
    if (token) GdiplusShutdown(token);
}
#endif

#ifdef XCGUI_DYNAMIC_GDIPLUS
void unload_cycles() {
    wchar_t exe[32768]{}; require(GetModuleFileNameW(nullptr,exe,32768)!=0,"load-test exe path");
    const fs::path dll=fs::path(exe).parent_path()/L"XCGUI_rebuilt.dll";
    require(dll.is_absolute()&&fs::is_regular_file(dll),"absolute sibling rebuilt DLL");
    DWORD warmed=0;
    for(int cycle=0;cycle<9;++cycle) {
        require(absent(L"XCGUI_rebuilt.dll")&&absent(L"XCGUI.dll"),"no implicit/static XCGUI imports");
        HMODULE module=LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        require(module!=nullptr,"actual LoadLibraryExW rebuilt");
        wchar_t loaded[32768]{};
        require(GetModuleFileNameW(module,loaded,32768)&&fs::equivalent(dll,loaded),"actual mapped rebuilt path");
        bind_dynamic(module); require(p_XC_GetHandleCount()==0&&p_XInitXCGUI(FALSE),"fresh module and real GDI+ session");
        HWINDOW window=p_XWnd_Create(0,0,64,64,L"gdiplus-unload",nullptr,0);
        require(window&&IsWindow(p_XWnd_GetHWND(window)),"real window in unload cycle");
        {
            Surface surface;
            HDRAW draw=p_XDraw_CreateGDI(window,surface.dc); require(draw!=nullptr,"live draw for unload acceptance");
            const RECT r{12,16,28,30}; const RECTF f{32.25f,16.75f,48.625f,30.125f};
            CALL(XDraw_SetBrushColor,draw,0xff0000ffu); CALL(XDraw_FillRect,draw,&r);
            require(surface.pixels[20*side+20]==0xffff0000u,"loaded rebuilt DLL draws literal opaque red");
            CALL(XDraw_SetLineWidth,draw,2); CALL(XDraw_SetLineWidthF,draw,2.5f);
            CALL(XDraw_SetClipRect,draw,&r); CALL(XDraw_ClearClip,draw);
            CALL(XDraw_EnableSmoothingMode,draw,TRUE); CALL(XDraw_EnableWndTransparent,draw,TRUE);
            CALL(XDraw_SetBrushColor,draw,0xffff0000u); CALL(XDraw_FillRectF,draw,&f);
            CALL(XDraw_DrawRect,draw,&r); CALL(XDraw_DrawRectF,draw,&f);
            CALL(XDraw_DrawLine,draw,4,4,12,12); CALL(XDraw_DrawLineF,draw,4.25f,32.75f,18.625f,43.125f);
            CALL(XDraw_FillEllipse,draw,&r); CALL(XDraw_FillEllipseF,draw,&f);
            CALL(XDraw_DrawEllipse,draw,&r); CALL(XDraw_DrawEllipseF,draw,&f);
            HBRUSH owned=p_XDraw_GDI_CreateSolidBrush(draw,RGB(7,8,9)); require(owned!=nullptr,"canvas GDI ownership during unload");
            p_XDraw_Destroy(draw); require(GdiFlush()!=FALSE&&retired(owned),"draw/GDI+ and owned GDI released before Shutdown");
            p_XWnd_DestroyWindow(window); p_XExitXCGUI();
            require(FreeLibrary(module)!=FALSE&&absent(L"XCGUI_rebuilt.dll"),"FreeLibrary really removes rebuilt module");
            check(GetObjectType(surface.dc)==OBJ_MEMDC&&GetCurrentObject(surface.dc,OBJ_BITMAP)==surface.bitmap&&
                  SetPixelV(surface.dc,1,1,RGB(1,2,3)),"caller HDC/DIB remains usable after real DLL unload");
        }
        require(absent(L"XCGUI.dll"),"unload test never loaded original");
        const DWORD current=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        if(cycle==0) warmed=current; else check(current==warmed,"GDI resource equality across real reload cycles");
        std::printf("UNLOAD|cycle=%d|module-unloaded=1|caller-alive=1|gdi-delta=%ld|path=%s\n",cycle,
            static_cast<long>(current)-warmed,fs::path(loaded).u8string().c_str());
    }
}
#endif

void report_calls() {
#ifdef XCGUI_NATIVE_GDIPLUS
    constexpr const char* prefix="NATIVE_CONTROL_CALL";
#else
    constexpr const char* prefix="CALL";
#endif
#define REPORT(name) std::printf("%s|" #name "|count=%u\n",prefix,calls_##name); \
    check(calls_##name>0,"actual invocation " #name);
    GDIPLUS_APIS(REPORT)
#undef REPORT
}
} // namespace

int wmain(int argc,wchar_t** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        setup_evidence(argc,argv); images("entry");
#ifdef XCGUI_DYNAMIC_GDIPLUS
        unload_cycles(); report_calls(); images("after-real-unloads");
#else
        HMODULE module=nullptr; HWINDOW window=nullptr;
#ifdef XCGUI_NATIVE_GDIPLUS
        ULONG_PTR native_token=0; HWND native_window=nullptr;
#endif
#ifdef XCGUI_ORIGINAL_ORACLE
        module=load_original(); bind_dynamic(module);
#elif !defined(XCGUI_NATIVE_GDIPLUS)
        bind_linked();
#endif
#if !defined(XCGUI_NATIVE_GDIPLUS)
        if (option(argc, argv, L"--d2d-probe")) {
            d2d_canvas(option(argc, argv, L"--caller-gdiplus"));
            images("after-d2d-probe");
#ifdef XCGUI_ORIGINAL_ORACLE
            require(FreeLibrary(module) != FALSE && absent(L"XCGUI.dll"), "focused original unloaded");
#endif
            std::printf("RESULT=%s checks=%u failures=%u snapshots=4\n", failures ? "FAIL" : "PASS",
                        checks + static_cast<unsigned>(test_support::checks), failures);
            return failures ? 1 : 0;
        }
#endif
#ifdef XCGUI_NATIVE_GDIPLUS
        const GdiplusStartupInput input;
        require(GdiplusStartup(&native_token,&input,nullptr)==Ok&&native_token,"native independent Startup");
        native_window=CreateWindowExW(0,L"STATIC",L"native-gdiplus-control",WS_POPUP,0,0,64,64,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        require(native_window&&IsWindow(native_window),"native independent valid hidden window");
#else
        require(p_XInitXCGUI(FALSE)!=FALSE,"valid XInitXCGUI(FALSE) GDI+ session");
        window=p_XWnd_Create(0,0,64,64,L"draw-gdiplus-public-acceptance",nullptr,0);
        require(window&&IsWindow(p_XWnd_GetHWND(window)),"valid ordinary public window");
#endif
        images("initialized");
        basic_rows(window); primitive_matrix(window); line_matrix(window); state_sequences(window);
#ifndef XCGUI_NATIVE_GDIPLUS
        mixed_ownership(window); lifecycle(window);
#ifndef XCGUI_ORIGINAL_ORACLE
        safety_only(window);
#endif
        p_XWnd_DestroyWindow(window); p_XExitXCGUI();
#else
        GdiplusShutdown(native_token); require(DestroyWindow(native_window)!=FALSE,"native window cleanup");
#endif
        report_calls(); images("after-normal-shutdown");
#ifdef XCGUI_ORIGINAL_ORACLE
        require(FreeLibrary(module)!=FALSE&&absent(L"XCGUI.dll"),"original really unloaded after canvas cleanup/Shutdown");
        images("original-unloaded");
#else
        (void)module;
#endif
#endif
        std::printf("RESULT=%s checks=%u failures=%u snapshots=%u\n",failures?"FAIL":"PASS",
                    checks+static_cast<unsigned>(test_support::checks),failures,snapshots);
        return failures?1:0;
    } catch(const std::exception& error) {
        std::fprintf(stderr,"FAIL GDI+ acceptance: %s\n",error.what());
        std::printf("RESULT=FAIL checks=%u failures=%u snapshots=%u\n",checks+static_cast<unsigned>(test_support::checks),failures+1,snapshots);
        return 1;
    }
}
