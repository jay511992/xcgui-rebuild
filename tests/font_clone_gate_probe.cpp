// Ordinal 906 receives the same valid external native font in all three modes.
#include "oracle_support.h"
#include <objidl.h>
#include <gdiplus.h>
#include <memory>

using test_support::require;
namespace fs = std::filesystem;

int wmain(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    try {
        require(argc == 3, "args: rebuilt-dll ready|gdi|dwrite");
        const std::wstring mode = argv[2];
        require(mode == L"ready" || mode == L"gdi" || mode == L"dwrite", "known clone gate mode");
        const bool initialize = mode != L"ready", dwrite = mode == L"dwrite";
        ULONG_PTR token = 0;
        Gdiplus::GdiplusStartupInput input;
        require(Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok, "caller GDI+ startup");
        HMODULE module = nullptr;
#ifdef XCGUI_ORIGINAL_ORACLE
        require(test_support::absent(L"XCGUI_rebuilt.dll"), "original process isolation");
        const fs::path dll = L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll";
        require(test_support::digest_file(dll) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "fixed original gate");
#else
        require(test_support::absent(L"XCGUI.dll"), "candidate process isolation");
        const fs::path dll = fs::absolute(argv[1]);
        require(dll.filename() == L"XCGUI_rebuilt.dll", "candidate only");
#endif
        module = LoadLibraryW(dll.c_str());
        require(module != nullptr, "load exact library");
        wchar_t loaded[32768]{};
        require(GetModuleFileNameW(module, loaded, 32768) && fs::equivalent(loaded, dll), "loaded exact path");
#define PROC(name) auto p_##name = reinterpret_cast<decltype(&::name)>(GetProcAddress(module, #name)); require(p_##name != nullptr, #name)
        PROC(XInitXCGUI); PROC(XExitXCGUI); PROC(XC_IsEnableD2D); PROC(XFont_CreateFromFont);
        PROC(XFont_GetFont); PROC(XFont_GetFontInfo); PROC(XFont_Destroy); PROC(XC_GetHandleCount);
#undef PROC
        if (initialize) require(p_XInitXCGUI(dwrite) && (p_XC_IsEnableD2D() != FALSE) == dwrite, "requested initialized backend");
        const int baseline = p_XC_GetHandleCount();
        auto source = std::make_unique<Gdiplus::Font>(L"Arial", 20.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
        require(source->GetLastStatus() == Gdiplus::Ok, "valid external native Font in every mode");
        HFONTX clone = p_XFont_CreateFromFont(source.get());
        std::printf("OBS|valid-native-input|1\nOBS|initialized|%d\nOBS|dwrite|%d\nOBS|clone|%d\n", initialize, dwrite, clone != nullptr);
        require((clone != nullptr) == !dwrite, "906 rejects valid native input only in D2D mode");
        if (clone) {
            auto* native = static_cast<Gdiplus::Font*>(p_XFont_GetFont(clone));
            require(native && native != source.get() && native->GetSize() == 20.5f &&
                    native->GetStyle() == Gdiplus::FontStyleBold && native->GetUnit() == Gdiplus::UnitPoint,
                    "true native clone retains fractional size/style/unit");
            font_info_ info{}; p_XFont_GetFontInfo(clone, &info);
            require(info.nSize == 20 && info.nStyle == 1 && wcscmp(info.name, L"Arial") == 0, "ordinary info contract");
            source.reset();
            Gdiplus::Bitmap bitmap(128, 64, PixelFormat32bppARGB);
            {
                Gdiplus::Graphics graphics(&bitmap);
                Gdiplus::SolidBrush brush(Gdiplus::Color(255, 0, 0, 0));
                require(graphics.DrawString(L"ABCD", 4, native, Gdiplus::PointF(0, 0), &brush) == Gdiplus::Ok,
                        "ordinary clone glyphs survive external source destruction");
            }
            p_XFont_Destroy(clone);
        } else source.reset();
        require(p_XC_GetHandleCount() == baseline, "clone handles released or no publication");
        if (initialize) p_XExitXCGUI();
        require(FreeLibrary(module) && test_support::absent(dll.filename().c_str()), "true library unload");
        Gdiplus::GdiplusShutdown(token);
        std::printf("RESULT=PASS checks=%d\n", test_support::checks);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL clone gate: %s\n", error.what()); return 1;
    }
}
