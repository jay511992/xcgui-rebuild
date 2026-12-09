// Core initialization observations.
//
// Compiled twice: once against the rebuilt import library, once resolving the exports from the
// isolated original XCGUI.dll. Only observations that are safe in both processes are printed, so
// the two runs compare line by line. The original's XInitXCGUI path is deliberately NOT executed:
// the two runs compare line by line. The full init state machine - first/second init, registered
// classes, exit and re-init - runs in BOTH processes: the previous claim that the original's init
// blocks in this host was a measurement error (see docs/VERIFICATION-152.md).
#include <windows.h>
#include <psapi.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>

#include "xcgui_rebuild.h"

namespace {

int checks = 0;
int failures = 0;

void check(bool condition, const char* message) {
    ++checks;
    if (!condition) {
        ++failures;
        std::printf("FAIL %s\n", message);
    }
}

using init_fn = BOOL(WINAPI*)(BOOL);
using exit_fn = void(WINAPI*)();
using is_init_fn = BOOL(WINAPI*)();
using register_class_fn = BOOL(WINAPI*)(const wchar_t*);

init_fn p_init = nullptr;
exit_fn p_exit = nullptr;
is_init_fn p_is_init = nullptr;
register_class_fn p_register_class = nullptr;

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

bool class_registered(const wchar_t* name) {
    WNDCLASSEXW info{};
    info.cbSize = sizeof(info);
    return ::GetClassInfoExW(::GetModuleHandleW(nullptr), name, &info) != FALSE;
}

void* resolve_or_die(HMODULE module, const char* name) {
    void* address = reinterpret_cast<void*>(::GetProcAddress(module, name));
    if (address == nullptr) {
        std::fprintf(stderr, "missing original export %s\n", name);
        std::exit(2);
    }
    return address;
}

// Spawns this executable with one extra argument and reports its exit code (0xFFFFFFFF when the
// child could not be started or never finished).
void run_child(const wchar_t* mode, DWORD* exit_code) {
    wchar_t self_path[32768]{};
    if (!::GetModuleFileNameW(nullptr, self_path, 32768)) {
        return;
    }
    std::wstring command = L"\"" + std::wstring(self_path) + L"\" " + mode;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION child{};
    if (!::CreateProcessW(nullptr, &command[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                          &startup, &child)) {
        return;
    }
    const DWORD deadline = ::GetTickCount() + 30000;
    for (;;) {
        DWORD code = 0;
        if (::GetExitCodeProcess(child.hProcess, &code) && code != STILL_ACTIVE) {
            *exit_code = code;
            break;
        }
        if (::GetTickCount() > deadline) {
            break;
        }
        ::Sleep(20);
    }
    ::CloseHandle(child.hThread);
    ::CloseHandle(child.hProcess);
}

} // namespace
int wmain(int argc, wchar_t** argv) {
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
    p_is_init = reinterpret_cast<is_init_fn>(resolve_or_die(module, "XC_IsInit"));
    p_register_class =
        reinterpret_cast<register_class_fn>(resolve_or_die(module, "XC_RegisterWindowClassName"));
#else
    p_init = &::XInitXCGUI;
    p_exit = &::XExitXCGUI;
    p_is_init = &::XC_IsInit;
    p_register_class = &::XC_RegisterWindowClassName;
#endif

    // Child mode: a second XInitXCGUI must terminate the process (the original's level-2 debug
    // branch does exit(0)), so the re-entry observation cannot be made in-process.
    if (argc > 1 && std::wcscmp(argv[1], L"--reinit-child") == 0) {
        if (p_init(FALSE) != TRUE) {
            return 8;
        }
        p_init(FALSE);
        return 9;  // reaching here means the second call returned normally
    }
    if (argc > 1 && std::wcscmp(argv[1], L"--repeat-exit-child") == 0) {
        if (p_init(FALSE) != TRUE) {
            return 8;
        }
        p_exit();
        p_exit();
        return 9;  // reaching here means the repeated exit returned normally
    }
    // Shared observations: both processes must agree on these.
    const BOOL initial = p_is_init();
    std::printf("INIT|is-init-before|%d\n", initial ? 1 : 0);
    check(initial == FALSE, "the process starts uninitialised");

    const wchar_t* probe_class = L"XCGUI_probe_class";
    const BOOL first = p_register_class(probe_class);
    const BOOL second = p_register_class(probe_class);
    std::printf("INIT|register-class|%d,%d\n", first ? 1 : 0, second ? 1 : 0);
    check(first == TRUE, "a fresh window class registers");
    check(second == TRUE, "registering the same class again reports success");

    const BOOL null_class = p_register_class(nullptr);
    std::printf("INIT|register-null|%d\n", null_class ? 1 : 0);
    check(null_class == FALSE, "a NULL class name is rejected");

    std::printf("INIT|class-query|%d\n", class_registered(probe_class) ? 1 : 0);
    check(class_registered(probe_class), "the probe class is queryable through GetClassInfoExW");

    const BOOL first_init = p_init(FALSE);
    const BOOL init_state = p_is_init();
    const BOOL init_class = class_registered(L"XCGUI");
    std::printf("INIT|gdi-init|%d,%d,%d\n", first_init ? 1 : 0, init_state ? 1 : 0,
                init_class ? 1 : 0);
    check(first_init == TRUE, "the first XInitXCGUI call succeeds");
    check(init_state == TRUE, "XC_IsInit reports the initialised state");
    check(init_class, "init registered the XCGUI window class");

    // Rebuilt-only: the original's termination behaviour was measured with a scratch probe (exit
    // code 0 for both a second XInitXCGUI and a repeated XExitXCGUI). The child spawn is not run
    // from the oracle process because a ctest-launched grandchild of the original DLL hangs in
    // this host; nothing is printed here so the compared output stays identical.
#ifndef XCGUI_ORIGINAL_ORACLE
    DWORD reinit_exit = 0xFFFFFFFFu;
    run_child(L"--reinit-child", &reinit_exit);
    check(reinit_exit == 0, "a second XInitXCGUI terminates the process with code 0");
#endif

    p_exit();
    const BOOL after_exit = p_is_init();
    const BOOL class_after_exit = class_registered(L"XCGUI");
    std::printf("INIT|after-exit|%d,%d\n", after_exit ? 1 : 0, class_after_exit ? 1 : 0);
    check(after_exit == FALSE, "XExitXCGUI clears the initialised state");
    check(!class_after_exit, "XExitXCGUI unregisters the XCGUI class");

#ifndef XCGUI_ORIGINAL_ORACLE
    DWORD repeat_exit_code = 0xFFFFFFFFu;
    run_child(L"--repeat-exit-child", &repeat_exit_code);
    check(repeat_exit_code == 0, "a repeated XExitXCGUI terminates the process with code 0");
#endif
    const BOOL d2d_init = p_init(TRUE);
    const BOOL d2d_state = p_is_init();
    std::printf("INIT|d2d-init|%d,%d\n", d2d_init ? 1 : 0, d2d_state ? 1 : 0);
    check(d2d_init == TRUE, "XInitXCGUI(TRUE) succeeds");
    check(d2d_state == TRUE, "the D2D init path also sets the initialised state");
    p_exit();
    std::printf("INIT|d2d-exit|%d\n", p_is_init() ? 1 : 0);
    check(p_is_init() == FALSE, "the D2D cycle exits cleanly");

    // GDI+ must be usable again after a shutdown cycle.
    const BOOL third_init = p_init(FALSE);
    std::printf("INIT|third-init|%d\n", third_init ? 1 : 0);
    check(third_init == TRUE, "a third init after exit succeeds");
    p_exit();
    std::printf("INIT|third-exit|%d\n", p_is_init() ? 1 : 0);
    check(p_is_init() == FALSE, "the third cycle exits cleanly");

    std::printf("RESULT=%s checks=%d failures=%d\n", failures == 0 ? "PASS" : "FAIL", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
