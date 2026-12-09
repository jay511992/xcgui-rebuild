// Minimal plug-in DLL used to prove that XC_LoadDll runs the optional "LoadDll" entry point.
//
// The original XCGUI.dll does:
//     module = LoadLibraryW(name);
//     if (module) { auto fn = GetProcAddress(module, "LoadDll"); if (fn) fn(); }
//     return module;
// so the only externally observable effect of the callback is whatever the plug-in does. This
// fixture counts its own invocations and exposes the counter, which lets the test compare the
// original and the rebuilt loader on identical input.
#include <windows.h>

namespace {
volatile LONG g_load_dll_calls = 0;
} // namespace

extern "C" __declspec(dllexport) void LoadDll() {
    ::InterlockedIncrement(&g_load_dll_calls);
}

extern "C" __declspec(dllexport) LONG GetLoadDllCallCount() {
    return ::InterlockedCompareExchange(&g_load_dll_calls, 0, 0);
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    (void)instance;
    (void)reason;
    (void)reserved;
    return TRUE;
}
