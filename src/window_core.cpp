// Window object core: XWnd_Create / destroy / identity / geometry / visibility / coordinate
// mapping.
//
// Semantics measured on the isolated original DLL (docs/EVIDENCE-XWND-CORE.md):
//   * the object type is 1 and base type is 1, so XC_IsHWINDOW() reports TRUE and O
//     XObj_GetType() reports 1;
//   * XWnd_Create() makes a real Win32 window of class "XCGUI" with WS_POPUP, so the client
//     area equals the requested size (no caption, no border) and the window is hidden until
//     XWnd_Show()/XWnd_ShowWindow() asks otherwise;
//   * the title is passed to the window only at creation: XWnd_SetTitle() updates the library
//     field and does NOT call SetWindowTextW (verified with GetWindowTextW on the original);
//   * geometry follows the per-window DPI field (docs/EVIDENCE-XWND-DPI.md). SetPosition
//     always uses physical coordinates, while SetRect scales each edge before moving;
//   * XWnd_Show() forwards ShowWindow(hwnd, show ? SW_SHOW : SW_HIDE) and XWnd_ShowWindow()
//     forwards the caller's command verbatim and returns ShowWindow()'s raw value.
//
// Deliberate deviation, documented in docs/VERIFICATION-164.md: an invalid window handle is a
// safe no-op here. The original funnels invalid handles through XC_DebugPrintf(2, ...), which
// terminates the calling process under the default flags (measured: XWnd_GetDPI(NULL) exits).
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"

#include <windows.h>
#include <emmintrin.h>

#include <cstdint>
#include <cstring>
#include <new>
#include <string>

#include "object_model.h"
#include "window_core.h"
#include "window_ui.h"
#include "element_model.h"
#include <algorithm>

namespace {

constexpr UINT kDeferredWindowDestroy = WM_APP + 0x37b;

struct WindowObject {
    xcgui::ObjectHeader header;
    HWND hwnd;
    int id;
    int dpi;
    HMONITOR last_monitor;
    bool borderless_client;
    std::uint32_t handle;
    bool destroying;
    BOOL limit_size;
    SIZE minimum_size;
    HCURSOR cursor;  // Borrowed: never destroyed by the window.
    std::wstring name;
    std::wstring title;
    std::vector<HXCGUI> children;
    HELE focus = nullptr;
};

// The standalone Point/RectToDPI exports divide in double before narrowing, whereas
// the existing geometry exports convert DPI to float BEFORE dividing by 96. These
// paths differ for large DPI values. Use explicit SSE operations to retain the
// original single-precision steps and x64 CVTT* invalid result (INT32_MIN), without
// an out-of-range C++ float-to-int cast or a fused multiply/add.
__m128 StandaloneDPIScale(int dpi) {
    const __m128d value = _mm_cvtsi32_sd(_mm_setzero_pd(), dpi);
    return _mm_cvtsd_ss(_mm_setzero_ps(), _mm_div_sd(value, _mm_set_sd(96.0)));
}

__m128 GeometryDPIScale(int dpi) {
    return _mm_div_ss(_mm_cvtsi32_ss(_mm_setzero_ps(), dpi), _mm_set_ss(96.0f));
}

LONG ScaleCoordinate(LONG value, __m128 scale) {
    const __m128 product = _mm_mul_ss(_mm_cvtsi32_ss(_mm_setzero_ps(), value), scale);
    return _mm_cvttss_si32(_mm_add_ss(product, _mm_set_ss(0.5f)));
}

LONG UnscaleCoordinate(LONG value, __m128 scale) {
    const __m128 quotient = _mm_div_ss(_mm_cvtsi32_ss(_mm_setzero_ps(), value), scale);
    return _mm_cvttss_si32(_mm_add_ss(quotient, _mm_set_ss(0.5f)));
}

LONG ScaleScreenCoordinate(LONG value, LONG origin, __m128 scale) {
    const __m128 product = _mm_mul_ss(_mm_cvtsi32_ss(_mm_setzero_ps(), value), scale);
    const __m128 translated = _mm_add_ss(product, _mm_cvtsi32_ss(_mm_setzero_ps(), origin));
    return _mm_cvttss_si32(_mm_add_ss(translated, _mm_set_ss(0.5f)));
}

void UnscaleRect(RECT* rect, int dpi) {
    const __m128 scale = GeometryDPIScale(dpi);
    const __m128 values = _mm_cvtepi32_ps(_mm_loadu_si128(reinterpret_cast<const __m128i*>(rect)));
    const __m128 quotient = _mm_div_ps(values, _mm_shuffle_ps(scale, scale, 0));
    _mm_storeu_si128(reinterpret_cast<__m128i*>(rect),
                    _mm_cvttps_epi32(_mm_add_ps(quotient, _mm_set1_ps(0.5f))));
}

int SubtractEdges(LONG right, LONG left) {
    // The original SUB operates on 32-bit registers, including wraparound.
    const std::uint32_t bits = static_cast<std::uint32_t>(right) - static_cast<std::uint32_t>(left);
    int result;
    static_assert(sizeof(result) == sizeof(bits), "x64 Win32 int must be 32 bits");
    std::memcpy(&result, &bits, sizeof(result));
    return result;
}

WindowObject* ResolveWindow(HWINDOW hWindow) {
    const std::uint32_t handle =
        xcgui::FromHandle(reinterpret_cast<HXCGUI>(hWindow));
    xcgui::ObjectHeader* object = xcgui::LookupObject(handle);
    if (object == nullptr || object->kind != xcgui::Kind::window) {
        return nullptr;
    }
    return reinterpret_cast<WindowObject*>(object);
}

HWINDOW MakeHandle(std::uint32_t handle) {
    return reinterpret_cast<HWINDOW>(xcgui::ToHandle(handle));
}

// Shared by XWnd_Create and XWnd_CreateEx: registers the object, then creates the real window so
// that a creation failure leaves no object behind.
HWINDOW RegisterAndCreate(int x, int y, int cx, int cy, const wchar_t* title, HWND parent,
                          DWORD ex_style, DWORD win_style, const wchar_t* class_name,
                          bool borderless_client) {
    auto* window = new (std::nothrow) WindowObject{};
    if (window == nullptr) {
        return nullptr;
    }
    window->hwnd = nullptr;
    window->id = 0;
    window->dpi = 96;  // Constructor RVA 0x1F7100; automatic DPI is not implemented yet.
    window->borderless_client = borderless_client;
    window->limit_size = TRUE;
    window->minimum_size = {100, 100};
    window->cursor = ::LoadCursorW(nullptr, IDC_ARROW);
    window->header.kind = xcgui::Kind::window;
    window->header.type = xcgui::kTypeWindow;
    window->header.base_type = xcgui::kTypeWindow;
    window->header.ext_type = 0;
    window->header.type_chain = nullptr;
    window->header.type_chain_size = 0;
    if (title != nullptr) {
        window->title.assign(title);
    }

    window->hwnd = ::CreateWindowExW(ex_style, class_name, window->title.c_str(), win_style,
                                     x, y, cx, cy, parent, nullptr, ::GetModuleHandleW(nullptr),
                                     nullptr);
    if (window->hwnd == nullptr) {
        delete window;
        return nullptr;
    }
    const std::uint32_t handle = xcgui::RegisterObject(&window->header);
    if (handle == 0) {
        ::DestroyWindow(window->hwnd);
        delete window;
        return nullptr;
    }
    window->handle = handle;
    return MakeHandle(handle);
}

} // namespace

namespace {
WindowObject* FindWindow(HWND hwnd) {
    struct Lookup { HWND hwnd; WindowObject* window; } lookup{hwnd, nullptr};
    xcgui::ForEachObject([](xcgui::ObjectHeader* object, void* context) {
        auto& found = *static_cast<Lookup*>(context);
        if (object->kind == xcgui::Kind::window) {
            auto* window = reinterpret_cast<WindowObject*>(object);
            if (window->hwnd == found.hwnd) { found.window = window; return false; }
        }
        return true;
    }, &lookup);
    return lookup.window;
}
} // namespace

bool xcgui::UsesBorderlessWindowClient(HWND hwnd) {
    const WindowObject* window = FindWindow(hwnd);
    return window && window->borderless_client;
}

bool xcgui::ApplyWindowCursor(HWND hwnd) {
    const WindowObject* window = FindWindow(hwnd);
    if (!window) return false;
    ::SetCursor(window->cursor);
    return true;
}

void xcgui::ReleaseNativeWindow(HWND hwnd) {
    WindowObject* window = FindWindow(hwnd);
    if (!window) return;
    const auto children = window->children;
    for (auto child : children) ui::DestroyWidget(child);
    window->hwnd = nullptr;
    xcgui::UnregisterObject(window->handle);
    // An explicit DestroyWindow caller retains the allocation across synchronous
    // native callbacks. Native destruction owns it when there is no API caller.
    if (!window->destroying) delete window;
}

HWINDOW xcgui::WindowFromNative(HWND hwnd) {
    auto* window = FindWindow(hwnd);
    return window ? MakeHandle(window->handle) : nullptr;
}
bool xcgui::AttachWindowChild(HWINDOW handle, HXCGUI child) {
    auto* window = ResolveWindow(handle);
    if (!window || window->destroying) return false;
    window->children.push_back(child);
    return true;
}
void xcgui::DetachWindowChild(HWINDOW handle, HXCGUI child) {
    if (auto* window = ResolveWindow(handle)) {
        auto& children = window->children;
        children.erase(std::remove(children.begin(), children.end(), child), children.end());
    }
}
std::vector<HXCGUI> xcgui::WindowChildren(HWINDOW handle) {
    auto* window = ResolveWindow(handle);
    return window ? window->children : std::vector<HXCGUI>{};
}

bool xcgui::ApplyWindowMinMax(HWND hwnd, MINMAXINFO* info) {
    WindowObject* found = FindWindow(hwnd);
    if (!found) return false;
    WindowObject& window = *found;
    if (!window.limit_size) return true;
    // Original OnGetMinMaxInfo RVA0x209590 caches the most recent intersecting
    // monitor and uses it if the window is subsequently moved off all monitors.
    if (const HMONITOR current = ::MonitorFromWindow(hwnd, MONITOR_DEFAULTTONULL)) {
        window.last_monitor = current;
    }
    MONITORINFO monitor{sizeof(monitor)};
    if (window.last_monitor && ::GetMonitorInfoW(window.last_monitor, &monitor)) {
        info->ptMaxPosition = {monitor.rcWork.left - monitor.rcMonitor.left,
                               monitor.rcWork.top - monitor.rcMonitor.top};
        // IMUL EAX wraps before CVTDQ2PD/DIVSD/CVTTSD2SI, including arbitrary
        // signed DPI accepted by SetDPI. Dividing a signed32 value by96 stays in range.
        const auto minimum = [&window](LONG value) {
            const std::uint32_t bits = static_cast<std::uint32_t>(window.dpi) *
                                        static_cast<std::uint32_t>(value);
            std::int32_t product;
            std::memcpy(&product, &bits, sizeof(product));
            return static_cast<LONG>(static_cast<double>(product) / 96.0);
        };
        if (window.minimum_size.cx > 0) info->ptMinTrackSize.x = minimum(window.minimum_size.cx);
        if (window.minimum_size.cy > 0) info->ptMinTrackSize.y = minimum(window.minimum_size.cy);
        info->ptMaxSize = {monitor.rcWork.right - monitor.rcWork.left,
                           monitor.rcWork.bottom - monitor.rcWork.top};
        info->ptMaxTrackSize = info->ptMaxSize;
    }
    return true;
}

extern "C" HWINDOW WINAPI XWnd_Create(int x, int y, int cx, int cy, const wchar_t* pTitle,
                                      HWND hWndParent, int XCStyle) {
    (void)XCStyle;  // The measured default style (0) uses WS_POPUP; other style bits are unverified.
    return RegisterAndCreate(x, y, cx, cy, pTitle, hWndParent, 0, WS_POPUP, L"XCGUI", true);
}

extern "C" HWINDOW WINAPI XWnd_CreateEx(DWORD dwExStyle, DWORD dwStyle, const wchar_t* lpClassName,
                                        int x, int y, int cx, int cy, const wchar_t* pTitle,
                                        HWND hWndParent, int XCStyle) {
    (void)XCStyle;  // Style bits beyond the measured default are unverified.
    const wchar_t* class_name = (lpClassName != nullptr && *lpClassName != L'\0') ? lpClassName
                                                                                 : L"XCGUI";
    return RegisterAndCreate(x, y, cx, cy, pTitle, hWndParent, dwExStyle, dwStyle,
                             class_name, false);
}

extern "C" void WINAPI XWnd_DestroyWindow(HWINDOW hWindow) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window == nullptr || window->destroying) {
        return;
    }
    if (std::any_of(window->children.begin(), window->children.end(),
                    [](HXCGUI child) { return xcgui::ui::HasActiveWidgetCallback(child); })) {
        if (window->hwnd) PostMessageW(window->hwnd, kDeferredWindowDestroy,
                                       static_cast<WPARAM>(window->handle), 0);
        return;
    }
    window->destroying = true;
    // External classes do not run our WM_NCDESTROY hook. If their HWND was
    // already destroyed, the explicit call must still reclaim the object.
    // A failed destroy of a live HWND (e.g. another thread) retains ownership.
    if (window->hwnd && !::DestroyWindow(window->hwnd) && ::IsWindow(window->hwnd)) {
        window->destroying = false;
        return;
    }
    // Registered library classes released the slot in WM_NCDESTROY. A caller's
    // custom class has no such hook; the explicit API still releases its object.
    if (xcgui::LookupObject(window->handle) == &window->header)
    {
        const auto children = window->children;
        for (auto child : children) xcgui::ui::DestroyWidget(child);
        xcgui::UnregisterObject(window->handle);
    }
    delete window;
}

bool xcgui::HandleDeferredWindowDestroyMessage(HWND hwnd, UINT message) {
    if (message != kDeferredWindowDestroy) return false;
    const auto handle = WindowFromNative(hwnd);
    if (handle) XWnd_DestroyWindow(handle);
    return true;
}

extern "C" HWND WINAPI XWnd_GetHWND(HWINDOW hWindow) {
    WindowObject* window = ResolveWindow(hWindow);
    return window != nullptr ? window->hwnd : nullptr;
}

extern "C" HELE WINAPI XWnd_GetFocusEle(HWINDOW handle) {
    auto* window = ResolveWindow(handle);
    return window && GetFocus()==window->hwnd && xcgui::ui::LookupWidget(window->focus) ? window->focus : nullptr;
}

extern "C" void WINAPI XWnd_SetFocusEle(HWINDOW handle, HELE element) {
    auto* window = ResolveWindow(handle);
    auto* widget = xcgui::ui::LookupWidget(element);
    if (!window || (element && (!widget || !widget->focus_enabled || widget->window != handle))) return;
    auto previous = window->focus;
    if (previous == element) return;
    window->focus = element;
    if (previous) xcgui::ui::SendWidgetEvent(previous, XE_KILLFOCUS, 0, 0);
    if (element) xcgui::ui::SendWidgetEvent(element, XE_SETFOCUS, 0, 0);
}

extern "C" int WINAPI XWnd_GetID(HWINDOW hWindow) {
    WindowObject* window = ResolveWindow(hWindow);
    return window != nullptr ? window->id : 0;
}

extern "C" void WINAPI XWnd_SetID(HWINDOW hWindow, int nID) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window != nullptr) {
        window->id = nID;
    }
}

extern "C" const wchar_t* WINAPI XWnd_GetName(HWINDOW hWindow) {
    WindowObject* window = ResolveWindow(hWindow);
    return window != nullptr ? window->name.c_str() : L"";
}

extern "C" void WINAPI XWnd_SetName(HWINDOW hWindow, const wchar_t* pName) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window != nullptr) {
        window->name.assign(pName != nullptr ? pName : L"");
    }
}

extern "C" const wchar_t* WINAPI XWnd_GetTitle(HWINDOW hWindow) {
    WindowObject* window = ResolveWindow(hWindow);
    return window != nullptr ? window->title.c_str() : L"";
}

extern "C" void WINAPI XWnd_SetTitle(HWINDOW hWindow, const wchar_t* pTitle) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window != nullptr) {
        // The original stores the title only; the Win32 window text keeps its creation value.
        window->title.assign(pTitle != nullptr ? pTitle : L"");
    }
}

extern "C" int WINAPI XWnd_GetDPI(HWINDOW hWindow) {
    WindowObject* window = ResolveWindow(hWindow);
    return window != nullptr ? window->dpi : 0;
}

extern "C" void WINAPI XWnd_SetDPI(HWINDOW hWindow, int nDPI) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window != nullptr) {
        // No validation, resize, invalidation or cached scale in the original setter.
        window->dpi = nDPI;
    }
}

extern "C" void WINAPI XWnd_PointToDPI(HWINDOW hWindow, POINT* pPt) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window == nullptr || pPt == nullptr || window->dpi == 96) {
        return;
    }
    const __m128 scale = StandaloneDPIScale(window->dpi);
    pPt->x = ScaleCoordinate(pPt->x, scale);
    pPt->y = ScaleCoordinate(pPt->y, scale);
}

extern "C" void WINAPI XWnd_RectToDPI(HWINDOW hWindow, RECT* pRect) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window == nullptr || pRect == nullptr || window->dpi == 96) {
        return;
    }
    const __m128 scale = StandaloneDPIScale(window->dpi);
    pRect->left = ScaleCoordinate(pRect->left, scale);
    pRect->right = ScaleCoordinate(pRect->right, scale);
    pRect->top = ScaleCoordinate(pRect->top, scale);
    pRect->bottom = ScaleCoordinate(pRect->bottom, scale);
}

extern "C" void WINAPI XWnd_GetRect(HWINDOW hWindow, RECT* pRect) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window == nullptr || pRect == nullptr || window->hwnd == nullptr) {
        return;
    }
    ::GetWindowRect(window->hwnd, pRect);
    // Unlike GetClientRect, the original transforms the caller buffer even if Win32 fails.
    if (window->dpi != 96) {
        UnscaleRect(pRect, window->dpi);
    }
}

extern "C" void WINAPI XWnd_SetRect(HWINDOW hWindow, RECT* pRect) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window == nullptr || pRect == nullptr || window->hwnd == nullptr) {
        return;
    }
    RECT physical = *pRect;
    if (window->dpi != 96) {
        const __m128 scale = GeometryDPIScale(window->dpi);
        physical.left = ScaleCoordinate(physical.left, scale);
        physical.top = ScaleCoordinate(physical.top, scale);
        physical.right = ScaleCoordinate(physical.right, scale);
        physical.bottom = ScaleCoordinate(physical.bottom, scale);
    }
    ::SetWindowPos(window->hwnd, nullptr, physical.left, physical.top,
                   SubtractEdges(physical.right, physical.left),
                   SubtractEdges(physical.bottom, physical.top), SWP_NOZORDER | SWP_NOACTIVATE);
    // Original auto-redraw dirty-region registration is outside the current window core.
}

extern "C" void WINAPI XWnd_SetPosition(HWINDOW hWindow, int x, int y) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window == nullptr || window->hwnd == nullptr) {
        return;
    }
    ::SetWindowPos(window->hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

extern "C" BOOL WINAPI XWnd_GetClientRect(HWINDOW hWindow, RECT* pRect) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window == nullptr || pRect == nullptr || window->hwnd == nullptr) {
        return FALSE;
    }
    const BOOL result = ::GetClientRect(window->hwnd, pRect);
    if (result && window->dpi != 96) {
        UnscaleRect(pRect, window->dpi);
    }
    // The unimplemented transparent-shadow mode also insets this rectangle in the original.
    return result;
}

extern "C" void WINAPI XWnd_Show(HWINDOW hWindow, BOOL bShow) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window == nullptr || window->hwnd == nullptr) {
        return;
    }
    ::ShowWindow(window->hwnd, bShow != FALSE ? SW_SHOW : SW_HIDE);
}

extern "C" BOOL WINAPI XWnd_ShowWindow(HWINDOW hWindow, int nCmdShow) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window == nullptr || window->hwnd == nullptr) {
        return FALSE;
    }
    // The original returns ShowWindow()'s raw value (measured: SW_HIDE on a visible window gives
    // 24 on this host), so the value is forwarded unchanged instead of being normalised to 0/1.
    return static_cast<BOOL>(::ShowWindow(window->hwnd, nCmdShow));
}

extern "C" BOOL WINAPI XWnd_ClientToScreen(HWINDOW hWindow, POINT* pPt) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window == nullptr || pPt == nullptr || window->hwnd == nullptr) {
        return FALSE;
    }
    if (window->dpi == 96) {
        return ::ClientToScreen(window->hwnd, pPt);
    }
    POINT origin{};
    ::ClientToScreen(window->hwnd, &origin);
    const __m128 scale = GeometryDPIScale(window->dpi);
    pPt->x = ScaleScreenCoordinate(pPt->x, origin.x, scale);
    pPt->y = ScaleScreenCoordinate(pPt->y, origin.y, scale);
    // RVA 0x20F76E clears EAX; this branch updates the point but always returns FALSE.
    return FALSE;
}

extern "C" BOOL WINAPI XWnd_ScreenToClient(HWINDOW hWindow, POINT* pPt) {
    WindowObject* window = ResolveWindow(hWindow);
    if (window == nullptr || pPt == nullptr || window->hwnd == nullptr) {
        return FALSE;
    }
    const BOOL result = ::ScreenToClient(window->hwnd, pPt);
    if (window->dpi != 96) {
        const __m128 scale = GeometryDPIScale(window->dpi);
        pPt->x = UnscaleCoordinate(pPt->x, scale);
        pPt->y = UnscaleCoordinate(pPt->y, scale);
    }
    return result;
}

extern "C" void WINAPI XWnd_SetMinimumSize(HWINDOW hWindow, int width, int height) {
    if (WindowObject* window = ResolveWindow(hWindow)) window->minimum_size = {width, height};
}

extern "C" void WINAPI XWnd_EnableLimitWindowSize(HWINDOW hWindow, BOOL bEnable) {
    if (WindowObject* window = ResolveWindow(hWindow)) window->limit_size = bEnable;
}

extern "C" void WINAPI XWnd_SetCursor(HWINDOW hWindow, HCURSOR hCursor) {
    if (WindowObject* window = ResolveWindow(hWindow)) window->cursor = hCursor;
}

extern "C" HCURSOR WINAPI XWnd_GetCursor(HWINDOW hWindow) {
    const WindowObject* window = ResolveWindow(hWindow);
    return window ? window->cursor : nullptr;
}

extern "C" BOOL WINAPI XWnd_GetCursorPos(HWINDOW hWindow, POINT* pPt) {
    const WindowObject* window = ResolveWindow(hWindow);
    if (!window || !pPt) return FALSE;
    const BOOL result = ::GetCursorPos(pPt);
    if (window->dpi != 96) {
        RECT rect{};
        ::GetWindowRect(window->hwnd, &rect);
        const __m128 scale = GeometryDPIScale(window->dpi);
        const auto convert = [scale](LONG coordinate, LONG origin) {
            const __m128 delta = _mm_cvtsi32_ss(_mm_setzero_ps(), SubtractEdges(coordinate, origin));
            const __m128 translated = _mm_add_ss(_mm_div_ss(delta, scale),
                                                _mm_cvtsi32_ss(_mm_setzero_ps(), origin));
            return _mm_cvttss_si32(_mm_add_ss(translated, _mm_set_ss(0.5f)));
        };
        pPt->x = convert(pPt->x, rect.left);
        // Original RVA0x20f4f0 uses the newly written X for Y, including DPI0.
        pPt->y = convert(pPt->x, rect.top);
    }
    return result;
}

extern "C" BOOL WINAPI XWnd_AdjustInScreen(HWINDOW hWindow, int nBorderSpace, BOOL bCoverTaskBar) {
    WindowObject* window = ResolveWindow(hWindow);
    if (!window) return FALSE;
    const HWND hwnd = window->hwnd;
    if (const HMONITOR current = ::MonitorFromWindow(hwnd, MONITOR_DEFAULTTONULL))
        window->last_monitor = current;
    MONITORINFO monitor{sizeof(monitor)};
    if (!window->last_monitor || !::GetMonitorInfoW(window->last_monitor, &monitor)) return FALSE;
    const RECT area = bCoverTaskBar ? monitor.rcMonitor : monitor.rcWork;
    RECT rect{};
    ::GetWindowRect(hwnd, &rect);
    const int width = SubtractEdges(rect.right, rect.left), height = SubtractEdges(rect.bottom, rect.top);
    const auto add = [](LONG a, LONG b) {
        const std::uint32_t bits = static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b);
        LONG result; std::memcpy(&result, &bits, sizeof(result)); return result;
    };
    BOOL moved = FALSE;
    if (rect.right > area.right) {
        rect.left = SubtractEdges(SubtractEdges(area.right, nBorderSpace), width); moved = TRUE;
    }
    if (rect.bottom > area.bottom) {
        rect.top = SubtractEdges(SubtractEdges(area.bottom, nBorderSpace), height); moved = TRUE;
    }
    if (rect.left < area.left) { rect.left = add(area.left, nBorderSpace); moved = TRUE; }
    if (rect.top < area.top) { rect.top = add(area.top, nBorderSpace); moved = TRUE; }
    if (moved) ::SetWindowPos(hwnd, HWND_TOP, rect.left, rect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    return moved;
}

