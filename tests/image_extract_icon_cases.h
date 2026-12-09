static void load_image(Context& c, const fs::path& input, const std::string& name, bool direct_frame) {
    const auto copy = c.output / (fs::path(name).wstring() + input.extension().wstring());
    fs::copy_file(input, copy, fs::copy_options::overwrite_existing);
    const HIMAGE loaded = direct_frame ? p_XImage_LoadFromExtractIcon(copy.c_str()) : p_XImgSrc_LoadFromExtractIcon(copy.c_str());
    require(loaded != nullptr, "extract fixture icon");
    Image image; image.name = name;
    image.source = direct_frame ? p_XImage_GetImageSrc(loaded) : loaded;
    check(p_XObj_GetType(image.source) == 82 && p_XImgSrc_GetRefCount(image.source) == (direct_frame ? 1 : 0), "initial source refs0/frame hold");
    observe(name + ".initial-source-refs", p_XImgSrc_GetRefCount(image.source));
    image.frame = direct_frame ? loaded : p_XImage_LoadSrc(image.source);
    require(image.frame != nullptr, "source entry consumed through LoadSrc");
    check(p_XObj_GetType(image.frame) == 88 && p_XImage_GetRefCount(image.frame) == 0 &&
          p_XImgSrc_GetRefCount(image.source) == 1, "initial frame/source ownership");
    check(p_XImage_GetDrawType(image.frame) == 0 && p_XImage_IsCenter(image.frame) == TRUE, "default image draw state");
    image.provenance = file_text(p_XImgSrc_GetFile(image.source));
    const auto renamed = c.output / (fs::path(name).wstring() + L"-renamed.bin");
    fs::rename(copy, renamed); require(fs::remove(renamed), "input deleted before native read or drawing");
    image.native = ReadImagePixels(p_XImgSrc_GetGdiplusBitmap(image.source), p_XImgSrc_GetWicBitMap(image.source));
    check(image.native.width > 0 && image.native.height > 0 && image.native.premultiplied == c.wic, "actual native backend");
    std::ostringstream pixel_text;
    for (const auto pixel : image.native.pixels) { char hex[16]{}; sprintf_s(hex, "%08x,", pixel); pixel_text << hex; }
    observe(name + ".native-pixels", pixel_text.str());
    observe(name + ".file-deleted", !fs::exists(copy) && !fs::exists(renamed));
    c.state(name, image);
    p_XImage_AddRef(image.frame); p_XImgSrc_AddRef(image.source);
    c.images.push_back(std::move(image));
}
static void contract(Context& c) {
    for (bool direct_frame : {false, true}) {
        const auto prefix = std::string(direct_frame ? "frame-" : "source-");
        for (const char* name : {"group-first", "group-second", "mask-only", "zero-alpha"})
            load_image(c, c.fixtures / (std::string(name) + ".ico"), prefix + name, direct_frame);
        load_image(c, c.modules / "extract_icon_groups_exe.exe", prefix + "groups-exe", direct_frame);
        load_image(c, c.modules / "extract_icon_groups_dll.dll", prefix + "groups-dll", direct_frame);
        const int baseline = p_XC_GetHandleCount();
        const auto reject = [&](const char* name, const wchar_t* path) {
            const auto value = direct_frame ? p_XImage_LoadFromExtractIcon(path) : p_XImgSrc_LoadFromExtractIcon(path);
            observe(prefix + "failure-" + name, value != nullptr);
            check(value == nullptr, prefix + name + " rejected");
            if (value) { if (direct_frame) p_XImage_Destroy(value); else p_XImgSrc_Destroy(value); }
            check(p_XC_GetHandleCount() == baseline, "rejected file leaves no registry entries");
        };
        reject("null", nullptr); reject("empty", L"");
        reject("missing", (c.fixtures / "missing-icon.ico").c_str());
        reject("invalid", (c.fixtures / "invalid.ico").c_str());
        reject("text", (c.fixtures / "not-an-icon.txt").c_str());
        reject("directory", c.fixtures.c_str());
        reject("no-icon-exe", (c.modules / "extract_icon_empty_exe.exe").c_str());
        reject("no-icon-dll", (c.modules / "extract_icon_empty_dll.dll").c_str());
    }
}
static void windows(Context& c, bool clipped) {
    c.adapter = p_XAdListView_Create(); require(c.adapter != nullptr, "adapter"); p_XAd_AddRef(c.adapter);
    require(p_XAdListView_Group_AddColumn(c.adapter, L"title") == 0 &&
            p_XAdListView_Item_AddColumn(c.adapter, L"icon") == 0, "adapter columns");
    require(p_XAdListView_Group_AddItemText(c.adapter, L"Extracted icons", -1) == 0 &&
            p_XAdListView_Item_AddItemImage(c.adapter, 0, c.images[0].frame, -1) == 0, "adapter row");
    c.window = p_XWnd_Create(80, 80, 360, 260, L"ExtractIcon source and frame", nullptr, 0);
    require(c.window != nullptr, "real window"); c.hwnd = p_XWnd_GetHWND(c.window);
    c.list = p_XListView_Create(16, 16, 240, 180, c.window); require(c.list != nullptr, "real ListView");
    require(p_XListView_SetItemTemplate(c.list, item_template()) != FALSE, "type63 template");
    p_XListView_SetGroupHeight(c.list, 24); p_XListView_SetItemSize(c.list, 96, 80);
    p_XListView_EnableTemplateReuse(c.list, TRUE); p_XListView_BindAdapter(c.list, c.adapter);
    ShowWindow(c.hwnd, SW_SHOWNOACTIVATE);
    for (int dpi : {96, 144}) {
        c.dpi = dpi; p_XWnd_SetDPI(c.window, dpi);
        if (clipped) {
            RECT viewport{16, 16, 64, 71}; p_XEle_SetRect(c.list, &viewport, TRUE, 0, 0);
            p_XListView_RefreshData(c.list);
            for (std::size_t i : {0u, 6u}) {
                c.replace(c.images[i]);
                c.screenshot(c.images[i].name + "-clip-" + std::to_string(dpi), c.images[i], true);
            }
        } else {
            for (const auto& image : c.images) {
                c.replace(image);
                c.screenshot(image.name + "-" + std::to_string(dpi), image, false);
            }
            for (std::size_t i : {0u, 6u}) {
                c.replace(c.images[i]); p_XListView_RefreshData(c.list);
                c.screenshot(c.images[i].name + "-refresh-" + std::to_string(dpi), c.images[i], false);
                c.replace(c.images[i+1]);
                c.screenshot(c.images[i].name + "-replace-" + std::to_string(dpi), c.images[i+1], false);
            }
        }
    }
}
