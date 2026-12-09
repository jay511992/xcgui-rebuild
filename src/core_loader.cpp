// Independent implementations of XCGUI loader / path helper exports.
//
// Evidence:
//   XC_LoadLibrary      va 0x18001a6d0  decompiled/0001/000000018001a6d0.cpp (thunk -> LoadLibraryW)
//   XC_GetProcAddress   va 0x18001a6e0  decompiled/0001/000000018001a6e0.cpp (thunk -> GetProcAddress)
//   XC_FreeLibrary      va 0x18001a6f0  decompiled/0001/000000018001a6f0.cpp (thunk -> FreeLibrary)
//   XC_MakeFullPath     va 0x180038770  decompiled/0003/0000000180038770.cpp (PathCombineW into a
//                                       function-local static buffer, static empty string on failure)
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include "xcgui_undocumented.h"

#include <shlwapi.h>
#include <cwchar>

namespace {
// The original keeps one static "empty" string and one static combined-path
// buffer; both are returned to the caller without copying, so callers must not
// free them and later calls invalidate the contents.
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

// XC_LoadDll: LoadLibraryW + optional "LoadDll" plug-in entry point, exactly as the original
// (decompiled/0001/000000018001a700.cpp). The loaded module is *not* tracked or freed here; the
// caller owns the handle and the plug-in callback runs before this function returns.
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
