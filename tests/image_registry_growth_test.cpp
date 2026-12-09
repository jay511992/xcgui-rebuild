// Real DLL regression for IMG-R1: capacity growth must not consume caller source.
#include "oracle_support.h"
#include "image_native_test.h"
#include <cstdio>
#include <set>

using test_support::require;
namespace fs = std::filesystem;
int wmain(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    try {
        require(argc == 4, "role absolute-DLL backend");
        const bool original = std::wstring(argv[1]) == L"--original";
        require(original || std::wstring(argv[1]) == L"--rebuilt", "explicit DLL role");
        const fs::path dll(argv[2]); const bool d2d = std::wstring(argv[3]) == L"d2d";
        require(dll.is_absolute() && fs::is_regular_file(dll), "absolute real DLL");
        if (original) {
            require(test_support::digest_file(dll) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "original SHA gate");
        } else { require(_wcsicmp(dll.filename().c_str(), L"XCGUI_rebuilt.dll") == 0, "rebuilt only"); }
        for (int cycle = 0; cycle < 3; ++cycle) {
            require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "modules absent before load");
            HMODULE module = LoadLibraryExW(dll.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
            require(module != nullptr, "load exact selected module");
            wchar_t loaded[32768]{};
            require(GetModuleFileNameW(module, loaded, 32768) && fs::equivalent(loaded, dll), "exact image loaded");
#define PROC(name) auto name = reinterpret_cast<decltype(&::name)>(GetProcAddress(module, #name)); require(name != nullptr, #name)
            PROC(XInitXCGUI); PROC(XExitXCGUI); PROC(XC_IsEnableD2D); PROC(XC_GetHandleCount);
            PROC(XObj_GetType); PROC(XObj_GetTypeBase); PROC(XC_IsHXCGUI);
            PROC(XImgSrc_LoadFromData); PROC(XImgSrc_GetRefCount); PROC(XImgSrc_GetWidth);
            PROC(XImgSrc_GetGdiplusBitmap); PROC(XImgSrc_GetWicBitMap); PROC(XImgSrc_ModifyData);
            PROC(XImage_LoadSrc); PROC(XImage_GetWidth); PROC(XImage_GetImageSrc); PROC(XImage_Destroy);
#undef PROC
            require(XC_GetHandleCount() == 0, "reload starts with empty registry");
            require(XInitXCGUI(d2d ? TRUE : FALSE) && (XC_IsEnableD2D() != FALSE) == d2d, "actual requested backend");
            const int baseline = XC_GetHandleCount();
            const std::uint32_t pixel = 0xff123456u;
            HIMAGE source = XImgSrc_LoadFromData(&pixel, 1, 1);
            require(source && XImgSrc_GetRefCount(source) == 0, "caller source initially refs0");
            const auto gp = XImgSrc_GetGdiplusBitmap(source), wic = XImgSrc_GetWicBitMap(source);
            std::vector<HIMAGE> frames, shared;
            std::set<HIMAGE> unique;
            for (const int count : {1000, 2000, 4000}) {
                while (XC_GetHandleCount() < count) {
                    HIMAGE frame = XImage_LoadSrc(reinterpret_cast<HIMAGE>(static_cast<std::uintptr_t>(999999)));
                    require(frame != nullptr && unique.insert(frame).second, "fill distinct live frame slots");
                    frames.push_back(frame);
                }
                HIMAGE frame = XImage_LoadSrc(source);
                // This exact statement is RED against the public299 fixed table.
                require(frame != nullptr, "LoadSrc must grow registry past initial/current capacity");
                frames.push_back(frame); shared.push_back(frame);
                require(unique.insert(frame).second && XC_GetHandleCount() == count + 1, "growth creates exactly one new slot");
                require(XObj_GetType(source) == static_cast<XC_OBJECT_TYPE>(82) &&
                        XObj_GetTypeBase(source) == static_cast<XC_OBJECT_TYPE>(82), "existing source survives growth");
                require(XImgSrc_GetRefCount(source) == static_cast<int>(shared.size()), "successful frame commits one source ref");
                require(XImgSrc_GetGdiplusBitmap(source) == gp && XImgSrc_GetWicBitMap(source) == wic,
                        "growth leaves existing native pointer unchanged");
                require(ReadImagePixels(gp, wic).pixels == std::vector<std::uint32_t>{pixel}, "existing native pixels survive growth");
                require(XImage_GetImageSrc(frame) == source && XImage_GetWidth(frame) == 1 &&
                        XC_IsHXCGUI(frame, static_cast<XC_OBJECT_TYPE>(88)), "high handle resolves type and shared source");
                std::printf("OBS|cycle=%d|live=%d|source_type=82|source_refs=%zu|pixel=%08x\n", cycle, count + 1, shared.size(), pixel);
            }
            // Free slots spread below/above the old boundary and allocate again.
            for (const std::size_t index : {100u, 1500u, 3500u}) {
                HIMAGE old = frames[index]; XImage_Destroy(old); unique.erase(old);
                require(XObj_GetType(old) == XC_ERROR, "unregistered low/high slot no longer resolves");
                frames[index] = nullptr;
            }
            for (int i = 0; i < 3; ++i) {
                HIMAGE replacement = XImage_LoadSrc(reinterpret_cast<HIMAGE>(static_cast<std::uintptr_t>(999999)));
                require(replacement && unique.insert(replacement).second, "released capacity remains reusable without live alias");
                frames.push_back(replacement);
            }
            require(XC_GetHandleCount() == 4001, "reallocation restores live count");
            const std::uint32_t replacement[] = {0xff112233u, 0xff445566u};
            require(XImgSrc_ModifyData(source, replacement, 2, 1), "source replacement after multiple growths");
            for (auto frame : shared) { require(XImage_GetWidth(frame) == 2, "old and high frames retain shared live source"); }
            for (auto frame : frames) { if (frame) { XImage_Destroy(frame); } }
            require(XObj_GetType(source) == XC_ERROR && XC_GetHandleCount() == baseline, "all grown slots and final source cleaned");
            // Multiple further create/destroy rounds exercise registry capacity reuse.
            for (int i = 0; i < 4100; ++i) {
                HIMAGE frame = XImage_LoadSrc(reinterpret_cast<HIMAGE>(static_cast<std::uintptr_t>(999999)));
                require(frame != nullptr, "capacity usable after complete cleanup"); XImage_Destroy(frame);
            }
            require(XC_GetHandleCount() == baseline, "reused slots clean");
            XExitXCGUI(); require(FreeLibrary(module) != FALSE, "FreeLibrary after grown registry cleanup");
            require(test_support::absent(original ? L"XCGUI.dll" : L"XCGUI_rebuilt.dll"), "module really unloaded");
            std::printf("OBS|cycle=%d|cleanup=0|unloaded=1\n", cycle);
        }
        std::printf("RESULT=PASS checks=%d failures=0\n", test_support::checks); return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL image registry: %s\n", error.what()); return 1;
    }
}
