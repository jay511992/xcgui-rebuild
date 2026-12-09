// Public scenarios. Each expected state is independent of the renderer implementation.
static void set_mode(HIMAGE frame, int mode) {
    const BOOL changed = mode == 2 ? p_XImage_SetDrawTypeAdaptive(frame, 2, 2, 2, 2) :
        p_XImage_SetDrawType(frame, static_cast<image_draw_type_>(mode));
    check(changed == TRUE, "mode accepted");
    check(static_cast<int>(p_XImage_GetDrawType(frame)) == mode &&
        p_XImage_IsStretch(frame) == (mode == 1) && p_XImage_IsAdaptive(frame) == (mode == 2) &&
        p_XImage_IsTile(frame) == (mode == 3), "mode predicates exact");
}
static void contract(Context& c) {
    const int widths[] = {12, 128, 13}, heights[] = {8, 32, 9};
    for (int i = 0; i < 3; ++i) {
        const auto data = pattern(widths[i], heights[i]);
        c.sources[i] = p_XImgSrc_LoadFromData(data.data(), widths[i], heights[i]); need(c.sources[i] != nullptr, "source");
        p_XImgSrc_AddRef(c.sources[i]); c.frames[i] = p_XImage_LoadSrc(c.sources[i]); need(c.frames[i] != nullptr, "frame");
        p_XImage_AddRef(c.frames[i]);
        native_pixels[c.sources[i]] = ReadImagePixels(p_XImgSrc_GetGdiplusBitmap(c.sources[i]), p_XImgSrc_GetWicBitMap(c.sources[i])).pixels;
        c.state("new" + std::to_string(i), c.frames[i]);
    }
    auto frame = c.frames[0];
    c.adapter = adapter_for(frame);
    c.window = p_XWnd_Create(80, 80, 360, 260, L"Image draw modes acceptance", nullptr, 0); need(c.window != nullptr, "window");
    c.hwnd = p_XWnd_GetHWND(c.window); need(IsWindow(c.hwnd) != FALSE, "real HWND");
    const int origin = origin_suite || origin_controls ? 17 : 16;
    c.list = p_XListView_Create(origin, origin, 240, 180, c.window); need(c.list != nullptr, "ListView");
    need(p_XListView_SetItemTemplate(c.list, item_template(64, 48)) != FALSE, "template transfer");
    p_XListView_SetGroupHeight(c.list, 24); p_XListView_SetItemSize(c.list, 96, 80);
    p_XListView_EnableTemplateReuse(c.list, TRUE); p_XListView_BindAdapter(c.list, c.adapter);
    ShowWindow(c.hwnd, SW_SHOWNOACTIVATE);
    if (origin_suite) {
        // Exactly the reviewer's four 144-DPI cases; frozen original BMPs are reused.
        c.dpi = 144; p_XWnd_SetDPI(c.window, 144);
        for (int mode : {1, 2, 3, 4}) {
            auto image = c.frames[mode == 4 ? 1 : 0];
            c.replace(image); set_mode(image, mode);
            c.capture("odd-origin144-" + std::to_string(mode), image);
        }
        return;
    }
    if (origin_controls) {
        for (int dpi : {96, 144}) {
            c.dpi = dpi; p_XWnd_SetDPI(c.window, dpi);
            for (int mode : {1, 2, 3, 4, 5}) {
                if (dpi == 144 && mode != 5) continue;
                auto image = c.frames[mode == 4 ? 1 : 0];
                c.replace(image); set_mode(image, mode);
                c.capture("odd-origin" + std::to_string(dpi) + "-" + std::to_string(mode), image);
            }
        }
        return;
    }
    if (geometry_suite) {
        for (int dpi : {96, 144}) {
            c.dpi = dpi; p_XWnd_SetDPI(c.window, dpi);
            for (int tiny : {1, 0}) {
                const int width = tiny ? 4 : 65, height = tiny ? 3 : 49;
                need(p_XListView_SetItemTemplate(c.list, item_template(width, height)) != FALSE, "geometry template");
                p_XListView_RefreshData(c.list);
                for (int mode = 0; mode <= 5; ++mode) {
                    auto image = c.frames[mode == 4 ? 1 : 0];
                    c.replace(image); set_mode(image, mode);
                    const auto name = std::string(tiny ? "tiny" : "odd") + std::to_string(dpi) + "-" + std::to_string(mode);
                    c.capture(name, image);
                    auto picture = p_XListView_GetTemplateObject(c.list, 0, 0, 101); RECT actual{}; shape_rect(picture, &actual);
                    check(actual.right - actual.left == width && actual.bottom - actual.top == height, "actual target dimensions");
                }
            }
        }
        return;
    }
    if (!supplement) {
        // This suite consumes already frozen r3 originals; never re-probe the original.
        c.capture("default", frame);
        p_XImage_EnableCenter(frame, FALSE); c.capture("center-off", frame);
        p_XImage_EnableCenter(frame, 2); c.capture("center-raw2", frame);
        p_XImage_EnableCenter(frame, TRUE);
        for (const auto& step : {std::pair<const char*, int>{"stretch", 1}, {"tile", 3},
                 {"fixed-ratio-small", 4}, {"border-unconfigured", 5}, {"adaptive", 2}}) {
            set_mode(frame, step.second); c.capture(step.first, frame);
        }
        check(p_XImage_SetDrawTypeAdaptive(frame, 1, 1, 3, 2) == TRUE, "asymmetric margins accepted");
        c.capture("adaptive-asymmetric", frame);
        set_mode(frame, 2); set_mode(frame, 5); c.capture("adaptive-border", frame);
        check(p_XImage_SetDrawTypeAdaptive(frame, 0, 0, 0, 0) == TRUE, "zero margins accepted");
        c.capture("adaptive-zero", frame);
        c.dpi = 144; p_XWnd_SetDPI(c.window, 144); p_XImage_EnableCenter(frame, FALSE);
        for (const auto& step : {std::pair<const char*, int>{"dpi144-stretch", 1},
                  {"dpi144-tile", 3}, {"dpi144-adaptive", 2}}) {
            set_mode(frame, step.second); c.capture(step.first, frame);
        }
        c.dpi = 96; p_XWnd_SetDPI(c.window, 96);
        c.replace(c.frames[1]); set_mode(c.frames[1], 4); c.capture("large-fixed-ratio", c.frames[1]);
        p_XImage_EnableCenter(c.frames[1], FALSE); c.capture("large-fixed-ratio-center-off", c.frames[1]);
        return;
    }
    // Rejected enum must leave mode, margins, source, raw center and refs unchanged.
    for (int previous = 0; previous <= 5; ++previous) {
        set_mode(frame, previous); p_XImage_EnableCenter(frame, -7);
        for (int invalid : {-1, 2, 6, (-2147483647 - 1), 2147483647}) {
            const auto refs = p_XImage_GetRefCount(frame);
            const auto source_refs = p_XImgSrc_GetRefCount(c.sources[0]);
            const auto label = "reject" + std::to_string(previous) + "-" + std::to_string(invalid);
            const BOOL accepted = p_XImage_SetDrawType(frame, static_cast<image_draw_type_>(invalid));
            observe(label + ".return", accepted); c.state(label, frame);
            check(accepted == FALSE && static_cast<int>(p_XImage_GetDrawType(frame)) == previous &&
                  p_XImage_IsCenter(frame) == -7 && p_XImage_GetRefCount(frame) == refs &&
                  p_XImgSrc_GetRefCount(c.sources[0]) == source_refs, "rejected enum preserves state and ownership");
        }
    }
    c.capture("rejected-border", frame);
    c.peer = p_XImage_LoadSrc(c.sources[0]); need(c.peer != nullptr, "same-source peer"); p_XImage_AddRef(c.peer);
    c.state("peer-default", c.peer); c.state("main-independent", frame);
    check(p_XImage_GetDrawType(c.peer) == image_draw_type_default && p_XImage_IsCenter(c.peer) == TRUE,
          "new frame state independent");
    p_XImage_Release(c.peer); c.peer = nullptr;
    p_XImage_EnableCenter(frame, TRUE);
    struct Margins { const char* name; int left, top, right, bottom; };
    const Margins margins[] = {{"negative", -1, -2, -3, -1}, {"mixed", -1, 2, 3, -2},
        {"oversized-left", 13, 9, 3, 2}, {"oversized-right", 2, 2, 14, 10},
        {"source-edge", 12, 8, 0, 0}, {"asymmetric", 1, 1, 3, 2}};
    for (int dpi : {96, 144}) {
        c.dpi = dpi; p_XWnd_SetDPI(c.window, dpi);
        for (const auto& m : margins) {
            const auto name = std::string(m.name) + std::to_string(dpi);
            observe(name + ".return", p_XImage_SetDrawTypeAdaptive(frame, m.left, m.top, m.right, m.bottom));
            c.capture(name, frame);
        }
        need(p_XListView_SetItemTemplate(c.list, item_template(4, 3)) != FALSE, "small destination");
        set_mode(frame, 2); c.capture("small-adaptive" + std::to_string(dpi), frame);
        set_mode(frame, 5); c.capture("small-border" + std::to_string(dpi), frame);
        need(p_XListView_SetItemTemplate(c.list, item_template(64, 48)) != FALSE, "restore target");
        if (dpi == 144) {
            c.capture("border144", frame);
            c.replace(c.frames[1]); set_mode(c.frames[1], 4); c.capture("large-ratio144", c.frames[1]);
            c.replace(frame);
        }
    }
    c.replace(c.frames[2]); frame = c.frames[2];
    // Genuine alpha compositing and an outer ListView clip, all six dispatches.
    for (int dpi : {96, 144}) {
        c.dpi = dpi; p_XWnd_SetDPI(c.window, dpi);
        for (int mode = 0; mode <= 5; ++mode) {
            set_mode(frame, mode); c.capture("alpha" + std::to_string(dpi) + "-" + std::to_string(mode), frame);
        }
        RECT clipped{16, 16, 256, 71}; p_XEle_SetRect(c.list, &clipped, TRUE, adjustLayout_all, 0);
        for (int mode = 0; mode <= 5; ++mode) {
            set_mode(frame, mode); c.capture("clip" + std::to_string(dpi) + "-" + std::to_string(mode), frame);
        }
        RECT restored{16, 16, 256, 196}; p_XEle_SetRect(c.list, &restored, TRUE, adjustLayout_all, 0);
    }
    c.dpi = 96; p_XWnd_SetDPI(c.window, 96);
    set_mode(frame, 3); p_XListView_RefreshItem(c.list, 0, 0); c.capture("refresh-tile", frame);
    for (int i = 0; i < 24; ++i) need(p_XAdListView_Item_AddItemImage(c.adapter, 0, frame, -1) == i + 1, "scroll items");
    c.redraw(); check(p_XSView_ScrollPosV(c.list, 12) != FALSE, "scroll away"); c.redraw();
    int first = -1, last = -1, bg = -1, bi = -1, eg = -1, ei = -1;
    p_XListView_GetVisibleItemRange(c.list, &first, &last, &bg, &bi, &eg, &ei);
    need(bg == 0 && bi + 2 <= ei, "fully visible reused row");
    set_mode(frame, 2); c.capture("reuse-adaptive", frame, bi + 2);
    p_XSView_ScrollPosV(c.list, 0); c.capture("reuse-return", frame);
    auto other = adapter_for(c.frames[1]);
    p_XAd_Release(c.adapter); p_XListView_BindAdapter(c.list, other); c.adapter = other;
    frame = c.frames[1]; set_mode(frame, 4); c.capture("rebound-ratio", frame);
    // Warm the exact mode sequence before recording steady-state resource use.
    for (int i = 0; i < 6; ++i) { set_mode(frame, i); c.redraw(); }
    GdiFlush(); const DWORD gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    const DWORD user = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    DWORD handles = 0; need(GetProcessHandleCount(GetCurrentProcess(), &handles) != FALSE, "process handle baseline");
    for (int i = 0; i < 128; ++i) { set_mode(frame, i % 6); p_XWnd_Redraw(c.window, TRUE); }
    GdiFlush(); DWORD after = 0; GetProcessHandleCount(GetCurrentProcess(), &after);
    observe("paint-loop.count", 128);
    observe("paint-loop.gdi-delta", static_cast<int>(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS)) - static_cast<int>(gdi));
    observe("paint-loop.user-delta", static_cast<int>(GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS)) - static_cast<int>(user));
    observe("paint-loop.handle-delta", static_cast<int>(after) - static_cast<int>(handles));
    check(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == gdi &&
        GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS) == user && after == handles, "mode switching resources stable");
}
