int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc != 7) return 2; // DLL, evidence, backend, fixtures, modules, contract|window|clip
    Context c; HMODULE module = nullptr; bool initialized = false, com = false, unloaded = false;
    std::string role = "rebuilt";
    std::intptr_t retained[2]{}; ImagePixels retained_pixels[2];
    const fs::path path = fs::absolute(argv[1]);
    try {
        c.output = fs::absolute(argv[2]); fs::create_directories(c.output);
        c.fixtures = fs::absolute(argv[4]); c.modules = fs::absolute(argv[5]);
        const std::wstring suite(argv[6]);
        require(suite == L"contract" || suite == L"window" || suite == L"clip", "known suite");
        require(std::wstring(argv[3]) == L"gdi" || std::wstring(argv[3]) == L"wic", "known backend");
        c.wic = std::wstring(argv[3]) == L"wic";
        const bool original = _wcsicmp(path.filename().c_str(), L"XCGUI.dll") == 0;
#ifdef IMAGE_EXTRACT_ICON_LINKED
        require(!original && test_support::absent(L"XCGUI.dll"), "linked rebuilt isolation");
        role = "linked"; module = GetModuleHandleW(L"XCGUI_rebuilt.dll");
        wchar_t actual[32768]{};
        require(GetModuleFileNameW(module, actual, 32768) != 0 && fs::equivalent(path, actual), "linked package path");
#else
        require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "isolated process");
        if (original) {
            role = "original";
            require(test_support::digest_file(path) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "fixed original gate");
            std::puts("ORIGINAL_LOAD|sha256=fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d");
        }
        module = LoadLibraryW(path.c_str());
#endif
        require(module != nullptr, "load exact target DLL"); std::printf("ROLE|%s\n", role.c_str());
        for (const auto& entry : {std::pair<const char*, int>{"XImgSrc_LoadFromExtractIcon", 1000}, {"XImage_LoadFromExtractIcon", 959}}) {
            auto symbol = GetProcAddress(module, entry.first);
            require(symbol && symbol == GetProcAddress(module, MAKEINTRESOURCEA(entry.second)), "required original ordinal/name");
            std::printf("ORDINAL|%s|%d\n", entry.first, entry.second);
        }
#ifndef IMAGE_EXTRACT_ICON_LINKED
#define LOAD(name) p_##name.fn = reinterpret_cast<decltype(p_##name.fn)>(GetProcAddress(module, #name)); require(p_##name.fn != nullptr, "missing " #name);
        APIS(LOAD)
#undef LOAD
#endif
        if (original) {
            shape_rect = reinterpret_cast<decltype(shape_rect)>(GetProcAddress(module, "XShape_GetRect"));
            auto suppress = reinterpret_cast<decltype(&::XC_EnableErrorMessageBox)>(GetProcAddress(module, "XC_EnableErrorMessageBox"));
            require(shape_rect && suppress, "original shape observation and diagnostics"); suppress(FALSE);
        } else shape_rect = reinterpret_cast<decltype(shape_rect)>(p_XEle_GetRect.fn);
        ImmDisableIME(GetCurrentThreadId()); require(InitializeImageConsumerCom(), "consumer COM"); com = true;
        require(p_XInitXCGUI(c.wic ? TRUE : FALSE) != FALSE, "backend initialization"); initialized = true;
        require((p_XC_IsEnableD2D() != FALSE) == c.wic, "actual backend");
        const int baseline = p_XC_GetHandleCount(); contract(c);
        require(c.images.size() == 12, "complete dual-entry six-input matrix");
        if (suite != L"contract") windows(c, suite == L"clip");
        if (c.wic) for (int i = 0; i < 2; ++i) {
            const auto& image = c.images[static_cast<std::size_t>(i) * 6];
            retained[i] = p_XImgSrc_GetWicBitMap(image.source); require(retained[i] != 0, "native WIC hold");
            RetainImageWic(retained[i]); retained_pixels[i] = image.native;
        }
        if (c.window) {
            p_XWnd_DestroyWindow(c.window); c.window = nullptr; pump();
            observe("cleanup.window", IsWindow(c.hwnd) == FALSE, ",", p_XObj_GetType(c.list));
            check(IsWindow(c.hwnd) == FALSE && p_XObj_GetType(c.list) == XC_ERROR, "window and list destroyed");
        }
        if (c.adapter) { p_XAd_Release(c.adapter); c.adapter = nullptr; }
        for (auto& image : c.images) {
            c.state("cleanup-" + image.name, image);
            p_XImage_Release(image.frame); image.frame = nullptr;
            p_XImgSrc_Release(image.source); image.source = nullptr;
        }
        observe("cleanup.handles-delta", p_XC_GetHandleCount() - baseline);
        check(p_XC_GetHandleCount() == baseline, "all handles recovered");
    } catch (const std::exception& error) { ++failures; std::printf("ERROR|%s\n", error.what()); }
    if (c.window && p_XWnd_DestroyWindow.fn) { p_XWnd_DestroyWindow(c.window); pump(); }
    if (c.adapter && p_XAd_Release.fn) p_XAd_Release(c.adapter);
    for (auto& image : c.images) {
        if (image.frame && p_XImage_Release.fn) p_XImage_Release(image.frame);
        if (image.source && p_XImgSrc_Release.fn) p_XImgSrc_Release(image.source);
    }
    if (initialized) p_XExitXCGUI();
#ifdef IMAGE_EXTRACT_ICON_LINKED
    check(module && !test_support::absent(L"XCGUI_rebuilt.dll"), "linked import still mapped");
#else
    if (module) { unloaded = FreeLibrary(module) && test_support::absent(path.filename().c_str()); check(unloaded, "actual DLL unload"); }
#endif
    try {
        for (int i = 0; i < 2; ++i) if (retained[i]) {
            const auto prefix = std::string(i ? "cleanup.frame" : "cleanup.source");
            const auto actual = ReadImagePixels(0, retained[i]);
            const bool readable = actual.pixels == retained_pixels[i].pixels && actual.width == retained_pixels[i].width &&
                                  actual.height == retained_pixels[i].height;
            observe(prefix + ".wic-readable", readable); check(readable, "WIC after image/core/DLL teardown");
            const auto refs = ReleaseImageWic(retained[i]); retained[i] = 0;
            observe(prefix + ".wic-release", refs); check(refs == 0, "last native hold released");
        }
    } catch (const std::exception& error) { ++failures; std::printf("ERROR|%s\n", error.what()); }
    for (auto value : retained) if (value) ReleaseImageWic(value);
    if (com) UninitializeImageConsumerCom();
    std::printf("UNLOAD|%d\n", unloaded);
    for (const auto& entry : calls) std::printf("CALL|%s|%u\n", entry.first.c_str(), entry.second);
    std::ofstream out(c.output / "receipt.json");
    out << "{\n\"status\":\"" << (failures ? "FAIL" : "PASS") << "\",\"role\":\"" << role
        << "\",\"backend\":\"" << (c.wic ? "wic" : "gdi") << "\",\"checks\":" << checks
        << ",\"failures\":" << failures << ",\"unloaded\":" << (unloaded ? "true" : "false") << ",\n\"observations\":{";
    bool first = true;
    for (const auto& e : observations) { out << (first ? "" : ",") << "\n\"" << e.first << "\":\"" << e.second << "\""; first = false; }
    out << "\n},\"calls\":{"; first = true;
    for (const auto& e : calls) { out << (first ? "" : ",") << "\n\"" << e.first << "\":" << e.second; first = false; }
    out << "\n}}\n";
    if (!out) { ++failures; std::puts("ERROR|receipt output failed"); }
    std::printf("RESULT=%s|checks=%u|failures=%u\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
