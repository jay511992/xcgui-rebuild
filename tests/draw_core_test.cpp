// HDRAW canvas core observations: creation on a caller-supplied DC, HDC access, brush offset and
// the three draw factory getters that alias the XC_Get*Factory exports.
//
// Compiled twice: once against the rebuilt import library, once resolving the same exports from
// the hash-gated original XCGUI.dll. Both processes initialise XCGUI and create a real window
// first, because XDraw_CreateGDI validates the window handle (an invalid one terminates the
// original process).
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
using wnd_create_fn = HWINDOW(WINAPI*)(int, int, int, int, const wchar_t*, HWND, int);
using wnd_destroy_fn = void(WINAPI*)(HWINDOW);
using wnd_hwnd_fn = HWND(WINAPI*)(HWINDOW);
using draw_create_gdi_fn = HDRAW(WINAPI*)(HWINDOW, HDC);
using draw_destroy_fn = void(WINAPI*)(HDRAW);
using draw_hdc_fn = HDC(WINAPI*)(HDRAW);
using offset_fn = void(WINAPI*)(HDRAW, int, int);
using get_offset_fn = void(WINAPI*)(HDRAW, int*, int*);
using vint_fn = vint(WINAPI*)();
using draw_factory_fn = vint(WINAPI*)(HDRAW);
using type_fn = XC_OBJECT_TYPE (*)(HXCGUI);
using count_fn = int(WINAPI*)();

init_fn p_init = nullptr;
exit_fn p_exit = nullptr;
wnd_create_fn p_wnd_create = nullptr;
wnd_destroy_fn p_wnd_destroy = nullptr;
wnd_hwnd_fn p_wnd_hwnd = nullptr;
draw_create_gdi_fn p_create_gdi = nullptr;
draw_destroy_fn p_destroy = nullptr;
draw_hdc_fn p_get_hdc = nullptr;
offset_fn p_set_offset = nullptr;
get_offset_fn p_get_offset = nullptr;
draw_factory_fn p_draw_d2d = nullptr;
draw_factory_fn p_draw_wic = nullptr;
draw_factory_fn p_draw_dwrite = nullptr;
vint_fn p_xc_d2d = nullptr;
vint_fn p_xc_wic = nullptr;
vint_fn p_xc_dwrite = nullptr;
type_fn p_get_type = nullptr;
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
    p_wnd_create = reinterpret_cast<wnd_create_fn>(resolve_or_die(module, "XWnd_Create"));
    p_wnd_destroy = reinterpret_cast<wnd_destroy_fn>(resolve_or_die(module, "XWnd_DestroyWindow"));
    p_wnd_hwnd = reinterpret_cast<wnd_hwnd_fn>(resolve_or_die(module, "XWnd_GetHWND"));
    p_create_gdi = reinterpret_cast<draw_create_gdi_fn>(resolve_or_die(module, "XDraw_CreateGDI"));
    p_destroy = reinterpret_cast<draw_destroy_fn>(resolve_or_die(module, "XDraw_Destroy"));
    p_get_hdc = reinterpret_cast<draw_hdc_fn>(resolve_or_die(module, "XDraw_GetHDC"));
    p_set_offset = reinterpret_cast<offset_fn>(resolve_or_die(module, "XDraw_SetOffset"));
    p_get_offset = reinterpret_cast<get_offset_fn>(resolve_or_die(module, "XDraw_GetOffset"));
    p_draw_d2d = reinterpret_cast<draw_factory_fn>(resolve_or_die(module, "XDraw_GetD2dFactory"));
    p_draw_wic = reinterpret_cast<draw_factory_fn>(resolve_or_die(module, "XDraw_GetD2dWICFactory"));
    p_draw_dwrite = reinterpret_cast<draw_factory_fn>(resolve_or_die(module, "XDraw_GetD2dWriteFactory"));
    p_xc_d2d = reinterpret_cast<vint_fn>(resolve_or_die(module, "XC_GetD2dFactory"));
    p_xc_wic = reinterpret_cast<vint_fn>(resolve_or_die(module, "XC_GetWicFactory"));
    p_xc_dwrite = reinterpret_cast<vint_fn>(resolve_or_die(module, "XC_GetDWriteFactory"));
    p_get_type = reinterpret_cast<type_fn>(resolve_or_die(module, "XObj_GetType"));
    p_handle_count = reinterpret_cast<count_fn>(resolve_or_die(module, "XC_GetHandleCount"));
#else
    p_init = &::XInitXCGUI;
    p_exit = &::XExitXCGUI;
    p_wnd_create = &::XWnd_Create;
    p_wnd_destroy = &::XWnd_DestroyWindow;
    p_wnd_hwnd = &::XWnd_GetHWND;
    p_create_gdi = &::XDraw_CreateGDI;
    p_destroy = &::XDraw_Destroy;
    p_get_hdc = &::XDraw_GetHDC;
    p_set_offset = &::XDraw_SetOffset;
    p_get_offset = &::XDraw_GetOffset;
    p_draw_d2d = &::XDraw_GetD2dFactory;
    p_draw_wic = &::XDraw_GetD2dWICFactory;
    p_draw_dwrite = &::XDraw_GetD2dWriteFactory;
    p_xc_d2d = &::XC_GetD2dFactory;
    p_xc_wic = &::XC_GetWicFactory;
    p_xc_dwrite = &::XC_GetDWriteFactory;
    p_get_type = &::XObj_GetType;
    p_handle_count = &::XC_GetHandleCount;
#endif

    std::printf("DRAW|init|%d\n", p_init(FALSE) != FALSE ? 1 : 0);
    HWINDOW window = p_wnd_create(0, 0, 64, 64, L"draw-canvas", nullptr, 0);
    HWND hwnd = window != nullptr ? p_wnd_hwnd(window) : nullptr;
    std::printf("DRAW|window|handle=%d|hwnd=%d\n", window != nullptr ? 1 : 0, hwnd != nullptr ? 1 : 0);
    check(window != nullptr && hwnd != nullptr, "a real window is available for the canvas");

    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = 64;
    info.bmiHeader.biHeight = -64;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HDC screen = ::GetDC(nullptr);
    HDC memory = ::CreateCompatibleDC(screen);
    HBITMAP bitmap = ::CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    const HGDIOBJ old = ::SelectObject(memory, bitmap);
    ::ReleaseDC(nullptr, screen);
    std::printf("DRAW|memory-dc|dc=%d|bits=%d\n", memory != nullptr ? 1 : 0, bits != nullptr ? 1 : 0);
    check(memory != nullptr && bits != nullptr, "a 64x64 BGRA memory DC exists");

    const int count_before = p_handle_count();
    HDRAW draw = p_create_gdi(window, memory);
    const int draw_delta = p_handle_count() - count_before;
    std::printf("DRAW|create-gdi|handle=%d|increased=%d|type=%d\n", draw != nullptr ? 1 : 0,
                draw_delta > 0 ? 1 : 0,
                draw != nullptr ? p_get_type(reinterpret_cast<HXCGUI>(draw)) : -2);
    check(draw != nullptr, "XDraw_CreateGDI returns a canvas handle");
    check(draw_delta == 1, "the canvas registers exactly one object");
    check(p_get_type(reinterpret_cast<HXCGUI>(draw)) == 83, "the canvas object type is 83");

    const HDC canvas_dc = p_get_hdc(draw);
    std::printf("DRAW|get-hdc|equal=%d\n", canvas_dc == memory ? 1 : 0);
    check(canvas_dc == memory, "XDraw_GetHDC returns the caller's DC");

    int offset_x = -12345;
    int offset_y = -12345;
    p_get_offset(draw, &offset_x, &offset_y);
    std::printf("DRAW|offset-default|%d,%d\n", offset_x, offset_y);
    check(offset_x == 0 && offset_y == 0, "the brush offset starts at (0,0)");

    p_set_offset(draw, 3, 4);
    offset_x = offset_y = -12345;
    p_get_offset(draw, &offset_x, &offset_y);
    std::printf("DRAW|offset-set|%d,%d\n", offset_x, offset_y);
    check(offset_x == 3 && offset_y == 4, "XDraw_SetOffset round-trips");

    p_set_offset(draw, -2, -7);
    offset_x = offset_y = -12345;
    p_get_offset(draw, &offset_x, &offset_y);
    std::printf("DRAW|offset-negative|%d,%d\n", offset_x, offset_y);
    check(offset_x == -2 && offset_y == -7, "negative offsets are stored verbatim");

    p_destroy(draw);
    std::printf("DRAW|after-destroy|type=%d|delta=%d\n",
                p_get_type(reinterpret_cast<HXCGUI>(draw)), p_handle_count() - count_before);
    check(p_get_type(reinterpret_cast<HXCGUI>(draw)) == -1, "the destroyed canvas reports -1");
    check(p_handle_count() == count_before, "the canvas slot is released");

    // The three draw factory getters alias the XC_Get*Factory exports in the original PE.
    std::printf("DRAW|factories-gdi|d2d=%d|wic=%d|dwrite=%d\n", p_draw_d2d(draw) != 0 ? 1 : 0,
                p_draw_wic(draw) != 0 ? 1 : 0, p_draw_dwrite(draw) != 0 ? 1 : 0);
    std::printf("DRAW|factory-alias|d2d=%d|wic=%d|dwrite=%d\n",
                p_draw_d2d(draw) == p_xc_d2d() ? 1 : 0, p_draw_wic(draw) == p_xc_wic() ? 1 : 0,
                p_draw_dwrite(draw) == p_xc_dwrite() ? 1 : 0);
    check(p_draw_d2d(draw) == p_xc_d2d() && p_draw_wic(draw) == p_xc_wic() &&
              p_draw_dwrite(draw) == p_xc_dwrite(),
          "the draw factory getters return the same values as the XC_* ones");

    if (hwnd != nullptr) {
        p_wnd_destroy(window);
    }
    p_exit();

    // Second cycle with the Direct2D backend, where the factories are real objects.
    std::printf("DRAW|d2d-init|%d\n", p_init(TRUE) != FALSE ? 1 : 0);
    std::printf("DRAW|factories-d2d|d2d=%d|wic=%d|dwrite=%d|alias=%d\n", p_draw_d2d(draw) != 0 ? 1 : 0,
                p_draw_wic(draw) != 0 ? 1 : 0, p_draw_dwrite(draw) != 0 ? 1 : 0,
                (p_draw_d2d(draw) == p_xc_d2d() && p_draw_wic(draw) == p_xc_wic() &&
                 p_draw_dwrite(draw) == p_xc_dwrite())
                    ? 1
                    : 0);
    check(p_draw_d2d(draw) == p_xc_d2d() && p_draw_wic(draw) == p_xc_wic() &&
              p_draw_dwrite(draw) == p_xc_dwrite(),
          "the aliases still match with the Direct2D backend active");
    p_exit();

    ::SelectObject(memory, old);
    ::DeleteObject(bitmap);
    ::DeleteDC(memory);

    std::printf("RESULT=%s checks=%d failures=%d\n", failures == 0 ? "PASS" : "FAIL", checks,
                failures);
    return failures == 0 ? 0 : 1;
}

