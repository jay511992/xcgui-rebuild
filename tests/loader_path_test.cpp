// Behaviour observations for XC_LoadLibrary / XC_GetProcAddress / XC_FreeLibrary /
// XC_MakeFullPath. Compiled twice: once against the isolated original XCGUI.dll
// (XCGUI_ORIGINAL_ORACLE) and once against the rebuilt import library. Every
// observation is printed so the two runs can be compared line by line.
#include <windows.h>
#include <psapi.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>

#include "xcgui_rebuild.h"
#include "xcgui_undocumented.h"

static int checks = 0, failures = 0;
static void check(bool condition, const char* message) {
    ++checks;
    if (!condition) { ++failures; std::fprintf(stderr, "FAIL %s\n", message); }
}

static bool absent(const wchar_t* name) {
    if (GetModuleHandleW(name)) { return false; }
    HMODULE modules[1024]{}; DWORD needed = 0;
    if (!EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &needed) || needed > sizeof(modules)) { return false; }
    for (std::size_t i = 0; i < needed / sizeof(HMODULE); ++i) {
        wchar_t path[32768]{};
        if (!GetModuleFileNameW(modules[i], path, 32768)) { return false; }
        const wchar_t* base = std::wcsrchr(path, L'\\');
        if (_wcsicmp(base ? base + 1 : path, name) == 0) { return false; }
    }
    return true;
}

using load_fn = HMODULE(WINAPI*)(const wchar_t*);
using proc_fn = FARPROC(WINAPI*)(HMODULE, const char*);
using free_fn = BOOL(WINAPI*)(HMODULE);
using path_fn = const wchar_t*(WINAPI*)(const wchar_t*, const wchar_t*);

static load_fn p_load;
static proc_fn p_proc;
static free_fn p_free;
static path_fn p_path;

// Prints one path observation and returns the reported string.
static const wchar_t* observe(const char* label, const wchar_t* dir, const wchar_t* file) {
    const wchar_t* result = p_path(dir, file);
    const bool is_input = (result == file) && file != nullptr;
    const bool is_empty = result != nullptr && *result == L'\0';
    std::printf("PATH|%s|%ls|same_as_input=%d|empty=%d\n", label,
                result ? result : L"<null>", is_input ? 1 : 0, is_empty ? 1 : 0);
    return result;
}

int wmain() {
#ifdef XCGUI_ORIGINAL_ORACLE
    if (!absent(L"XCGUI_rebuilt.dll")) { return 3; }
    HMODULE module = LoadLibraryW(L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll");
    if (!module) { return 4; }
    auto resolve = [&](const char* name) -> void* {
        void* address = reinterpret_cast<void*>(GetProcAddress(module, name));
        if (!address) { std::fprintf(stderr, "missing original export %s\n", name); std::exit(2); }
        return address;
    };
    p_load = reinterpret_cast<load_fn>(resolve("XC_LoadLibrary"));
    p_proc = reinterpret_cast<proc_fn>(resolve("XC_GetProcAddress"));
    p_free = reinterpret_cast<free_fn>(resolve("XC_FreeLibrary"));
    p_path = reinterpret_cast<path_fn>(resolve("XC_MakeFullPath"));
#else
    if (!absent(L"XCGUI.dll")) { return 3; }
    HMODULE module = LoadLibraryW(L"XCGUI_rebuilt.dll");
    if (!module) { return 3; }
    // Address-of a dllimport symbol resolves through the generated import library.
    p_load = &XC_LoadLibrary;
    p_proc = &XC_GetProcAddress;
    p_free = &XC_FreeLibrary;
    p_path = &XC_MakeFullPath;
#endif

    // --- library loading: success, missing module, null name ---
    SetLastError(0xDEADBEEF);
    HMODULE kernel = p_load(L"kernel32.dll");
    std::printf("LIB|kernel32|ok=%d|error=%lu\n", kernel != nullptr, GetLastError());
    check(kernel != nullptr, "XC_LoadLibrary loads kernel32");

    SetLastError(0xDEADBEEF);
    HMODULE missing = p_load(L"xcgui_no_such_module_12345.dll");
    const DWORD missingError = GetLastError();
    std::printf("LIB|missing|ok=%d|error=%lu\n", missing != nullptr, missingError);
    check(missing == nullptr && missingError != 0, "XC_LoadLibrary reports a missing module");

    SetLastError(0xDEADBEEF);
    HMODULE nullLoad = p_load(nullptr);
    std::printf("LIB|null|ok=%d|error=%lu\n", nullLoad != nullptr, GetLastError());
    check(nullLoad == nullptr, "XC_LoadLibrary rejects NULL");

    // --- procedure lookup: success, missing name, invalid module ---
    FARPROC known = p_proc(kernel, "GetCurrentProcessId");
    std::printf("PROC|known|ok=%d\n", known != nullptr);
    check(known != nullptr, "XC_GetProcAddress finds a known export");

    SetLastError(0xDEADBEEF);
    FARPROC unknown = p_proc(kernel, "XcguiNoSuchProcedure12345");
    std::printf("PROC|unknown|ok=%d|error=%lu\n", unknown != nullptr, GetLastError());
    check(unknown == nullptr, "XC_GetProcAddress reports a missing export");

    SetLastError(0xDEADBEEF);
    FARPROC badModule = p_proc(nullptr, "GetCurrentProcessId");
    std::printf("PROC|null_module|ok=%d|error=%lu\n", badModule != nullptr, GetLastError());
    check(badModule == nullptr, "XC_GetProcAddress rejects NULL module");

    // --- release: real handle, then double free, then NULL ---
    const BOOL released = p_free(kernel);
    std::printf("FREE|kernel|ok=%d\n", released);
    check(released != FALSE, "XC_FreeLibrary releases a real handle");

    SetLastError(0xDEADBEEF);
    const BOOL doubleFree = p_free(kernel);
    std::printf("FREE|double|ok=%d|error=%lu\n", doubleFree, GetLastError());
    // kernel32 stays resident in the process, so a second release may still report
    // success; that value is environment dependent and is only observed, not asserted.

    // A handle this process never received must be rejected.
    SetLastError(0xDEADBEEF);
    const BOOL bogusFree = p_free(reinterpret_cast<HMODULE>(static_cast<uintptr_t>(0x1234)));
    std::printf("FREE|bogus|ok=%d|error=%lu\n", bogusFree, GetLastError());
    check(bogusFree == FALSE, "XC_FreeLibrary rejects a handle it never returned");
    const BOOL nullFree = p_free(nullptr);
    std::printf("FREE|null|ok=%d|error=%lu\n", nullFree, GetLastError());
    check(nullFree == FALSE, "XC_FreeLibrary rejects NULL");

    // --- path combining ---
    observe("relative", L"C:\\base", L"sub\\file.txt");
    observe("parent", L"C:\\base\\", L"..\\x.txt");
    observe("rooted", L"C:\\base", L"\\rooted.txt");
    observe("absolute", L"C:\\base", L"D:\\other\\y.txt");
    observe("drive_relative", L"C:\\base", L"C:z.txt");
    observe("empty_file", L"C:\\base", L"");
    observe("null_file", L"C:\\base", nullptr);
    observe("null_dir", nullptr, L"rel.txt");
    observe("empty_dir", L"", L"a.txt");
    observe("trailing", L"C:\\base", L"a.txt");

    // The combined result lives in one static buffer: a later call invalidates it.
    const wchar_t* first = p_path(L"C:\\base", L"first.txt");
    wchar_t snapshot[64]{};
    if (first) { ::wcsncpy_s(snapshot, 64, first, 63); }
    const wchar_t* second = p_path(L"C:\\base", L"second.txt");
    const bool aliases = first == second;
    const bool overwritten = first != nullptr && second != nullptr && std::wcscmp(first, snapshot) != 0;
    std::printf("ALIAS|same_buffer=%d|overwritten=%d|second=%ls\n",
                aliases ? 1 : 0, overwritten ? 1 : 0, second ? second : L"<null>");
    check(aliases && overwritten, "XC_MakeFullPath reuses one static result buffer");

    // NULL/empty file argument yields a stable empty string that stays empty.
    const wchar_t* empty1 = p_path(L"C:\\base", nullptr);
    const wchar_t* empty2 = p_path(L"C:\\base", L"");
    std::printf("EMPTY|same_buffer=%d|len=%zu\n", empty1 == empty2 ? 1 : 0,
                empty1 ? std::wcslen(empty1) : 0);
    check(empty1 != nullptr && *empty1 == L'\0' && empty1 == empty2,
          "XC_MakeFullPath returns one stable empty string");

#ifdef XCGUI_ORIGINAL_ORACLE
    FreeLibrary(module);
    if (!absent(L"XCGUI_rebuilt.dll")) { return 6; }
#else
    FreeLibrary(module);
    if (!absent(L"XCGUI.dll")) { return 6; }
    if (GetModuleHandleW(L"XCGUI_rebuilt.dll") != module) { return 6; }
#endif
    std::printf("RESULT=%s checks=%d failures=%d\n", failures == 0 ? "PASS" : "FAIL", checks, failures);
    return failures == 0 ? 0 : 1;
}
