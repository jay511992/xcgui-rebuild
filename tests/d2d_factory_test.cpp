// Observations for the Direct2D backend queries and the plug-in DLL loader.
//
//   XC_GetD2dFactory   0x180021420  returns the ID2D1Factory created by XInitXCGUI
//   XC_GetWicFactory   0x180021430  returns the IWICImagingFactory created by XInitXCGUI
//   XC_GetDWriteFactory 0x180021440 returns the IDWriteFactory created by XInitXCGUI
//   XC_IsEnableD2D     0x180019640  returns the backend flag (global state +704, set by init)
//   XC_LoadDll         0x18001a700  LoadLibraryW + optional plug-in "LoadDll" entry point
//
// Compiled twice: once against the rebuilt import library, once resolving the same exports from
// the hash-gated original XCGUI.dll. Every observation - the pre-init factory state, the whole
// plug-in loader matrix and the post-init/post-exit backend state - is printed by both processes
// so they compare line by line.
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

using load_dll_fn = HMODULE(WINAPI*)(const wchar_t*);
using factory_fn = vint (*)();
using enable_fn = BOOL(WINAPI*)();
using init_fn = BOOL(WINAPI*)(BOOL);
using exit_fn = void(WINAPI*)();
using count_fn = LONG(WINAPI*)();

load_dll_fn p_load_dll = nullptr;
factory_fn p_d2d = nullptr;
factory_fn p_wic = nullptr;
factory_fn p_dwrite = nullptr;
enable_fn p_enable = nullptr;
init_fn p_init = nullptr;
exit_fn p_exit = nullptr;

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

LONG fixture_calls(HMODULE fixture) {
    auto query = reinterpret_cast<count_fn>(
        reinterpret_cast<void*>(::GetProcAddress(fixture, "GetLoadDllCallCount")));
    if (query == nullptr) {
        std::fprintf(stderr, "the fixture does not export GetLoadDllCallCount\n");
        std::exit(5);
    }
    return query();
}

// The official declarations type the factories as `vint` (__int64), so a factory is compared
// against 0 rather than nullptr.
int non_null(vint value) {
    return value != 0 ? 1 : 0;
}

} // namespace

int wmain() {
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
    p_load_dll = reinterpret_cast<load_dll_fn>(resolve_or_die(module, "XC_LoadDll"));
    p_d2d = reinterpret_cast<factory_fn>(resolve_or_die(module, "XC_GetD2dFactory"));
    p_wic = reinterpret_cast<factory_fn>(resolve_or_die(module, "XC_GetWicFactory"));
    p_dwrite = reinterpret_cast<factory_fn>(resolve_or_die(module, "XC_GetDWriteFactory"));
    p_enable = reinterpret_cast<enable_fn>(resolve_or_die(module, "XC_IsEnableD2D"));
    p_init = reinterpret_cast<init_fn>(resolve_or_die(module, "XInitXCGUI"));
    p_exit = reinterpret_cast<exit_fn>(resolve_or_die(module, "XExitXCGUI"));
#else
    p_load_dll = &::XC_LoadDll;
    p_d2d = &::XC_GetD2dFactory;
    p_wic = &::XC_GetWicFactory;
    p_dwrite = &::XC_GetDWriteFactory;
    p_enable = &::XC_IsEnableD2D;
    p_init = &::XInitXCGUI;
    p_exit = &::XExitXCGUI;
#endif

    // --- shared: the factory globals and the backend flag before any initialisation ---
    const int d2d_before = non_null(p_d2d());
    const int wic_before = non_null(p_wic());
    const int dwrite_before = non_null(p_dwrite());
    const int enable_before = p_enable() != FALSE ? 1 : 0;
    std::printf("FACTORY|d2d-before|%d\n", d2d_before);
    std::printf("FACTORY|wic-before|%d\n", wic_before);
    std::printf("FACTORY|dwrite-before|%d\n", dwrite_before);
    std::printf("FACTORY|is-enable-d2d-before|%d\n", enable_before);
    check(d2d_before == 0, "the Direct2D factory starts NULL");
    check(wic_before == 0, "the WIC factory starts NULL");
    check(dwrite_before == 0, "the DirectWrite factory starts NULL");
    check(enable_before == 0, "the Direct2D backend flag starts clear");

    // --- shared: plug-in loading through XC_LoadDll ---
    const wchar_t* fixture_name = L"xcgui_load_dll_fixture.dll";
    HMODULE fixture = ::LoadLibraryW(fixture_name);
    if (fixture == nullptr) {
        std::printf("FAIL the loader fixture could not be loaded\n");
        return 5;
    }
    const LONG before_calls = fixture_calls(fixture);
    std::printf("LOADDLL|fixture-calls-before|%ld\n", before_calls);
    check(before_calls == 0, "the fixture starts with no LoadDll calls");

    const HMODULE first = p_load_dll(fixture_name);
    const LONG after_first = fixture_calls(fixture);
    std::printf("LOADDLL|fixture|ok=%d|calls=%ld\n", first != nullptr ? 1 : 0, after_first);
    check(first != nullptr, "XC_LoadDll returns the loaded module");
    check(after_first == 1, "XC_LoadDll invoked the plug-in LoadDll entry point once");

    const HMODULE second = p_load_dll(fixture_name);
    const LONG after_second = fixture_calls(fixture);
    std::printf("LOADDLL|fixture-again|ok=%d|calls=%ld\n", second != nullptr ? 1 : 0, after_second);
    check(second == first, "loading the same module twice returns the same handle");
    check(after_second == 2, "every XC_LoadDll call runs the plug-in entry point");

    SetLastError(0xDEADBEEF);
    const HMODULE missing = p_load_dll(L"xcgui_no_such_plugin_146.dll");
    std::printf("LOADDLL|missing|ok=%d|error_nonzero=%d\n", missing != nullptr ? 1 : 0,
                GetLastError() != 0 ? 1 : 0);
    check(missing == nullptr, "XC_LoadDll returns NULL for a missing module");

    SetLastError(0xDEADBEEF);
    const HMODULE null_name = p_load_dll(nullptr);
    std::printf("LOADDLL|null|ok=%d|error=%lu\n", null_name != nullptr ? 1 : 0, GetLastError());
    check(null_name == nullptr, "XC_LoadDll rejects NULL");

    const HMODULE plain = p_load_dll(L"version.dll");
    const LONG after_plain = fixture_calls(fixture);
    std::printf("LOADDLL|no-entry-point|ok=%d|fixture_calls=%ld\n", plain != nullptr ? 1 : 0,
                after_plain);
    check(plain != nullptr, "a module without a LoadDll export still loads");
    check(after_plain == after_second, "no plug-in callback runs for a module without the export");

    ::FreeLibrary(fixture);

    // Both processes run the same init cycles; every observation is printed and compared.
    const BOOL gdi_init = p_init(FALSE);
    const int gdi_flag = p_enable() != FALSE ? 1 : 0;
    const int gdi_d2d = non_null(p_d2d());
    std::printf("FACTORY|gdi-init|ok=%d|flag=%d|d2d=%d\n", gdi_init != FALSE ? 1 : 0, gdi_flag,
                gdi_d2d);
    check(gdi_init == TRUE, "XInitXCGUI(FALSE) succeeds");
    check(gdi_flag == 0, "the GDI+ path leaves the Direct2D backend flag clear");
    check(p_d2d() == 0 && p_wic() == 0 && p_dwrite() == 0,
          "the GDI+ path creates no Direct2D/WIC/DWrite factory");
    p_exit();
    const int gdi_exit_flag = p_enable() != FALSE ? 1 : 0;
    std::printf("FACTORY|after-gdi-exit|d2d=%d|wic=%d|dwrite=%d|flag=%d\n", non_null(p_d2d()),
                non_null(p_wic()), non_null(p_dwrite()), gdi_exit_flag);
    check(p_d2d() == 0 && p_wic() == 0 && p_dwrite() == 0,
          "the factories stay NULL after the GDI+ cycle");
    check(gdi_exit_flag == gdi_flag, "exit does not change the backend flag");

    // The D2D path creates all three factories and sets the flag on this host (measured on both
    // sides); a failure would release everything and leave the flag clear instead.
    const BOOL d2d_init = p_init(TRUE);
    const int d2d_flag = p_enable() != FALSE ? 1 : 0;
    const int d2d_factory = non_null(p_d2d());
    const int wic_factory = non_null(p_wic());
    const int dwrite_factory = non_null(p_dwrite());
    std::printf("FACTORY|d2d-init|ok=%d|flag=%d|d2d=%d|wic=%d|dwrite=%d\n",
                d2d_init != FALSE ? 1 : 0, d2d_flag, d2d_factory, wic_factory, dwrite_factory);
    check(d2d_init == TRUE, "XInitXCGUI(TRUE) succeeds");
    check(d2d_factory == d2d_flag && wic_factory == d2d_flag && dwrite_factory == d2d_flag,
          "the Direct2D backend flag always matches the created factories");
    p_exit();
    const int d2d_exit_flag = p_enable() != FALSE ? 1 : 0;
    std::printf("FACTORY|after-d2d-exit|d2d=%d|wic=%d|dwrite=%d|flag=%d\n", non_null(p_d2d()),
                non_null(p_wic()), non_null(p_dwrite()), d2d_exit_flag);
    check(p_d2d() == 0 && p_wic() == 0 && p_dwrite() == 0,
          "XExitXCGUI releases every factory");
    check(d2d_exit_flag == d2d_flag, "exit keeps the backend flag the init set");

    std::printf("RESULT=%s checks=%d failures=%d\n", failures == 0 ? "PASS" : "FAIL", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
