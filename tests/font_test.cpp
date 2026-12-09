// Behaviour observations for the rebuilt font exports.
//
// Compiled twice: once against the isolated original XCGUI.dll (after XInitXCGUI),
// once against the rebuilt import library.
//
// Absolute handles and absolute live counts are deliberately NOT compared: the
// original needs XInitXCGUI first and therefore starts at handle 6 with five
// subsystem objects present, while this build has no such prerequisite. Only
// object type/base type, ref counts, font fields, LOGFONTW fields and count
// *deltas* are printed, which is the part the SDK actually promises.
#include <windows.h>
#include <psapi.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>

#include "xcgui_rebuild.h"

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

using create_fn = HFONTX(WINAPI*)(int);
using createex_fn = HFONTX(WINAPI*)(const wchar_t*, int, int);
using fromlf_fn = HFONTX(WINAPI*)(LOGFONTW*);
using fromhf_fn = HFONTX(WINAPI*)(HFONT);
using void_fn = void(WINAPI*)(HFONTX);
using ref_fn = int(WINAPI*)(HFONTX);
using auto_fn = void(WINAPI*)(HFONTX, BOOL);
using setul_fn = void(WINAPI*)(HFONTX, BOOL, BOOL);
using getul_fn = void(WINAPI*)(HFONTX, BOOL*, BOOL*);
using info_fn = void(WINAPI*)(HFONTX, font_info_*);
using logf_fn = BOOL(WINAPI*)(HFONTX, HDC, LOGFONTW*);
using type_fn = XC_OBJECT_TYPE(WINAPI*)(HXCGUI);
using count_fn = int(WINAPI*)();
using init_fn = BOOL(WINAPI*)(BOOL);

static create_fn p_create;
static createex_fn p_createex;
static fromlf_fn p_fromlf;
static fromhf_fn p_fromhf;
static void_fn p_destroy, p_addref, p_release;
static ref_fn p_ref;
static auto_fn p_auto;
static setul_fn p_setul;
static getul_fn p_getul;
static info_fn p_info;
static logf_fn p_logf;
static type_fn p_type, p_base;
static count_fn p_count;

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
    p_create = reinterpret_cast<create_fn>(resolve("XFont_Create"));
    p_createex = reinterpret_cast<createex_fn>(resolve("XFont_CreateEx"));
    p_fromlf = reinterpret_cast<fromlf_fn>(resolve("XFont_CreateFromLOGFONTW"));
    p_fromhf = reinterpret_cast<fromhf_fn>(resolve("XFont_CreateFromHFONT"));
    p_destroy = reinterpret_cast<void_fn>(resolve("XFont_Destroy"));
    p_addref = reinterpret_cast<void_fn>(resolve("XFont_AddRef"));
    p_release = reinterpret_cast<void_fn>(resolve("XFont_Release"));
    p_ref = reinterpret_cast<ref_fn>(resolve("XFont_GetRefCount"));
    p_auto = reinterpret_cast<auto_fn>(resolve("XFont_EnableAutoDestroy"));
    p_setul = reinterpret_cast<setul_fn>(resolve("XFont_SetUnderlineEdit"));
    p_getul = reinterpret_cast<getul_fn>(resolve("XFont_GetUnderlineEdit"));
    p_info = reinterpret_cast<info_fn>(resolve("XFont_GetFontInfo"));
    p_logf = reinterpret_cast<logf_fn>(resolve("XFont_GetLOGFONTW"));
    p_type = reinterpret_cast<type_fn>(resolve("XC_GetObjectType"));
    p_base = reinterpret_cast<type_fn>(resolve("XObj_GetTypeBase"));
    p_count = reinterpret_cast<count_fn>(resolve("XC_GetHandleCount"));
    const auto init = reinterpret_cast<init_fn>(resolve("XInitXCGUI"));
    if (!init(FALSE)) { return 5; }
#else
    if (!absent(L"XCGUI.dll")) { return 3; }
    HMODULE module = LoadLibraryW(L"XCGUI_rebuilt.dll");
    if (!module) { return 3; }
    p_create = &XFont_Create;
    p_createex = &XFont_CreateEx;
    p_fromlf = &XFont_CreateFromLOGFONTW;
    p_fromhf = &XFont_CreateFromHFONT;
    p_destroy = &XFont_Destroy;
    p_addref = &XFont_AddRef;
    p_release = &XFont_Release;
    p_ref = &XFont_GetRefCount;
    p_auto = &XFont_EnableAutoDestroy;
    p_setul = &XFont_SetUnderlineEdit;
    p_getul = &XFont_GetUnderlineEdit;
    p_info = &XFont_GetFontInfo;
    p_logf = &XFont_GetLOGFONTW;
    p_type = &XC_GetObjectType;
    p_base = &XObj_GetTypeBase;
    p_count = &XC_GetHandleCount;
#endif

    const int base_count = p_count();
    const HFONTX font = p_create(12);
    const int created_delta = p_count() - base_count;
    font_info_ info{};
    p_info(font, &info);
    LOGFONTW lf{};
    HDC dc = GetDC(nullptr);
    const BOOL logf_ok = p_logf(font, dc, &lf);
    ReleaseDC(nullptr, dc);
    std::printf("F|create|type=%d|base=%d|countDelta=%d|ref=%d|size=%d|style=%d|nameLen=%zu\n",
                p_type(font), p_base(font), created_delta, p_ref(font), info.nSize, info.nStyle,
                std::wcslen(info.name));
    std::printf("F|logf|ok=%d|height=%ld|weight=%ld|italic=%d|underline=%d|strike=%d|faceLen=%zu\n",
                logf_ok, lf.lfHeight, lf.lfWeight, lf.lfItalic, lf.lfUnderline, lf.lfStrikeOut,
                std::wcslen(lf.lfFaceName));
    check(p_type(font) == 84 && p_base(font) == 84, "font type and base type are 84");
    check(created_delta == 1, "creating a font registers exactly one object");
    check(info.nSize == 12 && info.nStyle == 0, "default size/style");
    check(lf.lfHeight == -16 && lf.lfWeight == 400, "12pt maps to -16 px, weight 400");

    p_addref(font);
    const int ref1 = p_ref(font);
    p_addref(font);
    const int ref2 = p_ref(font);
    p_release(font);
    const int ref3 = p_ref(font);
    const int alive_after_release = p_count() - base_count;
    std::printf("F|refs|after1=%d|after2=%d|afterRelease=%d|stillAlive=%d\n",
                ref1, ref2, ref3, alive_after_release);
    check(ref1 == 1 && ref2 == 2 && ref3 == 1, "ref counting follows AddRef/Release");
    check(alive_after_release == 1, "Release with ref>0 does not free the object");

    BOOL underline = 0, strike = 0;
    p_setul(font, TRUE, TRUE);
    p_getul(font, &underline, &strike);
    std::printf("F|ul|set=%d/%d\n", underline, strike);
    check(underline != FALSE && strike != FALSE, "underline/strikeout flags stored");
    p_setul(font, FALSE, FALSE);
    p_getul(font, &underline, &strike);
    std::printf("F|ul|cleared=%d/%d\n", underline, strike);
    check(underline == FALSE && strike == FALSE, "underline/strikeout flags cleared");

    p_auto(font, TRUE);
    p_destroy(font);
    const int destroyed_delta = p_count() - base_count;
    std::printf("F|destroy|countDelta=%d\n", destroyed_delta);
    check(destroyed_delta == 0, "Destroy frees the object even with ref count > 0");

    const HFONTX named = p_createex(L"SimSun", 18, static_cast<int>(fontStyle_bold));
    p_info(named, &info);
    std::printf("F|createEx|type=%d|size=%d|style=%d|name=%ls\n",
                p_type(named), info.nSize, info.nStyle, info.name);
    check(p_type(named) == 84 && info.nSize == 18 && info.nStyle == 1, "CreateEx keeps size and style");
    check(std::wcscmp(info.name, L"SimSun") == 0, "CreateEx preserves the family name");
    p_destroy(named);

    LOGFONTW src{};
    src.lfHeight = -24;
    src.lfWeight = FW_BOLD;
    src.lfItalic = TRUE;
    ::wcsncpy_s(src.lfFaceName, L"Arial", _TRUNCATE);
    const HFONTX fromlf = p_fromlf(&src);
    p_info(fromlf, &info);
    std::printf("F|fromLF|type=%d|size=%d|style=%d|name=%ls\n",
                p_type(fromlf), info.nSize, info.nStyle, info.name);
    check(p_type(fromlf) == 84 && info.nSize == -24 && info.nStyle == 3, "FromLOGFONTW keeps height and style");
    check(std::wcscmp(info.name, L"Arial") == 0, "FromLOGFONTW keeps the family name");

    HFONT gdi = CreateFontIndirectW(&src);
    const HFONTX fromhf = p_fromhf(gdi);
    p_info(fromhf, &info);
    std::printf("F|fromHF|type=%d|size=%d|style=%d|nameLen=%zu\n",
                p_type(fromhf), info.nSize, info.nStyle, std::wcslen(info.name));
    check(p_type(fromhf) == 84 && info.nSize == 24 && info.nStyle == 3,
          "FromHFONT reports absolute height and derived style");
    DeleteObject(gdi);
    p_destroy(fromlf);
    p_destroy(fromhf);

    std::printf("F|final|countDelta=%d\n", p_count() - base_count);
    check(p_count() - base_count == 0, "all fonts released");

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
