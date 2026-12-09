// Utility behavior test and optional isolated original-DLL oracle.
// The rebuilt variant imports ONLY XCGUI_rebuilt.dll. The oracle variant loads
// only the approved original absolute path; neither process loads the other.
#include <windows.h>
#include <psapi.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>

#ifndef XCGUI_ORIGINAL_ORACLE
#include "xcgui_rebuild.h"
#include "xcgui_undocumented.h"
#endif

struct Api {
    int (WINAPI* unicode_to_ansi)(const wchar_t*, int, char*, int);
    int (WINAPI* ansi_to_unicode)(const char*, int, wchar_t*, int);
    const char* (WINAPI* itoa)(int);
    const wchar_t* (WINAPI* itow)(int);
    const char* (WINAPI* ftoa)(float);
    const wchar_t* (WINAPI* ftow)(float);
    const wchar_t* (WINAPI* atow)(const char*);
    const char* (WINAPI* wtoa)(const wchar_t*);
    const wchar_t* (WINAPI* utf8tow)(const char*);
    const wchar_t* (WINAPI* utf8tow_ex)(const char*, int);
    const char* (WINAPI* utf8toa)(const char*);
    const char* (WINAPI* atoutf8)(const char*);
    const char* (WINAPI* wtoutf8)(const wchar_t*);
    const char* (WINAPI* wtoutf8_ex)(const wchar_t*, int);
    const wchar_t* (WINAPI* i64tow)(__int64);
    const wchar_t* (WINAPI* fftow)(double);
    BOOL (WINAPI* rect_in_rect)(RECT*, RECT*);
    void (WINAPI* combine_rect)(RECT*, RECT*, RECT*);
    void* (WINAPI* alloc)(int);
    void (WINAPI* release)(void*);
    void (WINAPI* init_font)(LOGFONTW*, wchar_t*, int, BOOL, BOOL, BOOL, BOOL);
    COLORREF (WINAPI* hex_to_color)(const wchar_t*);
    COLORREF (WINAPI* hex_to_color_a)(const char*);
    DWORD (WINAPI* hex_to_dec)(const wchar_t*);
    DWORD (WINAPI* hex_to_dec_a)(const char*);
    const wchar_t* (WINAPI* color_to_hex)(COLORREF);
};

static int failures = 0;
static int checks = 0;

static bool absent(const wchar_t* name) {
    if (GetModuleHandleW(name)) { return false; }
    HMODULE modules[1024]{};
    DWORD needed = 0;
    if (!EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &needed) || needed > sizeof(modules)) {
        return false;
    }
    for (std::size_t i = 0; i < needed / sizeof(HMODULE); ++i) {
        wchar_t path[32768]{};
        if (!GetModuleFileNameW(modules[i], path, 32768)) { return false; }
        const wchar_t* base = std::wcsrchr(path, L'\\');
        if (_wcsicmp(base ? base + 1 : path, name) == 0) { return false; }
    }
    return true;
}

static void check(bool condition, const char* label) {
    ++checks;
    if (!condition) {
        ++failures;
        std::fprintf(stderr, "FAIL %s\n", label);
    }
}

static void wide(const char* api, const char* test, const wchar_t* value) {
    std::printf("%s|%s|wide=", api, test);
    if (!value) { std::printf("NULL"); }
    else {
        for (const wchar_t* p = value; *p; ++p) { std::printf("%04X", static_cast<unsigned>(*p)); }
    }
    std::printf("\n");
}

static void ansi(const char* api, const char* test, const char* value) {
    std::printf("%s|%s|bytes=", api, test);
    if (!value) { std::printf("NULL"); }
    else {
        for (const unsigned char* p = reinterpret_cast<const unsigned char*>(value); *p; ++p) {
            std::printf("%02X", *p);
        }
    }
    std::printf("\n");
}

static void number(const char* api, const char* test, unsigned value) {
    std::printf("%s|%s|value=%u\n", api, test, value);
}

static void run(const Api& a) {
    ansi("XC_itoa", "negative", a.itoa(-1234567));
    wide("XC_itow", "positive", a.itow(1234567));
    ansi("XC_ftoa", "six_decimals", a.ftoa(1.25f));
    wide("XC_ftow", "two_decimals", a.ftow(-1.25f));
    wide("XC_i64tow", "negative", a.i64tow(-9223372036854775807LL));
    wide("XC_fftow", "round", a.fftow(3.14159));
    wide("XC_atow", "ascii", a.atow("ASCII text"));
    wide("XC_atow", "null", a.atow(nullptr));
    ansi("XC_wtoa", "ascii", a.wtoa(L"ASCII text"));
    ansi("XC_wtoa", "null", a.wtoa(nullptr));
    wide("XC_utf8tow", "chinese", a.utf8tow("A\xE4\xB8\xAD"));
    wide("XC_utf8tow", "null", a.utf8tow(nullptr));
    const char explicit_utf8[] = {'A', '\xE4', '\xB8', '\xAD', 'B'};
    wide("XC_utf8towEx", "explicit_no_nul", a.utf8tow_ex(explicit_utf8, 5));
    wide("XC_utf8towEx", "valid_prefix", a.utf8tow_ex("AB", 1));
    ansi("XC_utf8toa", "ascii", a.utf8toa("ASCII text"));
    ansi("XC_atoutf8", "chinese", a.atoutf8("A中"));
    ansi("XC_wtoutf8", "chinese", a.wtoutf8(L"A中"));
    ansi("XC_wtoutf8Ex", "explicit", a.wtoutf8_ex(L"A中B", 3));
    ansi("XC_wtoutf8Ex", "truncated", a.wtoutf8_ex(L"A中B", 2));
    wchar_t unicode[32]{};
    char local[64]{};
    number("XC_AnsiToUnicode", "length", static_cast<unsigned>(a.ansi_to_unicode("ABC", 3, unicode, 32)));
    wide("XC_AnsiToUnicode", "result", unicode);
    number("XC_AnsiToUnicode", "zero_capacity", static_cast<unsigned>(a.ansi_to_unicode("A", 1, unicode, 0)));
    number("XC_UnicodeToAnsi", "length", static_cast<unsigned>(a.unicode_to_ansi(L"ABC", 3, local, 64)));
    ansi("XC_UnicodeToAnsi", "result", local);
    number("XC_UnicodeToAnsi", "zero_capacity", static_cast<unsigned>(a.unicode_to_ansi(L"A", 1, local, 0)));

    RECT first{0, 0, 10, 10}, overlap{9, 9, 20, 20}, touching{10, 0, 20, 20};
    number("XC_RectInRect", "overlap", a.rect_in_rect(&first, &overlap) != FALSE);
    number("XC_RectInRect", "touching_is_not_overlap", a.rect_in_rect(&first, &touching) != FALSE);
    RECT second{20, -5, 30, 40}, combined{};
    a.combine_rect(&combined, &first, &second);
    std::printf("XC_CombineRect|bounds|value=%ld,%ld,%ld,%ld\n", combined.left, combined.top, combined.right, combined.bottom);
    auto* memory = static_cast<unsigned char*>(a.alloc(64));
    check(memory != nullptr, "XC_Malloc");
    unsigned sum = 0;
    if (memory) {
        for (int i = 0; i < 64; ++i) { memory[i] = static_cast<unsigned char>(i); sum += memory[i]; }
    }
    number("XC_Malloc", "writable_sum", sum);
    a.release(memory);
    number("XC_Free", "owned_release_completed", 1);
    a.release(nullptr);
    number("XC_Free", "null_release_completed", 1);

    LOGFONTW font{};
    std::memset(&font, 0xCC, sizeof(font));
    wchar_t name[] = L"Arial";
    a.init_font(&font, name, 24, TRUE, TRUE, FALSE, TRUE);
    std::printf("XC_InitFont|fields|height=%ld weight=%ld italic=%u underline=%u strike=%u charset=%u\n",
        font.lfHeight, font.lfWeight, font.lfItalic, font.lfUnderline, font.lfStrikeOut, font.lfCharSet);
    wide("XC_InitFont", "face", font.lfFaceName);
    const wchar_t* color_inputs[] = {L"#123", L"#112233", L"#80112233", L"FFFFFFFF", L"#GG"};
    for (int i = 0; i < 5; ++i) {
        std::printf("XC_HexToColor|case%d|value=%08X\n", i, a.hex_to_color(color_inputs[i]));
    }
    const char* color_inputs_a[] = {"#123", "#112233", "#80112233", "FFFFFFFF", "#GG"};
    for (int i = 0; i < 5; ++i) {
        std::printf("XC_HexToColorA|case%d|value=%08X\n", i, a.hex_to_color_a(color_inputs_a[i]));
    }
    number("XC_HexToDec", "maximum", a.hex_to_dec(L"FfFfFfFf"));
    number("XC_HexToDec", "overlong", a.hex_to_dec(L"123456789"));
    number("XC_HexToDec", "invalid", a.hex_to_dec(L"12G4"));
    number("XC_HexToDecA", "maximum", a.hex_to_dec_a("FfFfFfFf"));
    number("XC_HexToDecA", "overlong", a.hex_to_dec_a("123456789"));
    number("XC_HexToDecA", "invalid", a.hex_to_dec_a("12G4"));
    wide("XC_ColorToHex", "argb", a.color_to_hex(0x80112233));

    check(std::strcmp(a.itoa(-1234567), "-1234567") == 0, "itoa value");
    check(std::wcscmp(a.itow(1234567), L"1234567") == 0, "itow value");
    check(std::strcmp(a.ftoa(1.25f), "1.250000") == 0, "ftoa value");
    check(std::wcscmp(a.ftow(-1.25f), L"-1.25") == 0, "ftow value");
    check(std::wcscmp(a.utf8tow("A\xE4\xB8\xAD"), L"A中") == 0, "utf8 Chinese");
    check(std::strcmp(a.wtoutf8(L"A中"), "A\xE4\xB8\xAD") == 0, "UTF-8 output");
    check(a.rect_in_rect(&first, &overlap) == TRUE && a.rect_in_rect(&first, &touching) == FALSE, "strict rectangle edges");
    check(combined.left == 0 && combined.top == -5 && combined.right == 30 && combined.bottom == 40, "combined bounds");
    check(a.hex_to_color(L"#112233") == 0xFF332211, "ARGB to COLORREF");
    check(a.hex_to_color_a("#112233") == 0xFF332211, "ANSI ARGB to COLORREF");
    check(a.hex_to_dec(L"123456789") == 0 && a.hex_to_dec_a("123456789") == 0, "hex length failure");
    check(a.hex_to_dec(L"12G4") == 0 && a.hex_to_dec_a("12G4") == 0, "hex invalid failure");
    check(std::wcscmp(a.color_to_hex(0x80112233), L"#80332211") == 0, "color hex text");
    check(font.lfHeight == 24 && font.lfWeight == FW_BOLD && font.lfItalic && !font.lfUnderline && font.lfStrikeOut && font.lfCharSet == GB2312_CHARSET, "LOGFONT fields");
}

#ifdef XCGUI_ORIGINAL_ORACLE
static HMODULE original = nullptr;
template <typename T>
static T symbol(const char* name) {
    FARPROC address = GetProcAddress(original, name);
    if (!address) { std::fprintf(stderr, "missing original export: %s\n", name); std::exit(2); }
    return reinterpret_cast<T>(address);
}
#define LOAD(field, name) api.field = symbol<decltype(api.field)>(#name)
#else
#define LOAD(field, name) api.field = &name
#endif

int wmain() {
#ifdef XCGUI_ORIGINAL_ORACLE
    if (!absent(L"XCGUI_rebuilt.dll")) { return 3; }
    constexpr const wchar_t* path = L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll";
    original = LoadLibraryW(path);
    if (!original) { std::fwprintf(stderr, L"LoadLibrary failed %lu\n", GetLastError()); return 4; }
#else
    if (!absent(L"XCGUI.dll") || !GetModuleHandleW(L"XCGUI_rebuilt.dll")) { return 3; }
#endif
    Api api{};
    LOAD(unicode_to_ansi, XC_UnicodeToAnsi); LOAD(ansi_to_unicode, XC_AnsiToUnicode);
    LOAD(itoa, XC_itoa); LOAD(itow, XC_itow); LOAD(ftoa, XC_ftoa); LOAD(ftow, XC_ftow);
    LOAD(atow, XC_atow); LOAD(wtoa, XC_wtoa); LOAD(utf8tow, XC_utf8tow); LOAD(utf8tow_ex, XC_utf8towEx);
    LOAD(utf8toa, XC_utf8toa); LOAD(atoutf8, XC_atoutf8); LOAD(wtoutf8, XC_wtoutf8); LOAD(wtoutf8_ex, XC_wtoutf8Ex);
    LOAD(i64tow, XC_i64tow); LOAD(fftow, XC_fftow); LOAD(rect_in_rect, XC_RectInRect); LOAD(combine_rect, XC_CombineRect);
    LOAD(alloc, XC_Malloc); LOAD(release, XC_Free); LOAD(init_font, XC_InitFont);
    LOAD(hex_to_color, XC_HexToColor); LOAD(hex_to_color_a, XC_HexToColorA);
    LOAD(hex_to_dec, XC_HexToDec); LOAD(hex_to_dec_a, XC_HexToDecA); LOAD(color_to_hex, XC_ColorToHex);
    run(api);
#ifdef XCGUI_ORIGINAL_ORACLE
    FreeLibrary(original);
    if (!absent(L"XCGUI_rebuilt.dll")) { return 5; }
#else
    if (!absent(L"XCGUI.dll") || !GetModuleHandleW(L"XCGUI_rebuilt.dll")) { return 5; }
#endif
    std::printf("RESULT=%s checks=%d failures=%d\n", failures == 0 ? "PASS" : "FAIL", checks, failures);
    return failures == 0 ? 0 : 1;
}
