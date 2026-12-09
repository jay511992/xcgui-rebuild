// Win32 module loading and path helpers.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include "xcgui_undocumented.h"

#include <shlwapi.h>
#include <cwchar>

namespace {
// Callers must not free either static result. Copy the combined path if it
// must survive another call.
wchar_t g_empty_path[1] = {L'\0'};
wchar_t g_combined_path[MAX_PATH] = {L'\0'};
} // namespace

extern "C" HMODULE WINAPI XC_LoadLibrary(const wchar_t* lpFileName) {
    return LoadLibraryW(lpFileName);
}

extern "C" FARPROC WINAPI XC_GetProcAddress(HMODULE hModule, const char* lpProcName) {
    return GetProcAddress(hModule, lpProcName);
}

extern "C" BOOL WINAPI XC_FreeLibrary(HMODULE hModule) {
    return FreeLibrary(hModule);
}

extern "C" const wchar_t* WINAPI XC_MakeFullPath(const wchar_t* pszDir, const wchar_t* pszFile) {
    if (!pszFile || !*pszFile) {
        return g_empty_path;
    }
    // A drive-qualified name is already absolute and is returned as-is.
    if (pszFile[1] == L':') {
        return pszFile;
    }
    if (!PathCombineW(g_combined_path, pszDir, pszFile)) {
        return g_empty_path;
    }
    return g_combined_path;
}

// Run the optional plug-in initializer before returning. The caller owns the
// module handle and must release it.
extern "C" HMODULE WINAPI XC_LoadDll(const wchar_t* pDllFileName) {
    HMODULE module = LoadLibraryW(pDllFileName);
    if (module == nullptr) {
        return nullptr;
    }
    if (auto load_dll = reinterpret_cast<void (*)()>(GetProcAddress(module, "LoadDll"))) {
        load_dll();
    }
    return module;
}
