#include "oracle_support.h"
#include <cstdio>

using test_support::require;
namespace fs = std::filesystem;

int wmain(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    try {
        require(argc == 5, "args: dll fixture font-first|core-first clean|live");
        const fs::path dll = fs::absolute(argv[1]), fixture = fs::absolute(argv[2]);
        const bool font_first = std::wstring(argv[3]) == L"font-first";
        const bool live = std::wstring(argv[4]) == L"live";
        require(font_first || std::wstring(argv[3]) == L"core-first", "known startup order");
        require(live || std::wstring(argv[4]) == L"clean", "known cleanup mode");
        DWORD warmed_gdi = 0, warmed_user = 0;
        for (int cycle = 0; cycle < 4; ++cycle) {
            require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "isolated dynamic process");
            HMODULE module = LoadLibraryW(dll.c_str()); require(module != nullptr, "load current candidate");
            wchar_t loaded[32768]{};
            require(GetModuleFileNameW(module, loaded, 32768) && fs::equivalent(dll, loaded), "exact loaded candidate");
#define PROC(name) auto p_##name = reinterpret_cast<decltype(&::name)>(GetProcAddress(module, #name)); require(p_##name != nullptr, #name)
            PROC(XInitXCGUI); PROC(XExitXCGUI); PROC(XFont_CreateEx); PROC(XFont_CreateFromFile);
            PROC(XC_SetDefaultFont); PROC(XC_GetDefaultFont); PROC(XC_GetTextSize); PROC(XFont_Destroy);
            PROC(XC_GetHandleCount); PROC(XC_IsInit); PROC(XFont_GetFont);
#undef PROC
            std::printf("STAGE|cycle-%d-%s\n", cycle, font_first ? "font-first" : "core-first");
            HFONTX ordinary = nullptr;
            if (font_first) {
                require(!p_XC_IsInit(), "standalone ready has no core prerequisite");
                ordinary = p_XFont_CreateEx(L"Arial", 12, 0);
                require(ordinary && p_XFont_GetFont(ordinary), "font before core");
            }
            require(p_XInitXCGUI(FALSE), "GDI core starts");
            if (!font_first) ordinary = p_XFont_CreateEx(L"Arial", 12, 0);
            require(ordinary != nullptr, "ordinary font alive across core/font startup");
            const auto font = p_XFont_CreateFromFile(fixture.c_str(), 12, 0);
            require(font != nullptr, "private collection created");
            p_XC_SetDefaultFont(ordinary);
            SIZE measured{}; p_XC_GetTextSize(L"ABCD", 4, font, &measured);
            require(measured.cx > 0 && measured.cy > 0, "actual private glyph measurement");
            if (!live) {
                p_XFont_Destroy(font);
                p_XC_SetDefaultFont(nullptr);
                require(p_XC_GetHandleCount() == 0, "all font owners released");
                p_XExitXCGUI();
                require(!p_XC_IsInit(), "core exit completed");
            }
            std::printf("STAGE|cycle-%d-true-library-unload-%s\n", cycle, live ? "live" : "clean");
            require(FreeLibrary(module) && test_support::absent(L"XCGUI_rebuilt.dll"), "real unload including live default/private owners");
            const DWORD gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
            const DWORD user = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
            if (cycle == 0) { warmed_gdi = gdi; warmed_user = user; }
            else require(gdi == warmed_gdi && user == warmed_user, "no accumulated GDI/USER objects");
            std::printf("UNLOAD|cycle=%d|gdi=%lu|user=%lu|complete=1\n", cycle, gdi, user);
        }
        std::printf("RESULT=PASS checks=%d\n", test_support::checks);
        return 0;
    } catch (const std::exception& error) { std::fprintf(stderr, "FAIL core/font unload: %s\n", error.what()); return 1; }
}
