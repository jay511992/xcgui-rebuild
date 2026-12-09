// Core initialization exports: XInitXCGUI / XExitXCGUI / XC_IsInit /
// XC_RegisterWindowClassName.
//
// Evidence (local decompiled artifacts):
//   XC_IsInit                  0x180022570  returns the global init flag (n2 != 0)
//   XInitXCGUI                 0x180022460  forwards to sub_180021900(bD2D)
//   XExitXCGUI                 0x180022560  thunk to XExitXCGUI_0
//   XC_RegisterWindowClassName 0x180018CD0  GetClassInfoExW hit -> 1, else RegisterClassExW
//                                          (CS_DBLCLKS, cbSize 80, library WndProc) and push the
//                                          name into a global vector; failure -> 0
//   sub_180021900              CoInitialize + HeapSetInformation + hInstance + register the
//                              "XCGUI" class (retry "XCGUI:%d" up to 100 times) + two clipboard
//                              formats + Shcore!GetDpiForMonitor + optional D3D11 probe and
//                              d2d1/DWrite/WIC factories + GdiplusStartup + backend selection;
//                              second call logs and returns 0
//   XExitXCGUI_0               closes the internal window, stops animations, tears the backend
//                              down, GdiplusShutdown, CoUninitialize, UnregisterClassW for every
//                              tracked name, clears the flag and calls the optional exit callback
//
// This build has no window or control model yet, so the internal top-level window, the animation
// list and the optional exit callback do not exist. Everything that is observable in this build -
// the init state machine, the registered window classes, the clipboard formats, the GDI+ token and
// the D2D/WIC/DWrite factories - is implemented for real. docs/VERIFICATION-142.md records the
// remaining gaps explicitly.
// xcgui_rebuild.h is deliberately not included here: its `struct POINTF` (the official header
// tells users to comment that definition out when it clashes) collides with the `POINTF` that
// ocidl.h declares for the COM headers this file needs. None of the exports below uses an XCGUI
// type - they only need BOOL/wchar_t from windows.h - so the clash is avoided rather than patched.
#include <windows.h>
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_undocumented.h"
#include "window_core.h"
#include "images/natural_renderer.h"
#include "resource_file.h"
#include "font_runtime.h"

#include <d2d1.h>
#include <d3d11.h>
#include <dwrite.h>
#include <gdiplus.h>
#include <wincodec.h>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace {

std::mutex g_init_mutex;
bool g_initializing = false;
bool g_initialized = false;
HINSTANCE g_instance = nullptr;
std::vector<std::wstring> g_window_classes;

bool g_gdiplus_started = false;

HMODULE g_shcore = nullptr;
HMODULE g_d2d1 = nullptr;
HMODULE g_dwrite = nullptr;
ID2D1Factory* g_d2d_factory = nullptr;
IWICImagingFactory* g_wic_factory = nullptr;
IDWriteFactory* g_dwrite_factory = nullptr;
bool g_d2d_backend = false;

LRESULT CALLBACK XCGUIWindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (xcgui::HandleDeferredWidgetDestroyMessage(message, wparam)) return 0;
    if (xcgui::HandleDeferredWindowDestroyMessage(window, message)) return 0;
    LRESULT element_result = 0;
    if (xcgui::ui::DispatchWindow(window, message, wparam, lparam, element_result)) return element_result;
    // Original WndProc RVA0x220f0 returns WVR_REDRAW without DefWindowProc's
    // client inset. In particular, minimized borderless windows retain their
    // native minimized rectangle as client size instead of 0x0.
    if (message == WM_NCCALCSIZE && xcgui::UsesBorderlessWindowClient(window)) {
        return WVR_REDRAW;
    }
    if (message == WM_GETMINMAXINFO &&
        xcgui::ApplyWindowMinMax(window, reinterpret_cast<MINMAXINFO*>(lparam))) {
        return 0;
    }
    if (message == WM_SETCURSOR && xcgui::ApplyWindowCursor(window)) return 0;
    if (message == WM_NCDESTROY) xcgui::ReleaseNativeWindow(window);
    return ::DefWindowProcW(window, message, wparam, lparam);
}

// Shared by XC_RegisterWindowClassName and the init path. It must not lock: XInitXCGUI already
// owns the non-recursive g_init_mutex for the whole call, and the original has no re-entrancy
// guard either.
bool RegisterClassLocked(const wchar_t* name) {
    const HINSTANCE instance = g_instance != nullptr ? g_instance : ::GetModuleHandleW(nullptr);
    WNDCLASSEXW existing{};
    existing.cbSize = sizeof(existing);
    if (::GetClassInfoExW(instance, name, &existing)) {
        return true;
    }
    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.style = CS_DBLCLKS;
    window_class.lpfnWndProc = XCGUIWindowProc;
    window_class.hInstance = instance;
    window_class.lpszClassName = name;
    if (!::RegisterClassExW(&window_class)) {
        return false;
    }
    g_window_classes.emplace_back(name);
    return true;
}

// Releases the Direct2D/WIC/DWrite objects and modules. The backend flag is deliberately NOT
// touched here: the original writes it only from XInitXCGUI (sub_180028CA0), and the measured
// original behaviour after XExitXCGUI is `XC_IsEnableD2D() == 1` with all factories released.
void ReleaseBackend() {
    xcgui::images::ReleaseNaturalRenderer();
    if (g_dwrite_factory != nullptr) {
        g_dwrite_factory->Release();
        g_dwrite_factory = nullptr;
    }
    if (g_wic_factory != nullptr) {
        g_wic_factory->Release();
        g_wic_factory = nullptr;
    }
    if (g_d2d_factory != nullptr) {
        g_d2d_factory->Release();
        g_d2d_factory = nullptr;
    }
    if (g_dwrite != nullptr) {
        ::FreeLibrary(g_dwrite);
        g_dwrite = nullptr;
    }
    if (g_d2d1 != nullptr) {
        ::FreeLibrary(g_d2d1);
        g_d2d1 = nullptr;
    }
}

// Mirrors the bD2D branch of the original: probe a hardware D3D11 device, then resolve the
// Direct2D/DirectWrite entry points and create the D2D, WIC and DWrite factories. Any failure
// releases everything and leaves the GDI+ backend selected.
bool InitializeDirect2D() {
    if (HMODULE d3d11 = ::LoadLibraryW(L"d3d11.dll")) {
        using create_device_fn = HRESULT(WINAPI*)(IUnknown*, D3D_DRIVER_TYPE, HMODULE, UINT,
                                                  const D3D_FEATURE_LEVEL*, UINT, UINT,
                                                  ID3D11Device**, D3D_FEATURE_LEVEL*, void*);
        auto create_device = reinterpret_cast<create_device_fn>(
            ::GetProcAddress(d3d11, "D3D11CreateDevice"));
        if (create_device != nullptr) {
            // The original passes six descending feature levels (11.1 .. 9.1), flags 0x20
            // (BGRA_SUPPORT) and SDK version 7; only the HRESULT and the device are used.
            const D3D_FEATURE_LEVEL levels[6] = {
                D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1,
                D3D_FEATURE_LEVEL_10_0, D3D_FEATURE_LEVEL_9_2, D3D_FEATURE_LEVEL_9_1};
            ID3D11Device* device = nullptr;
            D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
            const HRESULT status = create_device(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0x20u,
                                                 levels, 6, 7, &device, &level, nullptr);
            if (device != nullptr) {
                device->Release();
            }
            if (FAILED(status)) {
                ::FreeLibrary(d3d11);
                return false;
            }
        }
        ::FreeLibrary(d3d11);
    }

    g_d2d1 = ::LoadLibraryW(L"d2d1.dll");
    g_dwrite = ::LoadLibraryW(L"DWrite.dll");
    if (g_d2d1 == nullptr || g_dwrite == nullptr) {
        ReleaseBackend();
        return false;
    }
    using d2d_create_fn = HRESULT(WINAPI*)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*,
                                           void**);
    using dwrite_create_fn = HRESULT(WINAPI*)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);
    auto d2d_create = reinterpret_cast<d2d_create_fn>(::GetProcAddress(g_d2d1, "D2D1CreateFactory"));
    auto dwrite_create =
        reinterpret_cast<dwrite_create_fn>(::GetProcAddress(g_dwrite, "DWriteCreateFactory"));
    if (d2d_create == nullptr || dwrite_create == nullptr ||
        ::GetProcAddress(g_d2d1, "D2D1MakeRotateMatrix") == nullptr) {
        ReleaseBackend();
        return false;
    }
    D2D1_FACTORY_OPTIONS options{};
    if (FAILED(d2d_create(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), &options,
                          reinterpret_cast<void**>(&g_d2d_factory)))) {
        ReleaseBackend();
        return false;
    }
    // CLSID_WICImagingFactory is the class id; IID_IWICImagingFactory is a different GUID. Using
    // the interface IID here returns REGDB_E_CLASSNOTREG (measured) and silently disables D2D.
    if (FAILED(::CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                  __uuidof(IWICImagingFactory),
                                  reinterpret_cast<void**>(&g_wic_factory)))) {
        ReleaseBackend();
        return false;
    }
    if (FAILED(dwrite_create(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                             reinterpret_cast<IUnknown**>(&g_dwrite_factory)))) {
        ReleaseBackend();
        return false;
    }
    return true;
}

} // namespace

extern "C" BOOL WINAPI XC_RegisterWindowClassName(const wchar_t* name) {
    if (name == nullptr) {
        return FALSE;
    }
    const std::lock_guard<std::mutex> lock(g_init_mutex);
    return RegisterClassLocked(name) ? TRUE : FALSE;
}

extern "C" BOOL WINAPI XInitXCGUI(BOOL bD2D) {
    const std::lock_guard<std::mutex> lock(g_init_mutex);
    if (g_initializing || g_initialized) {
        // The original calls XC_DebugPrintf(2, ...) and then returns 0, but the level-2 branch of
        // that helper terminates the process with code 0 under the default flags (measured: a
        // second XInitXCGUI kills the caller). XDebug_Print carries the same level-2 behaviour, so
        // this path is faithfully non-returning; the `return` below only guards static analysis.
        XDebug_Print(2, "XInitXCGUI: XCGUI is already initialized");
        return FALSE;
    }
    // The original sets its flag before doing any work, so a re-entrant call returns 0 even when
    // the first attempt later fails. That ordering is preserved.
    g_initializing = true;
    ::CoInitialize(nullptr);
    ::HeapSetInformation(nullptr, ::HeapEnableTerminationOnCorruption, nullptr, 0);
    g_instance = ::GetModuleHandleW(nullptr);
    xcgui::resource_file::AppendInitialDirectories();

    bool registered = false;
    std::wstring class_name = L"XCGUI";
    for (int attempt = 0; attempt < 100 && !registered; ++attempt) {
        if (attempt > 0) {
            class_name = L"XCGUI:" + std::to_wstring(attempt);
        }
        registered = RegisterClassLocked(class_name.c_str());
    }
    if (!registered) {
        g_initializing = false;
        ::CoUninitialize();
        return FALSE;
    }

    ::RegisterClipboardFormatW(L"HTML Format");
    ::RegisterClipboardFormatW(L"XCGUI_RichEdit_Format");
    g_shcore = ::LoadLibraryW(L"Shcore.dll");

    bool d2d_ready = false;
    if (bD2D) {
        d2d_ready = InitializeDirect2D();
    }
    // The original starts GDI+ only on the non-D2D path (bD2D == FALSE or any Direct2D step
    // failed and released the factories), so a working Direct2D backend leaves GDI+ unstarted.
    if (!d2d_ready) {
        // Separate startup/hook pairs on the same UI thread can start a GDI+
        // worker when the first is unhooked, even with background suppression.
        // Share the font runtime so its final shutdown never waits for that
        // worker under the DLL loader lock.
        g_gdiplus_started = xcgui::fonts::StartCoreRuntime();
    }
    g_d2d_backend = d2d_ready;
    g_initializing = false;
    g_initialized = true;
    return TRUE;
}

extern "C" void WINAPI XExitXCGUI() {
    const std::lock_guard<std::mutex> lock(g_init_mutex);
    if (!g_initialized) {
        // The original reports this through XC_DebugPrintf(2, ...) and the level-2 branch exits the
        // process under the default flags (measured: a repeated XExitXCGUI kills the caller), so
        // this path never returns either.
        XDebug_Print(2, "XExitXCGUI: XCGUI is not initialized");
        return;
    }
    ReleaseBackend();
    if (g_gdiplus_started) {
        xcgui::fonts::ReleaseCoreRuntime();
        g_gdiplus_started = false;
    }
    ::CoUninitialize();
    for (const std::wstring& name : g_window_classes) {
        ::UnregisterClassW(name.c_str(), g_instance);
    }
    g_window_classes.clear();
    if (g_shcore != nullptr) {
        ::FreeLibrary(g_shcore);
        g_shcore = nullptr;
    }
    g_instance = nullptr;
    g_initialized = false;
}

extern "C" BOOL WINAPI XC_IsInit() {
    const std::lock_guard<std::mutex> lock(g_init_mutex);
    return g_initialized ? TRUE : FALSE;
}

// Backend accessors. The original returns the raw globals written by sub_180021900
// (qword_18033A378 / ppv / qword_18033A380) and the backend flag stored in the global state at
// +704 (written by sub_180028CA0). The official declarations type the factories as `vint`
// (__int64), so the pointer value is passed through unchanged. Neither takes a lock in the
// original either, so a caller that reads during XExitXCGUI sees the same torn state.
extern "C" intptr_t WINAPI XC_GetD2dFactory() {
    return reinterpret_cast<intptr_t>(g_d2d_factory);
}

extern "C" intptr_t WINAPI XC_GetWicFactory() {
    return reinterpret_cast<intptr_t>(g_wic_factory);
}

extern "C" intptr_t WINAPI XC_GetDWriteFactory() {
    return reinterpret_cast<intptr_t>(g_dwrite_factory);
}

extern "C" BOOL WINAPI XC_IsEnableD2D() {
    return g_d2d_backend ? TRUE : FALSE;
}

namespace xcgui {
bool CoreD2DBackendActive() { return g_d2d_backend; }
} // namespace xcgui
