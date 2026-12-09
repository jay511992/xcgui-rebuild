// Run the unchanged 34 center scenes, followed by transparent compositing,
// outer-list clipping and a warmed repeated-paint resource check.
#define IMAGE_RENDERER_REGRESSION
#include "image_center_test.cpp"

static void renderer_contract(Context& c) {
    auto pixels = pattern(13, 9);
    constexpr unsigned alpha[] = {0, 64, 128, 192, 255};
    for (std::size_t i = 0; i < pixels.size(); ++i)
        pixels[i] = (pixels[i] & 0xffffff) | (alpha[i % 5] << 24);
    auto source = p_XImgSrc_LoadFromData(pixels.data(), 13, 9);
    need(source != nullptr, "transparent source"); p_XImgSrc_AddRef(source);
    auto frame = p_XImage_LoadSrc(source);
    need(frame != nullptr, "transparent frame"); p_XImage_AddRef(frame);
    const auto native_before = ReadImagePixels(p_XImgSrc_GetGdiplusBitmap(source), p_XImgSrc_GetWicBitMap(source));
    c.replace(frame);
    need(p_XListView_SetItemTemplate(c.list, item_template(64, 48)) != FALSE, "alpha template");
    p_XImage_EnableCenter(frame, 2);
    auto capture = [&](const std::string& name) {
        c.redraw();
        auto root = p_XListView_GetTemplateObject(c.list, 0, 0, 100);
        auto picture = p_XListView_GetTemplateObject(c.list, 0, 0, 101);
        RECT r{}, p{}, l{};
        p_XEle_GetRect(reinterpret_cast<HELE>(root), &r); shape_rect(picture, &p); p_XEle_GetRect(c.list, &l);
        observe(name + ".root-rect", rect_text(r)); observe(name + ".picture-rect", rect_text(p));
        observe(name + ".list-rect", rect_text(l)); observe(name + ".dpi", c.dpi);
        observe(name + ".center", p_XImage_IsCenter(frame));
        observe(name + ".refs", p_XImage_GetRefCount(frame), ",", p_XImgSrc_GetRefCount(source));
        RECT sample{l.left+r.left+p.left, l.top+r.top+p.top, l.left+r.left+p.right, l.top+r.top+p.bottom};
        sample = {MulDiv(sample.left,c.dpi,96), MulDiv(sample.top,c.dpi,96),
                  MulDiv(sample.right,c.dpi,96), MulDiv(sample.bottom,c.dpi,96)};
        Capture screen(c.hwnd, c.output / (name + ".bmp")); screen.measure(name, sample);
        check(ReadImagePixels(p_XImgSrc_GetGdiplusBitmap(source), p_XImgSrc_GetWicBitMap(source)).pixels == native_before.pixels,
              name + " native unchanged");
    };
    for (int dpi : {96,144}) {
        c.dpi=dpi; p_XWnd_SetDPI(c.window,dpi);
        capture("alpha" + std::to_string(dpi));
    }
    const auto module = GetModuleHandleW(L"XCGUI_rebuilt.dll") ? GetModuleHandleW(L"XCGUI_rebuilt.dll") : GetModuleHandleW(L"XCGUI.dll");
    Tracked<decltype(&::XEle_SetRect)> set_rect{"XEle_SetRect", reinterpret_cast<decltype(&::XEle_SetRect)>(GetProcAddress(module, "XEle_SetRect"))};
    need(set_rect.fn != nullptr, "list rectangle API");
    RECT clipped{16,16,256,71};
    set_rect(c.list, &clipped, TRUE, adjustLayout_all, 0);
    for (int dpi : {96,144}) {
        c.dpi=dpi; p_XWnd_SetDPI(c.window,dpi);
        capture("outer-clip" + std::to_string(dpi));
    }
    RECT restored{16,16,256,196};
    set_rect(c.list,&restored,TRUE,adjustLayout_all,0);
    c.dpi=96; p_XWnd_SetDPI(c.window,96); c.redraw();
    // One redraw does not establish steady native-driver resource ownership.
    // Use the same fixed burst twice; initialization may occur in the first,
    // but any growth in the second fails before the measured 128-paint burst.
    for(int i=0;i<128;++i) p_XWnd_Redraw(c.window,TRUE);
    GdiFlush();
    const DWORD warm_gdi=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    const DWORD warm_user=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS);
    DWORD warm_handles=0; GetProcessHandleCount(GetCurrentProcess(), &warm_handles);
    for(int i=0;i<128;++i) p_XWnd_Redraw(c.window,TRUE);
    GdiFlush();
    const DWORD gdi_before=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    const DWORD user_before=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS);
    DWORD handles_before=0; GetProcessHandleCount(GetCurrentProcess(), &handles_before);
    observe("paint-warmup.count",256);
    observe("paint-warmup.gdi-delta",static_cast<int>(gdi_before)-static_cast<int>(warm_gdi));
    observe("paint-warmup.user-delta",static_cast<int>(user_before)-static_cast<int>(warm_user));
    observe("paint-warmup.handle-delta",static_cast<int>(handles_before)-static_cast<int>(warm_handles));
    check(gdi_before == warm_gdi && user_before == warm_user && handles_before == warm_handles,
          "paint warm-up resources stabilized");
    for(int i=0;i<128;++i) p_XWnd_Redraw(c.window,TRUE);
    GdiFlush();
    DWORD handles_after=0; GetProcessHandleCount(GetCurrentProcess(), &handles_after);
    const int gdi_delta=static_cast<int>(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS))-static_cast<int>(gdi_before);
    const int user_delta=static_cast<int>(GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS))-static_cast<int>(user_before);
    observe("paint-loop.count",128); observe("paint-loop.gdi-delta",gdi_delta); observe("paint-loop.user-delta",user_delta);
    observe("paint-loop.handle-delta",static_cast<int>(handles_after)-static_cast<int>(handles_before));
    check(gdi_delta == 0 && user_delta == 0 && handles_after == handles_before, "repeated paint resources recovered");
    c.replace(c.frames[2]);
    observe("alpha-cleanup.refs",p_XImage_GetRefCount(frame),",",p_XImgSrc_GetRefCount(source));
    p_XImage_Release(frame); p_XImgSrc_Release(source);
}
