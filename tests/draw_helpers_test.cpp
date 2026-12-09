// Public SDK calls only. Catches missing exports, incorrect const RECT backing
// writes, swapped offset axes, signed-overflow errors, guard overruns, changes to
// by-value XY caller data, pixels, canvas state, resources and caller ownership.
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include "xcgui_rebuild.h"
#include "oracle_support.h"

#include <array>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <type_traits>

static_assert(std::is_same_v<decltype(&::XDraw_ConvRect), void (WINAPI*)(HDRAW, const RECT*)>);
static_assert(std::is_same_v<decltype(&::XDraw_ConvXY), void (WINAPI*)(HDRAW, int, int)>);
static_assert(std::is_same_v<decltype(&::XDraw_FillRectColor), void (WINAPI*)(HDRAW, const RECT*, COLORREF)>);
static_assert(std::is_same_v<decltype(&::XDraw_FillRectColorF), void (WINAPI*)(HDRAW, const RECTF*, COLORREF)>);

#define HELPERS(X) X(XDraw_ConvRect) X(XDraw_ConvXY)
#define COLORS(X) X(XDraw_FillRectColor) X(XDraw_FillRectColorF)
#define COLOR_SUPPORT(X) X(XDraw_SetBrushColor) X(XDraw_FillRect) X(XDraw_EnableWndTransparent)
#define SUPPORT(X) X(XInitXCGUI) X(XExitXCGUI) X(XWnd_Create) X(XWnd_GetHWND) \
    X(XWnd_DestroyWindow) X(XDraw_CreateGDI) X(XDraw_Destroy) X(XDraw_GetHDC) \
    X(XDraw_SetOffset) X(XDraw_GetOffset) X(XC_GetHandleCount)
#define DECLARE(name) decltype(&::name) p_##name = nullptr;
HELPERS(DECLARE)
COLORS(DECLARE)
COLOR_SUPPORT(DECLARE)
SUPPORT(DECLARE)
#undef DECLARE
unsigned calls_XDraw_ConvRect = 0, calls_XDraw_ConvXY = 0;
unsigned calls_XDraw_FillRectColor = 0, calls_XDraw_FillRectColorF = 0;
#define CALL(name, ...) (++calls_##name, p_##name(__VA_ARGS__))

namespace {
namespace fs = std::filesystem;
using test_support::require;
constexpr int side = 64;
constexpr std::size_t byte_count = side * side * 4;
using Buffer = std::array<BYTE, byte_count>;
constexpr std::array<BYTE, 4> background{0x11, 0x22, 0x33, 0xa7};
unsigned checks = 0, failures = 0, snapshots = 0;
fs::path evidence;

void check(bool value, const char* message) {
    ++checks;
    if (!value) { ++failures; std::fprintf(stderr, "FAIL %s\n", message); }
}
void check_rect(const RECT& actual, const RECT& expected) {
    check(actual.left == expected.left && actual.top == expected.top &&
          actual.right == expected.right && actual.bottom == expected.bottom,
          "ConvRect exact caller backing RECT");
}

struct Surface {
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ previous = nullptr;
    BYTE* pixels = nullptr;
    Surface() {
        BITMAPINFO info{};
        info.bmiHeader = {sizeof(BITMAPINFOHEADER), side, -side, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
        dc = CreateCompatibleDC(nullptr);
        void* storage = nullptr;
        bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &storage, nullptr, 0);
        require(dc && bitmap && storage, "caller owns real 64x64 top-down BGRA DIB/DC");
        previous = SelectObject(dc, bitmap);
        require(previous && previous != HGDI_ERROR, "caller selects its DIB");
        pixels = static_cast<BYTE*>(storage);
        require(SetPixelV(dc, 0, 0, RGB(0x33, 0x22, 0x11)) &&
                SetPixelV(dc, 0, 63, RGB(0x66, 0x55, 0x44)) && GdiFlush(), "native physical row markers");
        require(pixels[0] == 0x11 && pixels[2] == 0x33 &&
                pixels[63 * side * 4] == 0x44 && pixels[63 * side * 4 + 2] == 0x66,
                "physical top-down BGRA row order");
    }
    ~Surface() {
        check(SelectObject(dc, previous) == bitmap, "caller withdraws its DIB after canvas destruction");
        check(DeleteObject(bitmap) != FALSE, "caller deletes its borrowed DIB exactly once");
        check(DeleteDC(dc) != FALSE, "caller deletes its borrowed HDC exactly once");
    }
    Surface(const Surface&) = delete;
    Surface& operator=(const Surface&) = delete;
};

void check_bgra(const Surface& surface, int x, int y, BYTE b, BYTE g, BYTE r, BYTE a) {
    const BYTE* pixel = surface.pixels + (y * side + x) * 4;
    check(pixel[0] == b && pixel[1] == g && pixel[2] == r && pixel[3] == a, "literal BGRA pixel");
}
void reset_surface(Surface& surface, std::array<BYTE, 4> bgra) {
    require(GdiFlush() != FALSE, "flush before direct caller buffer writes");
    for (std::size_t i = 0; i < byte_count; i += 4) std::memcpy(surface.pixels + i, bgra.data(), 4);
}
void save(const std::string& name, const void* data, std::size_t size) {
    FILE* file = nullptr;
    require(_wfopen_s(&file, (evidence / fs::u8path(name)).c_str(), L"wb") == 0 && file, "open evidence artifact");
    const auto written = std::fwrite(data, 1, size, file);
    const int closed = std::fclose(file);
    require(written == size && closed == 0, "write complete evidence artifact");
    ++snapshots;
}

struct DcState {
    std::array<HGDIOBJ, 4> selected;
    POINT current{}, window{}, viewport{};
    int background_mode, map_mode;
    COLORREF background_color, text_color;
    explicit DcState(HDC dc) : selected{GetCurrentObject(dc, OBJ_BITMAP), GetCurrentObject(dc, OBJ_BRUSH),
        GetCurrentObject(dc, OBJ_PEN), GetCurrentObject(dc, OBJ_FONT)},
        background_mode(GetBkMode(dc)), map_mode(GetMapMode(dc)),
        background_color(GetBkColor(dc)), text_color(GetTextColor(dc)) {
        require(GetCurrentPositionEx(dc, &current) && GetWindowOrgEx(dc, &window) &&
                GetViewportOrgEx(dc, &viewport), "observable caller DC state");
    }
    bool same(const DcState& other) const {
        return selected == other.selected && current.x == other.current.x && current.y == other.current.y &&
            window.x == other.window.x && window.y == other.window.y && viewport.x == other.viewport.x &&
            viewport.y == other.viewport.y && background_mode == other.background_mode && map_mode == other.map_mode &&
            background_color == other.background_color && text_color == other.text_color;
    }
};
struct Resources {
    int handles = p_XC_GetHandleCount();
    DWORD gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS), process = 0;
    Resources() { require(GetProcessHandleCount(GetCurrentProcess(), &process) != FALSE, "process handle count"); }
    bool same(const Resources& other) const { return handles == other.handles && gdi == other.gdi && process == other.process; }
};

struct GuardedRect { std::uint64_t before; RECT rect; std::uint64_t after; };
struct GuardedXY { std::uint64_t before; int x, y; std::uint64_t after; };
constexpr std::uint64_t guard_left = 0x0123456789abcdefULL, guard_right = 0xfedcba9876543210ULL;
static_assert(sizeof(RECT) == 16 && sizeof(GuardedRect) == 32 && offsetof(GuardedRect, rect) == 8 &&
              offsetof(GuardedRect, after) == 24 && sizeof(GuardedXY) == 24, "exact guard-adjacent caller backing");
struct Fixture { const char* name; int ox, oy; RECT input, expected; };
// Literal expectations were hand-derived before implementation and confirmed
// by a separate hash-gated original process. No production arithmetic is reused.
constexpr Fixture fixtures[]{
    {"positive", 3, 4, {12,16,28,30}, {9,12,25,26}},
    {"zero", 0, 0, {12,16,28,30}, {12,16,28,30}},
    {"negative", -3, -4, {12,16,28,30}, {15,20,31,34}},
    {"mixed", 3, -4, {12,16,28,30}, {9,20,25,34}},
    {"coordinate-extremes", 1, -1, {INT_MIN,INT_MAX,INT_MAX,INT_MIN}, {INT_MAX,INT_MIN,2147483646,-2147483647}},
    {"offset-extremes", INT_MIN, INT_MAX, {0,0,-1,-1}, {INT_MIN,-2147483647,INT_MAX,INT_MIN}},
    {"both-min", INT_MIN, INT_MIN, {INT_MIN,INT_MIN,INT_MAX,INT_MAX}, {0,0,-1,-1}},
    {"both-max", INT_MAX, INT_MAX, {INT_MIN,INT_MIN,INT_MAX,INT_MAX}, {1,1,0,0}},
    {"inverted", 3, 4, {28,30,12,16}, {25,26,9,12}},
    {"degenerate", -1, 1, {0,0,0,0}, {1,-1,1,-1}},
};

void unchanged(HDRAW draw, const Surface& surface, const Buffer& pixels, const DcState& state,
               const Resources& resources, int ox, int oy) {
    int actual_x = 0, actual_y = 0;
    p_XDraw_GetOffset(draw, &actual_x, &actual_y);
    check(actual_x == ox && actual_y == oy, "helper preserves canvas offset");
    check(p_XDraw_GetHDC(draw) == surface.dc && state.same(DcState(surface.dc)), "helper preserves caller HDC and DC state");
    require(GdiFlush() != FALSE, "helper pixel observation flush");
    check(std::memcmp(pixels.data(), surface.pixels, byte_count) == 0, "helper preserves all 16384 BGRA bytes");
    check(resources.same(Resources()), "helper preserves canvas/GDI/process handle counts");
}

void test_coords_guard_and_value_args(HWINDOW window) {
    Surface surface;
    reset_surface(surface, background);
    check_bgra(surface, 0, 0, 0x11, 0x22, 0x33, 0xa7);
    check_bgra(surface, 63, 63, 0x11, 0x22, 0x33, 0xa7);
    const int slots = p_XC_GetHandleCount();
    HDRAW draw = p_XDraw_CreateGDI(window, surface.dc);
    require(draw != nullptr && p_XDraw_GetHDC(draw) == surface.dc, "real caller-HDC canvas");
    check(p_XC_GetHandleCount() == slots + 1, "canvas registers exactly one handle");
    Buffer pixels{};
    std::memcpy(pixels.data(), surface.pixels, byte_count);
    save("coords.before.bgra", surface.pixels, byte_count);
    for (const auto& fixture : fixtures) {
        p_XDraw_SetOffset(draw, fixture.ox, fixture.oy);
        GuardedRect backing{guard_left, fixture.input, guard_right};
        GuardedXY caller{guard_left, fixture.input.left, fixture.input.top, guard_right};
        const GuardedXY original_caller = caller;
        const int x = caller.x, y = caller.y;
        const DcState state(surface.dc);
        const Resources resources;
        save(std::string(fixture.name) + ".before.rect", &backing, sizeof(backing));
        save(std::string(fixture.name) + ".before.xy", &caller, sizeof(caller));
        CALL(XDraw_ConvRect, draw, &backing.rect);
        check_rect(backing.rect, fixture.expected);
        check(backing.before == guard_left && backing.after == guard_right, "both 64-bit RECT guards preserved");
        unchanged(draw, surface, pixels, state, resources, fixture.ox, fixture.oy);
        save(std::string(fixture.name) + ".rect.bgra", surface.pixels, byte_count);
        CALL(XDraw_ConvXY, draw, x, y);
        check(x == fixture.input.left && y == fixture.input.top &&
              std::memcmp(&caller, &original_caller, sizeof(caller)) == 0, "ConvXY keeps by-value caller data and guards");
        unchanged(draw, surface, pixels, state, resources, fixture.ox, fixture.oy);
        save(std::string(fixture.name) + ".xy.bgra", surface.pixels, byte_count);
        save(std::string(fixture.name) + ".after.rect", &backing, sizeof(backing));
        save(std::string(fixture.name) + ".after.xy", &caller, sizeof(caller));
        std::printf("OBS|%s|rect=%ld,%ld,%ld,%ld|guards=%016llx,%016llx|xy=%d,%d|offset=%d,%d|canvas_delta=%d|gdi_delta=%ld|process_delta=%ld\n",
            fixture.name, backing.rect.left, backing.rect.top, backing.rect.right, backing.rect.bottom,
            static_cast<unsigned long long>(backing.before), static_cast<unsigned long long>(backing.after), x, y,
            fixture.ox, fixture.oy, p_XC_GetHandleCount() - resources.handles,
            static_cast<long>(Resources().gdi) - resources.gdi, static_cast<long>(Resources().process) - resources.process);
    }
#ifndef XCGUI_ORIGINAL_ORACLE
    // Rebuilt-only safe rejection; the original's fatal invalid inputs are not called.
    const DcState safety_state(surface.dc);
    const Resources safety_resources;
    const HDRAW invalids[]{nullptr, reinterpret_cast<HDRAW>(static_cast<std::uintptr_t>(0xffffffffu)), reinterpret_cast<HDRAW>(window)};
    for (HDRAW invalid : invalids) {
        GuardedRect backing{guard_left, {12,16,28,30}, guard_right};
        const auto before = backing;
        p_XDraw_ConvRect(invalid, &backing.rect);
        p_XDraw_ConvXY(invalid, 12, 16);
        check(std::memcmp(&before, &backing, sizeof(backing)) == 0, "rebuilt-only invalid handle preserves caller backing");
    }
    p_XDraw_ConvRect(draw, nullptr);
    unchanged(draw, surface, pixels, safety_state, safety_resources, -1, 1);
    std::printf("SAFETY|rebuilt-only=1|original-equivalence=0|invalid-handle-null-rect=1\n");
#endif
    p_XDraw_Destroy(draw);
    check(p_XC_GetHandleCount() == slots, "destroy releases exactly the canvas handle");
    check(GetObjectType(surface.dc) == OBJ_MEMDC && GetCurrentObject(surface.dc, OBJ_BITMAP) == surface.bitmap,
          "canvas borrowed caller DC and DIB survive destruction");
    check(std::memcmp(pixels.data(), surface.pixels, byte_count) == 0, "Destroy preserves entire caller buffer");
    save("coords.destroy.bgra", surface.pixels, byte_count);
    require(SetPixelV(surface.dc, 63, 63, RGB(0x44,0x55,0x66)) && GdiFlush(), "caller draws after canvas destruction");
    check_bgra(surface, 63, 63, 0x66, 0x55, 0x44, 0);
    reset_surface(surface, background);
    save("coords.caller-owned.bgra", surface.pixels, byte_count);
    std::printf("OWNERSHIP|caller-dc-dib-alive=1|canvas-handle-delta=%d\n", p_XC_GetHandleCount() - slots);
}

struct GuardedRectF { std::uint64_t before; RECTF rect; std::uint64_t after; };
static_assert(sizeof(GuardedRectF) == 32 && offsetof(GuardedRectF, rect) == 8 &&
              offsetof(GuardedRectF, after) == 24, "RECTF guards directly flank all input bytes");
constexpr std::array<BYTE, 4> gray{128,128,128,255};
struct ColorFixture {
    const char* name;
    COLORREF color;
    RECT rect;
    float fraction;
    int ox, oy;
    BOOL transparent;
    std::array<BYTE, 4> pixel;
};
constexpr ColorFixture color_fixtures[]{
    {"red255", 0xff0000ffu, {12,16,28,30}, 0, 0,0,FALSE, {0,0,255,255}},
    {"red128", 0x800000ffu, {12,16,28,30}, 0, 0,0,FALSE, {64,64,192,255}},
    {"red0", 0x000000ffu, {12,16,28,30}, 0, 0,0,FALSE, gray},
    {"offset", 0xff0000ffu, {12,16,28,30}, 0, 3,4,FALSE, {0,0,255,255}},
    {"transparent", 0xff0000ffu, {12,16,28,30}, 0, 0,0,TRUE, {1,1,255,255}},
    {"transparent-half", 0x800000ffu, {12,16,28,30}, 0, 0,0,TRUE, {64,64,192,255}},
    {"channels", 0xff563412u, {12,16,28,30}, 0, 0,0,FALSE, {86,52,18,255}},
    {"reverse-x", 0xff0000ffu, {28,16,12,30}, 0, 0,0,FALSE, {0,0,255,255}},
    {"reverse-y", 0xff0000ffu, {12,30,28,16}, 0, 0,0,FALSE, {0,0,255,255}},
    {"zero-width", 0xff0000ffu, {12,16,12,30}, 0, 0,0,FALSE, {0,0,255,255}},
    {"zero-height", 0xff0000ffu, {12,16,28,16}, 0, 0,0,FALSE, {0,0,255,255}},
    {"quarter", 0xff0000ffu, {12,16,28,30}, .25f, 0,0,FALSE, {0,0,255,255}},
    {"three-quarter", 0xff0000ffu, {12,16,28,30}, .75f, 0,0,FALSE, {0,0,255,255}},
};

void check_color_buffer(const Surface& surface, RECT bounds, std::array<BYTE, 4> color) {
    bool equal = true;
    for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) {
        const auto& expected = x >= bounds.left && x < bounds.right && y >= bounds.top && y < bounds.bottom ? color : gray;
        if (std::memcmp(surface.pixels + (y * side + x) * 4, expected.data(), 4) != 0) equal = false;
    }
    check(equal, "full BGRA buffer matches literal color and half-open bounds");
}

void test_fill_color_pixels_and_persistent_brush(HWINDOW window) {
    // Native GDI+ lazily retains one process-wide GDI object at first raster
    // fill, even after Graphics/brush deletion. Prime that native path once,
    // before canvas resource baselines; the synchronous notification fixture
    // and the library still own their separate startup tokens.
    {
        Surface native_surface;
        const Resources native_before;
        Gdiplus::GpGraphics* graphics = nullptr;
        Gdiplus::GpSolidFill* brush = nullptr;
        using namespace Gdiplus::DllExports;
        require(GdipCreateFromHDC(native_surface.dc, &graphics) == Gdiplus::Ok &&
                GdipCreateSolidFill(0xffff0000u, &brush) == Gdiplus::Ok &&
                GdipFillRectangle(graphics, brush, 12,16,16,14) == Gdiplus::Ok,
                "complete first native GDI+ raster fill before resource baselines");
        require(GdipDeleteBrush(brush) == Gdiplus::Ok && GdipDeleteGraphics(graphics) == Gdiplus::Ok && GdiFlush(),
                "release native fixture brush and Graphics");
        std::printf("FIXTURE|native-first-fill|gdi-delta=%ld\n", static_cast<long>(Resources().gdi) - native_before.gdi);
    }
    for (bool floating : {false, true}) for (const auto& fixture : color_fixtures) {
        const std::string id = std::string(floating ? "F-" : "I-") + fixture.name;
        Surface surface;
        reset_surface(surface, gray);
        const Resources before;
        const DcState dc_state(surface.dc);
        HDRAW draw = p_XDraw_CreateGDI(window, surface.dc);
        require(draw && p_XDraw_GetHDC(draw) == surface.dc, "real color-fill canvas");
        check(p_XC_GetHandleCount() == before.handles + 1, "color canvas owns one handle");
        p_XDraw_SetOffset(draw, fixture.ox, fixture.oy);
        p_XDraw_SetBrushColor(draw, 0xff00ff00u);
        p_XDraw_EnableWndTransparent(draw, fixture.transparent);
        GuardedRect backing{guard_left, fixture.rect, guard_right};
        GuardedRectF backing_f{guard_left,
            {static_cast<float>(fixture.rect.left) + fixture.fraction,
             static_cast<float>(fixture.rect.top) + fixture.fraction,
             static_cast<float>(fixture.rect.right) + fixture.fraction,
             static_cast<float>(fixture.rect.bottom) + fixture.fraction}, guard_right};
        const auto original = backing;
        const auto original_f = backing_f;
        const void* input = floating ? static_cast<const void*>(&backing_f) : &backing;
        save(id + ".before.rect", input, sizeof(backing));
        save(id + ".baseline.bgra", surface.pixels, byte_count);
        const Resources resources;
        if (floating) CALL(XDraw_FillRectColorF, draw, &backing_f.rect, fixture.color);
        else CALL(XDraw_FillRectColor, draw, &backing.rect, fixture.color);
        save(id + ".draw.bgra", surface.pixels, byte_count);
        require(GdiFlush() != FALSE, "color fill GdiFlush");
        save(id + ".flush.bgra", surface.pixels, byte_count);
        save(id + ".after.rect", input, sizeof(backing));
        check(std::memcmp(&backing, &original, sizeof(backing)) == 0 &&
              std::memcmp(&backing_f, &original_f, sizeof(backing_f)) == 0, "all RECT/RECTF input bytes and guards unchanged");
        const bool reverse = fixture.rect.left > fixture.rect.right || fixture.rect.top > fixture.rect.bottom;
        const bool empty = reverse || fixture.rect.left == fixture.rect.right || fixture.rect.top == fixture.rect.bottom;
        const LONG shift = floating && fixture.fraction > 0 ? 1 : 0;
        const RECT bounds = empty ? RECT{} : RECT{12 - fixture.ox + shift,16 - fixture.oy + shift,
                                                  28 - fixture.ox + shift,30 - fixture.oy + shift};
        check_color_buffer(surface, bounds, fixture.pixel);
        if (!empty) check_bgra(surface, 16, 20, fixture.pixel[0], fixture.pixel[1], fixture.pixel[2], fixture.pixel[3]);
        unsigned changed = 0;
        for (std::size_t i = 0; i < byte_count; i += 4)
            changed += std::memcmp(surface.pixels + i, gray.data(), 4) != 0;
        check(changed == (empty || fixture.color == 0x000000ffu ? 0u : 224u), "exact changed pixel area");
        // Reverse rejects before setting the brush. Zero edges and alpha0 still
        // replace it. Disabling transparency must retain the adjusted alpha254.
        p_XDraw_EnableWndTransparent(draw, FALSE);
        reset_surface(surface, gray);
        const RECT next{12,16,28,30};
        p_XDraw_FillRect(draw, &next);
        require(GdiFlush() != FALSE, "persistent brush observation flush");
        const std::array<BYTE,4> brush_pixel = reverse ? std::array<BYTE,4>{0,255,0,255} : fixture.pixel;
        check_color_buffer(surface, {12-fixture.ox,16-fixture.oy,28-fixture.ox,30-fixture.oy}, brush_pixel);
        save(id + ".brush.bgra", surface.pixels, byte_count);
        int ox = 0, oy = 0;
        p_XDraw_GetOffset(draw, &ox, &oy);
        check(ox == fixture.ox && oy == fixture.oy, "color call preserves offset");
        check(p_XDraw_GetHDC(draw) == surface.dc && dc_state.same(DcState(surface.dc)), "color call preserves borrowed DC state");
        const Resources after_color;
        if (!resources.same(after_color)) std::fprintf(stderr, "DIAG %s color resources: handles=%d/%d gdi=%lu/%lu process=%lu/%lu\n",
            id.c_str(), resources.handles,after_color.handles,resources.gdi,after_color.gdi,resources.process,after_color.process);
        check(resources.same(after_color), "color calls preserve canvas/GDI/process counts");
        Buffer final_pixels{};
        std::memcpy(final_pixels.data(), surface.pixels, byte_count);
        p_XDraw_Destroy(draw);
        const Resources after_destroy;
        if (!before.same(after_destroy)) std::fprintf(stderr, "DIAG %s destroy resources: handles=%d/%d gdi=%lu/%lu process=%lu/%lu\n",
            id.c_str(), before.handles,after_destroy.handles,before.gdi,after_destroy.gdi,before.process,after_destroy.process);
        check(before.same(after_destroy), "color canvas releases its resources");
        check(GetObjectType(surface.dc) == OBJ_MEMDC && GetCurrentObject(surface.dc, OBJ_BITMAP) == surface.bitmap,
              "caller DC/DIB survive color canvas destruction");
        check(std::memcmp(final_pixels.data(), surface.pixels, byte_count) == 0, "destroy preserves final color buffer");
        save(id + ".destroy.bgra", surface.pixels, byte_count);
        require(SetPixelV(surface.dc,63,63,RGB(0x44,0x55,0x66)) && GdiFlush(), "caller paints after color canvas destruction");
        check_bgra(surface,63,63,0x66,0x55,0x44,0);
        std::printf("OBS|%s|color=%08lx|bounds=%ld,%ld,%ld,%ld|changed=%u|brush=%u,%u,%u,%u|offset=%d,%d\n",
            id.c_str(), fixture.color, bounds.left,bounds.top,bounds.right,bounds.bottom,changed,
            brush_pixel[0],brush_pixel[1],brush_pixel[2],brush_pixel[3],ox,oy);
    }
    std::printf("OWNERSHIP|caller-dc-dib-alive=1|canvas-handle-delta=0\n");
}

void image_check(const char* phase) {
#ifdef XCGUI_ORIGINAL_ORACLE
    require(test_support::absent(L"XCGUI_rebuilt.dll"), "original probe excludes rebuilt image");
#else
    require(test_support::absent(L"XCGUI.dll"), "normal test never loads original image");
#endif
    std::printf("IMAGE|phase=%s|original=%d|rebuilt=%d\n", phase,
        !test_support::absent(L"XCGUI.dll"), !test_support::absent(L"XCGUI_rebuilt.dll"));
}

void check_ordinals(HMODULE module, bool fill_color) {
    struct NamedOrdinal { const char* first; WORD second; };
    const std::array<NamedOrdinal,2> items = fill_color
        ? std::array<NamedOrdinal,2>{{{"XDraw_FillRectColor",539}, {"XDraw_FillRectColorF",540}}}
        : std::array<NamedOrdinal,2>{{{"XDraw_ConvRect",487}, {"XDraw_ConvXY",488}}};
    for (const auto& item : items) {
        FARPROC named = GetProcAddress(module, item.first);
        FARPROC ordinal = GetProcAddress(module, MAKEINTRESOURCEA(item.second));
        check(named && named == ordinal, "helper name resolves to exact original ordinal");
        std::printf("ABI|%s|ordinal=%u|same=%d\n", item.first, static_cast<unsigned>(item.second), named && named == ordinal);
    }
}
} // namespace

int wmain(int argc, wchar_t** argv) {
    HMODULE original_module = nullptr;
    HANDLE pinned = INVALID_HANDLE_VALUE;
    try {
        fs::path original_path;
        bool explicit_evidence = false;
        std::wstring selected = L"coords";
        wchar_t scratch[32768]{};
        const DWORD length = GetEnvironmentVariableW(L"PI_SCRATCH_DIR", scratch, 32768);
        if (length > 0 && length < 32768) evidence = fs::path(scratch) / "draw-helpers";
        for (int i = 1; i < argc; ++i) {
            const std::wstring arg = argv[i];
            require(i + 1 < argc, "option requires value");
            if (arg == L"--case") selected = argv[++i];
            else if (arg == L"--evidence-dir") { evidence = argv[++i]; explicit_evidence = true; }
            else if (arg == L"--original-dll") original_path = argv[++i];
            else require(false, "unknown test option");
        }
        require((selected == L"coords" || selected == L"fill-color") && evidence.is_absolute(),
                "--case coords/fill-color with absolute evidence directory");
        const bool fill_color = selected == L"fill-color";
        if (fill_color && !explicit_evidence) evidence = fs::path(scratch) / "draw-fill-color";
        // Deep controller session paths must also work after integration.
        auto native = evidence.lexically_normal().native();
        if (native.rfind(L"\\\\?\\", 0) != 0) native = native.rfind(L"\\\\", 0) == 0
            ? L"\\\\?\\UNC\\" + native.substr(2) : L"\\\\?\\" + native;
        evidence = native;
        fs::create_directories(evidence);
        image_check("entry");
#ifdef XCGUI_ORIGINAL_ORACLE
        require(original_path.is_absolute(), "absolute --original-dll is mandatory for isolated original");
        pinned = CreateFileW(original_path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        require(pinned != INVALID_HANDLE_VALUE, "pin original read-only without replacement/write sharing");
        const std::string hash = test_support::digest_file(original_path);
        require(hash == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "approved original SHA256 before load");
        original_module = LoadLibraryExW(original_path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        wchar_t loaded[32768]{};
        require(original_module && GetModuleFileNameW(original_module, loaded, 32768) && fs::equivalent(original_path, loaded),
                "original loads from pinned exact absolute path");
        std::printf("ORIGINAL_LOAD|sha256=%s|path=%s\n", hash.c_str(), fs::path(loaded).u8string().c_str());
#define BIND(name) p_##name = reinterpret_cast<decltype(&::name)>(GetProcAddress(original_module, #name)); require(p_##name != nullptr, "resolve " #name);
        SUPPORT(BIND)
        if (fill_color) { COLORS(BIND) COLOR_SUPPORT(BIND) }
        else { HELPERS(BIND) }
#undef BIND
        check_ordinals(original_module, fill_color);
#else
        require(original_path.empty(), "normal test does not accept an original DLL");
#define BIND(name) p_##name = &::name;
        SUPPORT(BIND)
        if (fill_color) { COLORS(BIND) COLOR_SUPPORT(BIND) }
        else { HELPERS(BIND) }
#undef BIND
        check_ordinals(GetModuleHandleW(L"XCGUI_rebuilt.dll"), fill_color);
#endif
        image_check("bound");
        // Finish notification setup before measuring process resources. The default
        // worker briefly owns a palette/DC after Startup returns. This fixture owns
        // a separate token; XInitXCGUI/XExitXCGUI retain the library's own lifetime.
        const Gdiplus::GdiplusStartupInput notification_input(nullptr, TRUE, FALSE);
        Gdiplus::GdiplusStartupOutput notification_output{};
        ULONG_PTR gdiplus_token = 0, notification_token = 0;
        require(Gdiplus::GdiplusStartup(&gdiplus_token, &notification_input,
                                      &notification_output) == Gdiplus::Ok,
                "start fixture GDI+ with synchronous notifications");
        require(notification_output.NotificationHook(&notification_token) == Gdiplus::Ok,
                "complete fixture GDI+ notification initialization");
        require(p_XInitXCGUI(FALSE) != FALSE, "real XCGUI GDI+ initialization");
        HWINDOW window = p_XWnd_Create(0,0,side,side,L"draw-helpers-coords",nullptr,0);
        require(window && IsWindow(p_XWnd_GetHWND(window)), "live real Windows canvas owner");
        if (fill_color) test_fill_color_pixels_and_persistent_brush(window);
        else test_coords_guard_and_value_args(window);
        p_XWnd_DestroyWindow(window);
        p_XExitXCGUI();
        notification_output.NotificationUnhook(notification_token);
        Gdiplus::GdiplusShutdown(gdiplus_token);
        if (fill_color) {
            check(calls_XDraw_FillRectColor == 13 && calls_XDraw_FillRectColorF == 13, "both color APIs actually called for every fixture");
            std::printf("CALL|XDraw_FillRectColor|count=%u\nCALL|XDraw_FillRectColorF|count=%u\n",
                calls_XDraw_FillRectColor, calls_XDraw_FillRectColorF);
        } else {
            check(calls_XDraw_ConvRect == 10 && calls_XDraw_ConvXY == 10, "both helper APIs actually called for every fixture");
            std::printf("CALL|XDraw_ConvRect|count=%u\nCALL|XDraw_ConvXY|count=%u\n", calls_XDraw_ConvRect, calls_XDraw_ConvXY);
        }
        image_check("after-exit");
        if (original_module) { require(FreeLibrary(original_module) != FALSE, "release isolated original module"); original_module = nullptr; }
        if (pinned != INVALID_HANDLE_VALUE) { CloseHandle(pinned); pinned = INVALID_HANDLE_VALUE; }
        std::printf("RESULT=%s case=%s fixtures=%u checks=%u failures=%u snapshots=%u\n", failures ? "FAIL" : "PASS",
            fill_color ? "fill-color" : "coords", fill_color ? 26u : 10u, checks, failures, snapshots);
        return failures ? 1 : 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "RESULT=FAIL %s\n", error.what());
        if (original_module) FreeLibrary(original_module);
        if (pinned != INVALID_HANDLE_VALUE) CloseHandle(pinned);
        return 1;
    }
}
