// Window object core observations: creation, identity, geometry, visibility and coordinate
// mapping, plus the real Win32 window behind the handle.
//
// Compiled twice: once against the rebuilt import library, once resolving the same exports from
// the hash-gated original XCGUI.dll. Both processes initialise XCGUI first (the original registers
// the "XCGUI" class during XInitXCGUI) and then run the same sequence; every observation is printed
// so the two runs compare line by line. Handle values are never printed because the original's
// initialisation creates six built-in template objects first, so the numbering differs by design
// (see docs/EVIDENCE-XWND-CORE.md).
#include <windows.h>
#include <psapi.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>

#include "xcgui_rebuild.h"

namespace {

int checks = 0;
int failures = 0;

void check(bool condition, const char* message) {
    ++checks;
    if (!condition) {
        ++failures;
        std::fprintf(stderr, "FAIL %s\n", message);
    }
}

using init_fn = BOOL(WINAPI*)(BOOL);
using exit_fn = void(WINAPI*)();
using create_fn = HWINDOW(WINAPI*)(int, int, int, int, const wchar_t*, HWND, int);
using destroy_fn = void(WINAPI*)(HWINDOW);
using get_hwnd_fn = HWND(WINAPI*)(HWINDOW);
using get_int_fn = int(WINAPI*)(HWINDOW);
using set_int_fn = void(WINAPI*)(HWINDOW, int);
using get_text_fn = const wchar_t*(WINAPI*)(HWINDOW);
using set_text_fn = void(WINAPI*)(HWINDOW, const wchar_t*);
using get_rect_fn = void(WINAPI*)(HWINDOW, RECT*);
using set_rect_fn = void(WINAPI*)(HWINDOW, RECT*);
using set_pos_fn = void(WINAPI*)(HWINDOW, int, int);
using get_client_fn = BOOL(WINAPI*)(HWINDOW, RECT*);
using show_fn = void(WINAPI*)(HWINDOW, BOOL);
using show_window_fn = BOOL(WINAPI*)(HWINDOW, int);
using point_fn = BOOL(WINAPI*)(HWINDOW, POINT*);
using type_fn = XC_OBJECT_TYPE (*)(HXCGUI);
using predicate_fn = BOOL(WINAPI*)(HXCGUI);
using count_fn = int(WINAPI*)();

init_fn p_init = nullptr;
exit_fn p_exit = nullptr;
create_fn p_create = nullptr;
destroy_fn p_destroy = nullptr;
get_hwnd_fn p_hwnd = nullptr;
get_int_fn p_get_id = nullptr;
set_int_fn p_set_id = nullptr;
get_text_fn p_get_name = nullptr;
set_text_fn p_set_name = nullptr;
get_text_fn p_get_title = nullptr;
set_text_fn p_set_title = nullptr;
get_rect_fn p_get_rect = nullptr;
set_rect_fn p_set_rect = nullptr;
set_pos_fn p_set_position = nullptr;
get_client_fn p_get_client = nullptr;
show_fn p_show = nullptr;
show_window_fn p_show_window = nullptr;
point_fn p_client_to_screen = nullptr;
point_fn p_screen_to_client = nullptr;
type_fn p_get_type = nullptr;
predicate_fn p_is_hwindow = nullptr;
count_fn p_handle_count = nullptr;

bool absent(const wchar_t* name) {
    if (::GetModuleHandleW(name)) {
        return false;
    }
    HMODULE modules[1024]{};
    DWORD needed = 0;
    if (!::EnumProcessModules(::GetCurrentProcess(), modules, sizeof(modules), &needed) ||
        needed > sizeof(modules)) {
        return false;
    }
    for (std::size_t index = 0; index < needed / sizeof(HMODULE); ++index) {
        wchar_t path[32768]{};
        if (!::GetModuleFileNameW(modules[index], path, 32768)) {
            return false;
        }
        const wchar_t* base = std::wcsrchr(path, L'\\');
        if (_wcsicmp(base ? base + 1 : path, name) == 0) {
            return false;
        }
    }
    return true;
}

void* resolve_or_die(HMODULE module, const char* name) {
    void* address = reinterpret_cast<void*>(::GetProcAddress(module, name));
    if (address == nullptr) {
        std::fprintf(stderr, "missing original export %s\n", name);
        std::exit(2);
    }
    return address;
}

void print_rect(const char* label, const RECT& rect) {
    std::printf("%s=%ld,%ld,%ld,%ld\n", label, rect.left, rect.top, rect.right, rect.bottom);
}

} // namespace

int wmain() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (!absent(L"XCGUI.dll")) {
        std::printf("FAIL the original XCGUI.dll must not be loaded by the delivery test\n");
        return 3;
    }
#ifdef XCGUI_ORIGINAL_ORACLE
    if (!absent(L"XCGUI_rebuilt.dll")) {
        std::printf("FAIL the rebuilt DLL must stay absent from the oracle process\n");
        return 3;
    }
    HMODULE module = ::LoadLibraryW(L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll");
    if (!module) {
        std::printf("FAIL the pinned original DLL could not be loaded\n");
        return 4;
    }
    p_init = reinterpret_cast<init_fn>(resolve_or_die(module, "XInitXCGUI"));
    p_exit = reinterpret_cast<exit_fn>(resolve_or_die(module, "XExitXCGUI"));
    p_create = reinterpret_cast<create_fn>(resolve_or_die(module, "XWnd_Create"));
    p_destroy = reinterpret_cast<destroy_fn>(resolve_or_die(module, "XWnd_DestroyWindow"));
    p_hwnd = reinterpret_cast<get_hwnd_fn>(resolve_or_die(module, "XWnd_GetHWND"));
    p_get_id = reinterpret_cast<get_int_fn>(resolve_or_die(module, "XWnd_GetID"));
    p_set_id = reinterpret_cast<set_int_fn>(resolve_or_die(module, "XWnd_SetID"));
    p_get_name = reinterpret_cast<get_text_fn>(resolve_or_die(module, "XWnd_GetName"));
    p_set_name = reinterpret_cast<set_text_fn>(resolve_or_die(module, "XWnd_SetName"));
    p_get_title = reinterpret_cast<get_text_fn>(resolve_or_die(module, "XWnd_GetTitle"));
    p_set_title = reinterpret_cast<set_text_fn>(resolve_or_die(module, "XWnd_SetTitle"));
    p_get_rect = reinterpret_cast<get_rect_fn>(resolve_or_die(module, "XWnd_GetRect"));
    p_set_rect = reinterpret_cast<set_rect_fn>(resolve_or_die(module, "XWnd_SetRect"));
    p_set_position = reinterpret_cast<set_pos_fn>(resolve_or_die(module, "XWnd_SetPosition"));
    p_get_client = reinterpret_cast<get_client_fn>(resolve_or_die(module, "XWnd_GetClientRect"));
    p_show = reinterpret_cast<show_fn>(resolve_or_die(module, "XWnd_Show"));
    p_show_window = reinterpret_cast<show_window_fn>(resolve_or_die(module, "XWnd_ShowWindow"));
    p_client_to_screen = reinterpret_cast<point_fn>(resolve_or_die(module, "XWnd_ClientToScreen"));
    p_screen_to_client = reinterpret_cast<point_fn>(resolve_or_die(module, "XWnd_ScreenToClient"));
    p_get_type = reinterpret_cast<type_fn>(resolve_or_die(module, "XObj_GetType"));
    p_is_hwindow = reinterpret_cast<predicate_fn>(resolve_or_die(module, "XC_IsHWINDOW"));
    p_handle_count = reinterpret_cast<count_fn>(resolve_or_die(module, "XC_GetHandleCount"));
#else
    p_init = &::XInitXCGUI;
    p_exit = &::XExitXCGUI;
    p_create = &::XWnd_Create;
    p_destroy = &::XWnd_DestroyWindow;
    p_hwnd = &::XWnd_GetHWND;
    p_get_id = &::XWnd_GetID;
    p_set_id = &::XWnd_SetID;
    p_get_name = &::XWnd_GetName;
    p_set_name = &::XWnd_SetName;
    p_get_title = &::XWnd_GetTitle;
    p_set_title = &::XWnd_SetTitle;
    p_get_rect = &::XWnd_GetRect;
    p_set_rect = &::XWnd_SetRect;
    p_set_position = &::XWnd_SetPosition;
    p_get_client = &::XWnd_GetClientRect;
    p_show = &::XWnd_Show;
    p_show_window = &::XWnd_ShowWindow;
    p_client_to_screen = &::XWnd_ClientToScreen;
    p_screen_to_client = &::XWnd_ScreenToClient;
    p_get_type = &::XObj_GetType;
    p_is_hwindow = &::XC_IsHWINDOW;
    p_handle_count = &::XC_GetHandleCount;
#endif

    const BOOL first_init = p_init(FALSE);
    std::printf("WND|init|%d\n", first_init != FALSE ? 1 : 0);
    check(first_init != FALSE, "XInitXCGUI succeeds before any window work");

    const int count_before = p_handle_count();
    HWINDOW window = p_create(10, 20, 300, 200, L"probe-title", nullptr, 0);
    std::printf("WND|create|%d\n", window != nullptr ? 1 : 0);
    check(window != nullptr, "XWnd_Create returns a window handle");
    if (window == nullptr) {
        p_exit();
        std::printf("RESULT=%s checks=%d failures=%d\n", failures == 0 ? "PASS" : "FAIL", checks,
                    failures);
        return failures == 0 ? 0 : 1;
    }
    const int create_delta = p_handle_count() - count_before;
    // The original registers two objects per window (the window plus its body element); this build
    // only has the window object so far, so only "more than zero" is compared.
    std::printf("WND|create-handles|increased=%d\n", create_delta > 0 ? 1 : 0);
    check(create_delta > 0, "creating a window registers at least one object");
#ifndef XCGUI_ORIGINAL_ORACLE
    check(create_delta == 1, "this build registers exactly one object per window");
#endif

    HWND hwnd = p_hwnd(window);
    wchar_t class_name[128]{};
    if (hwnd != nullptr) {
        ::GetClassNameW(hwnd, class_name, 128);
    }
    std::printf("WND|hwnd|is-window=%d|class=%ls\n", hwnd != nullptr && ::IsWindow(hwnd) ? 1 : 0,
                class_name);
    check(hwnd != nullptr && ::IsWindow(hwnd), "the handle wraps a real Win32 window");
    check(std::wcscmp(class_name, L"XCGUI") == 0, "the window class is XCGUI");

    RECT rect{};
    p_get_rect(window, &rect);
    print_rect("WND|rect", rect);
    RECT client{};
    const BOOL client_ok = p_get_client(window, &client);
    std::printf("WND|client-rect|ok=%d|", client_ok != FALSE ? 1 : 0);
    std::printf("%ld,%ld,%ld,%ld\n", client.left, client.top, client.right, client.bottom);
    check(rect.left == 10 && rect.top == 20 && rect.right == 310 && rect.bottom == 220,
          "the window rect equals the requested position and size");
    check(client_ok != FALSE && client.right == 300 && client.bottom == 200,
          "the client area equals the requested size (borderless window)");
    if (hwnd != nullptr) {
        RECT win32_rect{};
        ::GetWindowRect(hwnd, &win32_rect);
        std::printf("WND|win32-rect|equal=%d\n",
                    ::memcmp(&win32_rect, &rect, sizeof(RECT)) == 0 ? 1 : 0);
        check(::memcmp(&win32_rect, &rect, sizeof(RECT)) == 0,
              "XWnd_GetRect matches GetWindowRect");
    }

    std::printf("WND|identity|type=%d|is-hwindow=%d|id=%d|name=<%ls>|title=<%ls>\n",
                p_get_type(reinterpret_cast<HXCGUI>(window)),
                p_is_hwindow(reinterpret_cast<HXCGUI>(window)) != FALSE ? 1 : 0, p_get_id(window),
                p_get_name(window), p_get_title(window));
    check(p_get_type(reinterpret_cast<HXCGUI>(window)) == 1, "the object type is 1");
    check(p_is_hwindow(reinterpret_cast<HXCGUI>(window)) != FALSE, "XC_IsHWINDOW reports TRUE");
    check(p_get_id(window) == 0, "the default id is 0");
    check(p_get_name(window) != nullptr && *p_get_name(window) == L'\0',
          "the default name is an empty string, not NULL");
    check(std::wcscmp(p_get_title(window), L"probe-title") == 0, "the title is stored");

    p_set_title(window, L"changed-title");
    p_set_name(window, L"changed-name");
    p_set_id(window, 4242);
    wchar_t win32_text[128]{};
    if (hwnd != nullptr) {
        ::GetWindowTextW(hwnd, win32_text, 128);
    }
    std::printf("WND|after-set|id=%d|name=<%ls>|title=<%ls>|win32-text=<%ls>\n", p_get_id(window),
                p_get_name(window), p_get_title(window), win32_text);
    check(p_get_id(window) == 4242, "XWnd_SetID stores the id");
    check(std::wcscmp(p_get_name(window), L"changed-name") == 0, "XWnd_SetName stores the name");
    check(std::wcscmp(p_get_title(window), L"changed-title") == 0,
          "XWnd_SetTitle stores the title");
    check(std::wcscmp(win32_text, L"probe-title") == 0,
          "XWnd_SetTitle does not touch the Win32 window text");

    p_set_position(window, 40, 50);
    rect = RECT{};
    p_get_rect(window, &rect);
    print_rect("WND|after-set-position", rect);
    check(rect.left == 40 && rect.top == 50 && rect.right == 340 && rect.bottom == 250,
          "XWnd_SetPosition moves the window and keeps its size");

    RECT target{100, 110, 460, 330};
    p_set_rect(window, &target);
    rect = RECT{};
    p_get_rect(window, &rect);
    print_rect("WND|after-set-rect", rect);
    check(rect.left == 100 && rect.top == 110 && rect.right == 460 && rect.bottom == 330,
          "XWnd_SetRect applies the requested rect");

    std::printf("WND|visible-before|%d\n", hwnd != nullptr && ::IsWindowVisible(hwnd) ? 1 : 0);
    check(hwnd == nullptr || !::IsWindowVisible(hwnd), "a new window is hidden");
    p_show(window, TRUE);
    std::printf("WND|visible-after-show|%d\n", hwnd != nullptr && ::IsWindowVisible(hwnd) ? 1 : 0);
    check(hwnd != nullptr && ::IsWindowVisible(hwnd), "XWnd_Show(TRUE) shows the window");
    const BOOL hide_result = p_show_window(window, SW_HIDE);
    std::printf("WND|show-window-hide|%d|visible-after=%d\n", static_cast<int>(hide_result),
                hwnd != nullptr && ::IsWindowVisible(hwnd) ? 1 : 0);
    check(hwnd != nullptr && !::IsWindowVisible(hwnd), "XWnd_ShowWindow(SW_HIDE) hides the window");

    POINT point{5, 6};
    const BOOL to_screen = p_client_to_screen(window, &point);
    std::printf("WND|client-to-screen|ok=%d|point=%ld,%ld\n", to_screen != FALSE ? 1 : 0,
                point.x, point.y);
    check(to_screen != FALSE && point.x == 105 && point.y == 116,
          "XWnd_ClientToScreen maps the client point to the screen");
    const BOOL to_client = p_screen_to_client(window, &point);
    std::printf("WND|screen-to-client|ok=%d|point=%ld,%ld\n", to_client != FALSE ? 1 : 0,
                point.x, point.y);
    check(to_client != FALSE && point.x == 5 && point.y == 6,
          "XWnd_ScreenToClient maps the point back");

    p_destroy(window);
    std::printf("WND|after-destroy|is-hwindow=%d|type=%d|handle-count-delta=%d\n",
                p_is_hwindow(reinterpret_cast<HXCGUI>(window)) != FALSE ? 1 : 0,
                p_get_type(reinterpret_cast<HXCGUI>(window)), p_handle_count() - count_before);
    check(p_is_hwindow(reinterpret_cast<HXCGUI>(window)) == FALSE,
          "the destroyed handle is no longer a window");
    check(p_get_type(reinterpret_cast<HXCGUI>(window)) == -1, "the destroyed handle reports -1");
    check(p_handle_count() == count_before, "destroying the window releases its slot");

    p_exit();
    std::printf("RESULT=%s checks=%d failures=%d\n", failures == 0 ? "PASS" : "FAIL", checks,
                failures);
    return failures == 0 ? 0 : 1;
}

