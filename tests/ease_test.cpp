#include <windows.h>
#include <psapi.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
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
static unsigned bits(float value) { unsigned result; std::memcpy(&result, &value, sizeof(result)); return result; }
static bool close_to(float a, float b) { return std::fabs(a - b) <= 0.000002f * (1.0f + std::fabs(b)); }

using ease_fn = float(WINAPI*)(float, ease_type_);
using ease_linear_fn = float(WINAPI*)(float);
using ease_dispatch_fn = float(WINAPI*)(float, int);

static void* resolve(HMODULE module, const char* name) {
    void* address = reinterpret_cast<void*>(GetProcAddress(module, name));
    if (!address) { std::fprintf(stderr, "missing export %s\n", name); std::exit(2); }
    return address;
}

struct ease_entry { const char* name; ease_fn fn; };

int wmain() {
#ifdef XCGUI_ORIGINAL_ORACLE
    if (!absent(L"XCGUI_rebuilt.dll")) { return 3; }
    HMODULE module = LoadLibraryW(L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll");
    if (!module) { return 4; }
#else
    if (!absent(L"XCGUI.dll")) { return 3; }
    HMODULE module = LoadLibraryW(L"XCGUI_rebuilt.dll");
    if (!module) { return 3; }
#endif
    if (!module) { return 3; }
    const auto linear = reinterpret_cast<ease_linear_fn>(resolve(module, "XEase_Linear"));
    const auto dispatch = reinterpret_cast<ease_dispatch_fn>(resolve(module, "XEase_Ex"));
    const ease_entry table[] = {
        {"XEase_Quad", reinterpret_cast<ease_fn>(resolve(module, "XEase_Quad"))},
        {"XEase_Cubic", reinterpret_cast<ease_fn>(resolve(module, "XEase_Cubic"))},
        {"XEase_Quart", reinterpret_cast<ease_fn>(resolve(module, "XEase_Quart"))},
        {"XEase_Quint", reinterpret_cast<ease_fn>(resolve(module, "XEase_Quint"))},
        {"XEase_Sine", reinterpret_cast<ease_fn>(resolve(module, "XEase_Sine"))},
        {"XEase_Expo", reinterpret_cast<ease_fn>(resolve(module, "XEase_Expo"))},
        {"XEase_Circ", reinterpret_cast<ease_fn>(resolve(module, "XEase_Circ"))},
        {"XEase_Elastic", reinterpret_cast<ease_fn>(resolve(module, "XEase_Elastic"))},
        {"XEase_Back", reinterpret_cast<ease_fn>(resolve(module, "XEase_Back"))},
        {"XEase_Bounce", reinterpret_cast<ease_fn>(resolve(module, "XEase_Bounce"))},
    };
    const float positions[] = {0.0f, 0.1f, 0.25f, 0.5f, 0.75f, 0.9f, 1.0f};
    for (float p : positions) {
        const float value = linear(p);
        std::printf("XEase_Linear|0|%a|%08X\n", static_cast<double>(p), bits(value));
        check(value == p, "XEase_Linear identity");
    }
    struct direction_case { int flag; ease_type_ expected; };
    const direction_case directions[] = {
        {0, easeInOut},
        {static_cast<int>(ease_flag_in), easeIn},
        {static_cast<int>(ease_flag_out), easeOut},
        {static_cast<int>(ease_flag_inOut), easeIn},
    };
    for (int method = 1; method <= 10; ++method) {
        const ease_entry& entry = table[method - 1];
        for (float p : positions) {
            for (const auto& direction : directions) {
                const float value = entry.fn(p, direction.expected);
                std::printf("%s|%d|%a|%08X\n", entry.name, static_cast<int>(direction.expected),
                            static_cast<double>(p), bits(value));
                check(std::isfinite(value), "finite easing value");
                const float combined = dispatch(p, method | direction.flag);
                check(bits(value) == bits(combined), "XEase_Ex dispatch matches direct API");
            }
        }
    }
    const float fallback = dispatch(0.375f, 99);
    std::printf("XEase_Ex|99|%a|%08X\n", 0.375, bits(fallback));
    check(fallback == 0.375f, "XEase_Ex default returns input");
    check(table[0].fn(0.5f, easeIn) == 0.25f, "quad known value");
    check(close_to(table[6].fn(1.0f, easeIn), 1.0f), "circ endpoint");
    check(close_to(table[5].fn(0.0f, easeIn), 0.0f) && close_to(table[5].fn(1.0f, easeOut), 1.0f), "expo endpoints");
    check(close_to(table[9].fn(1.0f, easeOut), 1.0f), "bounce endpoint");
    for (int method = 0; method <= 11; ++method) {
        for (int direction : {0, 0x10000, 0x20000, 0x30000}) {
            for (float p : positions) {
                std::printf("GRID|%d|%d|%a|%08X\n", method, direction,
                            static_cast<double>(p), bits(dispatch(p, method | direction)));
            }
        }
    }
#ifndef XCGUI_ORIGINAL_ORACLE
    // Exercise all 12 exports through the generated import library too, and prove the
    // import-library entry points agree with the ones resolved from the module.
    check(XEase_Linear(0.25f) == 0.25f, "import library XEase_Linear");
    check(bits(XEase_Ex(0.375f, 99)) == bits(fallback), "import library XEase_Ex default");
    const ease_fn imported[] = {
        &XEase_Quad, &XEase_Cubic, &XEase_Quart, &XEase_Quint, &XEase_Sine,
        &XEase_Expo, &XEase_Circ, &XEase_Elastic, &XEase_Back, &XEase_Bounce,
    };
    const int direction_bits[] = {static_cast<int>(ease_flag_in), static_cast<int>(ease_flag_out), 0};
    for (int index = 0; index < 10; ++index) {
        for (int d = 0; d < 3; ++d) {
            const ease_type_ direction = d == 0 ? easeIn : d == 1 ? easeOut : easeInOut;
            const float via_import = imported[index](0.3f, direction);
            const float via_module = table[index].fn(0.3f, direction);
            check(bits(via_import) == bits(via_module), "import library matches module export");
            check(bits(dispatch(0.3f, (index + 1) | direction_bits[d])) == bits(via_import),
                  "import library value matches XEase_Ex dispatch");
        }
    }
#endif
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
