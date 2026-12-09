int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    Context c; HMODULE module = nullptr; bool initialized = false, com = false, unloaded = false;
    HIMAGE retained_sources[2]{}; std::intptr_t retained[2]{}; std::string role = "rebuilt";
    try {
        need(argc == 7, "DLL evidence backend fixtures resource-DLL exports|contract|window|resource-unload|clip|clip-resource-unload");
        const std::wstring suite(argv[6]);
        need(suite == L"exports" || suite == L"contract" || suite == L"window" || suite == L"resource-unload" ||
             suite == L"clip" || suite == L"clip-resource-unload", "known suite");
        clip_suite = suite == L"clip" || suite == L"clip-resource-unload";
        early_resource_unload = suite == L"resource-unload" || suite == L"clip-resource-unload";
        window_suite = suite == L"window" || early_resource_unload || clip_suite;
        const std::filesystem::path path(argv[1]); need(path.is_absolute(), "absolute DLL path");
        c.output = std::filesystem::absolute(argv[2]); std::filesystem::create_directories(c.output);
        fixture_directory = std::filesystem::absolute(argv[4]); resource_path = std::filesystem::absolute(argv[5]);
        const std::wstring backend(argv[3]); need(backend == L"gdi" || backend == L"wic", "known backend"); c.wic = backend == L"wic";
        const bool original = _wcsicmp(path.filename().c_str(), L"XCGUI.dll") == 0;
#ifdef IMAGE_ADAPTIVE_INPUTS_LINKED
        need(!original && test_support::absent(L"XCGUI.dll"), "linked rebuilt isolation");
        role = "linked"; module = GetModuleHandleW(L"XCGUI_rebuilt.dll");
        wchar_t actual[32768]{}; need(GetModuleFileNameW(module, actual, 32768) != 0 && std::filesystem::equivalent(path, actual), "linked package path");
#else
        need(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "isolated process");
        if (original) {
            role = "original";
            need(test_support::digest_file(path) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "fixed original gate");
            std::puts("ORIGINAL_LOAD|sha256=fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d");
        }
        module = LoadLibraryW(path.c_str());
#endif
        need(module != nullptr, "load target DLL"); std::printf("ROLE|%s\n", role.c_str());
        int missing = 0;
        for (const auto& entry : {std::pair<const char*, int>{"XImage_LoadMemoryAdaptive", 964}, {"XImage_LoadResAdaptive", 967}}) {
            auto symbol = GetProcAddress(module, entry.first);
            if (!symbol) { ++missing; std::printf("MISSING|%s|%d\n", entry.first, entry.second); }
            else {
                check(symbol == GetProcAddress(module, MAKEINTRESOURCEA(entry.second)), std::string("ordinal ") + entry.first);
                std::printf("ORDINAL|%s|%d\n", entry.first, entry.second);
            }
        }
        need(missing == 0, "required adaptive input exports missing");
        if (suite != L"exports") {
#ifndef IMAGE_ADAPTIVE_INPUTS_LINKED
#define LOAD(name) p_##name.fn = reinterpret_cast<decltype(p_##name.fn)>(GetProcAddress(module, #name)); need(p_##name.fn != nullptr, "missing " #name);
            APIS(LOAD)
#undef LOAD
#endif
            if (original) {
                shape_rect = reinterpret_cast<decltype(shape_rect)>(GetProcAddress(module, "XShape_GetRect"));
                auto suppress = reinterpret_cast<decltype(&::XC_EnableErrorMessageBox)>(GetProcAddress(module, "XC_EnableErrorMessageBox"));
                need(shape_rect && suppress, "original shape observation and diagnostics"); suppress(FALSE);
            } else shape_rect = reinterpret_cast<decltype(shape_rect)>(p_XEle_GetRect.fn);
            ImmDisableIME(GetCurrentThreadId()); need(InitializeImageConsumerCom(), "consumer COM"); com = true;
            need(p_XInitXCGUI(c.wic ? TRUE : FALSE) != FALSE, "backend initialization"); initialized = true;
            const int baseline = p_XC_GetHandleCount(); contract(c);
            if (c.wic) {
                for (int i = 0; i < 2; ++i) {
                    retained_sources[i] = c.sources[i * 2];
                    retained[i] = p_XImgSrc_GetWicBitMap(retained_sources[i]);
                    need(retained[i] != 0, "native WIC hold"); RetainImageWic(retained[i]);
                }
            }
            if (c.window) {
                p_XWnd_DestroyWindow(c.window); c.window = nullptr; pump();
                observe("cleanup.window", IsWindow(c.hwnd) == FALSE, ",", p_XObj_GetType(c.list));
            }
            if (c.adapter) { p_XAd_Release(c.adapter); c.adapter = nullptr; }
            for (int i = 0; i < 3; ++i) {
                c.state("cleanup" + std::to_string(i), c.frames[i]);
                p_XImage_Release(c.frames[i]); c.frames[i] = nullptr;
                p_XImgSrc_Release(c.sources[i]); c.sources[i] = nullptr;
            }
            observe("cleanup.handles-delta", p_XC_GetHandleCount() - baseline);
            check(p_XC_GetHandleCount() == baseline, "all handles recovered");
        }
    } catch (const std::exception& error) { ++failures; std::printf("ERROR|%s\n", error.what()); }
    if (c.window && p_XWnd_DestroyWindow.fn) { p_XWnd_DestroyWindow(c.window); pump(); }
    if (c.adapter && p_XAd_Release.fn) p_XAd_Release(c.adapter);
    for (int i = 0; i < 3; ++i) {
        if (c.frames[i] && p_XImage_Release.fn) p_XImage_Release(c.frames[i]);
        if (c.sources[i] && p_XImgSrc_Release.fn) p_XImgSrc_Release(c.sources[i]);
    }
    if (initialized) p_XExitXCGUI();
#ifdef IMAGE_ADAPTIVE_INPUTS_LINKED
    check(module && !test_support::absent(L"XCGUI_rebuilt.dll"), "linked import still mapped");
#else
    if (module) { unloaded = FreeLibrary(module) && test_support::absent(std::filesystem::path(argv[1]).filename().c_str()); check(unloaded, "actual DLL unload"); }
#endif
    for (int i = 0; i < 2; ++i) if (retained[i]) {
        const auto prefix = std::string(i ? "cleanup.resource" : "cleanup.memory");
        const bool readable = ReadImagePixels(0, retained[i]).pixels == native_pixels.at(retained_sources[i]);
        observe(prefix + ".wic-readable", readable); check(readable, "native WIC readable after teardown");
        const auto refs = ReleaseImageWic(retained[i]); observe(prefix + ".wic-release", refs); check(refs == 0, "native WIC refs recovered");
    }
    if (c.resource_module) need(FreeLibrary(c.resource_module) != FALSE, "resource module released after final native read");
    if (com) UninitializeImageConsumerCom();
    std::printf("UNLOAD|%d\n", unloaded);
    for (const auto& e : calls) std::printf("CALL|%s|%u\n", e.first.c_str(), e.second);
    receipt(c, role, unloaded);
    std::printf("RESULT=%s|checks=%u|failures=%u\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
