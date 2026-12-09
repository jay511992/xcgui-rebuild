// Real 32-bit DIB observations, compiled against the new import library or as a
// SHA256-gated, absolute-path-only original oracle. API types come from the SDK
// declarations, including BOOL Polyline and const POINT* MoveToEx.
// Expected pixels are produced independently by native GDI, using the recovered
// offset contract. Every snapshot compares all 16,384 bytes and emits SHA256.
#include <windows.h>
#include <psapi.h>
#include <bcrypt.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <map>
#include <string>
#include <vector>
#include "xcgui_rebuild.h"
#include <objidl.h>
#include <gdiplus.h>

#define CORE_APIS(X) \
    X(XInitXCGUI) X(XExitXCGUI) X(XWnd_Create) X(XWnd_GetHWND) \
    X(XWnd_DestroyWindow) X(XDraw_CreateGDI) X(XDraw_Destroy) \
    X(XDraw_GetHDC) X(XDraw_SetOffset) X(XDraw_GetOffset) \
    X(XObj_GetType) X(XC_GetHandleCount)
#define GDI_APIS(X) \
    X(XDraw_GDI_RestoreGDIOBJ) X(XDraw_GDI_SetBkMode) \
    X(XDraw_GDI_SelectClipRgn) X(XDraw_GDI_CreateSolidBrush) \
    X(XDraw_GDI_CreatePen) X(XDraw_GDI_CreateRectRgn) \
    X(XDraw_GDI_CreateRoundRectRgn) X(XDraw_GDI_CreatePolygonRgn) \
    X(XDraw_GDI_Rectangle) X(XDraw_GDI_FillRgn) X(XDraw_GDI_Ellipse) \
    X(XDraw_GDI_FrameRgn) X(XDraw_GDI_MoveToEx) X(XDraw_GDI_LineTo) \
    X(XDraw_GDI_Polyline) X(XDraw_GDI_DrawIconEx) X(XDraw_GDI_BitBlt) \
    X(XDraw_GDI_BitBlt2) X(XDraw_GDI_AlphaBlend) X(XDraw_GDI_SetPixel)
#define DECLARE_API(name) decltype(&::name) p_##name = nullptr;
CORE_APIS(DECLARE_API)
GDI_APIS(DECLARE_API)
#undef DECLARE_API
#define DECLARE_COUNT(name) unsigned calls_##name = 0;
GDI_APIS(DECLARE_COUNT)
#undef DECLARE_COUNT
#define CALL(name, ...) (++calls_##name, p_##name(__VA_ARGS__))

namespace {
constexpr int side = 64;
constexpr std::size_t byte_count = side * side * 4;
int checks = 0;
int failures = 0;
unsigned snapshots = 0;
std::wstring evidence_dir;
std::map<std::string, std::string> first_hashes;

void check(bool condition, const char* label) {
    ++checks;
    if (!condition) {
        ++failures;
        std::fprintf(stderr, "FAIL %s\n", label);
    }
}
void require(bool condition, const char* label) {
    check(condition, label);
    if (!condition) std::exit(2);
}
bool absent(const wchar_t* name) {
    if (::GetModuleHandleW(name)) return false;
    HMODULE modules[1024]{};
    DWORD bytes = 0;
    if (!::EnumProcessModules(::GetCurrentProcess(), modules, sizeof(modules), &bytes) ||
        bytes > sizeof(modules)) return false;
    for (std::size_t i = 0; i < bytes / sizeof(HMODULE); ++i) {
        wchar_t path[32768]{};
        if (!::GetModuleFileNameW(modules[i], path, 32768)) return false;
        const auto* base = std::wcsrchr(path, L'\\');
        if (_wcsicmp(base ? base + 1 : path, name) == 0) return false;
    }
    return true;
}
struct Sha256 {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    std::vector<unsigned char> object;
    Sha256() {
        require(::BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM,
                                             nullptr, 0) >= 0, "open SHA256");
        DWORD size = 0, copied = 0;
        require(::BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH,
                    reinterpret_cast<PUCHAR>(&size), sizeof(size), &copied, 0) >= 0,
                "SHA256 object size");
        object.resize(size);
        require(::BCryptCreateHash(algorithm, &hash, object.data(), size,
                                  nullptr, 0, 0) >= 0, "create SHA256");
    }
    ~Sha256() {
        if (hash) ::BCryptDestroyHash(hash);
        if (algorithm) ::BCryptCloseAlgorithmProvider(algorithm, 0);
    }
    void add(const void* data, DWORD size) {
        require(::BCryptHashData(hash, reinterpret_cast<PUCHAR>(const_cast<void*>(data)),
                                size, 0) >= 0, "hash bytes");
    }
    std::string finish() {
        unsigned char digest[32]{};
        require(::BCryptFinishHash(hash, digest, sizeof(digest), 0) >= 0, "finish SHA256");
        char text[65]{};
        constexpr char hex[] = "0123456789abcdef";
        for (unsigned i = 0; i < 32; ++i) {
            text[i * 2] = hex[digest[i] >> 4];
            text[i * 2 + 1] = hex[digest[i] & 15];
        }
        return text;
    }
};

#ifdef XCGUI_ORIGINAL_ORACLE
HMODULE load_original() {
    constexpr auto path = L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll";
    // Keep a read-only handle open WITHOUT write/delete sharing through the load,
    // so the file checked here cannot be replaced between the hash and mapping.
    HANDLE file = ::CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    require(file != INVALID_HANDLE_VALUE, "open pinned original read only");
    Sha256 sha;
    unsigned char block[65536];
    DWORD count = 0;
    for (;;) {
        require(::ReadFile(file, block, sizeof(block), &count, nullptr) != FALSE,
                "read pinned original");
        if (!count) break;
        sha.add(block, count);
    }
    require(sha.finish() == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d",
            "pinned original SHA256 before loading");
    HMODULE module = ::LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
                                                  LOAD_LIBRARY_SEARCH_SYSTEM32);
    ::CloseHandle(file);
    require(module != nullptr, "load absolute pinned original");
    wchar_t loaded[32768]{};
    require(::GetModuleFileNameW(module, loaded, 32768) != 0 && _wcsicmp(path, loaded) == 0,
            "original loaded from exact absolute path");
    return module;
}
#endif

void setup_evidence() {
    wchar_t scratch[32768]{};
    DWORD length = ::GetEnvironmentVariableW(L"PI_SCRATCH_DIR", scratch, 32768);
    require(length > 0 && length < 32768 && length >= 3 && scratch[1] == L':' &&
            (scratch[2] == L'\\' || scratch[2] == L'/'), "absolute session PI_SCRATCH_DIR");
    std::wstring qa(scratch);
    while (!qa.empty() && (qa.back() == L'\\' || qa.back() == L'/')) qa.pop_back();
    const auto cut = qa.find_last_of(L"\\/");
    if (_wcsicmp(qa.substr(cut + 1).c_str(), L"qa") != 0) qa += L"\\qa";
    require(::CreateDirectoryW(qa.c_str(), nullptr) || ::GetLastError() == ERROR_ALREADY_EXISTS,
            "create qa evidence directory");
#ifdef XCGUI_ORIGINAL_ORACLE
    evidence_dir = qa + L"\\draw-gdi-oracle";
#else
    evidence_dir = qa + L"\\draw-gdi-rebuilt";
#endif
    require(::CreateDirectoryW(evidence_dir.c_str(), nullptr) ||
            ::GetLastError() == ERROR_ALREADY_EXISTS, "create pixel evidence directory");
}
void save_bytes(const char* stage, const char* suffix, const void* bytes) {
    std::wstring filename = evidence_dir + L"\\";
    for (const char* c = stage; *c; ++c) filename += static_cast<wchar_t>(*c);
    for (const char* c = suffix; *c; ++c) filename += static_cast<wchar_t>(*c);
    FILE* file = nullptr;
    require(_wfopen_s(&file, filename.c_str(), L"wb") == 0 && file, "open BGRA evidence");
    const auto written = std::fwrite(bytes, 1, byte_count, file);
    const int closed = std::fclose(file);
    require(written == byte_count && closed == 0, "write complete BGRA evidence");
}
struct Surface {
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ previous = nullptr;
    std::uint32_t* pixels = nullptr;
    Surface() {
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = side;
        info.bmiHeader.biHeight = -side;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        dc = ::CreateCompatibleDC(nullptr);
        void* bits = nullptr;
        bitmap = ::CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        require(dc && bitmap && bits, "real 32-bit BGRA DIB and DC");
        previous = ::SelectObject(dc, bitmap);
        require(previous && previous != HGDI_ERROR, "select DIB");
        pixels = static_cast<std::uint32_t*>(bits);
        clear();
    }
    ~Surface() {
        check(::SelectObject(dc, previous) == bitmap, "withdraw caller DIB before deletion");
        check(::DeleteObject(bitmap) != FALSE, "delete caller DIB");
        check(::DeleteDC(dc) != FALSE, "delete caller DC");
    }
    void clear(std::uint32_t color = 0) {
        require(::GdiFlush() != FALSE, "GdiFlush before DIB write");
        for (int i = 0; i < side * side; ++i) pixels[i] = color;
    }
    Surface(const Surface&) = delete;
    Surface& operator=(const Surface&) = delete;
};
unsigned nonzero_rgb(const Surface& s) {
    unsigned count = 0;
    for (int i = 0; i < side * side; ++i) if (s.pixels[i] & 0x00ffffffu) ++count;
    return count;
}
void snapshot(const char* stage, Surface& actual, Surface& expected, bool visible = true) {
    require(::GdiFlush() != FALSE, "GdiFlush before full DIB comparison");
    const bool same = std::memcmp(actual.pixels, expected.pixels, byte_count) == 0;
    const unsigned lit = nonzero_rgb(actual);
    check(same, stage);
    if (visible) check(lit > 0, "visible nonzero RGB pixels");
    Sha256 sha;
    sha.add(actual.pixels, static_cast<DWORD>(byte_count));
    const auto hash = sha.finish();
    const auto inserted = first_hashes.emplace(stage, hash);
    if (!inserted.second) check(inserted.first->second == hash, "repeat produces identical full-buffer SHA256");
    std::printf("GDI|%s|sha256=%s|nonzero=%u|reference=%d\n",
                stage, hash.c_str(), lit, same ? 1 : 0);
    save_bytes(stage, ".bgra", actual.pixels);
    save_bytes(stage, ".reference.bgra", expected.pixels);
    ++snapshots;
}
void same_result(const char* stage, BOOL actual, BOOL expected) {
    std::printf("GDI|%s|result=%d|native=%d\n", stage, actual, expected);
    check(actual == expected && actual != FALSE, stage);
}
void same_return(const char* stage, BOOL actual, BOOL expected) {
    // Boundary/native-failure cases may legitimately return zero. Callers must
    // supply the recovered precondition's result, rather than blanket native GDI.
    std::printf("GDI|%s|result=%d|expected=%d\n", stage, actual, expected);
    check(actual == expected, stage);
}
bool retired(HGDIOBJ object) {
    if (!object) return false;
    // GetObjectType alone can return a cached OBJ_PEN after deletion on Windows.
    // Query actual object data (or the actual region) after the caller's flush.
    const DWORD type = ::GetObjectType(object);
    if (!type) return true;
    if (type == OBJ_REGION) {
        RECT box{};
        return ::GetRgnBox(static_cast<HRGN>(object), &box) == ERROR;
    }
    unsigned char data[128]{};
    return ::GetObjectW(object, sizeof(data), data) == 0;
}
void cleanup_fallback(HGDIOBJ object) {
    // A broken implementation should fail the ownership assertion, while the
    // fixture still releases any survivor. Never pass stock/external objects.
    if (object && !retired(object)) check(::DeleteObject(object) != FALSE,
                                              "cleanup surviving canvas-created object");
}
void region_equal(const char* stage, HRGN actual, HRGN expected) {
    require(actual && expected, "region fixture created");
    const bool equal = ::EqualRgn(actual, expected) != FALSE;
    RECT box{};
    const int kind = ::GetRgnBox(actual, &box);
    std::printf("GDI|%s|equal=%d|kind=%d|box=%ld,%ld,%ld,%ld\n", stage,
                equal ? 1 : 0, kind, box.left, box.top, box.right, box.bottom);
    check(equal, stage);
}

void primitives(HWINDOW window, int ox, int oy, const char* label) {
    Surface actual, expected;
    HDRAW draw = p_XDraw_CreateGDI(window, actual.dc);
    require(draw != nullptr, "canvas for primitives");
    if (ox || oy) p_XDraw_SetOffset(draw, ox, oy);
    int x = -99, y = -99;
    p_XDraw_GetOffset(draw, &x, &y);
    check(x == ox && y == oy, "default/positive/negative canvas offsets");
    const auto stock_brush = ::GetStockObject(WHITE_BRUSH);
    const auto stock_pen = ::GetStockObject(BLACK_PEN);
    HBRUSH external_brush = ::CreateSolidBrush(RGB(12, 29, 43));
    HPEN external_pen = ::CreatePen(PS_SOLID, 1, RGB(230, 221, 211));
    require(external_brush && external_pen, "external state fixtures");
    const HGDIOBJ old_brush = ::SelectObject(actual.dc, external_brush);
    const HGDIOBJ old_pen = ::SelectObject(actual.dc, external_pen);

    HBRUSH brush1 = CALL(XDraw_GDI_CreateSolidBrush, draw, RGB(30, 120, 210));
    HBRUSH brush2 = CALL(XDraw_GDI_CreateSolidBrush, draw, RGB(170, 50, 90));
    HPEN pen1 = CALL(XDraw_GDI_CreatePen, draw, PS_SOLID, 1, RGB(240, 220, 20));
    HPEN pen2 = CALL(XDraw_GDI_CreatePen, draw, PS_SOLID, 2, RGB(20, 230, 80));
    require(brush1 && brush2 && pen1 && pen2, "canvas brush/pen fixtures");
    const bool unselected = ::GetCurrentObject(actual.dc, OBJ_BRUSH) == external_brush &&
                            ::GetCurrentObject(actual.dc, OBJ_PEN) == external_pen;
    check(unselected, "object creation preserves selected caller brush and pen");
    std::printf("GDI|%s-state|create-unselected=%d\n", label, unselected ? 1 : 0);
    check(::SelectObject(actual.dc, brush1) == external_brush, "select canvas brush");
    check(::SelectObject(actual.dc, pen1) == external_pen, "select canvas pen");
    HBRUSH native_brush = ::CreateSolidBrush(RGB(30, 120, 210));
    HPEN native_pen = ::CreatePen(PS_SOLID, 1, RGB(240, 220, 20));
    require(native_brush && native_pen, "native reference brush/pen");
    const HGDIOBJ eb = ::SelectObject(expected.dc, native_brush);
    const HGDIOBJ ep = ::SelectObject(expected.dc, native_pen);
    const int b1 = CALL(XDraw_GDI_SetBkMode, draw, TRUE);
    const int b2 = CALL(XDraw_GDI_SetBkMode, draw, FALSE);
    const int b3 = CALL(XDraw_GDI_SetBkMode, draw, -7);
    std::printf("GDI|%s-bkmode|previous=%d,%d,%d|current=%d\n", label, b1, b2, b3,
                ::GetBkMode(actual.dc));
    check(b1 == OPAQUE && b2 == TRANSPARENT && b3 == OPAQUE &&
          ::GetBkMode(actual.dc) == TRANSPARENT, "BOOL background mode translation");
    char stage[128]{};
    std::snprintf(stage, sizeof(stage), "%s-rectangle", label);
    same_result(stage, CALL(XDraw_GDI_Rectangle, draw, 8, 9, 28, 24),
                ::Rectangle(expected.dc, 8 - ox, 9 - oy, 28 - ox, 24 - oy));
    snapshot(stage, actual, expected);

    check(::SelectObject(actual.dc, brush2) == brush1, "replace selected brush");
    check(::SelectObject(actual.dc, pen2) == pen1, "replace selected pen");
    HBRUSH native_brush2 = ::CreateSolidBrush(RGB(170, 50, 90));
    HPEN native_pen2 = ::CreatePen(PS_SOLID, 2, RGB(20, 230, 80));
    require(native_brush2 && native_pen2, "replacement native fixtures");
    ::SelectObject(expected.dc, native_brush2);
    ::SelectObject(expected.dc, native_pen2);
    RECT ellipse{30, 10, 49, 29}, preserved = ellipse;
    std::snprintf(stage, sizeof(stage), "%s-ellipse", label);
    same_result(stage, CALL(XDraw_GDI_Ellipse, draw, &ellipse),
                ::Ellipse(expected.dc, 30 - ox, 10 - oy, 49 - ox, 29 - oy));
    check(std::memcmp(&ellipse, &preserved, sizeof(ellipse)) == 0, "Ellipse RECT unchanged");
    snapshot(stage, actual, expected);

    ::MoveToEx(actual.dc, 2, 3, nullptr);
    ::MoveToEx(expected.dc, 2, 3, nullptr);
    POINT previous{-999, -999}; // Writable storage, passed with the SDK const type.
    const BOOL moved = CALL(XDraw_GDI_MoveToEx, draw, 9, 34, &previous);
    POINT native_previous{};
    const BOOL native_moved = ::MoveToEx(expected.dc, 9 - ox, 34 - oy, &native_previous);
    POINT current{};
    ::GetCurrentPositionEx(actual.dc, &current);
    std::printf("GDI|%s-moveto|result=%d|previous=%ld,%ld|current=%ld,%ld\n", label,
                moved, previous.x, previous.y, current.x, current.y);
    check(moved == native_moved && moved && previous.x == 2 && previous.y == 3 &&
          current.x == 9 - ox && current.y == 34 - oy,
          "MoveToEx writes previous physical position despite const declaration");
    std::snprintf(stage, sizeof(stage), "%s-line", label);
    same_result(stage, CALL(XDraw_GDI_LineTo, draw, 45, 36),
                ::LineTo(expected.dc, 45 - ox, 36 - oy));
    snapshot(stage, actual, expected);
    POINT line[]{{9, 42}, {20, 32}, {33, 46}, {51, 36}};
    POINT line_copy[4];
    POINT shifted[4];
    std::memcpy(line_copy, line, sizeof(line));
    for (int i = 0; i < 4; ++i) shifted[i] = {line[i].x - ox, line[i].y - oy};
    std::snprintf(stage, sizeof(stage), "%s-polyline", label);
    same_result(stage, CALL(XDraw_GDI_Polyline, draw, line, 4),
                ::Polyline(expected.dc, shifted, 4));
    check(std::memcmp(line_copy, line, sizeof(line)) == 0, "Polyline POINT input unchanged");
    snapshot(stage, actual, expected);

    HRGN rect = CALL(XDraw_GDI_CreateRectRgn, draw, 5, 5, 21, 17);
    HRGN round = CALL(XDraw_GDI_CreateRoundRectRgn, draw, 25, 35, 49, 56, 9, 7);
    POINT polygon[]{{7, 23}, {23, 19}, {30, 30}, {18, 43}, {5, 34}};
    POINT polygon_copy[5], shifted_polygon[5];
    std::memcpy(polygon_copy, polygon, sizeof(polygon));
    for (int i = 0; i < 5; ++i) shifted_polygon[i] = {polygon[i].x - ox, polygon[i].y - oy};
    HRGN poly = CALL(XDraw_GDI_CreatePolygonRgn, draw, polygon, 5, WINDING);
    HRGN native_rect = ::CreateRectRgn(5 - ox, 5 - oy, 21 - ox, 17 - oy);
    HRGN native_round = ::CreateRoundRectRgn(25 - ox, 35 - oy, 49 - ox, 56 - oy, 9, 7);
    HRGN native_poly = ::CreatePolygonRgn(shifted_polygon, 5, WINDING);
    check(std::memcmp(polygon_copy, polygon, sizeof(polygon)) == 0,
          "CreatePolygonRgn POINT input unchanged");
    std::snprintf(stage, sizeof(stage), "%s-rect-region", label);
    region_equal(stage, rect, native_rect);
    std::snprintf(stage, sizeof(stage), "%s-round-region", label);
    region_equal(stage, round, native_round);
    std::snprintf(stage, sizeof(stage), "%s-polygon-region", label);
    region_equal(stage, poly, native_poly);
    std::snprintf(stage, sizeof(stage), "%s-fill-region", label);
    same_result(stage, CALL(XDraw_GDI_FillRgn, draw, poly, brush1),
                ::FillRgn(expected.dc, native_poly, native_brush));
    snapshot(stage, actual, expected);
    std::snprintf(stage, sizeof(stage), "%s-frame-region", label);
    same_result(stage, CALL(XDraw_GDI_FrameRgn, draw, round, brush2, 2, 3),
                ::FrameRgn(expected.dc, native_round, native_brush2, 2, 3));
    snapshot(stage, actual, expected);

    // Clear both DIBs so clip containment assertions cannot pass on old pixels.
    actual.clear(); expected.clear();
    const int clipped = CALL(XDraw_GDI_SelectClipRgn, draw, rect);
    const int native_clipped = ::SelectClipRgn(expected.dc, native_rect);
    check(clipped == native_clipped && clipped == SIMPLEREGION, "rectangular clip selected");
    std::snprintf(stage, sizeof(stage), "%s-clip", label);
    same_result(stage, CALL(XDraw_GDI_Rectangle, draw, 0, 0, 60, 60),
                ::Rectangle(expected.dc, -ox, -oy, 60 - ox, 60 - oy));
    require(::GdiFlush() != FALSE, "flush clip result");
    bool contained = true;
    for (int py = 0; py < side; ++py) for (int px = 0; px < side; ++px)
        if (actual.pixels[py * side + px] && !::PtInRegion(rect, px, py)) contained = false;
    std::printf("GDI|%s-clip-state|result=%d|contained=%d\n", label, clipped, contained ? 1 : 0);
    check(contained, "clip suppresses all pixels outside region");
    snapshot(stage, actual, expected);
    const int removed = CALL(XDraw_GDI_SelectClipRgn, draw, nullptr);
    check(removed == ::SelectClipRgn(expected.dc, nullptr), "NULL clip removes clipping");
    const COLORREF color = RGB(91, 182, 73);
    const COLORREF result = CALL(XDraw_GDI_SetPixel, draw, 53, 52, color);
    const COLORREF native_result = ::SetPixel(expected.dc, 53 - ox, 52 - oy, color);
    std::printf("GDI|%s-setpixel|result=%lu|native=%lu\n", label, result, native_result);
    check(result == native_result && result == color, "SetPixel returns COLORREF");
    std::snprintf(stage, sizeof(stage), "%s-setpixel", label);
    snapshot(stage, actual, expected);

    // Withdraw and retire the independent reference objects before checking
    // the API-created handles' lifetime.
    ::SelectObject(expected.dc, eb); ::SelectObject(expected.dc, ep);
    for (auto object : {reinterpret_cast<HGDIOBJ>(native_brush),
                       reinterpret_cast<HGDIOBJ>(native_brush2),
                       reinterpret_cast<HGDIOBJ>(native_pen),
                       reinterpret_cast<HGDIOBJ>(native_pen2),
                       reinterpret_cast<HGDIOBJ>(native_rect),
                       reinterpret_cast<HGDIOBJ>(native_round),
                       reinterpret_cast<HGDIOBJ>(native_poly)})
        check(::DeleteObject(object) != FALSE, "delete native reference object");

    // GDI-only creators do not remember native SelectObject calls. Explicitly
    // restore the caller's objects BEFORE requesting canvas-owned cleanup.
    check(::SelectObject(actual.dc, external_brush) == brush2, "withdraw replacement brush");
    check(::SelectObject(actual.dc, external_pen) == pen2, "withdraw replacement pen");
    // A DIB DC retains the last *realized* pen/brush after deselection. Drawing
    // with the caller's replacements retires that native GDI realization before
    // the ownership query (also reproduced by native-gdiplus-retirement.py).
    check(::Rectangle(actual.dc, 1, 1, 4, 4) != FALSE, "realize caller objects before Restore");
    require(::GdiFlush() != FALSE, "commit native deselection before object deletion");
    CALL(XDraw_GDI_RestoreGDIOBJ, draw);
    require(::GdiFlush() != FALSE, "flush queued object deletion after Restore");
    const HGDIOBJ owned[]{brush1, brush2, pen1, pen2, rect, round, poly};
    bool deleted = true;
    for (auto object : owned) deleted = retired(object) && deleted;
    const bool external_valid = ::GetObjectType(external_brush) == OBJ_BRUSH &&
                                ::GetObjectType(external_pen) == OBJ_PEN &&
                                ::GetCurrentObject(actual.dc, OBJ_BRUSH) == external_brush &&
                                ::GetCurrentObject(actual.dc, OBJ_PEN) == external_pen;
    const bool stock_valid = ::GetObjectType(stock_brush) == OBJ_BRUSH &&
                             ::GetObjectType(stock_pen) == OBJ_PEN;
    std::printf("GDI|%s-restore|owned-retired=%d|external=%d|stock=%d|dc=%d\n", label,
                deleted ? 1 : 0, external_valid ? 1 : 0, stock_valid ? 1 : 0,
                ::GetObjectType(actual.dc) == OBJ_MEMDC ? 1 : 0);
    check(deleted && external_valid && stock_valid, "restore ownership and caller state");
    for (auto object : owned) cleanup_fallback(object);
    CALL(XDraw_GDI_RestoreGDIOBJ, draw); // Idempotent cleanup of an empty vector.
    p_XDraw_Destroy(draw);
    check(p_XObj_GetType(reinterpret_cast<HXCGUI>(draw)) == -1, "destroy retracts primitive canvas");
    check(::GetObjectType(actual.dc) == OBJ_MEMDC &&
          ::GetCurrentObject(actual.dc, OBJ_BITMAP) == actual.bitmap, "caller DC and DIB survive");
    // Verify the surviving external objects can still draw after canvas destruction.
    check(::Rectangle(actual.dc, 1, 1, 4, 4) != FALSE, "caller DC draws after Destroy");
    ::SelectObject(actual.dc, old_brush); ::SelectObject(actual.dc, old_pen);
    check(::DeleteObject(external_brush) != FALSE, "delete external brush once");
    check(::DeleteObject(external_pen) != FALSE, "delete external pen once");
}

HICON create_icon() {
    // 8x8 opaque color quadrants, generated entirely in memory. The 1bpp AND
    // mask is zero; the color bitmap is BGRA with alpha 255.
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = 8; info.bmiHeader.biHeight = -8;
    info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP color = ::CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    unsigned char mask_bits[16]{};
    HBITMAP mask = ::CreateBitmap(8, 8, 1, 1, mask_bits);
    require(color && mask && bits, "self-contained icon bitmaps");
    auto* pixels = static_cast<std::uint32_t*>(bits);
    for (int y = 0; y < 8; ++y) for (int x = 0; x < 8; ++x)
        pixels[y * 8 + x] = 0xff000000u | (x < 4 ? 0x00c02010u : 0x0010a0e0u) |
                           (y < 4 ? 0x00000500u : 0x00003000u);
    ICONINFO icon{};
    icon.fIcon = TRUE; icon.hbmColor = color; icon.hbmMask = mask;
    HICON result = ::CreateIconIndirect(&icon);
    check(::DeleteObject(color) != FALSE && ::DeleteObject(mask) != FALSE,
          "delete copied icon fixture bitmaps");
    require(result != nullptr, "create in-memory icon");
    return result;
}
void transfers(HWINDOW window) {
    Surface actual, expected, source;
    for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x)
        source.pixels[y * side + x] = ((x * 7 + y * 3) & 255u) << 24 |
                                    ((x * 11 + 13) & 255u) << 16 |
                                    ((y * 9 + 17) & 255u) << 8 |
                                    ((x * 5 + y * 7 + 19) & 255u);
    const std::vector<std::uint32_t> source_copy(source.pixels, source.pixels + side * side);
    HDRAW draw = p_XDraw_CreateGDI(window, actual.dc);
    HDRAW src_draw = p_XDraw_CreateGDI(window, source.dc);
    require(draw && src_draw, "two canvases for transfer");
    require(p_XDraw_GetHDC(draw) == actual.dc && p_XDraw_GetHDC(src_draw) == source.dc,
            "transfers use caller DCs");
    HICON icon = create_icon();
    constexpr std::array<POINT, 3> offsets{{{0, 0}, {4, 3}, {-3, -2}}};
    const char* labels[]{"default", "positive", "negative"};
    char stage[128]{};
    for (std::size_t i = 0; i < offsets.size(); ++i) {
        const int ox = offsets[i].x, oy = offsets[i].y;
        p_XDraw_SetOffset(draw, ox, oy);
        p_XDraw_SetOffset(src_draw, -2, 5); // Different offsets on BOTH axes.
        actual.clear(); expected.clear();
        std::snprintf(stage, sizeof(stage), "%s-raw-bitblt", labels[i]);
        same_result(stage, CALL(XDraw_GDI_BitBlt, draw, 10, 12, 19, 15, source.dc, 7, 8, SRCCOPY),
                    ::BitBlt(expected.dc, 10 - ox, 12 - oy, 19, 15, source.dc, 7, 8, SRCCOPY));
        snapshot(stage, actual, expected);
        actual.clear(); expected.clear();
        std::snprintf(stage, sizeof(stage), "%s-bitblt2", labels[i]);
        // Original contract: source x - offset_x, source y + offset_y.
        same_result(stage, CALL(XDraw_GDI_BitBlt2, draw, 15, 17, 18, 16, src_draw, 6, 7, SRCCOPY),
                    ::BitBlt(expected.dc, 15 - ox, 17 - oy, 18, 16, source.dc, 8, 12, SRCCOPY));
        require(::GdiFlush() != FALSE, "flush BitBlt2 sample");
        check(actual.pixels[(17 - oy) * side + 15 - ox] == source.pixels[12 * side + 8],
              "BitBlt2 source y adds its own positive offset");
        snapshot(stage, actual, expected);
        actual.clear(); expected.clear();
        std::snprintf(stage, sizeof(stage), "%s-icon", labels[i]);
        same_result(stage, CALL(XDraw_GDI_DrawIconEx, draw, 22, 24, icon, 8, 8, 0,
                                nullptr, DI_NORMAL),
                    ::DrawIconEx(expected.dc, 22 - ox, 24 - oy, icon, 8, 8, 0, nullptr, DI_NORMAL));
        snapshot(stage, actual, expected);
        constexpr int alphas[]{-128, -1, 0, 1, 128, 254, 255, 256, 511};
        for (int alpha : alphas) {
            actual.clear(0x00402010u); expected.clear(0x00402010u);
            const BYTE byte_alpha = static_cast<BYTE>(alpha);
            const BLENDFUNCTION blend{AC_SRC_OVER, 0, byte_alpha, 0};
            std::snprintf(stage, sizeof(stage), "%s-alpha-%d", labels[i], alpha);
            same_result(stage, CALL(XDraw_GDI_AlphaBlend, draw, 13, 14, 20, 16,
                                    source.dc, 4, 6, 10, 8, alpha),
                        ::AlphaBlend(expected.dc, 13 - ox, 14 - oy, 20, 16,
                                     source.dc, 4, 6, 10, 8, blend));
            require(::GdiFlush() != FALSE, "flush alpha sample");
            const auto sample = actual.pixels[(14 - oy) * side + 13 - ox];
            const bool effect = sample != 0x00402010u;
            std::printf("GDI|%s-state|byte=%u|sample=%08x|changed=%d\n", stage,
                        static_cast<unsigned>(byte_alpha), sample, effect ? 1 : 0);
            if (byte_alpha == 0) check(sample == 0x00402010u, "alpha zero including 256 unchanged");
            if (byte_alpha == 255) check((sample & 0x00ffffffu) ==
                                          (source.pixels[6 * side + 4] & 0x00ffffffu),
                                         "opaque alpha ignores source per-pixel alpha");
            if (byte_alpha == 128) check(effect, "half alpha visibly changes destination");
            snapshot(stage, actual, expected);
        }
    }
    check(::GdiFlush() != FALSE && std::memcmp(source.pixels, source_copy.data(), byte_count) == 0,
          "all transfers preserve source DIB bytes");
    check(::DestroyIcon(icon) != FALSE, "delete local icon fixture");
    p_XDraw_Destroy(src_draw); p_XDraw_Destroy(draw);
    check(::GetObjectType(source.dc) == OBJ_MEMDC && ::GetObjectType(actual.dc) == OBJ_MEMDC,
          "both transfer caller DCs survive Destroy");
}

void lifecycle(HWINDOW window) {
    Surface caller;
    const int count = p_XC_GetHandleCount();
    auto cycle = [&]() {
        HDRAW draw = p_XDraw_CreateGDI(window, caller.dc);
        require(draw != nullptr, "stress canvas");
        check(p_XC_GetHandleCount() == count + 1, "one canvas handle slot");
        const POINT points[]{{1, 1}, {5, 1}, {3, 6}};
        const HGDIOBJ objects[]{CALL(XDraw_GDI_CreateSolidBrush, draw, RGB(1, 2, 3)),
            CALL(XDraw_GDI_CreatePen, draw, PS_DASH, 1, RGB(4, 5, 6)),
            CALL(XDraw_GDI_CreateRectRgn, draw, 1, 2, 8, 9),
            CALL(XDraw_GDI_CreateRoundRectRgn, draw, 1, 2, 8, 9, 3, 4),
            CALL(XDraw_GDI_CreatePolygonRgn, draw, points, 3, ALTERNATE)};
        for (auto object : objects) require(object != nullptr, "five lifecycle-owned objects");
        p_XDraw_Destroy(draw); // Destructor must invoke owned-object cleanup itself.
        require(::GdiFlush() != FALSE, "flush queued object deletion after Destroy");
        check(p_XObj_GetType(reinterpret_cast<HXCGUI>(draw)) == -1 &&
              p_XC_GetHandleCount() == count, "Destroy retracts slot and type");
        bool deleted = true;
        for (auto object : objects) deleted = deleted && retired(object);
        check(deleted, "Destroy retires all five object classes");
        for (auto object : objects) cleanup_fallback(object);
    };
    cycle(); // Populate native GDI object caches before resource measurement.
    require(::GdiFlush() != FALSE, "flush resource baseline");
    const DWORD before = ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS);
    require(before != 0, "GDI resource count available");
    bool stable = true;
    for (int i = 0; i < 32; ++i) {
        cycle();
        require(::GdiFlush() != FALSE, "flush lifecycle resources");
        const DWORD current = ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS);
        stable = current == before && stable;
    }
    const auto after = ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS);
    std::printf("GDI|lifecycle|cycles=32|gdi-delta=%ld|stable=%d|slots=%d|caller=%d\n",
                static_cast<long>(after) - static_cast<long>(before), stable ? 1 : 0,
                p_XC_GetHandleCount() == count ? 1 : 0,
                ::GetObjectType(caller.dc) == OBJ_MEMDC ? 1 : 0);
    check(stable && after == before, "no GDI object leak across 32 real canvas cycles");
}

void boundaries(HWINDOW window) {
    Surface actual, expected;
    actual.clear(0x00203040u); expected.clear(0x00203040u);
    const std::vector<std::uint32_t> saved(actual.pixels, actual.pixels + side * side);
    HDRAW draw = p_XDraw_CreateGDI(window, actual.dc);
    require(draw != nullptr, "valid canvas for recovered guard/failure cases");
    p_XDraw_SetOffset(draw, 3, -2);
    ::MoveToEx(actual.dc, 6, 7, nullptr);
    ::MoveToEx(expected.dc, 6, 7, nullptr);
    POINT points[]{{9, 10}, {15, 11}, {12, 20}};
    POINT preserved[3];
    std::memcpy(preserved, points, sizeof(points));
    const int slots = p_XC_GetHandleCount();
    require(::GdiFlush() != FALSE, "boundary resource baseline flush");
    const DWORD resources = ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS);
    auto unchanged = [&](const char* stage, int current_x = 6, int current_y = 7) {
        require(::GdiFlush() != FALSE, "flush failure-state observations");
        POINT current{};
        require(::GetCurrentPositionEx(actual.dc, &current) != FALSE, "query failure current position");
        const bool pixels = std::memcmp(saved.data(), actual.pixels, byte_count) == 0;
        const bool input = std::memcmp(preserved, points, sizeof(points)) == 0;
        const bool position = current.x == current_x && current.y == current_y;
        const bool count = p_XC_GetHandleCount() == slots;
        const bool gdi = ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS) == resources;
        std::printf("GDI|%s-state|pixels=%d|input=%d|position=%d|slots=%d|gdi=%d\n", stage,
                    pixels ? 1 : 0, input ? 1 : 0, position ? 1 : 0, count ? 1 : 0, gdi ? 1 : 0);
        check(pixels && input && position && count && gdi,
              "boundary preserves DIB/input/current position/slots/GDI objects");
        snapshot(stage, actual, expected);
    };
    const RECT rectangles[]{{20, 9, 8, 19}, {8, 19, 20, 9},
                            {12, 9, 12, 19}, {8, 15, 20, 15}};
    const char* names[]{"boundary-ellipse-reverse-x", "boundary-ellipse-reverse-y",
                        "boundary-ellipse-zero-width", "boundary-ellipse-zero-height"};
    for (unsigned i = 0; i < 4; ++i) {
        RECT rectangle = rectangles[i];
        // 0x78100 rejects reversed coordinates BEFORE native Ellipse; zero
        // width/height passes its strict > guards and keeps the raw GDI BOOL.
        const BOOL reference = rectangle.left > rectangle.right || rectangle.top > rectangle.bottom
            ? FALSE : ::Ellipse(expected.dc, rectangle.left - 3, rectangle.top + 2,
                               rectangle.right - 3, rectangle.bottom + 2);
        same_return(names[i], CALL(XDraw_GDI_Ellipse, draw, &rectangle), reference);
        check(std::memcmp(&rectangle, &rectangles[i], sizeof(rectangle)) == 0,
              "boundary Ellipse input RECT unchanged");
        unchanged(names[i]);
    }
    for (int count : {0, -1}) {
        char stage[96]{};
        std::snprintf(stage, sizeof(stage), "boundary-polygon-count-%d", count);
        // 0x77D70 returns NULL for a negative count, while count 0 reaches GDI
        // with a nonnull zero-length allocation. No input point is dereferenced.
        HRGN region = CALL(XDraw_GDI_CreatePolygonRgn, draw, points, count, ALTERNATE);
        HRGN reference = count < 0 ? nullptr : ::CreatePolygonRgn(points, 0, ALTERNATE);
        std::printf("GDI|%s|handle=%d|expected=%d\n", stage, region ? 1 : 0, reference ? 1 : 0);
        check((region != nullptr) == (reference != nullptr), "Polygon zero/negative recovered guard");
        if (region && reference) region_equal(stage, region, reference);
        if (reference) check(::DeleteObject(reference) != FALSE, "delete zero-count native region");
        CALL(XDraw_GDI_RestoreGDIOBJ, draw);
        require(::GdiFlush() != FALSE, "flush zero-count polygon cleanup");
        if (region) check(retired(region), "zero-count registered region retired by Restore");
        unchanged(stage);
    }
    for (int count : {0, -1, 1}) {
        char stage[96]{};
        std::snprintf(stage, sizeof(stage), "boundary-polyline-count-%d", count);
        POINT shifted{points[0].x - 3, points[0].y + 2};
        // 0x784F0 returns FALSE before allocation for count<1. A single point
        // reaches native Polyline, whose result is compared without forcing TRUE.
        const BOOL reference = count < 1 ? FALSE : ::Polyline(expected.dc, &shifted, 1);
        same_return(stage, CALL(XDraw_GDI_Polyline, draw, points, count), reference);
        unchanged(stage);
    }
    const COLORREF pixel = CALL(XDraw_GDI_SetPixel, draw, 1000, -1000, RGB(1, 2, 3));
    const COLORREF native_pixel = ::SetPixel(expected.dc, 997, -998, RGB(1, 2, 3));
    std::printf("GDI|boundary-offcanvas-setpixel|result=%lu|expected=%lu\n", pixel, native_pixel);
    check(pixel == CLR_INVALID && pixel == native_pixel, "off-canvas SetPixel fails with CLR_INVALID");
    unchanged("boundary-offcanvas-setpixel");
    const BOOL bitblt = CALL(XDraw_GDI_BitBlt, draw, 10, 10, 8, 8, nullptr, 0, 0, SRCCOPY);
    const BOOL native_bitblt = ::BitBlt(expected.dc, 7, 12, 8, 8, nullptr, 0, 0, SRCCOPY);
    same_return("boundary-null-source-bitblt", bitblt, native_bitblt);
    check(bitblt == FALSE && native_bitblt == FALSE, "NULL source HDC native failure");
    unchanged("boundary-null-source-bitblt");
    same_result("boundary-moveto-null-output", CALL(XDraw_GDI_MoveToEx, draw, 21, 22, nullptr),
                ::MoveToEx(expected.dc, 18, 24, nullptr));
    unchanged("boundary-moveto-null-output", 18, 24);
    p_XDraw_Destroy(draw);
    check(p_XC_GetHandleCount() == slots - 1, "boundary canvas releases its handle slot");
}

void reuse_and_external(HWINDOW window) {
    Surface actual, expected;
    HDRAW draw = p_XDraw_CreateGDI(window, actual.dc);
    require(draw != nullptr, "same canvas for Restore and re-registration");
    const int slots = p_XC_GetHandleCount();
    HBRUSH brush = ::CreateSolidBrush(RGB(50, 170, 90));
    HPEN pen = ::CreatePen(PS_SOLID, 1, RGB(220, 20, 70));
    HRGN external = ::CreateRectRgn(9, 10, 35, 33);
    require(brush && pen && external, "caller-owned brush/pen/region");
    const HGDIOBJ ab = ::SelectObject(actual.dc, brush), ap = ::SelectObject(actual.dc, pen);
    const HGDIOBJ eb = ::SelectObject(expected.dc, brush), ep = ::SelectObject(expected.dc, pen);
    CALL(XDraw_GDI_RestoreGDIOBJ, draw); // Still-live canvas, initially empty vector.
    const POINT polygon[]{{12, 14}, {29, 12}, {34, 29}, {15, 35}};
    auto verify_external = [&]() {
        RECT box{};
        const bool valid = ::GetRgnBox(external, &box) == SIMPLEREGION &&
            box.left == 9 && box.top == 10 && box.right == 35 && box.bottom == 33 &&
            ::GetObjectType(brush) == OBJ_BRUSH && ::GetObjectType(pen) == OBJ_PEN &&
            ::GetObjectType(actual.dc) == OBJ_MEMDC &&
            ::GetObjectType(::GetStockObject(WHITE_BRUSH)) == OBJ_BRUSH &&
            ::GetObjectType(::GetStockObject(BLACK_PEN)) == OBJ_PEN;
        check(valid, "external region/brush/pen/DC/stock remain valid");
        return valid;
    };
    auto consumer = [&](HGDIOBJ owned, const char* stage, int kind) {
        require(owned != nullptr, "re-registered object created");
        check(::GetCurrentObject(actual.dc, OBJ_BRUSH) == brush &&
              ::GetCurrentObject(actual.dc, OBJ_PEN) == pen,
              "re-registration never automatically selects brush/pen");
        actual.clear(); expected.clear();
        if (kind == OBJ_BRUSH) {
            HBRUSH native = ::CreateSolidBrush(RGB(10, 80, 160));
            require(native != nullptr, "native reuse brush");
            check(::SelectObject(actual.dc, owned) == brush, "borrow re-registered brush");
            ::SelectObject(expected.dc, native);
            same_result(stage, CALL(XDraw_GDI_Rectangle, draw, 10, 11, 30, 28),
                        ::Rectangle(expected.dc, 10, 11, 30, 28));
            snapshot(stage, actual, expected);
            check(::SelectObject(actual.dc, brush) == owned, "deselect re-registered brush");
            ::SelectObject(expected.dc, brush);
            check(::DeleteObject(native) != FALSE, "delete native reuse brush");
        } else if (kind == OBJ_PEN) {
            HPEN native = ::CreatePen(PS_SOLID, 2, RGB(190, 40, 120));
            require(native != nullptr, "native reuse pen");
            check(::SelectObject(actual.dc, owned) == pen, "borrow re-registered pen");
            ::SelectObject(expected.dc, native);
            same_result(stage, CALL(XDraw_GDI_Rectangle, draw, 10, 11, 30, 28),
                        ::Rectangle(expected.dc, 10, 11, 30, 28));
            snapshot(stage, actual, expected);
            check(::SelectObject(actual.dc, pen) == owned, "deselect re-registered pen");
            ::SelectObject(expected.dc, pen);
            check(::DeleteObject(native) != FALSE, "delete native reuse pen");
        } else {
            // Regions are borrowed as arguments, never selected via SelectObject.
            same_result(stage, CALL(XDraw_GDI_FillRgn, draw, static_cast<HRGN>(owned), brush),
                        ::FillRgn(expected.dc, static_cast<HRGN>(owned), brush));
            snapshot(stage, actual, expected);
        }
        check(::Rectangle(actual.dc, 1, 1, 4, 4) != FALSE &&
              ::Rectangle(expected.dc, 1, 1, 4, 4) != FALSE, "realize external objects before reuse cleanup");
        require(::GdiFlush() != FALSE, "flush reused-object deselection");
        CALL(XDraw_GDI_RestoreGDIOBJ, draw);
        require(::GdiFlush() != FALSE, "flush reuse Restore deletion");
        const bool deleted = retired(owned);
        std::printf("GDI|%s-cleanup|retired=%d|same-canvas=%d|external=%d\n", stage,
                    deleted ? 1 : 0, p_XC_GetHandleCount() == slots ? 1 : 0, verify_external() ? 1 : 0);
        check(deleted && p_XC_GetHandleCount() == slots, "Restore clears re-registered object but retains canvas");
        cleanup_fallback(owned);
    };
    consumer(CALL(XDraw_GDI_CreateSolidBrush, draw, RGB(10, 80, 160)), "reuse-brush", OBJ_BRUSH);
    consumer(CALL(XDraw_GDI_CreatePen, draw, PS_SOLID, 2, RGB(190, 40, 120)), "reuse-pen", OBJ_PEN);
    consumer(CALL(XDraw_GDI_CreateRectRgn, draw, 11, 12, 31, 29), "reuse-rect-region", OBJ_REGION);
    consumer(CALL(XDraw_GDI_CreateRoundRectRgn, draw, 11, 12, 31, 29, 7, 9), "reuse-round-region", OBJ_REGION);
    consumer(CALL(XDraw_GDI_CreatePolygonRgn, draw, polygon, 4, WINDING), "reuse-polygon-region", OBJ_REGION);
    actual.clear(); expected.clear();
    same_return("external-select-clip", CALL(XDraw_GDI_SelectClipRgn, draw, external),
                ::SelectClipRgn(expected.dc, external));
    same_result("external-fill-region", CALL(XDraw_GDI_FillRgn, draw, external, brush),
                ::FillRgn(expected.dc, external, brush));
    snapshot("external-fill-region", actual, expected);
    // Use a second caller brush to make the external frame visible over the fill.
    HBRUSH frame = ::CreateSolidBrush(RGB(10, 20, 230));
    require(frame != nullptr, "caller external frame brush");
    same_result("external-frame-region", CALL(XDraw_GDI_FrameRgn, draw, external, frame, 3, 2),
                ::FrameRgn(expected.dc, external, frame, 3, 2));
    snapshot("external-frame-region", actual, expected);
    check(::DeleteObject(frame) != FALSE, "caller deletes borrowed frame brush");
    CALL(XDraw_GDI_SelectClipRgn, draw, nullptr); ::SelectClipRgn(expected.dc, nullptr);
    CALL(XDraw_GDI_RestoreGDIOBJ, draw);
    require(::GdiFlush() != FALSE, "flush external Restore");
    check(verify_external(), "Restore does not own external HRGN");
    // Create all five again on this same HDRAW and let Destroy clean this vector.
    const HGDIOBJ final_owned[]{CALL(XDraw_GDI_CreateSolidBrush, draw, RGB(13, 23, 33)),
        CALL(XDraw_GDI_CreatePen, draw, PS_SOLID, 1, RGB(43, 53, 63)),
        CALL(XDraw_GDI_CreateRectRgn, draw, 1, 2, 8, 9),
        CALL(XDraw_GDI_CreateRoundRectRgn, draw, 1, 2, 8, 9, 3, 4),
        CALL(XDraw_GDI_CreatePolygonRgn, draw, polygon, 4, ALTERNATE)};
    for (auto object : final_owned) require(object != nullptr, "final re-registration fixture");
    p_XDraw_Destroy(draw);
    require(::GdiFlush() != FALSE, "flush reuse Destroy deletion");
    bool all_retired = true;
    for (auto object : final_owned) {
        all_retired = retired(object) && all_retired;
        cleanup_fallback(object);
    }
    const bool external_alive = verify_external();
    std::printf("GDI|reuse-destroy|retired=%d|type=%d|slots=%d|external=%d\n", all_retired ? 1 : 0,
                p_XObj_GetType(reinterpret_cast<HXCGUI>(draw)),
                p_XC_GetHandleCount() == slots - 1 ? 1 : 0, external_alive ? 1 : 0);
    check(all_retired && external_alive && p_XC_GetHandleCount() == slots - 1,
          "same-canvas re-registration Destroy owns only the five created objects");
    check(::FillRgn(actual.dc, external, brush) != FALSE, "external region usable after Destroy");
    ::SelectObject(actual.dc, ab); ::SelectObject(actual.dc, ap);
    ::SelectObject(expected.dc, eb); ::SelectObject(expected.dc, ep);
    check(::DeleteObject(external) != FALSE, "caller deletes external HRGN successfully once");
    check(::DeleteObject(brush) != FALSE && ::DeleteObject(pen) != FALSE,
          "caller deletes external brush and pen successfully once");
}

#ifndef XCGUI_ORIGINAL_ORACLE
void rebuilt_guards_only(HWINDOW window) {
    // These are safety extensions; the original's invalid-HDRAW branches are
    // fatal. Emit no observations and never count them as oracle-equivalent calls.
    Surface surface;
    surface.clear(0x00204060u);
    const std::vector<std::uint32_t> saved(surface.pixels, surface.pixels + side * side);
    HDRAW draw = p_XDraw_CreateGDI(window, surface.dc);
    require(draw != nullptr, "rebuilt-only valid canvas");
    const int slots = p_XC_GetHandleCount();
    ::MoveToEx(surface.dc, 4, 5, nullptr);
    require(::GdiFlush() != FALSE, "rebuilt-only resource baseline flush");
    const DWORD resources = ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS);
    const RECT rect{1, 2, 12, 13};
    const POINT points[]{{2, 3}, {7, 8}, {10, 3}};
    const HDRAW invalids[]{nullptr, reinterpret_cast<HDRAW>(static_cast<std::uintptr_t>(0xffffffffu)),
                          reinterpret_cast<HDRAW>(window)};
    for (HDRAW invalid : invalids) {
        POINT previous{-77, -88};
        p_XDraw_GDI_RestoreGDIOBJ(invalid);
        check(p_XDraw_GDI_SetBkMode(invalid, TRUE) == 0, "rebuilt-only invalid SetBkMode");
        check(p_XDraw_GDI_SelectClipRgn(invalid, nullptr) == ERROR, "rebuilt-only invalid SelectClipRgn");
        check(p_XDraw_GDI_CreateSolidBrush(invalid, RGB(1, 2, 3)) == nullptr, "rebuilt-only invalid brush");
        check(p_XDraw_GDI_CreatePen(invalid, PS_SOLID, 1, RGB(1, 2, 3)) == nullptr, "rebuilt-only invalid pen");
        check(p_XDraw_GDI_CreateRectRgn(invalid, 1, 2, 8, 9) == nullptr, "rebuilt-only invalid rect region");
        check(p_XDraw_GDI_CreateRoundRectRgn(invalid, 1, 2, 8, 9, 3, 4) == nullptr, "rebuilt-only invalid round region");
        check(p_XDraw_GDI_CreatePolygonRgn(invalid, points, 3, ALTERNATE) == nullptr, "rebuilt-only invalid polygon");
        const BOOL results[]{p_XDraw_GDI_Rectangle(invalid, 1, 2, 8, 9),
            p_XDraw_GDI_FillRgn(invalid, nullptr, nullptr), p_XDraw_GDI_Ellipse(invalid, &rect),
            p_XDraw_GDI_FrameRgn(invalid, nullptr, nullptr, 1, 1),
            p_XDraw_GDI_MoveToEx(invalid, 7, 8, &previous), p_XDraw_GDI_LineTo(invalid, 7, 8),
            p_XDraw_GDI_Polyline(invalid, points, 3),
            p_XDraw_GDI_DrawIconEx(invalid, 0, 0, nullptr, 8, 8, 0, nullptr, DI_NORMAL),
            p_XDraw_GDI_BitBlt(invalid, 0, 0, 8, 8, surface.dc, 0, 0, SRCCOPY),
            p_XDraw_GDI_BitBlt2(invalid, 0, 0, 8, 8, draw, 0, 0, SRCCOPY),
            p_XDraw_GDI_BitBlt2(draw, 0, 0, 8, 8, invalid, 0, 0, SRCCOPY),
            p_XDraw_GDI_AlphaBlend(invalid, 0, 0, 8, 8, surface.dc, 0, 0, 8, 8, 128)};
        for (BOOL result : results) check(result == FALSE, "rebuilt-only invalid/wrong-type handle returns FALSE");
        check(p_XDraw_GDI_SetPixel(invalid, 2, 3, RGB(1, 2, 3)) == CLR_INVALID,
              "rebuilt-only invalid SetPixel");
        check(previous.x == -77 && previous.y == -88, "rebuilt-only invalid MoveTo preserves output");
        require(::GdiFlush() != FALSE, "flush rebuilt-only invalid cases");
        POINT current{};
        ::GetCurrentPositionEx(surface.dc, &current);
        check(std::memcmp(surface.pixels, saved.data(), byte_count) == 0 && current.x == 4 &&
              current.y == 5 && p_XC_GetHandleCount() == slots &&
              ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS) == resources,
              "rebuilt-only invalid matrix preserves full pixels/current position/handle/GDI count");
    }
    const BOOL pointers[]{p_XDraw_GDI_Ellipse(draw, nullptr),
        p_XDraw_GDI_Polyline(draw, nullptr, 3), p_XDraw_GDI_Polyline(draw, nullptr, 0),
        p_XDraw_GDI_Polyline(draw, nullptr, -1), p_XDraw_GDI_FillRgn(draw, nullptr, nullptr),
        p_XDraw_GDI_FrameRgn(draw, nullptr, nullptr, 1, 1),
        p_XDraw_GDI_DrawIconEx(draw, 0, 0, nullptr, 8, 8, 0, nullptr, DI_NORMAL),
        p_XDraw_GDI_AlphaBlend(draw, 0, 0, 8, 8, nullptr, 0, 0, 8, 8, 128)};
    for (BOOL result : pointers) check(result == FALSE, "rebuilt-only NULL pointer/native object failure");
    check(p_XDraw_GDI_CreatePolygonRgn(draw, nullptr, 3, ALTERNATE) == nullptr &&
          p_XDraw_GDI_CreatePolygonRgn(draw, nullptr, -1, ALTERNATE) == nullptr,
          "rebuilt-only polygon NULL positive/negative count guards");
    // The double-ended count0 case above confirms this host's native GDI
    // returns NULL. A NULL caller pointer is safe at count0 and reads no input.
    HRGN empty = p_XDraw_GDI_CreatePolygonRgn(draw, nullptr, 0, ALTERNATE);
    check(empty == nullptr, "rebuilt-only polygon NULL/count0 follows native NULL result");
    p_XDraw_GDI_RestoreGDIOBJ(draw);
    require(::GdiFlush() != FALSE, "flush rebuilt-only pointer matrix");
    POINT current{};
    ::GetCurrentPositionEx(surface.dc, &current);
    check(empty == nullptr && std::memcmp(surface.pixels, saved.data(), byte_count) == 0 &&
          current.x == 4 && current.y == 5 && p_XC_GetHandleCount() == slots &&
          ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS) == resources,
          "rebuilt-only pointer/count guards preserve full DIB/input/state/resources");
    p_XDraw_Destroy(draw);
    // The now-stale handle is never sent to the original oracle.
    check(p_XDraw_GDI_Rectangle(draw, 1, 2, 8, 9) == FALSE &&
          p_XDraw_GDI_CreateSolidBrush(draw, RGB(1, 2, 3)) == nullptr,
          "rebuilt-only stale draw handle rejected after Destroy");
    check(p_XC_GetHandleCount() == slots - 1, "rebuilt-only guards leave no canvas slots");
}
#endif
} // namespace

int wmain() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    require(absent(L"XCGUI.dll"), "original absent at test entry");
#ifdef XCGUI_ORIGINAL_ORACLE
    require(absent(L"XCGUI_rebuilt.dll"), "rebuilt absent in oracle before load");
    HMODULE module = load_original();
#define BIND_API(name) p_##name = reinterpret_cast<decltype(&::name)>(::GetProcAddress(module, #name)); \
    require(p_##name != nullptr, "resolve original " #name);
#else
#define BIND_API(name) p_##name = &::name;
#endif
    CORE_APIS(BIND_API)
    GDI_APIS(BIND_API)
#undef BIND_API
    setup_evidence();
    // Complete GDI+ notification setup synchronously: its default worker briefly
    // owns a palette and window DC after Startup returns. Counting those across
    // canvas cycles races their release (9 -> 7). This fixture owns a separate
    // token; the library still acquires/releases its own token through Init/Exit.
    const Gdiplus::GdiplusStartupInput notification_input(nullptr, TRUE, FALSE);
    Gdiplus::GdiplusStartupOutput notification_output{};
    ULONG_PTR gdiplus_token = 0, notification_token = 0;
    require(Gdiplus::GdiplusStartup(&gdiplus_token, &notification_input,
                                  &notification_output) == Gdiplus::Ok,
            "start fixture GDI+ with synchronous notifications");
    require(notification_output.NotificationHook(&notification_token) == Gdiplus::Ok,
            "complete fixture GDI+ notification initialization");
    require(p_XInitXCGUI(FALSE) != FALSE, "XInitXCGUI FALSE real session");
    HWINDOW window = p_XWnd_Create(0, 0, side, side, L"draw-gdi-pixel-acceptance", nullptr, 0);
    require(window && ::IsWindow(p_XWnd_GetHWND(window)), "real valid XWnd_Create window");
    std::printf("GDI|setup|init=1|real-window=1|dib=64x64x32\n");
    const int baseline_slots = p_XC_GetHandleCount();
    lifecycle(window);
    const auto pixel_suite = [&]() {
        primitives(window, 0, 0, "default");
        primitives(window, 4, 3, "positive");
        primitives(window, -3, -2, "negative");
        transfers(window);
        boundaries(window);
        reuse_and_external(window);
    };
    // Warm the complete operation set twice: this host's original process grows
    // by 8 GDI objects on first use and 1 on second, then stabilizes. All created
    // object handles are still checked for retirement during both warmups.
    // Demand EXACT resource equality after each of two complete repetitions.
    // Snapshots remain checked during warmup, and repeated SHA256 must be equal.
    pixel_suite();
    pixel_suite();
    require(::GdiFlush() != FALSE, "suite resource baseline flush");
    const DWORD baseline_gdi = ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS);
    for (int repetition = 0; repetition < 2; ++repetition) {
        pixel_suite();
        require(::GdiFlush() != FALSE, "repeat suite resource flush");
        const auto current = ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS);
        std::printf("GDI|suite-repeat-%d|gdi-delta=%ld|slots=%d\n", repetition,
                    static_cast<long>(current) - static_cast<long>(baseline_gdi),
                    p_XC_GetHandleCount() == baseline_slots ? 1 : 0);
        check(current == baseline_gdi && p_XC_GetHandleCount() == baseline_slots,
              "complete pixel/state/icon suite does not leak after warmup");
    }
    require(::GdiFlush() != FALSE, "suite resource final flush");
    const DWORD final_gdi = ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS);
    const bool slots_equal = p_XC_GetHandleCount() == baseline_slots;
    std::printf("GDI|suite-cleanup|gdi-delta=%ld|slots=%d|snapshots=%u\n",
                static_cast<long>(final_gdi) - static_cast<long>(baseline_gdi),
                slots_equal ? 1 : 0, snapshots);
    check(final_gdi == baseline_gdi && slots_equal, "pixel/state/icon fixture suite leaks no GDI objects or slots");
#ifndef XCGUI_ORIGINAL_ORACLE
    rebuilt_guards_only(window);
    require(::GdiFlush() != FALSE, "flush rebuilt-only final resources");
    check(::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS) == baseline_gdi &&
          p_XC_GetHandleCount() == baseline_slots, "rebuilt-only safety matrix leaks no resources");
#endif
    p_XWnd_DestroyWindow(window);
    p_XExitXCGUI();
    notification_output.NotificationUnhook(notification_token);
    Gdiplus::GdiplusShutdown(gdiplus_token);
#define REPORT_API(name) std::printf("GDI|call|" #name "|count=%u\n", calls_##name); \
    check(calls_##name > 0, "actual invocation " #name);
    GDI_APIS(REPORT_API)
#undef REPORT_API
#ifdef XCGUI_ORIGINAL_ORACLE
    check(absent(L"XCGUI_rebuilt.dll"), "rebuilt remains absent from oracle after all calls");
    require(::FreeLibrary(module) != FALSE, "unload isolated original");
    check(absent(L"XCGUI.dll"), "original really unloaded");
#else
    check(absent(L"XCGUI.dll"), "normal test never loaded original");
#endif
    std::printf("RESULT=%s checks=%d failures=%d\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
