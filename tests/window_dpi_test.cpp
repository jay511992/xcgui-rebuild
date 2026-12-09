// Same observation source is compiled into two distinct executables. The oracle
// branch dynamically binds every XCGUI export, so it has no rebuilt import table.
#include <windows.h>
#include <psapi.h>
#include <bcrypt.h>

#include <cstdint>
#include <cstddef>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <limits>
#include <initializer_list>

#include "xcgui_rebuild.h"

#ifndef XCGUI_ORIGINAL_DLL_PATH
#error CMake must provide XCGUI_ORIGINAL_DLL_PATH
#endif

namespace {

constexpr wchar_t kOriginalPath[] = XCGUI_ORIGINAL_DLL_PATH;
constexpr char kExpectedOriginalSha256[] =
    "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d";
int checks = 0;
int failures = 0;
unsigned call_get_dpi = 0;
unsigned call_set_dpi = 0;
unsigned call_point_to_dpi = 0;
unsigned call_rect_to_dpi = 0;
unsigned call_get_rect = 0;
unsigned call_set_rect = 0;
unsigned call_get_client_rect = 0;
unsigned call_set_position = 0;
unsigned call_client_to_screen = 0;
unsigned call_screen_to_client = 0;

void check(bool condition, const char* message) {
    ++checks;
    if (!condition) {
        ++failures;
        std::fprintf(stderr, "FAIL %s\n", message);
    }
}

bool absent(const wchar_t* name) {
    if (::GetModuleHandleW(name) != nullptr) return false;
    HMODULE modules[1024]{};
    DWORD needed = 0;
    if (!::EnumProcessModules(::GetCurrentProcess(), modules, sizeof(modules), &needed) ||
        needed > sizeof(modules)) return false;
    for (std::size_t index = 0; index < needed / sizeof(HMODULE); ++index) {
        wchar_t path[32768]{};
        if (!::GetModuleFileNameW(modules[index], path, static_cast<DWORD>(_countof(path)))) return false;
        const wchar_t* base = std::wcsrchr(path, L'\\');
        if (_wcsicmp(base ? base + 1 : path, name) == 0) return false;
    }
    return true;
}

bool digest_original(HANDLE file, char (&result)[65]) {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    DWORD object_size = 0;
    DWORD copied = 0;
    unsigned char object[4096]{};
    bool ok = ::BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0 &&
              ::BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH,
                                  reinterpret_cast<PUCHAR>(&object_size), sizeof(object_size),
                                  &copied, 0) >= 0 && object_size <= sizeof(object) &&
              ::BCryptCreateHash(algorithm, &hash, object, object_size, nullptr, 0, 0) >= 0;
    unsigned char block[65536]{};
    while (ok) {
        DWORD read = 0;
        if (!::ReadFile(file, block, sizeof(block), &read, nullptr)) { ok = false; break; }
        if (read == 0) break;
        ok = ::BCryptHashData(hash, block, read, 0) >= 0;
    }
    unsigned char digest[32]{};
    if (ok) ok = ::BCryptFinishHash(hash, digest, sizeof(digest), 0) >= 0;
    if (hash) ::BCryptDestroyHash(hash);
    if (algorithm) ::BCryptCloseAlgorithmProvider(algorithm, 0);
    if (!ok) return false;
    constexpr char hex[] = "0123456789abcdef";
    for (std::size_t i = 0; i < sizeof(digest); ++i) {
        result[i * 2] = hex[digest[i] >> 4];
        result[i * 2 + 1] = hex[digest[i] & 15];
    }
    result[64] = '\0';
    return true;
}

bool same_absolute_path(const wchar_t* expected, const wchar_t* actual) {
    wchar_t expected_full[32768]{};
    wchar_t actual_full[32768]{};
    if (::GetFullPathNameW(expected, static_cast<DWORD>(_countof(expected_full)), expected_full,
                           nullptr) == 0 ||
        ::GetFullPathNameW(actual, static_cast<DWORD>(_countof(actual_full)), actual_full,
                           nullptr) == 0) {
        return false;
    }
    for (wchar_t* p = expected_full; *p; ++p) if (*p == L'/') *p = L'\\';
    for (wchar_t* p = actual_full; *p; ++p) if (*p == L'/') *p = L'\\';
    return _wcsicmp(expected_full, actual_full) == 0;
}

HMODULE load_verified_original() {
    HANDLE file = ::CreateFileW(kOriginalPath, GENERIC_READ, FILE_SHARE_READ, nullptr,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    check(file != INVALID_HANDLE_VALUE, "open original DLL read-only with replacement denied");
    if (file == INVALID_HANDLE_VALUE) return nullptr;
    char digest[65]{};
    const bool digest_ok = digest_original(file, digest);
    check(digest_ok && std::strcmp(digest, kExpectedOriginalSha256) == 0,
          "verify original DLL SHA-256 before loading it");
    if (!digest_ok || std::strcmp(digest, kExpectedOriginalSha256) != 0) {
        ::CloseHandle(file);
        return nullptr;
    }
    HMODULE module = ::LoadLibraryExW(kOriginalPath, nullptr,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    wchar_t loaded_path[32768]{};
    const bool exact = module &&
        ::GetModuleFileNameW(module, loaded_path, static_cast<DWORD>(_countof(loaded_path))) != 0 &&
        same_absolute_path(kOriginalPath, loaded_path);
    ::CloseHandle(file);
    check(exact, "load the verified original from its configured absolute path");
    if (module != nullptr && !exact) ::FreeLibrary(module);
    return exact ? module : nullptr;
}

void* resolve(HMODULE module, const char* name) {
    void* address = reinterpret_cast<void*>(::GetProcAddress(module, name));
    if (!address) { std::fprintf(stderr, "missing export %s\n", name); std::exit(2); }
    return address;
}

using init_fn = BOOL(WINAPI*)(BOOL);
using exit_fn = void(WINAPI*)();
using create_fn = HWINDOW(WINAPI*)(int, int, int, int, const wchar_t*, HWND, int);
using destroy_fn = void(WINAPI*)(HWINDOW);
using get_hwnd_fn = HWND(WINAPI*)(HWINDOW);
using get_dpi_fn = int(WINAPI*)(HWINDOW);
using set_dpi_fn = void(WINAPI*)(HWINDOW, int);
using point_fn = void(WINAPI*)(HWINDOW, POINT*);
using rect_dpi_fn = void(WINAPI*)(HWINDOW, RECT*);
using get_rect_fn = void(WINAPI*)(HWINDOW, RECT*);
using set_rect_fn = void(WINAPI*)(HWINDOW, RECT*);
using set_position_fn = void(WINAPI*)(HWINDOW, int, int);
using get_client_rect_fn = BOOL(WINAPI*)(HWINDOW, RECT*);
using map_point_fn = BOOL(WINAPI*)(HWINDOW, POINT*);

struct Api {
    init_fn init = nullptr; exit_fn exit = nullptr; create_fn create = nullptr;
    destroy_fn destroy = nullptr; get_hwnd_fn get_hwnd = nullptr;
    get_dpi_fn get_dpi = nullptr; set_dpi_fn set_dpi = nullptr;
    point_fn point_to_dpi = nullptr; rect_dpi_fn rect_to_dpi = nullptr;
    get_rect_fn get_rect = nullptr; set_rect_fn set_rect = nullptr;
    set_position_fn set_position = nullptr; get_client_rect_fn get_client_rect = nullptr;
    map_point_fn client_to_screen = nullptr; map_point_fn screen_to_client = nullptr;
};

void bind_original(Api& a, HMODULE m) {
#define BIND(field, type, name) a.field = reinterpret_cast<type>(resolve(m, name))
    BIND(init, init_fn, "XInitXCGUI"); BIND(exit, exit_fn, "XExitXCGUI");
    BIND(create, create_fn, "XWnd_Create"); BIND(destroy, destroy_fn, "XWnd_DestroyWindow");
    BIND(get_hwnd, get_hwnd_fn, "XWnd_GetHWND"); BIND(get_dpi, get_dpi_fn, "XWnd_GetDPI");
    BIND(set_dpi, set_dpi_fn, "XWnd_SetDPI"); BIND(point_to_dpi, point_fn, "XWnd_PointToDPI");
    BIND(rect_to_dpi, rect_dpi_fn, "XWnd_RectToDPI"); BIND(get_rect, get_rect_fn, "XWnd_GetRect");
    BIND(set_rect, set_rect_fn, "XWnd_SetRect"); BIND(set_position, set_position_fn, "XWnd_SetPosition");
    BIND(get_client_rect, get_client_rect_fn, "XWnd_GetClientRect");
    BIND(client_to_screen, map_point_fn, "XWnd_ClientToScreen");
    BIND(screen_to_client, map_point_fn, "XWnd_ScreenToClient");
#undef BIND
}

#ifndef XCGUI_ORIGINAL_ORACLE
void bind_rebuilt(Api& a) {
    a.init = &::XInitXCGUI; a.exit = &::XExitXCGUI; a.create = &::XWnd_Create;
    a.destroy = &::XWnd_DestroyWindow; a.get_hwnd = &::XWnd_GetHWND;
    a.get_dpi = &::XWnd_GetDPI; a.set_dpi = &::XWnd_SetDPI;
    a.point_to_dpi = &::XWnd_PointToDPI; a.rect_to_dpi = &::XWnd_RectToDPI;
    a.get_rect = &::XWnd_GetRect; a.set_rect = &::XWnd_SetRect;
    a.set_position = &::XWnd_SetPosition; a.get_client_rect = &::XWnd_GetClientRect;
    a.client_to_screen = &::XWnd_ClientToScreen; a.screen_to_client = &::XWnd_ScreenToClient;
}
#endif

void print_rect(const char* label, const RECT& r) {
    std::printf("%s=%ld,%ld,%ld,%ld\n", label, r.left, r.top, r.right, r.bottom);
}
void print_point(const char* label, const POINT& p) {
    std::printf("%s=%ld,%ld\n", label, p.x, p.y);
}
bool same_rect(const RECT& a, const RECT& b) { return std::memcmp(&a, &b, sizeof(RECT)) == 0; }

static_assert(sizeof(LONG) == 4 && sizeof(POINT) == 8 && sizeof(RECT) == 16,
              "official int32 geometry ABI");
struct alignas(16) GuardPoint { DWORD before; POINT value; DWORD after; };
struct alignas(16) GuardRect { DWORD before; RECT value; DWORD after; };
static_assert(offsetof(GuardPoint, value) == 4 && offsetof(GuardRect, value) == 4,
              "exercise legal 4-byte-aligned geometry, not 16-byte SIMD alignment");

void numeric_matrix(Api& api, HWINDOW first, HWINDOW second) {
    constexpr int dpis[] = {
        INT_MIN, INT_MIN + 1, -2000000000, -16777217, -192, -144, -120, -96,
        -95, -1, 0, 1, 2, 48, 72, 95, 96, 97, 120, 121, 144, 192, 240, 300,
        65535, 16777217, 100000001, 2147483520, INT_MAX - 1, INT_MAX
    };
    constexpr LONG values[] = {
        LONG_MIN, LONG_MIN + 1, -16777217, -16777216, -65537, -1001, -101, -9,
        -3, -2, -1, 0, 1, 2, 3, 7, 9, 101, 1001, 65537, 16777216, 16777217,
        LONG_MAX - 1, LONG_MAX
    };
    constexpr DWORD before = 0x89abcdefu, after = 0x76543210u;
    unsigned groups = 0, point_rect_differences = 0;
    for (int dpi : dpis) {
        api.set_dpi(first, dpi); ++call_set_dpi;
        const int stored = api.get_dpi(first); ++call_get_dpi;
        const int independent = api.get_dpi(second); ++call_get_dpi;
        std::printf("MATRIX_STATE|SetDPI=%d|GetDPI=%d|second=%d\n", dpi, stored, independent);
        check(stored == dpi && independent == 96, "matrix DPI state remains window-local");
        for (unsigned i = 0; i < _countof(values); ++i) {
            const LONG x = values[i], y = values[_countof(values) - 1 - i];
            GuardPoint p{before, {x, y}, after};
            GuardPoint q{before, {y, x}, after};
            GuardRect r{before, {x, y, y, x}, after};
            api.point_to_dpi(first, &p.value); ++call_point_to_dpi;
            api.point_to_dpi(first, &q.value); ++call_point_to_dpi;
            api.rect_to_dpi(first, &r.value); ++call_rect_to_dpi;
            const bool guards = p.before == before && p.after == after &&
                q.before == before && q.after == after && r.before == before && r.after == after;
            const bool same = p.value.x == r.value.left && p.value.y == r.value.top &&
                q.value.x == r.value.right && q.value.y == r.value.bottom;
            point_rect_differences += same ? 0u : 1u;
            std::printf("MATRIX|dpi=%d|case=%u|input=%ld,%ld,%ld,%ld|point=%ld,%ld|"
                "point2=%ld,%ld|rect=%ld,%ld,%ld,%ld|guards=%d|point-rect-equal=%d\n",
                dpi, i, x, y, y, x, p.value.x, p.value.y, q.value.x, q.value.y,
                r.value.left, r.value.top, r.value.right, r.value.bottom, guards ? 1 : 0, same ? 1 : 0);
            check(guards, "Point/Rect conversion only writes its official layout");
            if (dpi == 96) {
                check(p.value.x == x && p.value.y == y && q.value.x == y && q.value.y == x &&
                    r.value.left == x && r.value.top == y && r.value.right == y && r.value.bottom == x,
                    "96 identity keeps every int32 bit, including reversed RECT edges");
            }
            if (dpi == 0) {
                check(p.value.x == 0 && p.value.y == 0 && q.value.x == 0 && q.value.y == 0 &&
                    r.value.left == 0 && r.value.top == 0 && r.value.right == 0 && r.value.bottom == 0,
                    "zero DPI accepts all int32 input coordinates");
            }
            ++groups;
        }
        api.point_to_dpi(first, nullptr); ++call_point_to_dpi;
        api.rect_to_dpi(first, nullptr); ++call_rect_to_dpi;
        std::printf("MATRIX_NULL|dpi=%d|PointToDPI=returned|RectToDPI=returned\n", dpi);
    }
    std::printf("MATRIX_RESULT|groups=%u|point-rect-differences=%u\n", groups, point_rect_differences);
    check(groups == _countof(dpis) * _countof(values), "complete DPI/int32 matrix executed");
}

void geometry_matrix(Api& api, HWINDOW window) {
    HWND hwnd = api.get_hwnd(window);
    unsigned cases = 0;
    for (int dpi : {96, 120, 144}) {
        for (const RECT input : {RECT{-137, -91, 184, 126}, RECT{13, 17, 314, 220},
                                RECT{-3, -1, 298, 202}}) {
            RECT before{}, after_dpi{};
            check(::GetWindowRect(hwnd, &before) != FALSE, "read physical geometry before SetDPI");
            api.set_dpi(window, dpi); ++call_set_dpi;
            check(::GetWindowRect(hwnd, &after_dpi) != FALSE && same_rect(before, after_dpi),
                  "SetDPI only changes state and does not resize the HWND");
            RECT argument = input;
            api.set_rect(window, &argument); ++call_set_rect;
            RECT physical{}, physical_client{}, logical{}, client{};
            const BOOL wp = ::GetWindowRect(hwnd, &physical);
            const BOOL wc = ::GetClientRect(hwnd, &physical_client);
            api.get_rect(window, &logical); ++call_get_rect;
            const BOOL client_result = api.get_client_rect(window, &client); ++call_get_client_rect;
            POINT origin{}; const BOOL origin_result = ::ClientToScreen(hwnd, &origin);
            POINT point{-3, 7}; const BOOL cts = api.client_to_screen(window, &point); ++call_client_to_screen;
            POINT inverse = point; const BOOL stc = api.screen_to_client(window, &inverse); ++call_screen_to_client;
            std::printf("GEOMETRY|case=%u|dpi=%d|input=%ld,%ld,%ld,%ld|"
                "physical=%ld,%ld,%ld,%ld|logical=%ld,%ld,%ld,%ld|"
                "win32-client=%ld,%ld,%ld,%ld|api-client=%ld,%ld,%ld,%ld|"
                "win32-BOOL=%d,%d,%d|api-BOOL=%d,%d,%d|origin=%ld,%ld|"
                "screen=%ld,%ld|inverse=%ld,%ld|input-unchanged=%d\n",
                cases, dpi, input.left, input.top, input.right, input.bottom,
                physical.left, physical.top, physical.right, physical.bottom,
                logical.left, logical.top, logical.right, logical.bottom,
                physical_client.left, physical_client.top, physical_client.right, physical_client.bottom,
                client.left, client.top, client.right, client.bottom,
                static_cast<int>(wp), static_cast<int>(wc), static_cast<int>(origin_result),
                static_cast<int>(client_result), static_cast<int>(cts), static_cast<int>(stc),
                origin.x, origin.y, point.x, point.y, inverse.x, inverse.y, same_rect(input, argument) ? 1 : 0);
            check(wp && wc && origin_result && client_result == wc && same_rect(input, argument),
                  "valid geometry returns raw Win32 client BOOL and preserves SetRect input");
            check(cts == (dpi == 96 ? origin_result : FALSE) && stc == TRUE,
                  "coordinate APIs retain original raw BOOL branch results");
            if (dpi == 96) {
                check(same_rect(physical, input) && same_rect(physical, logical) &&
                    same_rect(physical_client, client) && inverse.x == -3 && inverse.y == 7,
                    "96 geometry and native coordinate roundtrip regression");
            }
            api.set_position(window, -211, -123); ++call_set_position;
            RECT positioned{}; const BOOL position_result = ::GetWindowRect(hwnd, &positioned);
            std::printf("GEOMETRY_POSITION|case=%u|dpi=%d|BOOL=%d|physical=%ld,%ld,%ld,%ld\n",
                cases, dpi, static_cast<int>(position_result), positioned.left, positioned.top,
                positioned.right, positioned.bottom);
            check(position_result && positioned.left == -211 && positioned.top == -123 &&
                positioned.right - positioned.left == physical.right - physical.left &&
                positioned.bottom - positioned.top == physical.bottom - physical.top,
                "SetPosition is physical at every tested DPI and keeps the physical size");
            ++cases;
        }
    }
    std::printf("GEOMETRY_RESULT|cases=%u\n", cases);
    check(cases == 9, "all nine geometry integrations executed");
}

#ifndef XCGUI_ORIGINAL_ORACLE
void rebuilt_safety(Api& api, HWINDOW handle) {
    const HWINDOW handles[] = {nullptr,
        reinterpret_cast<HWINDOW>(static_cast<std::uintptr_t>(0x7ffffffe)), handle};
    for (HWINDOW invalid : handles) {
        POINT p{-7, 11}; RECT r{1, -2, 3, -4}; const RECT saved = r;
        check(api.get_dpi(invalid) == 0, "rebuilt-only invalid/stale GetDPI safely returns zero");
        api.set_dpi(invalid, INT_MIN);
        api.point_to_dpi(invalid, &p);
        api.rect_to_dpi(invalid, &r);
        check(p.x == -7 && p.y == 11 && same_rect(r, saved),
              "rebuilt-only invalid/stale DPI writes preserve caller buffers");
        api.point_to_dpi(invalid, nullptr); api.rect_to_dpi(invalid, nullptr);
    }
}
#endif

} // namespace

int wmain() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    Api api;
#ifdef XCGUI_ORIGINAL_ORACLE
    if (!absent(L"XCGUI_rebuilt.dll")) return 3;
    if (!absent(L"XCGUI.dll")) return 3;
    HMODULE module = load_verified_original();
    if (!module) return 4;
    bind_original(api, module);
#else
    if (!absent(L"XCGUI.dll")) return 3;
    bind_rebuilt(api);
#endif
    const BOOL init_result = api.init(FALSE);
    std::printf("INIT|XInitXCGUI|BOOL=%d\n", static_cast<int>(init_result));
    check(init_result != FALSE, "XInitXCGUI(FALSE)");
    HWINDOW first = api.create(-137, -91, 321, 217, L"dpi-primary", nullptr, 0);
    HWINDOW second = api.create(41, 53, 91, 73, L"dpi-independent", nullptr, 0);
    check(first && second, "create two independent hidden windows");
    if (!first || !second) { api.exit(); return 1; }
    HWND hwnd = api.get_hwnd(first);
    HWND hwnd2 = api.get_hwnd(second);
    RECT physical{};
    const BOOL physical_ok = ::GetWindowRect(hwnd, &physical);
    print_rect("INITIAL|GetWindowRect", physical);
    check(physical_ok && physical.left < 0 && physical.top < 0 &&
          physical.right - physical.left == 321 && physical.bottom - physical.top == 217,
          "initial Win32 geometry is physical and has negative position");
    const int dpi_first = api.get_dpi(first); ++call_get_dpi;
    const int dpi_second = api.get_dpi(second); ++call_get_dpi;
    std::printf("INITIAL|GetDPI|first=%d|second=%d\n", dpi_first, dpi_second);
    check(dpi_first == 96 && dpi_second == 96, "new windows independently start at 96 DPI");

    api.set_dpi(first, 120); ++call_set_dpi;
    const int first_120 = api.get_dpi(first); ++call_get_dpi;
    const int second_still_96 = api.get_dpi(second); ++call_get_dpi;
    std::printf("DPI|SetDPI|first=%d|second=%d\n", first_120, second_still_96);
    check(first_120 == 120 && second_still_96 == 96, "DPI state is independent per window");
    api.set_dpi(second, 144); ++call_set_dpi;
    const int second_144 = api.get_dpi(second); ++call_get_dpi;
    const int first_still_120 = api.get_dpi(first); ++call_get_dpi;
    std::printf("DPI|independent-update|first=%d|second=%d\n", first_still_120, second_144);
    check(first_still_120 == 120 && second_144 == 144,
          "updating second window DPI does not change first window DPI");
    api.set_dpi(second, 96); ++call_set_dpi;

    POINT p96{16777217, -16777217};
    api.point_to_dpi(first, &p96); ++call_point_to_dpi;
    print_point("DPI120|PointToDPI|over-2^24", p96);
    POINT p_negative{-3, 1};
    api.point_to_dpi(first, &p_negative); ++call_point_to_dpi;
    print_point("DPI120|PointToDPI|negative", p_negative);
    POINT p_shared{-2, -1};
    api.point_to_dpi(first, &p_shared); ++call_point_to_dpi;
    print_point("DPI120|PointToDPI|shared-rect-edges", p_shared);
    RECT r_negative{-2, -1, 1, 2};
    api.rect_to_dpi(first, &r_negative); ++call_rect_to_dpi;
    print_rect("DPI120|RectToDPI|negative", r_negative);
    RECT r_shared{-2, -1, -2, -1};
    api.rect_to_dpi(first, &r_shared); ++call_rect_to_dpi;
    print_rect("DPI120|RectToDPI|shared-point", r_shared);

    RECT logical{-137, -91, 184, 126};
    api.set_rect(first, &logical); ++call_set_rect;
    RECT win32_set{}; const BOOL win32_set_ok = ::GetWindowRect(hwnd, &win32_set);
    RECT logical_read{}; api.get_rect(first, &logical_read); ++call_get_rect;
    RECT client_read{}; const BOOL client_ok = api.get_client_rect(first, &client_read); ++call_get_client_rect;
    print_rect("DPI120|SetRect|input", logical);
    print_rect("DPI120|SetRect|GetWindowRect", win32_set);
    std::printf("DPI120|GetClientRect|BOOL=%d\n", static_cast<int>(client_ok));
    print_rect("DPI120|GetRect|output", logical_read);
    print_rect("DPI120|GetClientRect|output", client_read);

    api.set_position(first, -211, -123); ++call_set_position;
    RECT pos_physical{}; const BOOL pos_ok = ::GetWindowRect(hwnd, &pos_physical);
    RECT pos_logical{}; api.get_rect(first, &pos_logical); ++call_get_rect;
    print_rect("DPI120|SetPosition|GetWindowRect", pos_physical);
    print_rect("DPI120|SetPosition|GetRect", pos_logical);
    POINT cts{7, -5}; const BOOL cts_ok = api.client_to_screen(first, &cts); ++call_client_to_screen;
    std::printf("DPI120|ClientToScreen|BOOL=%d\n", static_cast<int>(cts_ok)); print_point("DPI120|ClientToScreen|output", cts);
    POINT stc{-201, -129}; const BOOL stc_ok = api.screen_to_client(first, &stc); ++call_screen_to_client;
    std::printf("DPI120|ScreenToClient|BOOL=%d\n", static_cast<int>(stc_ok)); print_point("DPI120|ScreenToClient|output", stc);
    POINT stc_from_client{cts.x, cts.y};
    const BOOL stc_from_client_ok = api.screen_to_client(first, &stc_from_client); ++call_screen_to_client;
    std::printf("DPI120|ScreenToClient-from-ClientToScreen|BOOL=%d\n", static_cast<int>(stc_from_client_ok));
    print_point("DPI120|ScreenToClient-from-ClientToScreen|output", stc_from_client);

    api.set_dpi(first, 96); ++call_set_dpi;
    RECT id_input{-16777217, 16777217, 16777217, -16777217};
    RECT id_rect = id_input; api.rect_to_dpi(first, &id_rect); ++call_rect_to_dpi;
    POINT id_point{16777217, -16777217}; api.point_to_dpi(first, &id_point); ++call_point_to_dpi;
    print_rect("DPI96|RectToDPI|identity-over-2^24", id_rect);
    print_point("DPI96|PointToDPI|identity-over-2^24", id_point);
    RECT id_set{-37, -23, 364, 246}; api.set_rect(first, &id_set); ++call_set_rect;
    RECT id_physical{}; const BOOL id_physical_ok = ::GetWindowRect(hwnd, &id_physical);
    RECT id_logical{}; api.get_rect(first, &id_logical); ++call_get_rect;
    print_rect("DPI96|SetRect|GetWindowRect", id_physical);
    print_rect("DPI96|GetRect|output", id_logical);
    api.set_position(first, -47, -31); ++call_set_position;
    RECT position_96{}; const BOOL position_96_ok = ::GetWindowRect(hwnd, &position_96);
    RECT get_position_96{}; api.get_rect(first, &get_position_96); ++call_get_rect;
    print_rect("DPI96|SetPosition|GetWindowRect", position_96);
    print_rect("DPI96|SetPosition|GetRect", get_position_96);
    POINT point_96{0, 0};
    const BOOL cts_96 = api.client_to_screen(first, &point_96); ++call_client_to_screen;
    std::printf("DPI96|ClientToScreen|BOOL=%d\n", static_cast<int>(cts_96));
    print_point("DPI96|ClientToScreen|origin", point_96);
    POINT inverse_96 = point_96;
    const BOOL stc_96 = api.screen_to_client(first, &inverse_96); ++call_screen_to_client;
    std::printf("DPI96|ScreenToClient|BOOL=%d\n", static_cast<int>(stc_96));
    print_point("DPI96|ScreenToClient|roundtrip", inverse_96);
    POINT screen_96{0, 0};
    const BOOL cts_96_input = api.client_to_screen(first, &screen_96); ++call_client_to_screen;
    std::printf("DPI96|ClientToScreen-input|BOOL=%d\n", static_cast<int>(cts_96_input));
    print_point("DPI96|ClientToScreen-input|output", screen_96);
    POINT client_96{screen_96.x, screen_96.y};
    const BOOL stc_96_input = api.screen_to_client(first, &client_96); ++call_screen_to_client;
    std::printf("DPI96|ScreenToClient-input|BOOL=%d\n", static_cast<int>(stc_96_input));
    print_point("DPI96|ScreenToClient-input|output", client_96);

    api.set_dpi(first, 0); ++call_set_dpi;
    RECT zero_rect{12, -4, 19, -11}; api.rect_to_dpi(first, &zero_rect); ++call_rect_to_dpi;
    POINT zero_point{12, -4}; api.point_to_dpi(first, &zero_point); ++call_point_to_dpi;
    print_rect("DPI0|RectToDPI|output", zero_rect); print_point("DPI0|PointToDPI|output", zero_point);
    const int got_zero = api.get_dpi(first); ++call_get_dpi;
    api.set_dpi(first, -96); ++call_set_dpi;
    RECT negative_dpi{-2, -1, 1, 2}; api.rect_to_dpi(first, &negative_dpi); ++call_rect_to_dpi;
    POINT negative_dpi_point{-2, -1}; api.point_to_dpi(first, &negative_dpi_point); ++call_point_to_dpi;
    print_rect("DPI-96|RectToDPI|output", negative_dpi);
    print_point("DPI-96|PointToDPI|output", negative_dpi_point);
    check(negative_dpi.left == 2 && negative_dpi.top == 1 && negative_dpi.right == 0 &&
          negative_dpi.bottom == -1 && negative_dpi_point.x == 2 && negative_dpi_point.y == 1,
          "negative DPI is accepted and applies original signed scaling");
    RECT int32_rect{std::numeric_limits<LONG>::min(), std::numeric_limits<LONG>::max(),
                    std::numeric_limits<LONG>::max(), std::numeric_limits<LONG>::min()};
    api.set_dpi(first, 120); ++call_set_dpi;
    api.rect_to_dpi(first, &int32_rect); ++call_rect_to_dpi;
    print_rect("DPI120|RectToDPI|int32-boundaries", int32_rect);
    POINT int32_point{std::numeric_limits<LONG>::min(), std::numeric_limits<LONG>::max()};
    api.point_to_dpi(first, &int32_point); ++call_point_to_dpi;
    print_point("DPI120|PointToDPI|int32-boundaries", int32_point);
    api.set_dpi(first, std::numeric_limits<int>::min()); ++call_set_dpi;
    const int got_min = api.get_dpi(first); ++call_get_dpi;
    RECT min_dpi_rect{-2, -1, 1, 2}; api.rect_to_dpi(first, &min_dpi_rect); ++call_rect_to_dpi;
    POINT min_dpi_point{-2, -1}; api.point_to_dpi(first, &min_dpi_point); ++call_point_to_dpi;
    print_rect("DPI_INT32_MIN|RectToDPI|output", min_dpi_rect);
    print_point("DPI_INT32_MIN|PointToDPI|output", min_dpi_point);
    api.set_dpi(first, std::numeric_limits<int>::max()); ++call_set_dpi;
    const int got_max = api.get_dpi(first); ++call_get_dpi;
    RECT max_dpi_rect{-2, -1, 1, 2}; api.rect_to_dpi(first, &max_dpi_rect); ++call_rect_to_dpi;
    POINT max_dpi_point{-2, -1}; api.point_to_dpi(first, &max_dpi_point); ++call_point_to_dpi;
    print_rect("DPI_INT32_MAX|RectToDPI|output", max_dpi_rect);
    print_point("DPI_INT32_MAX|PointToDPI|output", max_dpi_point);
    api.set_dpi(first, 0); ++call_set_dpi;
    RECT zero_signed_rect{-2, -1, 1, 2}; api.rect_to_dpi(first, &zero_signed_rect); ++call_rect_to_dpi;
    POINT zero_signed_point{-2, -1}; api.point_to_dpi(first, &zero_signed_point); ++call_point_to_dpi;
    print_rect("DPI0|RectToDPI|signed-input", zero_signed_rect);
    print_point("DPI0|PointToDPI|signed-input", zero_signed_point);
    check(zero_signed_rect.left == 0 && zero_signed_rect.top == 0 && zero_signed_rect.right == 0 &&
          zero_signed_rect.bottom == 0 && zero_signed_point.x == 0 && zero_signed_point.y == 0,
          "zero DPI converts signed Point and Rect coordinates to zero");
    std::printf("DPI|extremes|zero=%d|min=%d|max=%d\n", got_zero, got_min, got_max);
    check(got_zero == 0 && got_min == std::numeric_limits<int>::min() && got_max == std::numeric_limits<int>::max(),
          "SetDPI/GetDPI preserve zero and signed int32 extremes");

    // The matrix above already exercises guarded NULL buffers at every DPI.

    // Rebuild semantics do not crash on a stale handle. Kept out of oracle equality.
#ifndef XCGUI_ORIGINAL_ORACLE
    RECT stale_rect{1, 2, 3, 4};
    api.get_rect(reinterpret_cast<HWINDOW>(static_cast<std::uintptr_t>(0x7ffffffe)), &stale_rect);
    api.point_to_dpi(reinterpret_cast<HWINDOW>(static_cast<std::uintptr_t>(0x7ffffffe)), nullptr);
#endif

    check(win32_set_ok && win32_set.left == -170 && win32_set.top == -113 && win32_set.right == 230 && win32_set.bottom == 158,
          "observed SetRect physical edges match 120 DPI contract");
    check(logical_read.left == -135 && logical_read.top == -89 && logical_read.right == 184 && logical_read.bottom == 126,
          "observed GetRect inverse rounding matches original");
    check(client_ok && client_read.left == 0 && client_read.top == 0 && client_read.right == 320 && client_read.bottom == 217,
          "observed GetClientRect logical client size matches original");
    check(p96.x == 20971520 && p96.y == -20971520, "120 DPI PointToDPI over 2^24 actual output");
    check(p_negative.x == -3 && p_negative.y == 1, "120 DPI PointToDPI negative point actual output");
    check(p_shared.x == -2 && p_shared.y == 0 && r_shared.left == p_shared.x &&
          r_shared.top == p_shared.y && r_shared.right == p_shared.x && r_shared.bottom == p_shared.y,
          "matching POINT and RECT edges expose their measured per-component behavior");
    check(r_negative.left == -2 && r_negative.top == 0 && r_negative.right == 1 && r_negative.bottom == 3,
          "120 DPI RectToDPI negative rectangle actual output");
    check(pos_ok && pos_physical.left == -211 && pos_physical.top == -123 &&
          pos_physical.right - pos_physical.left == 400 && pos_physical.bottom - pos_physical.top == 271,
          "SetPosition keeps physical size and physical coordinates");
    check(cts_ok == FALSE && cts.x == -201 && cts.y == -128, "120 DPI ClientToScreen raw BOOL and output");
    check(stc_ok != FALSE && stc.x == 8 && stc.y == -4, "120 DPI ScreenToClient raw BOOL and output");
    check(same_rect(id_rect, id_input) && id_point.x == 16777217 && id_point.y == -16777217,
          "96 DPI conversion is identity beyond float exact integer range");
    check(id_physical_ok && same_rect(id_physical, id_set) && same_rect(id_logical, id_set),
          "96 DPI SetRect/GetRect geometry is an identity");
    check(position_96_ok && position_96.left == -47 && position_96.top == -31 &&
          position_96.right - position_96.left == 401 && position_96.bottom - position_96.top == 269 &&
          same_rect(position_96, get_position_96),
          "96 DPI SetPosition moves in physical units and preserves physical dimensions");
    check(cts_96 == TRUE && point_96.x == -47 && point_96.y == -31,
          "96 DPI ClientToScreen preserves the raw success BOOL and physical point");
    check(stc_96 == TRUE && inverse_96.x == 0 && inverse_96.y == 0,
          "96 DPI ScreenToClient preserves the raw success BOOL and inverse point");
    check(cts_96_input == TRUE && screen_96.x == -47 && screen_96.y == -31 &&
          stc_96_input == TRUE && client_96.x == 0 && client_96.y == 0,
          "96 DPI coordinate mapping inputs match physical Win32 mapping");
    check(stc_from_client_ok != FALSE && stc_from_client.x == 8 && stc_from_client.y == -3,
          "120 DPI ScreenToClient follows the original non-inverse rounding result");
    check(hwnd2 && ::IsWindow(hwnd2) && second_still_96 == 96, "second live HWND remains independent");

    numeric_matrix(api, first, second);
    geometry_matrix(api, first);
    api.destroy(second); api.destroy(first);
#ifndef XCGUI_ORIGINAL_ORACLE
    rebuilt_safety(api, first);
#endif
    HWINDOW recreated = api.create(13, 17, 37, 29, L"dpi-recreated", nullptr, 0);
    check(recreated != nullptr, "window can be reconstructed after destruction");
    if (recreated) {
        const int recreated_dpi = api.get_dpi(recreated); ++call_get_dpi;
        HWND recreated_hwnd = api.get_hwnd(recreated);
        RECT recreated_physical{};
        const BOOL recreated_ok = recreated_hwnd && ::GetWindowRect(recreated_hwnd, &recreated_physical);
        RECT recreated_logical{}; api.get_rect(recreated, &recreated_logical); ++call_get_rect;
        std::printf("RECREATE|GetDPI=%d|GetWindowRect-BOOL=%d\n", recreated_dpi,
                    static_cast<int>(recreated_ok));
        print_rect("RECREATE|GetWindowRect", recreated_physical);
        print_rect("RECREATE|GetRect", recreated_logical);
        check(recreated_dpi == 96 && recreated_ok && same_rect(recreated_physical, recreated_logical),
              "recreated window returns to 96 DPI with identity geometry");
        api.destroy(recreated);
    }
    api.exit();
#ifdef XCGUI_ORIGINAL_ORACLE
    check(absent(L"XCGUI_rebuilt.dll"), "rebuilt image remained absent in oracle process");
    check(::FreeLibrary(module) != FALSE, "unload verified original image");
    check(absent(L"XCGUI.dll"), "original image unloaded after oracle process observations");
#else
    check(absent(L"XCGUI.dll"), "rebuilt probe never loaded original image");
#endif
    std::printf("API_CALLS|XWnd_GetDPI=%u|XWnd_SetDPI=%u|XWnd_PointToDPI=%u|XWnd_RectToDPI=%u|XWnd_GetRect=%u|XWnd_SetRect=%u|XWnd_GetClientRect=%u|XWnd_SetPosition=%u|XWnd_ClientToScreen=%u|XWnd_ScreenToClient=%u\n",
        call_get_dpi, call_set_dpi, call_point_to_dpi, call_rect_to_dpi, call_get_rect, call_set_rect,
        call_get_client_rect, call_set_position, call_client_to_screen, call_screen_to_client);
    std::printf("RESULT=%s checks=%d failures=%d\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}

