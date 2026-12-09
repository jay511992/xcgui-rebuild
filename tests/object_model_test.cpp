// Observations for the handle table, the type queries and the animation object.
//
// Compiled twice: once resolving every export from the isolated original XCGUI.dll
// (XCGUI_ORIGINAL_ORACLE), once against the rebuilt import library. Only
// ABI-visible values and observable state are printed, so the two runs can be
// compared line by line.
//
// Deliberately excluded from the comparison: the original's invalid-handle branch
// for the XAnima_* exports funnels through an internal debug print that terminates
// the process (measured), so those paths have no comparable observation.
#include <windows.h>
#include <psapi.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>

#include "xcgui_rebuild.h"

static int checks = 0, failures = 0;
static unsigned hv(HXCGUI h) { return static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(h)); }
static HXCGUI mk(unsigned v) { return reinterpret_cast<HXCGUI>(static_cast<std::uintptr_t>(v)); }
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

using create_fn   = HXCGUI(WINAPI*)(HXCGUI, int);
using release_fn  = BOOL(WINAPI*)(HXCGUI, BOOL);
using getui_fn    = HXCGUI(WINAPI*)(HXCGUI);
using getud_fn    = vint(WINAPI*)(HXCGUI);
using setud_fn    = void(WINAPI*)(HXCGUI, vint);
using autod_fn    = void(WINAPI*)(HXCGUI, BOOL);
using type_fn     = XC_OBJECT_TYPE(WINAPI*)(HXCGUI);
using typeex_fn   = XC_OBJECT_TYPE_EX(WINAPI*)(HXCGUI);
using setex_fn    = void(WINAPI*)(HXCGUI, XC_OBJECT_TYPE_EX);
using pred_fn     = BOOL(WINAPI*)(HXCGUI);
using ishx_fn     = BOOL(WINAPI*)(HXCGUI, XC_OBJECT_TYPE);
using count_fn    = int(WINAPI*)();

static create_fn   p_create;
static release_fn  p_release;
static getui_fn    p_getui;
static getud_fn    p_getud;
static setud_fn    p_setud;
static autod_fn    p_autod;
static type_fn     p_gettype;
static type_fn     p_gettype_alias;
static type_fn     p_getbase;

using alpha_fn  = HXCGUI(WINAPI*)(HXCGUI, UINT, BYTE, int, int, BOOL);
using alphax_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, BYTE, BYTE, int, int, BOOL);
using color_fn  = HXCGUI(WINAPI*)(HXCGUI, UINT, COLORREF, int, int, BOOL);
using delay_fn  = HXCGUI(WINAPI*)(HXCGUI, float);
using delayx_fn = HXCGUI(WINAPI*)(HXCGUI, float, int, int, BOOL);
using show_fn   = HXCGUI(WINAPI*)(HXCGUI, float, BOOL);
using destroyo_fn = HXCGUI(WINAPI*)(HXCGUI, float);
using rotate_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, float, int, int, BOOL);

static alpha_fn   p_alpha;
static alphax_fn  p_alphax;
static color_fn   p_color;
static delay_fn   p_delay;
static delayx_fn  p_delayx;

using move_fn   = HXCGUI(WINAPI*)(HXCGUI, UINT, float, float, int, int, BOOL);
using movex_fn  = HXCGUI(WINAPI*)(HXCGUI, UINT, float, float, float, float, int, int, BOOL);
using scale_fn  = HXCGUI(WINAPI*)(HXCGUI, UINT, float, float, int, int, BOOL);
using scalesz_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, float, float, int, int, BOOL);
using rotatex_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, float, float, int, int, BOOL);
using colorx_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, COLORREF, COLORREF, int, int, BOOL);
using layoutw_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, layout_size_, float, int, int, BOOL);
using layouth_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, layout_size_, float, int, int, BOOL);
using layouts_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, layout_size_, float, layout_size_, float, int, int, BOOL);

static move_fn    p_move;
static movex_fn   p_movex;
static scale_fn   p_scale;
static scalesz_fn p_scalesize;
static rotatex_fn p_rotatex;
static colorx_fn  p_colorx;
static layoutw_fn p_layoutw;
static layouth_fn p_layouth;
static layouts_fn p_layouts;
static show_fn    p_show;
static destroyo_fn p_destroyui;
static rotate_fn  p_rotate;
static typeex_fn   p_getex;
static setex_fn    p_setex;
static pred_fn     p_hele;
static pred_fn     p_wnd;
static pred_fn     p_shape;
static ishx_fn     p_ishx;
static count_fn    p_count;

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
    p_create = reinterpret_cast<create_fn>(resolve("XAnima_Create"));
    p_release = reinterpret_cast<release_fn>(resolve("XAnima_Release"));
    p_getui = reinterpret_cast<getui_fn>(resolve("XAnima_GetObjectUI"));
    p_getud = reinterpret_cast<getud_fn>(resolve("XAnima_GetUserData"));
    p_setud = reinterpret_cast<setud_fn>(resolve("XAnima_SetUserData"));
    p_autod = reinterpret_cast<autod_fn>(resolve("XAnima_EnableAutoDestroy"));
    p_gettype = reinterpret_cast<type_fn>(resolve("XObj_GetType"));
    p_gettype_alias = reinterpret_cast<type_fn>(resolve("XC_GetObjectType"));
    p_getbase = reinterpret_cast<type_fn>(resolve("XObj_GetTypeBase"));
    p_getex = reinterpret_cast<typeex_fn>(resolve("XObj_GetTypeEx"));
    p_setex = reinterpret_cast<setex_fn>(resolve("XObj_SetTypeEx"));
    p_hele = reinterpret_cast<pred_fn>(resolve("XC_IsHELE"));
    p_wnd = reinterpret_cast<pred_fn>(resolve("XC_IsHWINDOW"));
    p_shape = reinterpret_cast<pred_fn>(resolve("XC_IsShape"));
    p_ishx = reinterpret_cast<ishx_fn>(resolve("XC_IsHXCGUI"));
    p_count = reinterpret_cast<count_fn>(resolve("XC_GetHandleCount"));
    p_alpha = reinterpret_cast<alpha_fn>(resolve("XAnima_Alpha"));
    p_alphax = reinterpret_cast<alphax_fn>(resolve("XAnima_AlphaEx"));
    p_color = reinterpret_cast<color_fn>(resolve("XAnima_Color"));
    p_delay = reinterpret_cast<delay_fn>(resolve("XAnima_Delay"));
    p_delayx = reinterpret_cast<delayx_fn>(resolve("XAnima_DelayEx"));
    p_show = reinterpret_cast<show_fn>(resolve("XAnima_Show"));
    p_destroyui = reinterpret_cast<destroyo_fn>(resolve("XAnima_DestroyObjectUI"));
    p_rotate = reinterpret_cast<rotate_fn>(resolve("XAnima_Rotate"));
    p_move = reinterpret_cast<move_fn>(resolve("XAnima_Move"));
    p_movex = reinterpret_cast<movex_fn>(resolve("XAnima_MoveEx"));
    p_scale = reinterpret_cast<scale_fn>(resolve("XAnima_Scale"));
    p_scalesize = reinterpret_cast<scalesz_fn>(resolve("XAnima_ScaleSize"));
    p_rotatex = reinterpret_cast<rotatex_fn>(resolve("XAnima_RotateEx"));
    p_colorx = reinterpret_cast<colorx_fn>(resolve("XAnima_ColorEx"));
    p_layoutw = reinterpret_cast<layoutw_fn>(resolve("XAnima_LayoutWidth"));
    p_layouth = reinterpret_cast<layouth_fn>(resolve("XAnima_LayoutHeight"));
    p_layouts = reinterpret_cast<layouts_fn>(resolve("XAnima_LayoutSize"));
#else
    if (!absent(L"XCGUI.dll")) { return 3; }
    HMODULE module = LoadLibraryW(L"XCGUI_rebuilt.dll");
    if (!module) { return 3; }
    p_create = &XAnima_Create;
    p_release = &XAnima_Release;
    p_getui = &XAnima_GetObjectUI;
    p_getud = &XAnima_GetUserData;
    p_setud = &XAnima_SetUserData;
    p_autod = &XAnima_EnableAutoDestroy;
    p_gettype = &XObj_GetType;
    p_gettype_alias = &XC_GetObjectType;
    p_getbase = &XObj_GetTypeBase;
    p_getex = &XObj_GetTypeEx;
    p_setex = &XObj_SetTypeEx;
    p_hele = &XC_IsHELE;
    p_wnd = &XC_IsHWINDOW;
    p_shape = &XC_IsShape;
    p_ishx = &XC_IsHXCGUI;
    p_count = &XC_GetHandleCount;
    p_alpha = &XAnima_Alpha;
    p_alphax = &XAnima_AlphaEx;
    p_color = &XAnima_Color;
    p_delay = &XAnima_Delay;
    p_delayx = &XAnima_DelayEx;
    p_show = &XAnima_Show;
    p_destroyui = &XAnima_DestroyObjectUI;
    p_rotate = &XAnima_Rotate;
    p_move = &XAnima_Move;
    p_movex = &XAnima_MoveEx;
    p_scale = &XAnima_Scale;
    p_scalesize = &XAnima_ScaleSize;
    p_rotatex = &XAnima_RotateEx;
    p_colorx = &XAnima_ColorEx;
    p_layoutw = &XAnima_LayoutWidth;
    p_layouth = &XAnima_LayoutHeight;
    p_layouts = &XAnima_LayoutSize;
#endif

    // --- empty table ---
    const int empty_count = p_count();
    std::printf("T|empty|count=%d\n", empty_count);
    check(empty_count == 0, "handle table starts empty");

    // --- queries on out-of-range and empty handles (safe in both builds) ---
    const unsigned probes[] = {0u, 1u, 1000u, 1001u, 0x7FFFFFFFu, 0xFFFFFFFFu};
    for (unsigned handle : probes) {
        const HXCGUI h2 = mk(handle);
        const int t = p_gettype(h2);
        const int alias = p_gettype_alias(h2);
        const int b = p_getbase(h2);
        const int e = p_getex(h2);
        const int h = p_hele(h2);
        const int w = p_wnd(h2);
        const int s = p_shape(h2);
        std::printf("Q|%u|type=%d|alias=%d|base=%d|ex=%d|hele=%d|wnd=%d|shape=%d\n",
                    handle, t, alias, b, e, h, w, s);
        check(t == -1 && alias == -1 && b == -1 && e == -1, "empty handle reports -1");
        check(h == 0 && w == 0 && s == 0, "empty handle is not an element/window/shape");
    }

    // --- create a real animation object ---
    const HXCGUI anima = p_create(mk(0x1234), 3);
    const int after_create = p_count();
    std::printf("A|create|handle=%u|count=%d\n", hv(anima), after_create);
    check(hv(anima) != 0, "XAnima_Create returns a handle");
    check(after_create == 1, "creating an animation increments the live count");

    std::printf("A|types|type=%d|alias=%d|base=%d|ex=%d|hele=%d|wnd=%d|shape=%d\n",
                p_gettype(anima), p_gettype_alias(anima), p_getbase(anima), p_getex(anima),
                p_hele(anima), p_wnd(anima), p_shape(anima));
    check(p_gettype(anima) == 131, "animation type is 131");
    check(p_gettype_alias(anima) == 131, "XC_GetObjectType mirrors XObj_GetType");
    check(p_getbase(anima) == -1, "animation base type is -1");
    check(p_getex(anima) == 0, "animation ext type starts at 0");
    check(p_hele(anima) == 0 && p_wnd(anima) == 0 && p_shape(anima) == 0,
          "an animation is not an element/window/shape");

    const HXCGUI object_ui = p_getui(anima);
    const vint user_data_initial = p_getud(anima);
    const int chain131 = p_ishx(anima, static_cast<XC_OBJECT_TYPE>(131));
    const int chain_ele = p_ishx(anima, XC_ELE);
    std::printf("A|fields|objectUI=%u|userData=%lld|chain131=%d|chainEle=%d\n",
                hv(object_ui), static_cast<long long>(user_data_initial), chain131, chain_ele);
    check(hv(object_ui) == 0x1234, "GetObjectUI echoes the creation argument");
    check(user_data_initial == 0, "user data starts at 0");
    check(chain131 == 0 && chain_ele == 0, "animation type chain is empty");

    // --- user data round-trip (sequential, no argument-order ambiguity) ---
    p_setud(anima, 0xABCDEF);
    const vint user_data_set = p_getud(anima);
    std::printf("A|userData|after=%lld\n", static_cast<long long>(user_data_set));
    check(user_data_set == 0xABCDEF, "SetUserData is observable through GetUserData");

    p_autod(anima, TRUE);
    p_autod(anima, FALSE);
    std::printf("A|autoDestroy|toggled=1\n");

    // --- ext type round-trip ---
    p_setex(anima, static_cast<XC_OBJECT_TYPE_EX>(7777));
    const int ext_after = p_getex(anima);
    const int type_after = p_gettype(anima);
    std::printf("A|extType|ex=%d|type=%d\n", ext_after, type_after);
    check(ext_after == 7777, "SetTypeEx is observable through GetTypeEx");
    check(type_after == 131, "SetTypeEx does not disturb the object type");

    // --- release keeps the slot (measured original behaviour) ---
    const BOOL released = p_release(anima, TRUE);
    const int after_release = p_count();
    const int type_after_release = p_gettype(anima);
    const vint user_after_release = p_getud(anima);
    std::printf("A|release|ret=%d|count=%d|type=%d|userData=%lld\n",
                released, after_release, type_after_release, static_cast<long long>(user_after_release));
    check(released != FALSE, "Release reports success for a live animation");
    check(after_release == 1, "Release keeps the handle slot occupied");
    check(type_after_release == 131, "the handle stays resolvable after Release");
    check(user_after_release == 0xABCDEF, "Release preserves user data");


    // --- a second object gets the next handle ---
    const HXCGUI second = p_create(mk(0), 1);
    const int after_second = p_count();
    std::printf("A|second|handle=%u|count=%d|type=%d\n", hv(second), after_second, p_gettype(second));
    check(hv(second) == 2, "handles are allocated in ascending order");
    check(after_second == 2, "the live count tracks both objects");
    check(p_gettype(second) == 131, "the second animation is also type 131");

    // --- animation items appended to the first sequence ---
    const HXCGUI item_alpha = p_alpha(anima, 500, 128, 1, 0, FALSE);
    const int count_alpha = p_count();
    std::printf("I|alpha|handle=%u|count=%d|type=%d|base=%d\n",
                hv(item_alpha), count_alpha, p_gettype(item_alpha), p_getbase(item_alpha));
    check(hv(item_alpha) != 0, "XAnima_Alpha returns an item handle");
    check(p_gettype(item_alpha) == 133, "an animation item is type 133");
    check(p_getbase(item_alpha) == -1, "an animation item has base type -1");
    check(count_alpha == 3, "creating an item increments the live count");

    const HXCGUI item_alphax = p_alphax(anima, 400, 0, 255, 2, 1, TRUE);
    const HXCGUI item_color = p_color(anima, 300, RGB(1, 2, 3), 0, 0, FALSE);
    const HXCGUI item_delay = p_delay(anima, 100.0f);
    const HXCGUI item_delayx = p_delayx(anima, 50.0f, 3, 2, TRUE);
    const HXCGUI item_show = p_show(anima, 25.0f, TRUE);
    const HXCGUI item_destroy = p_destroyui(anima, 10.0f);
    const HXCGUI item_rotate = p_rotate(anima, 200, 90.0f, 1, 0, FALSE);
    const int count_items = p_count();
    std::printf("I|all|alphax=%u|color=%u|delay=%u|delayx=%u|show=%u|destroy=%u|rotate=%u|count=%d\n",
                hv(item_alphax), hv(item_color), hv(item_delay), hv(item_delayx),
                hv(item_show), hv(item_destroy), hv(item_rotate), count_items);
    check(count_items == 10, "all eight items are registered");
    check(p_gettype(item_alphax) == 133 && p_gettype(item_color) == 133 &&
          p_gettype(item_delay) == 133 && p_gettype(item_delayx) == 133 &&
          p_gettype(item_show) == 133 && p_gettype(item_destroy) == 133 &&
          p_gettype(item_rotate) == 133, "every item creator yields type 133");

    const HXCGUI item_handles[] = {item_alpha, item_alphax, item_color, item_delay,
                                  item_delayx, item_show, item_destroy, item_rotate};
    bool ascending = true;
    bool distinct = true;
    for (int i = 1; i < 8; ++i) {
        if (hv(item_handles[i]) <= hv(item_handles[i - 1])) { ascending = false; }
    }
    for (int i = 0; i < 8; ++i) {
        for (int j = i + 1; j < 8; ++j) {
            if (item_handles[i] == item_handles[j]) { distinct = false; }
        }
    }
    std::printf("I|order|ascending=%d|distinct=%d\n", ascending ? 1 : 0, distinct ? 1 : 0);
    check(ascending, "item handles are allocated in ascending order");
    check(distinct, "every item creator returns a distinct handle");

    // --- the remaining nine item creators (same structure, distinct kinds) ---
    const HXCGUI item_move = p_move(anima, 300, 1.0f, 2.0f, 1, 0, FALSE);
    const HXCGUI item_movex = p_movex(anima, 300, 0.0f, 0.0f, 9.0f, 8.0f, 1, 0, FALSE);
    const HXCGUI item_scale = p_scale(anima, 300, 2.0f, 2.0f, 0, 0, TRUE);
    const HXCGUI item_scalesize = p_scalesize(anima, 300, 100.0f, 50.0f, 1, 0, FALSE);
    const HXCGUI item_rotatex = p_rotatex(anima, 300, 0.0f, 180.0f, 1, 0, FALSE);
    const HXCGUI item_colorx = p_colorx(anima, 300, RGB(0, 0, 0), RGB(255, 255, 255), 0, 0, FALSE);
    const HXCGUI item_lw = p_layoutw(anima, 300, static_cast<layout_size_>(1), 120.0f, 1, 0, FALSE);
    const HXCGUI item_lh = p_layouth(anima, 300, static_cast<layout_size_>(2), 60.0f, 1, 0, FALSE);
    const HXCGUI item_ls = p_layouts(anima, 300, static_cast<layout_size_>(1), 120.0f,
                                     static_cast<layout_size_>(2), 60.0f, 0, 0, TRUE);
    const int count_more = p_count();
    std::printf("I|more|move=%u|movex=%u|scale=%u|scalesize=%u|rotatex=%u|colorx=%u|lw=%u|lh=%u|ls=%u|count=%d\n",
                hv(item_move), hv(item_movex), hv(item_scale), hv(item_scalesize), hv(item_rotatex),
                hv(item_colorx), hv(item_lw), hv(item_lh), hv(item_ls), count_more);
    check(count_more == 19, "the nine extra items are registered");
    check(p_gettype(item_move) == 133 && p_gettype(item_movex) == 133 &&
          p_gettype(item_scale) == 133 && p_gettype(item_scalesize) == 133 &&
          p_gettype(item_rotatex) == 133 && p_gettype(item_colorx) == 133 &&
          p_gettype(item_lw) == 133 && p_gettype(item_lh) == 133 &&
          p_gettype(item_ls) == 133, "the extra creators also yield type 133");

    const HXCGUI more_handles[] = {item_move, item_movex, item_scale, item_scalesize, item_rotatex,
                                   item_colorx, item_lw, item_lh, item_ls};
    bool more_ascending = true;
    bool more_distinct = true;
    for (int i = 1; i < 9; ++i) {
        if (hv(more_handles[i]) <= hv(more_handles[i - 1])) { more_ascending = false; }
    }
    for (int i = 0; i < 9; ++i) {
        for (int j = i + 1; j < 9; ++j) {
            if (more_handles[i] == more_handles[j]) { more_distinct = false; }
        }
    }
    std::printf("I|moreOrder|ascending=%d|distinct=%d\n", more_ascending ? 1 : 0, more_distinct ? 1 : 0);
    check(more_ascending, "extra item handles ascend");
    check(more_distinct, "extra item handles are distinct");


    // --- invalid handles are rejected by Release (comparable, non-terminating) ---
    const unsigned invalid_handles[] = {0u, 1000u, 1001u, 9999u};
    for (unsigned handle : invalid_handles) {
        const BOOL rejected = p_release(mk(handle), FALSE);
        std::printf("A|releaseInvalid|%u|ret=%d\n", handle, rejected);
        check(rejected == FALSE, "Release rejects handles it does not own");
    }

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
