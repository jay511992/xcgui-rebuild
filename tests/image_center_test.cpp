// Public image-center consumer. Original-only shape inspection uses XShape_GetRect;
// the rebuilt support path exposes the same stored rectangle through XEle_GetRect.
// CLI: <absolute-dll> <evidence-dir> <gdi|wic>. Dynamic builds really unload.
#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include "image_native_test.h"
#include <imm.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <sstream>
#include <string>

#define APIS(X) \
 X(XInitXCGUI) X(XExitXCGUI) X(XC_GetHandleCount) X(XObj_GetType) \
 X(XImage_EnableCenter) X(XImage_IsCenter) \
 X(XImgSrc_LoadFromData) X(XImgSrc_AddRef) X(XImgSrc_Release) X(XImgSrc_GetRefCount) \
 X(XImgSrc_GetWidth) X(XImgSrc_GetHeight) X(XImgSrc_GetGdiplusBitmap) X(XImgSrc_GetWicBitMap) \
 X(XImage_LoadSrc) X(XImage_AddRef) X(XImage_Release) X(XImage_GetRefCount) \
 X(XImage_GetWidth) X(XImage_GetHeight) X(XImage_GetImageSrc) \
 X(XWnd_Create) X(XWnd_GetHWND) X(XWnd_DestroyWindow) X(XWnd_Redraw) X(XWnd_SetDPI) \
 X(XAdListView_Create) X(XAd_AddRef) X(XAd_Release) X(XAdListView_Group_AddColumn) \
 X(XAdListView_Item_AddColumn) X(XAdListView_Group_AddItemText) \
 X(XAdListView_Item_AddItemImage) X(XAdListView_Item_SetImage) \
 X(XListView_Create) X(XListView_BindAdapter) X(XListView_SetItemSize) X(XListView_SetGroupHeight) \
 X(XListView_SetItemTemplate) X(XListView_GetTemplateObject) X(XListView_RefreshItem) \
 X(XListView_RefreshData) X(XListView_EnableTemplateReuse) X(XListView_GetVisibleItemRange) \
 X(XSView_ScrollPosV) X(XSView_GetViewPosV) \
 X(XTemp_Create) X(XTemp_CreateNode) X(XTemp_SetNodeAttribute) X(XTemp_AddNode) X(XTemp_AddNodeRoot) \
 X(XEle_GetRect)

static std::map<std::string, unsigned> calls;
template<class F> struct Tracked {
    const char* name;
    F fn;
    template<class... A> auto operator()(A... args) const -> decltype(fn(args...)) {
        ++calls[name]; return fn(args...);
    }
};
#ifdef IMAGE_CENTER_LINKED
#define DECLARE(name) static Tracked<decltype(&::name)> p_##name{#name, &::name};
#else
#define DECLARE(name) static Tracked<decltype(&::name)> p_##name{#name, nullptr};
#endif
APIS(DECLARE)
#undef DECLARE
static decltype(&::XShape_GetRect) shape_rect = nullptr;
static std::map<std::string, std::string> observations;
static unsigned checks = 0, failures = 0;
static void need(bool value, const char* label) { test_support::require(value, label); }
static void check(bool value, const std::string& label) {
    ++checks;
    if (!value) { ++failures; std::printf("FAIL|%s\n", label.c_str()); }
}
template<class... A> static void observe(const std::string& key, A... args) {
    std::ostringstream text; ((text << args), ...);
    need(observations.emplace(key, text.str()).second, "unique observation");
    std::printf("OBS|%s|%s\n", key.c_str(), text.str().c_str());
}
static std::string rect_text(RECT r) {
    std::ostringstream out; out << r.left << ',' << r.top << ',' << r.right << ',' << r.bottom; return out.str();
}
static void pump() {
    MSG msg{}; const auto until = GetTickCount64() + 35;
    do {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
            if (msg.message != WM_QUIT) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        Sleep(1);
    } while (GetTickCount64() < until);
}
static constexpr std::uint32_t palette[] = {
    0xffe5312d, 0xffeea422, 0xff2867e3, 0xffa049c7, 0xff20bbc5,
    0xffe86d9a, 0xff1fb870, 0xff765432, 0xff273849
};
static std::vector<std::uint32_t> pattern(int width, int height) {
    std::vector<std::uint32_t> result(width * height);
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        result[y * width + x] = palette[(y < 2 ? 0 : y >= height - 2 ? 2 : 1) * 3 +
                                        (x < 2 ? 0 : x >= width - 2 ? 2 : 1)];
        // Distinguish the one-pixel crop choice for an oversized image in an
        // odd target; a uniform center cannot prove the source position.
        if (width == 128 && x > 2 && x < width - 2 && y > 2 && y < height - 2 && x % 11 == 0)
            result[y * width + x] = palette[(x / 11) % 9];
    }
    return result;
}
struct Capture {
    int width = 0, height = 0;
    std::vector<std::uint32_t> pixels;
    Capture(HWND hwnd, const std::filesystem::path& path) {
        RECT r{}; need(GetClientRect(hwnd, &r) != FALSE, "client rectangle");
        width = r.right; height = r.bottom;
        BITMAPINFO info{}; info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = width; info.bmiHeader.biHeight = -height;
        info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
        auto dc = CreateCompatibleDC(nullptr); void* bits = nullptr;
        auto bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        need(dc && bitmap && bits, "capture DIB"); auto old = SelectObject(dc, bitmap);
        const auto captured = PrintWindow(hwnd, dc, PW_CLIENTONLY); GdiFlush();
        pixels.assign(static_cast<std::uint32_t*>(bits), static_cast<std::uint32_t*>(bits) + width * height);
        SelectObject(dc, old); DeleteObject(bitmap); DeleteDC(dc);
        need(captured != FALSE, "real HWND PrintWindow");
        BITMAPFILEHEADER header{}; header.bfType = 0x4d42;
        header.bfOffBits = sizeof(header) + sizeof(BITMAPINFOHEADER);
        header.bfSize = header.bfOffBits + width * height * 4;
        std::ofstream out(path, std::ios::binary);
        out.write(reinterpret_cast<const char*>(&header), sizeof(header));
        out.write(reinterpret_cast<const char*>(&info.bmiHeader), sizeof(info.bmiHeader));
        out.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size() * 4));
        need(bool(out), "complete BMP output");
    }
    void measure(const std::string& name, RECT sample) const {
        need(sample.left >= 0 && sample.top >= 0 && sample.right <= width && sample.bottom <= height, "bounded capture sample");
        int nonwhite = 0, counts[9]{}; RECT bounds{sample.right, sample.bottom, sample.left, sample.top};
        for (int y = sample.top; y < sample.bottom; ++y) for (int x = sample.left; x < sample.right; ++x) {
            const auto pixel = pixels[y * width + x] & 0xffffff;
            for (int i = 0; i < 9; ++i) if (pixel == (palette[i] & 0xffffff)) ++counts[i];
            if (pixel != 0xffffff) {
                ++nonwhite; bounds.left = std::min<LONG>(bounds.left, x); bounds.right = std::max<LONG>(bounds.right, x + 1);
                bounds.top = std::min<LONG>(bounds.top, y); bounds.bottom = std::max<LONG>(bounds.bottom, y + 1);
            }
        }
        if (!nonwhite) bounds = {};
        std::ostringstream colors; for (int i = 0; i < 9; ++i) colors << (i ? "," : "") << counts[i];
        observe(name + ".sample", rect_text(sample)); observe(name + ".bounds", rect_text(bounds));
        observe(name + ".nonwhite", nonwhite); observe(name + ".palette", colors.str());
        int outside = 0;
        for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
            if (x >= sample.left && x < sample.right && y >= sample.top && y < sample.bottom) continue;
            const auto rgb = pixels[y * width + x] & 0xffffff;
            if (std::any_of(std::begin(palette), std::end(palette), [rgb](auto p) { return (p & 0xffffff) == rgb; })) ++outside;
        }
        observe(name + ".outside-palette", outside);
        check(nonwhite > 0, name + " has real image pixels");
    }
};
static HTEMP item_template(int width, int height) {
    auto temp = p_XTemp_Create(listItemTemp_type_listView_item);
    auto root = p_XTemp_CreateNode(XC_ELE_LAYOUT), picture = p_XTemp_CreateNode(XC_SHAPE_PICTURE);
    need(temp && root && picture, "picture template");
    const auto attr = [](void* node, const wchar_t* key, const wchar_t* value) {
        need(p_XTemp_SetNodeAttribute(node, key, value) != FALSE, "template attribute");
    };
    attr(root, L"itemID", L"100"); attr(root, L"layout.width", L"fill"); attr(root, L"layout.height", L"fill");
    attr(picture, L"itemID", L"101");
    attr(picture, L"layout.width", std::to_wstring(width).c_str());
    attr(picture, L"layout.height", std::to_wstring(height).c_str());
    attr(picture, L"image", L"{binding field=icon}");
    need(p_XTemp_AddNode(root, picture) && p_XTemp_AddNodeRoot(temp, root), "attach picture");
    return temp;
}
struct Context {
    HWINDOW window = nullptr; HWND hwnd = nullptr; HELE list = nullptr; HXCGUI adapter = nullptr;
    HIMAGE sources[3]{}, frames[3]{}, peer = nullptr;
    int dpi = 96; bool wic = false;
    std::filesystem::path output;
    void state(const std::string& name, HIMAGE image) {
        const auto source = p_XImage_GetImageSrc(image);
        observe(name + ".center", p_XImage_IsCenter(image));
        observe(name + ".dimensions", p_XImage_GetWidth(image), ",", p_XImage_GetHeight(image), ";",
                p_XImgSrc_GetWidth(source), ",", p_XImgSrc_GetHeight(source));
        observe(name + ".refs", p_XImage_GetRefCount(image), ",", p_XImgSrc_GetRefCount(source));
        const auto actual = ReadImagePixels(p_XImgSrc_GetGdiplusBitmap(source), p_XImgSrc_GetWicBitMap(source));
        const bool same = actual.pixels == pattern(p_XImgSrc_GetWidth(source), p_XImgSrc_GetHeight(source));
        observe(name + ".native-unchanged", same); check(same, name + " unchanged source pixels");
    }
    void redraw() { p_XWnd_Redraw(window, TRUE); pump(); }
    void capture(const std::string& name, HIMAGE image, int item = 0) {
        redraw(); state(name, image);
        auto root = p_XListView_GetTemplateObject(list, 0, item, 100);
        auto picture = p_XListView_GetTemplateObject(list, 0, item, 101);
        check(p_XObj_GetType(root) == 53 && p_XObj_GetType(picture) == 63, name + " real type53/type63");
        RECT r{}, p{}, l{}; p_XEle_GetRect(reinterpret_cast<HELE>(root), &r); p_XEle_GetRect(list, &l);
        // Explicit test observation, not a new public shape API or a fallback.
        shape_rect(picture, &p);
        observe(name + ".root-rect", rect_text(r)); observe(name + ".picture-rect", rect_text(p));
        observe(name + ".list-rect", rect_text(l)); observe(name + ".dpi", dpi);
        observe(name + ".scroll", p_XSView_GetViewPosV(list)); observe(name + ".item", item);
        RECT sample{l.left + r.left + p.left, l.top + r.top + p.top,
                    l.left + r.left + p.right, l.top + r.top + p.bottom};
        sample = {MulDiv(sample.left, dpi, 96), MulDiv(sample.top, dpi, 96),
                  MulDiv(sample.right, dpi, 96), MulDiv(sample.bottom, dpi, 96)};
        Capture screen(hwnd, output / (name + ".bmp")); screen.measure(name, sample);
    }
    void replace(HIMAGE frame) {
        need(p_XAdListView_Item_SetImage(adapter, 0, 0, 0, frame) != FALSE, "replace bound image");
        p_XListView_RefreshItem(list, 0, 0);
    }
};
static HXCGUI adapter_for(HIMAGE frame) {
    auto adapter = p_XAdListView_Create(); need(adapter != nullptr, "adapter"); p_XAd_AddRef(adapter);
    need(p_XAdListView_Group_AddColumn(adapter, L"title") == 0 && p_XAdListView_Item_AddColumn(adapter, L"icon") == 0, "columns");
    need(p_XAdListView_Group_AddItemText(adapter, L"Image center", -1) == 0, "group");
    need(p_XAdListView_Item_AddItemImage(adapter, 0, frame, -1) == 0, "image item"); return adapter;
}
static void contract(Context& c) {
    const int widths[] = {12, 128, 13}, heights[] = {8, 32, 9};
    for (int i = 0; i < 3; ++i) {
        const auto data = pattern(widths[i], heights[i]);
        c.sources[i] = p_XImgSrc_LoadFromData(data.data(), widths[i], heights[i]); need(c.sources[i] != nullptr, "source");
        p_XImgSrc_AddRef(c.sources[i]); c.frames[i] = p_XImage_LoadSrc(c.sources[i]); need(c.frames[i] != nullptr, "frame");
        p_XImage_AddRef(c.frames[i]); c.state("new" + std::to_string(i), c.frames[i]);
    }
    p_XImage_EnableCenter(c.frames[0], FALSE);
    c.peer = p_XImage_LoadSrc(c.sources[0]); need(c.peer != nullptr, "peer same source"); p_XImage_AddRef(c.peer);
    c.state("peer-default", c.peer); c.state("main-stays-off", c.frames[0]);
    p_XImage_EnableCenter(c.peer, 2); c.state("peer-raw2", c.peer); c.state("main-independent", c.frames[0]);
    p_XImage_Release(c.peer); c.peer = p_XImage_LoadSrc(c.sources[0]); need(c.peer != nullptr, "new peer"); p_XImage_AddRef(c.peer);
    c.state("peer-new-default", c.peer); p_XImage_Release(c.peer); c.peer = nullptr;
    p_XImage_EnableCenter(c.frames[0], TRUE);
    c.adapter = adapter_for(c.frames[0]);
    c.window = p_XWnd_Create(80, 80, 420, 330, L"Image center acceptance", nullptr, 0); need(c.window != nullptr, "window");
    c.hwnd = p_XWnd_GetHWND(c.window); need(IsWindow(c.hwnd) != FALSE, "real HWND");
    c.list = p_XListView_Create(16, 16, 240, 180, c.window); need(c.list != nullptr, "ListView");
    need(p_XListView_SetItemTemplate(c.list, item_template(64, 48)) != FALSE, "template transfer");
    p_XListView_SetGroupHeight(c.list, 24); p_XListView_SetItemSize(c.list, 96, 80);
    p_XListView_EnableTemplateReuse(c.list, TRUE); p_XListView_BindAdapter(c.list, c.adapter);
    ShowWindow(c.hwnd, SW_SHOWNOACTIVATE);
    c.capture("small-default96", c.frames[0]);
    p_XImage_EnableCenter(c.frames[0], FALSE); c.capture("small-off96", c.frames[0]);
    p_XImage_EnableCenter(c.frames[0], 2); c.capture("small-raw2-96", c.frames[0]);
    p_XImage_EnableCenter(c.frames[0], -7); c.capture("small-negative96", c.frames[0]);
    p_XListView_RefreshItem(c.list, 0, 0); c.capture("small-refresh96", c.frames[0]);
    for (int dpi : {96, 144}) {
        c.dpi = dpi; p_XWnd_SetDPI(c.window, dpi);
        for (int odd : {0, 1}) {
            need(p_XListView_SetItemTemplate(c.list, item_template(64 + odd, 48 + odd)) != FALSE, "even/odd target template");
            p_XListView_RefreshData(c.list);
            for (int i = 0; i < 3; ++i) for (int center : {0, 2}) {
                p_XImage_EnableCenter(c.frames[i], center); c.replace(c.frames[i]);
                c.capture("matrix" + std::to_string(dpi) + "-" + std::to_string(odd) + "-" + std::to_string(i) + "-" + std::to_string(center), c.frames[i]);
            }
        }
    }
    p_XWnd_SetDPI(c.window, 96); c.dpi = 96;
    need(p_XListView_SetItemTemplate(c.list, item_template(64, 48)) != FALSE, "restore even template");
    p_XImage_EnableCenter(c.frames[0], FALSE); c.replace(c.frames[0]);
    for (int i = 0; i < 24; ++i) need(p_XAdListView_Item_AddItemImage(c.adapter, 0, c.frames[0], -1) == i + 1, "scroll items");
    c.redraw(); const auto old = p_XListView_GetTemplateObject(c.list, 0, 0, 101);
    check(p_XSView_ScrollPosV(c.list, 12) != FALSE, "scroll away"); c.redraw();
    observe("reuse.old-type", p_XObj_GetType(old));
    int first = -1, last = -1, bg = -1, bi = -1, eg = -1, ei = -1;
    p_XListView_GetVisibleItemRange(c.list, &first, &last, &bg, &bi, &eg, &ei);
    const int item = bi + 2; need(bg == 0 && item > 0 && item <= ei, "fully visible reused row");
    c.capture("reuse-off", c.frames[0], item);
    p_XImage_EnableCenter(c.frames[0], 2); c.capture("reuse-raw2", c.frames[0], item);
    p_XSView_ScrollPosV(c.list, 0); c.capture("reuse-return", c.frames[0]);
    auto other = adapter_for(c.frames[2]);
    p_XAd_Release(c.adapter); p_XListView_BindAdapter(c.list, other); c.adapter = other;
    p_XImage_EnableCenter(c.frames[2], FALSE); c.capture("rebound-off", c.frames[2]);
    p_XImage_EnableCenter(c.frames[2], 2); c.capture("rebound-raw2", c.frames[2]);
}
static void receipt(const Context& c, const std::string& role, bool unloaded) {
    if (c.output.empty()) return;
    std::ofstream out(c.output / "receipt.json");
    out << "{\n\"status\":\"" << (failures ? "FAIL" : "PASS") << "\",\"role\":\"" << role
        << "\",\"backend\":\"" << (c.wic ? "wic" : "gdi") << "\",\"checks\":" << checks
        << ",\"failures\":" << failures << ",\"unloaded\":" << (unloaded ? "true" : "false") << ",\n\"observations\":{";
    bool first = true;
    for (const auto& e : observations) { out << (first ? "" : ",") << "\n\"" << e.first << "\":\"" << e.second << "\""; first = false; }
    out << "\n},\"calls\":{"; first = true;
    for (const auto& e : calls) { out << (first ? "" : ",") << "\n\"" << e.first << "\":" << e.second; first = false; }
    out << "\n}}\n"; need(bool(out), "receipt written");
}
#ifdef IMAGE_RENDERER_REGRESSION
static void renderer_contract(Context& c);
#endif
int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    Context c; HMODULE module = nullptr; bool initialized = false, com = false, unloaded = false;
    std::intptr_t retained = 0; std::string role = "rebuilt";
    try {
        need(argc == 4, "<absolute-dll> <evidence-dir> <gdi|wic>");
        const std::filesystem::path path(argv[1]); need(path.is_absolute(), "absolute DLL path");
        c.output = std::filesystem::absolute(argv[2]); std::filesystem::create_directories(c.output);
        const std::wstring backend(argv[3]); need(backend == L"gdi" || backend == L"wic", "known backend"); c.wic = backend == L"wic";
        const bool original = _wcsicmp(path.filename().c_str(), L"XCGUI.dll") == 0;
#ifdef IMAGE_CENTER_LINKED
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
        for (const auto& entry : {std::pair<const char*, int>{"XImage_EnableCenter", 941}, {"XImage_IsCenter", 952}}) {
            auto symbol = GetProcAddress(module, entry.first);
            if (!symbol) { ++missing; std::printf("MISSING|%s|%d\n", entry.first, entry.second); }
            else {
                check(symbol == GetProcAddress(module, MAKEINTRESOURCEA(entry.second)), std::string("ordinal ") + entry.first);
                std::printf("ORDINAL|%s|%d\n", entry.first, entry.second);
            }
        }
        need(missing == 0, "required image center exports missing");
#ifndef IMAGE_CENTER_LINKED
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
#ifdef IMAGE_RENDERER_REGRESSION
        renderer_contract(c);
#endif
        if (c.wic) { retained = p_XImgSrc_GetWicBitMap(c.sources[0]); need(retained != 0, "native WIC hold"); RetainImageWic(retained); }
        p_XWnd_DestroyWindow(c.window); c.window = nullptr; pump();
        observe("cleanup.window", IsWindow(c.hwnd) == FALSE, ",", p_XObj_GetType(c.list));
        p_XAd_Release(c.adapter); c.adapter = nullptr;
        for (int i = 0; i < 3; ++i) {
            c.state("cleanup" + std::to_string(i), c.frames[i]);
            p_XImage_Release(c.frames[i]); c.frames[i] = nullptr; p_XImgSrc_Release(c.sources[i]); c.sources[i] = nullptr;
        }
        observe("cleanup.handles-delta", p_XC_GetHandleCount() - baseline);
        check(p_XC_GetHandleCount() == baseline, "all handles recovered");
    } catch (const std::exception& error) { ++failures; std::printf("ERROR|%s\n", error.what()); }
    if (c.window && p_XWnd_DestroyWindow.fn) { p_XWnd_DestroyWindow(c.window); pump(); }
    if (c.adapter && p_XAd_Release.fn) p_XAd_Release(c.adapter);
    if (c.peer && p_XImage_Release.fn) p_XImage_Release(c.peer);
    for (int i = 0; i < 3; ++i) {
        if (c.frames[i] && p_XImage_Release.fn) p_XImage_Release(c.frames[i]);
        if (c.sources[i] && p_XImgSrc_Release.fn) p_XImgSrc_Release(c.sources[i]);
    }
    if (initialized) p_XExitXCGUI();
#ifdef IMAGE_CENTER_LINKED
    check(module && !test_support::absent(L"XCGUI_rebuilt.dll"), "linked import still mapped");
#else
    if (module) { unloaded = FreeLibrary(module) && test_support::absent(std::filesystem::path(argv[1]).filename().c_str()); check(unloaded, "actual DLL unload"); }
#endif
    if (retained) {
        const bool readable = ReadImagePixels(0, retained).pixels == pattern(12, 8);
        observe("cleanup.wic-readable", readable); check(readable, "native WIC readable after teardown");
        const auto refs = ReleaseImageWic(retained); observe("cleanup.wic-release", refs); check(refs == 0, "native WIC refs recovered");
    }
    if (com) UninitializeImageConsumerCom();
    std::printf("UNLOAD|%d\n", unloaded);
    for (const auto& e : calls) std::printf("CALL|%s|%u\n", e.first.c_str(), e.second);
    receipt(c, role, unloaded);
    std::printf("RESULT=%s|checks=%u|failures=%u\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
