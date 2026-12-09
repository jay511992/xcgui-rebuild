// Both new loaders must publish independent native frames, then real type63 consumers.
static std::vector<char> read_fixture(const char* name) {
    std::ifstream input(fixture_directory / name, std::ios::binary | std::ios::ate);
    need(bool(input), "open encoded fixture");
    const auto size = input.tellg(); input.seekg(0);
    std::vector<char> data(static_cast<std::size_t>(size)); input.read(data.data(), size);
    need(bool(input), "read encoded fixture"); return data;
}
struct EncodedInput {
    BYTE* allocation = nullptr;
    void* data = nullptr;
    explicit EncodedInput(const std::vector<char>& bytes) {
        SYSTEM_INFO info{}; GetSystemInfo(&info);
        const auto pages = (bytes.size() + info.dwPageSize - 1) / info.dwPageSize * info.dwPageSize;
        allocation = static_cast<BYTE*>(VirtualAlloc(nullptr, pages + info.dwPageSize,
            MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        need(allocation != nullptr, "guarded input"); data = allocation + pages - bytes.size();
        std::memcpy(data, bytes.data(), bytes.size()); DWORD old = 0;
        need(VirtualProtect(allocation, pages, PAGE_READONLY, &old) != FALSE, "read-only encoded input");
        need(VirtualProtect(allocation + pages, info.dwPageSize, PAGE_NOACCESS, &old) != FALSE, "encoded end guard");
    }
    ~EncodedInput() { if (allocation) VirtualFree(allocation, 0, MEM_RELEASE); }
};
struct Margins { const char* name; int left, top, right, bottom; };
static HIMAGE load_memory(const char* file, const Margins& margin) {
    const auto data = read_fixture(file); EncodedInput input(data);
    // Guarded caller buffer is gone before any native pixel read or paint.
    return p_XImage_LoadMemoryAdaptive(input.data, static_cast<int>(data.size()),
        margin.left, margin.top, margin.right, margin.bottom);
}
static HIMAGE load_resource(int id, const wchar_t* type, HMODULE module, const Margins& margin) {
    return p_XImage_LoadResAdaptive(id, type, margin.left, margin.top, margin.right, margin.bottom, module);
}
static void track_frame(Context& c, const std::string& name, HIMAGE frame) {
    need(frame != nullptr, "successful adaptive frame");
    const auto source = p_XImage_GetImageSrc(frame);
    check(p_XObj_GetType(frame) == 88 && p_XObj_GetType(source) == 82, "real frame and source");
    check(p_XImage_GetRefCount(frame) == 0 && p_XImgSrc_GetRefCount(source) == 1, "initial ownership");
    check(p_XImage_GetDrawType(frame) == image_draw_type_adaptive && p_XImage_IsCenter(frame) == TRUE &&
        p_XImage_IsAdaptive(frame) == TRUE && p_XImage_IsStretch(frame) == FALSE && p_XImage_IsTile(frame) == FALSE,
        "new adaptive mode and default center");
    const auto native = ReadImagePixels(p_XImgSrc_GetGdiplusBitmap(source), p_XImgSrc_GetWicBitMap(source));
    check(native.width == 3 && native.height == 2 && native.premultiplied == c.wic, "native dimensions/backend");
    native_pixels[source] = native.pixels;
    c.state(name, frame);
}
static void contract(Context& c) {
    const Margins ordinary{"asymmetric", 1, 0, 2, 1};
    c.frames[0] = load_memory("pixels.png", ordinary);
    c.frames[1] = load_memory("pixels24.bmp", ordinary);
    HMODULE resource = LoadLibraryExW(resource_path.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE);
    need(resource != nullptr, "load resource-only DLL");
    c.frames[2] = load_resource(201, L"PNG", resource, ordinary);
    // Original WIC borrows resource bytes. Normal oracle use holds the module
    // through the final native read; the separate early-unload suite tests the
    // rebuilt decoder's already-accepted owning-stream guarantee.
    if (early_resource_unload) need(FreeLibrary(resource) != FALSE, "resource module freed before native read");
    else c.resource_module = resource;
    for (int i = 0; i < 3; ++i) {
        track_frame(c, "initial" + std::to_string(i), c.frames[i]);
        c.sources[i] = p_XImage_GetImageSrc(c.frames[i]);
        p_XImage_AddRef(c.frames[i]); p_XImgSrc_AddRef(c.sources[i]);
    }
    // PNG/BMP encoded routes and EXE/DLL resources exercise accepted input formats.
    for (const char* file : {"pixels8.bmp", "pixels32.bmp"}) {
        auto frame = load_memory(file, ordinary); track_frame(c, file, frame); p_XImage_Destroy(frame);
    }
    for (int module_kind : {0, 1, 2}) {
        HMODULE module = module_kind == 2 ? LoadLibraryExW(resource_path.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE) :
            (module_kind == 1 ? GetModuleHandleW(nullptr) : nullptr);
        need(module_kind != 2 || module != nullptr, "resource module loaded");
        for (int index = 1; index <= 5; ++index) {
            const int id = (module_kind == 2 ? 200 : 100) + index;
            std::wstring mutable_type = index == 1 ? L"PNG" : L"CUSTOM_IMAGE";
            const wchar_t* type = index <= 2 ? mutable_type.c_str() : MAKEINTRESOURCEW(index == 3 ? 10 : index == 4 ? 250 : 2);
            auto frame = load_resource(id, type, module, ordinary);
            const auto label = "resource" + std::to_string(module_kind) + "-" + std::to_string(id);
            observe(label + ".created", frame != nullptr);
            std::fill(mutable_type.begin(), mutable_type.end(), L'!');
            if (frame) { track_frame(c, label, frame); p_XImage_Destroy(frame); }
        }
        if (module_kind == 2) need(FreeLibrary(module) != FALSE, "resource matrix DLL freed");
    }
    const int baseline = p_XC_GetHandleCount();
    const auto encoded = read_fixture("pixels.png"); const char corrupt[] = "not an image";
    const auto reject = [&](const char* name, HIMAGE frame) {
        observe(std::string("failure.") + name, frame != nullptr);
        check(frame == nullptr, std::string("rejected ") + name);
        if (frame) p_XImage_Destroy(frame);
        check(p_XC_GetHandleCount() == baseline, "decode/resource failure cleanup");
    };
    reject("null", p_XImage_LoadMemoryAdaptive(nullptr, 16, 1, 0, 2, 1));
    reject("zero", p_XImage_LoadMemoryAdaptive(encoded.data(), 0, 1, 0, 2, 1));
    reject("corrupt", p_XImage_LoadMemoryAdaptive(corrupt, static_cast<int>(sizeof(corrupt)), 1, 0, 2, 1));
    reject("truncated", p_XImage_LoadMemoryAdaptive(encoded.data(), 12, 1, 0, 2, 1));
    reject("missing-resource", load_resource(9999, L"PNG", nullptr, ordinary));
    reject("null-type", load_resource(101, nullptr, nullptr, ordinary));
    reject("wrong-type", load_resource(101, L"MISSING", nullptr, ordinary));
    reject("corrupt-resource", load_resource(106, L"PNG", nullptr, ordinary));
    reject("default-exe-only", load_resource(201, L"PNG", nullptr, ordinary));
    resource = LoadLibraryExW(resource_path.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE);
    need(resource != nullptr, "explicit failure module");
    reject("explicit-no-exe-fallback", load_resource(101, L"PNG", resource, ordinary));
    need(FreeLibrary(resource) != FALSE, "failure module cleanup");
    if (!window_suite) return;

    c.adapter = adapter_for(c.frames[0]);
    c.window = p_XWnd_Create(80, 80, 360, 260, L"Adaptive memory and resource inputs", nullptr, 0);
    need(c.window != nullptr, "window"); c.hwnd = p_XWnd_GetHWND(c.window);
    c.list = p_XListView_Create(16, 16, 240, 180, c.window); need(c.list != nullptr, "ListView");
    need(p_XListView_SetItemTemplate(c.list, item_template(64, 48)) != FALSE, "template");
    p_XListView_SetGroupHeight(c.list, 24); p_XListView_SetItemSize(c.list, 96, 80);
    p_XListView_EnableTemplateReuse(c.list, TRUE); p_XListView_BindAdapter(c.list, c.adapter);
    ShowWindow(c.hwnd, SW_SHOWNOACTIVATE);
    if (clip_suite) {
        const Margins zero{"zero", 0, 0, 0, 0};
        for (int input : {0, 2}) {
            auto frame = input == 0 ? load_memory("pixels.png", zero) : load_resource(101, L"PNG", nullptr, zero);
            const auto prefix = std::string(input == 0 ? "parent-clip-memory-" : "parent-clip-resource-");
            track_frame(c, prefix + "initial", frame); p_XImage_AddRef(frame); c.replace(frame);
            for (int dpi : {96, 144}) {
                c.dpi = dpi; p_XWnd_SetDPI(c.window, dpi);
                RECT viewport{16, 16, 64, 71};
                p_XEle_SetRect(c.list, &viewport, TRUE, 0, 0);
                p_XListView_RefreshData(c.list);
                const auto name = prefix + std::to_string(dpi);
                c.capture(name, frame);
                RECT actual{}, root{}, picture{};
                p_XEle_GetRect(c.list, &actual);
                p_XEle_GetRect(reinterpret_cast<HELE>(p_XListView_GetTemplateObject(c.list, 0, 0, 100)), &root);
                shape_rect(p_XListView_GetTemplateObject(c.list, 0, 0, 101), &picture);
                check(EqualRect(&actual, &viewport) != FALSE, "real parent viewport resized");
                check(picture.right - picture.left == 64 && picture.bottom - picture.top == 48 &&
                    actual.left + root.left + picture.right > actual.right &&
                    actual.top + root.top + picture.bottom > actual.bottom,
                    "full 64x48 type63 crosses both parent edges");
            }
            c.replace(c.frames[0]); p_XImage_Release(frame);
        }
        return;
    }
    const Margins margins[] = {{"asymmetric", 1, 0, 2, 1}, {"zero", 0, 0, 0, 0},
        {"negative", -1, -2, -1, -2}, {"oversized", 4, 3, 5, 4}};
    for (int input : {0, 1, 2}) for (const auto& margin : margins) {
        auto frame = input < 2 ? load_memory(input ? "pixels24.bmp" : "pixels.png", margin) :
            load_resource(101, L"PNG", nullptr, margin);
        const auto prefix = std::string(input == 0 ? "memory-png-" : input == 1 ? "memory-bmp-" : "resource-png-") + margin.name;
        track_frame(c, prefix, frame); p_XImage_AddRef(frame); c.replace(frame);
        for (int dpi : {96, 144}) {
            c.dpi = dpi; p_XWnd_SetDPI(c.window, dpi);
            for (bool tiny : {false, true}) {
                const int width = tiny ? 4 : 64, height = tiny ? 3 : 48;
                need(p_XListView_SetItemTemplate(c.list, item_template(width, height)) != FALSE, "actual target template");
                p_XListView_RefreshData(c.list);
                const auto name = prefix + "-" + std::to_string(dpi) + (tiny ? "-tiny" : "-normal");
                c.capture(name, frame);
                RECT rect{}; shape_rect(p_XListView_GetTemplateObject(c.list, 0, 0, 101), &rect);
                check(rect.right - rect.left == width && rect.bottom - rect.top == height, "actual 4x3 or 64x48 target");
            }
        }
        c.replace(c.frames[0]); p_XImage_Release(frame);
    }
    c.dpi = 96; p_XWnd_SetDPI(c.window, 96);
    need(p_XListView_SetItemTemplate(c.list, item_template(64, 48)) != FALSE, "restore geometry");
    p_XListView_RefreshData(c.list); c.capture("memory-after-refresh", c.frames[0]);
    c.replace(c.frames[2]); c.capture("dll-resource-after-replace", c.frames[2]);
    auto other = adapter_for(c.frames[1]);
    p_XAd_Release(c.adapter); p_XListView_BindAdapter(c.list, other); c.adapter = other;
    c.capture("bmp-after-rebind", c.frames[1]);
}
