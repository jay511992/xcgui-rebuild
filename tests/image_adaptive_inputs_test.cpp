// Public adaptive-memory/resource consumer. Original-only shape inspection uses XShape_GetRect;
// the rebuilt support path exposes the same stored rectangle through XEle_GetRect.
// CLI: DLL evidence backend fixtures resource-DLL exports|contract|window. Dynamic builds unload.
#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include "image_native_test.h"
#include <imm.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <map>
#include <sstream>
#include <string>

int ReadInputFormat(std::intptr_t gp);

#define APIS(X) \
 X(XInitXCGUI) X(XExitXCGUI) X(XC_GetHandleCount) X(XObj_GetType) \
 X(XImage_LoadMemoryAdaptive) X(XImage_LoadResAdaptive) X(XImgSrc_GetFile) X(XImage_Destroy) \
 X(XImage_EnableCenter) X(XImage_IsCenter) \
 X(XImage_SetDrawType) X(XImage_GetDrawType) X(XImage_IsStretch) \
 X(XImage_IsAdaptive) X(XImage_IsTile) X(XImage_SetDrawTypeAdaptive) X(XEle_SetRect) \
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
#ifdef IMAGE_ADAPTIVE_INPUTS_LINKED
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

    }
};
static std::map<HIMAGE, std::vector<std::uint32_t>> native_pixels;
static bool window_suite = false;
static bool early_resource_unload = false;
static bool clip_suite = false;
static std::filesystem::path fixture_directory, resource_path;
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
    HMODULE resource_module = nullptr;
    HIMAGE sources[3]{}, frames[3]{}, peer = nullptr;
    int dpi = 96; bool wic = false;
    std::filesystem::path output;
    void state(const std::string& name, HIMAGE image) {
        const auto source = p_XImage_GetImageSrc(image);
        observe(name + ".state", static_cast<int>(p_XImage_GetDrawType(image)), ",", p_XImage_IsCenter(image), ",",
                p_XImage_IsStretch(image), ",", p_XImage_IsAdaptive(image), ",", p_XImage_IsTile(image));
        observe(name + ".dimensions", p_XImage_GetWidth(image), ",", p_XImage_GetHeight(image), ";",
                p_XImgSrc_GetWidth(source), ",", p_XImgSrc_GetHeight(source));
        observe(name + ".refs", p_XImage_GetRefCount(image), ",", p_XImgSrc_GetRefCount(source));
        const auto actual = ReadImagePixels(p_XImgSrc_GetGdiplusBitmap(source), p_XImgSrc_GetWicBitMap(source));
        observe(name + ".native-format", ReadInputFormat(p_XImgSrc_GetGdiplusBitmap(source)));
        std::ostringstream pixel_text;
        for (auto pixel : actual.pixels) { char hex[16]{}; sprintf_s(hex, "%08x,", pixel); pixel_text << hex; }
        observe(name + ".native-pixels", pixel_text.str());
        std::ostringstream file_text;
        const auto file = p_XImgSrc_GetFile(source);
        if (!file) file_text << "NULL";
        else for (auto text = file; *text; ++text) { char hex[16]{}; sprintf_s(hex, "%04x,", static_cast<unsigned>(*text)); file_text << hex; }
        observe(name + ".source-file", file_text.str());
        const bool same = actual.pixels == native_pixels.at(source);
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
    need(p_XAdListView_Group_AddItemText(adapter, L"Adaptive inputs", -1) == 0, "group");
    need(p_XAdListView_Item_AddItemImage(adapter, 0, frame, -1) == 0, "image item"); return adapter;
}
#include "image_adaptive_inputs_cases.h"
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
#include "image_adaptive_inputs_main.h"
