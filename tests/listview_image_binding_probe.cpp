// Dynamic real-window consumer. No private model access and no original forwarding.
// CLI: <absolute-dll> <evidence-dir> [gdi|wic|default-gdi|default-wic].
// Loading the original requires the same fixed integrity gate as the accepted oracles.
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
 X(XAdListView_Create) X(XAd_AddRef) X(XAd_Release) X(XAd_Destroy) X(XAd_GetRefCount) \
 X(XAdListView_Group_AddColumn) X(XAdListView_Item_AddColumn) \
 X(XAdListView_Group_AddItemText) X(XAdListView_Item_AddItemText) \
 X(XAdListView_Group_SetTextEx) X(XAdListView_Item_SetTextEx) X(XAdListView_Item_SetText) X(XAdListView_Group_GetTextEx) \
 X(XAdListView_Group_AddItemImage) X(XAdListView_Group_AddItemImageEx) \
 X(XAdListView_Item_AddItemImage) X(XAdListView_Item_AddItemImageEx) \
 X(XAdListView_Group_SetImage) X(XAdListView_Group_SetImageEx) \
 X(XAdListView_Item_SetImage) X(XAdListView_Item_SetImageEx) \
 X(XAdListView_Group_GetImage) X(XAdListView_Group_GetImageEx) \
 X(XAdListView_Item_GetImage) X(XAdListView_Item_GetImageEx) \
 X(XAdListView_Group_DeleteItem) X(XAdListView_Item_DeleteItem) \
 X(XAdListView_DeleteColumnGroup) X(XAdListView_DeleteColumnItem) \
 X(XAdListView_Group_DeleteAllChildItem) X(XAdListView_DeleteAllItem) \
 X(XAdListView_DeleteAllGroup) X(XAdListView_DeleteAll) \
 X(XTemp_Create) X(XTemp_CreateNode) X(XTemp_SetNodeAttribute) X(XTemp_AddNode) X(XTemp_AddNodeRoot) \
 X(XWnd_Create) X(XWnd_GetHWND) X(XWnd_DestroyWindow) X(XWnd_Redraw) X(XWnd_SetDPI) \
 X(XListView_Create) X(XListView_CreateEx) X(XListView_GetAdapter) X(XListView_BindAdapter) \
 X(XListView_SetItemTemplate) X(XListView_SetGroupHeight) X(XListView_SetItemSize) \
 X(XListView_GetTemplateObject) X(XListView_GetTemplateObjectGroup) X(XListView_GetItemIDFromHXCGUI) X(XListView_GetVisibleItemRange) \
 X(XListView_EnableTemplateReuse) X(XListView_RefreshItem) X(XListView_RefreshData) \
 X(XListView_ExpandGroup) X(XSView_ScrollPosV) X(XSView_GetViewPosV) \
 X(XEle_GetRect) X(XEle_Destroy) X(XShapeText_GetText) \
 X(XImgSrc_LoadFromData) X(XImage_LoadSrc) X(XImage_LoadFromData) \
 X(XImage_GetImageSrc) X(XImage_AddRef) X(XImage_Release) X(XImage_Destroy) X(XImage_GetRefCount) \
 X(XImgSrc_AddRef) X(XImgSrc_Release) X(XImgSrc_GetRefCount) \
 X(XImgSrc_GetGdiplusBitmap) X(XImgSrc_GetWicBitMap)

static std::map<std::string, unsigned> calls;
template<class F> struct Tracked {
    const char* name;
    F fn = nullptr;
    template<class... A> auto operator()(A... args) const -> decltype(fn(args...)) {
        ++calls[name]; return fn(args...);
    }
};
#define DECLARE(name) static Tracked<decltype(&::name)> p_##name{#name};
APIS(DECLARE)
#undef DECLARE
static std::map<std::string, std::string> observations;
static std::map<std::string, std::string> diagnostics;
static unsigned checks = 0, failures = 0;
static decltype(&::XShape_GetRect) diagnostic_shape_rect = nullptr;
static void check(bool good, const std::string& label) {
    ++checks;
    if (!good) { ++failures; std::printf("FAIL|%s\n", label.c_str()); }
}
static void need(bool good, const char* label) { test_support::require(good, label); }
template<class... A> static void observe(const std::string& key, A... values) {
    std::ostringstream out;
    ((out << values), ...);
    need(observations.emplace(key, out.str()).second, "unique observation");
    std::printf("OBS|%s|%s\n", key.c_str(), out.str().c_str());
}
template<class... A> static void diagnose(const std::string& key, A... values) {
    std::ostringstream out;
    ((out << values), ...);
    need(diagnostics.emplace(key, out.str()).second, "unique diagnostic");
}
static std::string u16(const wchar_t* value) {
    if (!value) return "NULL";
    std::string result;
    for (; *value; ++value) { char word[8]{}; sprintf_s(word, "%04x", static_cast<unsigned>(*value)); result += word; }
    return result;
}
static void pump() {
    MSG message{};
    const auto until = GetTickCount64() + 100;
    do {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message != WM_QUIT) { TranslateMessage(&message); DispatchMessageW(&message); }
        }
        Sleep(2);
    } while (GetTickCount64() < until);
}
static void attribute(void* node, const wchar_t* name, const wchar_t* value) {
    need(p_XTemp_SetNodeAttribute(node, name, value) != FALSE, "template attribute");
}
static HTEMP make_template(bool group) {
    auto temp = p_XTemp_Create(group ? listItemTemp_type_listView_group : listItemTemp_type_listView_item);
    auto root = p_XTemp_CreateNode(XC_ELE_LAYOUT);
    auto picture = p_XTemp_CreateNode(XC_SHAPE_PICTURE);
    auto text = p_XTemp_CreateNode(XC_SHAPE_TEXT);
    need(temp && root && picture && text, "real group/item picture template");
    attribute(root, L"itemID", L"500");
    attribute(root, L"layout.width", L"fill"); attribute(root, L"layout.height", L"fill");
    attribute(picture, L"itemID", L"501");
    attribute(picture, L"layout.width", L"32"); attribute(picture, L"layout.height", L"32");
    attribute(picture, L"image", L"{binding field=icon}");
    attribute(text, L"itemID", L"502");
    attribute(text, L"layout.width", L":1"); attribute(text, L"layout.height", L"fill");
    attribute(text, L"content", L"{binding field=title}");
    need(p_XTemp_AddNode(root, picture) && p_XTemp_AddNode(root, text) && p_XTemp_AddNodeRoot(temp, root), "attach template");
    return temp;
}

struct Capture {
    int width = 0, height = 0;
    std::vector<std::uint32_t> pixels;
    Capture(HWND hwnd, const std::filesystem::path& path) {
        RECT rect{}; need(GetClientRect(hwnd, &rect) != FALSE, "client rect");
        width = rect.right; height = rect.bottom;
        BITMAPINFO info{}; info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = width; info.bmiHeader.biHeight = -height;
        info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
        auto dc = CreateCompatibleDC(nullptr); void* bits = nullptr;
        auto bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        need(dc && bitmap && bits, "capture native DIB");
        auto old = SelectObject(dc, bitmap);
        need(PrintWindow(hwnd, dc, PW_CLIENTONLY) != FALSE, "actual HWND PrintWindow");
        GdiFlush();
        pixels.assign(static_cast<std::uint32_t*>(bits), static_cast<std::uint32_t*>(bits) + width * height);
        BITMAPFILEHEADER file{}; file.bfType = 0x4d42;
        file.bfOffBits = sizeof(file) + sizeof(BITMAPINFOHEADER);
        file.bfSize = file.bfOffBits + width * height * 4;
        std::ofstream out(path, std::ios::binary);
        out.write(reinterpret_cast<const char*>(&file), sizeof(file));
        out.write(reinterpret_cast<const char*>(&info.bmiHeader), sizeof(info.bmiHeader));
        out.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size() * 4));
        SelectObject(dc, old); DeleteObject(bitmap); DeleteDC(dc);
        need(bool(out), "write actual capture");
    }
    int count(RECT rect, int dpi, std::uint32_t color) const {
        int result = 0;
        for (int y = std::max(0, MulDiv(rect.top, dpi, 96)); y < std::min(height, MulDiv(rect.bottom, dpi, 96)); ++y)
            for (int x = std::max(0, MulDiv(rect.left, dpi, 96)); x < std::min(width, MulDiv(rect.right, dpi, 96)); ++x)
                if ((pixels[y * width + x] & 0xffffff) == (color & 0xffffff)) ++result;
        return result;
    }
};
static constexpr std::uint32_t colors[] = {0xffe5312d, 0xff2867e3, 0xff1fb870};
struct Context {
    HWINDOW window = nullptr;
    HWND hwnd = nullptr;
    HELE list = nullptr;
    HXCGUI adapter = nullptr;
    HIMAGE frames[3]{};
    HIMAGE sources[3]{};
    int dpi = 96;
    bool defaults = false;
    std::filesystem::path output;
    void redraw() { p_XWnd_Redraw(window, TRUE); pump(); }
    HXCGUI object(int group, int item, int id) const {
        return item < 0 ? p_XListView_GetTemplateObjectGroup(list, group, id) : p_XListView_GetTemplateObject(list, group, item, id);
    }
    void refs(const std::string& step) {
        for (int i = 0; i < 3; ++i) {
            observe(step + ".refs" + std::to_string(i), p_XImage_GetRefCount(frames[i]), ",", p_XImgSrc_GetRefCount(sources[i]));
            auto pixels = ReadImagePixels(p_XImgSrc_GetGdiplusBitmap(sources[i]), p_XImgSrc_GetWicBitMap(sources[i]));
            check(pixels.width == 16 && pixels.height == 16 && pixels.pixels.size() == 256 &&
                  std::all_of(pixels.pixels.begin(), pixels.pixels.end(), [&](auto value) { return value == colors[i]; }), step + ".native-readable");
        }
    }
    void snapshot(const std::string& step, int group, int item, const wchar_t* text, int image_index) {
        redraw();
        Capture capture(hwnd, output / (step + ".bmp"));
        auto root = object(group, item, defaults ? 0 : 500);
        auto picture = item < 0 && defaults ? nullptr : object(group, item, defaults ? 1 : 501);
        auto label = object(group, item, defaults ? (item < 0 ? 1 : 2) : 502);
        check(root && label && (item < 0 && defaults ? true : picture != nullptr), step + ".template-objects");
        check(p_XObj_GetType(root) == 53 && (!picture || p_XObj_GetType(picture) == 63) && p_XObj_GetType(label) == 62, step + ".types");
        const auto actual_text = label ? p_XShapeText_GetText(label) : nullptr;
        check(actual_text && wcscmp(actual_text, text) == 0, step + ".text");
        int g = -99, i = -99;
        const auto mapped = p_XListView_GetItemIDFromHXCGUI(list, picture ? picture : label, &g, &i);
        check(mapped && g == group && i == item, step + ".mapping");
        RECT rect{}; if (root) p_XEle_GetRect(reinterpret_cast<HELE>(root), &rect);
        if (diagnostic_shape_rect && picture) {
            RECT pic{}; diagnostic_shape_rect(picture, &pic);
            diagnose(step + ".picture_rect", pic.left, ",", pic.top, ",", pic.right, ",", pic.bottom);
        }
        if (diagnostic_shape_rect && defaults && label) {
            RECT text_rect{}; diagnostic_shape_rect(label, &text_rect);
            diagnose(step + ".text_rect", text_rect.left, ",", text_rect.top, ",", text_rect.right, ",", text_rect.bottom);
        }
        observe(step + ".instance", group, ",", item, ";", mapped, ",", g, ",", i, ";", u16(actual_text));
        diagnose(step + ".root_rect", rect.left, ",", rect.top, ",", rect.right, ",", rect.bottom);
        observe(step + ".rect", rect.left, ",", rect.top, ",", rect.right, ",", rect.bottom);
        observe(step + ".origin", rect.left, ",", rect.top);
        observe(step + ".scroll", p_XSView_GetViewPosV(list));
        RECT sample = rect;
        if (!defaults) { sample.right = sample.left + 32; sample.bottom = std::min(sample.bottom, sample.top + 32L); }
        OffsetRect(&sample, 16, 16);
        // Use the opaque center of the actual image, away from interpolation
        // at fractional DPI edges. Full-region counts remain in the evidence.
        const int center_x = defaults ? (rect.right - rect.left) / 2 : 16;
        const int center_y = defaults ? 32 : 16;
        RECT core{rect.left + 16 + center_x - 4, rect.top + 16 + center_y - 4,
                  rect.left + 16 + center_x + 4, rect.top + 16 + center_y + 4};
        const int area = (MulDiv(core.right, dpi, 96) - MulDiv(core.left, dpi, 96)) *
                         (MulDiv(core.bottom, dpi, 96) - MulDiv(core.top, dpi, 96));
        diagnose(step + ".core_device_rect", MulDiv(core.left, dpi, 96), ",", MulDiv(core.top, dpi, 96), ",",
                 MulDiv(core.right, dpi, 96), ",", MulDiv(core.bottom, dpi, 96));
        diagnose(step + ".sample_device_rect", MulDiv(sample.left, dpi, 96), ",", MulDiv(sample.top, dpi, 96), ",",
                 MulDiv(sample.right, dpi, 96), ",", MulDiv(sample.bottom, dpi, 96));
        for (int index = 0; index < 3; ++index) {
            const int count = capture.count(core, dpi, colors[index]);
            observe(step + ".pixels" + std::to_string(index), count);
            check(index == image_index ? count == area : count == 0, step + ".render-color" + std::to_string(index));
            const int full_count = capture.count(sample, dpi, colors[index]);
            diagnose(step + ".raster" + std::to_string(index), full_count);
            if (index != image_index) check(full_count == 0, step + ".no-other-image" + std::to_string(index));
        }
    }
};
static void run_contract(Context& c) {
    if (c.defaults) {
        c.window = p_XWnd_Create(80, 80, 640, 480, L"Default ListView image binding", nullptr, 0);
        need(c.window != nullptr, "real default window");
        c.hwnd = p_XWnd_GetHWND(c.window); need(IsWindow(c.hwnd) != FALSE, "real default HWND");
        c.list = p_XListView_CreateEx(16, 16, 480, 260, c.window); need(c.list != nullptr, "default ListView");
        c.adapter = p_XListView_GetAdapter(c.list);
    } else c.adapter = p_XAdListView_Create();
    need(c.adapter != nullptr, "adapter");
    p_XAd_AddRef(c.adapter);
    const wchar_t* icon = c.defaults ? L"name" : L"icon";
    const wchar_t* title = c.defaults ? L"name1" : L"title";
    if (!c.defaults) {
        need(p_XAdListView_Group_AddColumn(c.adapter, icon) == 0, "group icon column");
        need(p_XAdListView_Group_AddColumn(c.adapter, title) == 1, "group title column");
        need(p_XAdListView_Item_AddColumn(c.adapter, icon) == 0, "item icon column");
        need(p_XAdListView_Item_AddColumn(c.adapter, title) == 1, "item title column");
    }
    for (int index = 0; index < 3; ++index) {
        const std::vector<std::uint32_t> data(256, colors[index]);
        c.sources[index] = p_XImgSrc_LoadFromData(data.data(), 16, 16); need(c.sources[index] != nullptr, "public source");
        p_XImgSrc_AddRef(c.sources[index]);
        c.frames[index] = p_XImage_LoadSrc(c.sources[index]); need(c.frames[index] != nullptr, "public frame");
        p_XImage_AddRef(c.frames[index]);
    }
    if (c.defaults) need(p_XAdListView_Group_AddItemText(c.adapter, L"Default group", -1) == 0, "default group");
    else {
        need(p_XAdListView_Group_AddItemImage(c.adapter, c.frames[0], -1) == 0, "group image insertion");
        need(p_XAdListView_Group_SetTextEx(c.adapter, 0, title, L"Group A") != FALSE, "named group text");
    }
    need(p_XAdListView_Item_AddItemImage(c.adapter, 0, c.frames[1], -1) == 0, "item image insertion");
    need(p_XAdListView_Item_SetText(c.adapter, 0, 0, 1, L"Item B") != FALSE, "item text");
    if (!c.defaults) {
        c.window = p_XWnd_Create(80, 80, 640, 480, L"ListView image binding", nullptr, 0); need(c.window != nullptr, "real window");
        c.hwnd = p_XWnd_GetHWND(c.window); need(IsWindow(c.hwnd) != FALSE, "real HWND");
        c.list = p_XListView_Create(16, 16, 480, 260, c.window); need(c.list != nullptr, "real ListView");
    }
    if (!c.defaults) {
        need(p_XListView_SetItemTemplate(c.list, make_template(true)) != FALSE, "group template transfer");
        need(p_XListView_SetItemTemplate(c.list, make_template(false)) != FALSE, "item template transfer");
    }
    p_XListView_SetGroupHeight(c.list, 36); p_XListView_SetItemSize(c.list, 150, 40);
    p_XListView_EnableTemplateReuse(c.list, TRUE);
    if (!c.defaults) p_XListView_BindAdapter(c.list, c.adapter);
    ShowWindow(c.hwnd, SW_SHOWNOACTIVATE);
    c.snapshot("initial-group", 0, -1, c.defaults ? L"Default group" : L"Group A", c.defaults ? -1 : 0);
    c.snapshot("initial-item", 0, 0, L"Item B", 1);
    c.refs("initial");
    if (c.defaults) {
        // Extra named cells still use this real bound control. The original
        // auto-generated default field names are opaque to the consumer.
        const wchar_t* extra = L"probe-icon";
        const int group_column = p_XAdListView_Group_AddColumn(c.adapter, extra);
        const int item_column = p_XAdListView_Item_AddColumn(c.adapter, extra);
        need(group_column == 1 && item_column == 2, "default adapter derived column counts");
        need(p_XAdListView_Group_SetImage(c.adapter, 0, group_column, c.frames[0]) != FALSE, "default extra group image");
        need(p_XAdListView_Group_SetImageEx(c.adapter, 0, extra, c.frames[2]) != FALSE, "default extra group image Ex");
        check(p_XAdListView_Group_GetImage(c.adapter, 0, group_column) == c.frames[2] &&
              p_XAdListView_Group_GetImageEx(c.adapter, 0, extra) == c.frames[2], "default indexed/named group image");
        observe("default.named-group-image-text", u16(p_XAdListView_Group_GetTextEx(c.adapter, 0, extra)));
        need(p_XAdListView_Item_SetImage(c.adapter, 0, 0, 0, c.frames[2]) != FALSE, "default replace bound image");
        need(p_XAdListView_Item_SetImageEx(c.adapter, 0, 0, extra, c.frames[2]) != FALSE, "default extra item image Ex");
        check(p_XAdListView_Item_GetImage(c.adapter, 0, 0, 0) == c.frames[2] &&
              p_XAdListView_Item_GetImageEx(c.adapter, 0, 0, extra) == c.frames[2], "default indexed/named item image");
        c.snapshot("default-before-refresh", 0, 0, L"Item B", 1);
        p_XListView_RefreshItem(c.list, 0, 0);
        c.snapshot("default-replaced", 0, 0, L"Item B", 2);
        need(p_XAdListView_Group_AddItemImage(c.adapter, c.frames[0], -1) == 1, "default bound group image insertion");
        need(p_XAdListView_Group_AddItemImageEx(c.adapter, extra, c.frames[1], -1) == 2, "default bound named group image insertion");
        need(p_XAdListView_Item_AddItemImageEx(c.adapter, 0, extra, c.frames[0], 0) == 0, "default bound named item image insertion");
        need(p_XAdListView_Item_SetImage(c.adapter, 0, 0, 0, c.frames[0]) != FALSE, "default visible inserted image");
        need(p_XAdListView_Item_SetText(c.adapter, 0, 0, 1, L"Inserted A") != FALSE, "default inserted text");
        c.snapshot("default-inserted", 0, 0, L"Inserted A", 0);
        c.snapshot("default-moved", 0, 1, L"Item B", 2);
        need(p_XAdListView_Item_DeleteItem(c.adapter, 0, 0) != FALSE, "default inserted item deletion");
        need(p_XAdListView_Group_DeleteItem(c.adapter, 2) != FALSE && p_XAdListView_Group_DeleteItem(c.adapter, 1) != FALSE, "default inserted groups deletion");
        c.snapshot("default-deleted", 0, 0, L"Item B", 2);
        need(p_XAdListView_Item_SetImage(c.adapter, 0, 0, 0, nullptr) != FALSE, "default NULL clear");
        p_XListView_RefreshItem(c.list, 0, 0);
        c.snapshot("default-cleared", 0, 0, L"Item B", -1);
        c.refs("default-cleared");
        return;
    }
    check(wcscmp(p_XAdListView_Group_GetTextEx(c.adapter, 0, title), L"Group A") == 0, "named group data matches template");
    need(p_XAdListView_Item_SetImageEx(c.adapter, 0, 0, icon, c.frames[2]) != FALSE, "replace item image");
    // Original determines whether an already-created template refreshes before RefreshItem.
    c.snapshot("before-refresh", 0, 0, L"Item B", 1);
    c.refs("before-refresh");
    p_XListView_RefreshItem(c.list, 0, 0);
    c.snapshot("replaced-item", 0, 0, L"Item B", 2);
    need(p_XAdListView_Item_SetImage(c.adapter, 0, 0, 0, c.frames[2]) != FALSE, "same frame assignment");
    p_XListView_RefreshItem(c.list, 0, 0);
    c.snapshot("same-frame", 0, 0, L"Item B", 2);
    c.refs("same-frame");
    need(p_XAdListView_Group_SetImageEx(c.adapter, 0, icon, c.frames[2]) != FALSE, "replace group image");
    p_XListView_RefreshItem(c.list, 0, -1);
    c.snapshot("shared-group", 0, -1, L"Group A", 2);
    c.refs("shared");
    need(p_XAdListView_Group_SetImage(c.adapter, 0, 0, nullptr) != FALSE, "group NULL clear");
    p_XListView_RefreshItem(c.list, 0, -1);
    c.snapshot("null-group", 0, -1, L"Group A", -1);
    need(p_XAdListView_Group_SetImage(c.adapter, 0, 0, c.frames[2]) != FALSE, "restore group");
    p_XListView_RefreshItem(c.list, 0, -1);
    need(p_XAdListView_Item_SetImage(c.adapter, 0, 0, 0, nullptr) != FALSE, "NULL clear");
    p_XListView_RefreshItem(c.list, 0, 0);
    c.snapshot("null-item", 0, 0, L"Item B", -1);
    need(p_XAdListView_Item_SetImageEx(c.adapter, 0, 0, icon, c.frames[1]) != FALSE, "restore item");
    p_XListView_RefreshData(c.list);
    c.snapshot("restored-item", 0, 0, L"Item B", 1);
    need(p_XAdListView_Group_AddItemImageEx(c.adapter, icon, c.frames[0], 0) == 0, "bound group image insert Ex");
    need(p_XAdListView_Group_SetTextEx(c.adapter, 0, title, L"Inserted A") != FALSE, "inserted group title");
    need(p_XAdListView_Item_AddItemImageEx(c.adapter, 1, icon, c.frames[0], 0) == 0, "bound item image insert Ex");
    need(p_XAdListView_Item_SetTextEx(c.adapter, 1, 0, title, L"Inserted A") != FALSE, "inserted item title");
    c.snapshot("inserted-group", 0, -1, L"Inserted A", 0);
    c.snapshot("moved-group", 1, -1, L"Group A", 2);
    c.snapshot("inserted-item", 1, 0, L"Inserted A", 0);
    c.snapshot("moved-item", 1, 1, L"Item B", 1);
    need(p_XAdListView_Item_DeleteItem(c.adapter, 1, 0) != FALSE, "delete inserted item");
    need(p_XAdListView_Group_DeleteItem(c.adapter, 0) != FALSE, "delete inserted group");
    c.snapshot("deleted-move", 0, 0, L"Item B", 1);
    c.refs("deleted");
    for (int index = 0; index < 24; ++index) {
        const int at = p_XAdListView_Item_AddItemImage(c.adapter, 0, c.frames[index % 3], -1);
        need(at == index + 1, "bound item image append");
        need(p_XAdListView_Item_SetTextEx(c.adapter, 0, at, title, L"Scroll") != FALSE, "scroll title");
    }
    c.redraw();
    c.snapshot("scroll96-group", 0, -1, L"Group A", 2);
    const auto recycled = c.object(0, 0, 501);
    check(p_XSView_ScrollPosV(c.list, 12) != FALSE, "scroll to offscreen items");
    c.redraw();
    observe("reuse.old-object-type", p_XObj_GetType(recycled));
    int first_group = -1, last_group = -1, begin_group = -1, begin_item = -1, end_group = -1, end_item = -1;
    p_XListView_GetVisibleItemRange(c.list, &first_group, &last_group, &begin_group, &begin_item, &end_group, &end_item);
    const int middle = begin_item + 3;
    need(begin_group == 0 && middle > 0 && middle <= end_item, "visible recycled item");
    c.snapshot("reuse-visible", 0, middle, L"Scroll", (middle - 1) % 3);
    p_XSView_ScrollPosV(c.list, 0);
    c.snapshot("reuse-return", 0, 0, L"Item B", 1);
    check(p_XListView_ExpandGroup(c.list, 0, FALSE) != FALSE, "collapse"); c.redraw();
    check(p_XListView_ExpandGroup(c.list, 0, TRUE) != FALSE, "expand");
    c.snapshot("expand-return", 0, 0, L"Item B", 1);
    p_XWnd_SetDPI(c.window, 144); c.dpi = 144;
    p_XListView_RefreshData(c.list);
    c.snapshot("dpi144-group", 0, -1, L"Group A", 2);
    c.snapshot("dpi144-item", 0, 0, L"Item B", 1);
    p_XWnd_SetDPI(c.window, 96); c.dpi = 96;
    p_XAdListView_Group_DeleteAllChildItem(c.adapter, 0);
    c.redraw(); c.refs("clear-children");
    p_XWnd_SetDPI(c.window, 144); c.dpi = 144;
    p_XListView_RefreshData(c.list);
    c.snapshot("dpi144-no-scroll-group", 0, -1, L"Group A", 2);
    p_XWnd_SetDPI(c.window, 96); c.dpi = 96;
    p_XAdListView_DeleteColumnGroup(c.adapter, 0);
    p_XListView_RefreshData(c.list);
    c.snapshot("column-clear-group", 0, -1, L"Group A", -1);
    p_XAdListView_DeleteColumnItem(c.adapter, 0);
    p_XAdListView_DeleteAllItem(c.adapter);
    p_XAdListView_DeleteAllGroup(c.adapter);
    c.redraw(); c.refs("clear-groups");
    // Rebinding uses an adapter whose model and live controllers are both empty.
    auto other = p_XAdListView_Create(); need(other != nullptr, "replacement adapter"); p_XAd_AddRef(other);
    need(p_XAdListView_Group_AddColumn(other, icon) == 0 && p_XAdListView_Group_AddColumn(other, title) == 1, "rebind group columns");
    need(p_XAdListView_Item_AddColumn(other, icon) == 0 && p_XAdListView_Item_AddColumn(other, title) == 1, "rebind item columns");
    need(p_XAdListView_Group_AddItemImage(other, c.frames[1], -1) == 0, "rebind group");
    need(p_XAdListView_Group_SetTextEx(other, 0, title, L"Rebound B") != FALSE, "rebind group title");
    need(p_XAdListView_Item_AddItemImage(other, 0, c.frames[0], -1) == 0, "rebind item");
    need(p_XAdListView_Item_SetTextEx(other, 0, 0, title, L"Rebound A") != FALSE, "rebind item title");
    // Release the caller's old hold first: its final release clears the bound
    // controller even after another adapter has been bound (accepted P3).
    p_XAd_Release(c.adapter);
    p_XListView_BindAdapter(c.list, other); c.adapter = other;
    c.snapshot("rebound-group", 0, -1, L"Rebound B", 1);
    c.snapshot("rebound-item", 0, 0, L"Rebound A", 0);
    c.refs("rebound");
    check(p_XAdListView_Group_GetImage(c.adapter, 0, 0) == c.frames[1] &&
          p_XAdListView_Group_GetImageEx(c.adapter, 0, icon) == c.frames[1] &&
          p_XAdListView_Item_GetImage(c.adapter, 0, 0, 0) == c.frames[0] &&
          p_XAdListView_Item_GetImageEx(c.adapter, 0, 0, icon) == c.frames[0], "public image identities");
    // Invalid indices leave the bound image unchanged. A live adapter passed
    // as a frame blocks inside the original's diagnostic path; that separate
    // destructive observation is recorded outside this comparable fixture.
    check(p_XAdListView_Item_SetImage(c.adapter, -1, 0, 0, c.frames[1]) == FALSE, "invalid image row rejected");
    p_XListView_RefreshItem(c.list, 0, 0);
    c.snapshot("invalid-preserved", 0, 0, L"Rebound A", 0);
    auto shared_source_frame = p_XImage_LoadSrc(c.sources[0]); need(shared_source_frame != nullptr, "second frame same source");
    need(p_XAdListView_Item_SetImage(c.adapter, 0, 0, 0, shared_source_frame) != FALSE, "share source through distinct frame");
    p_XListView_RefreshItem(c.list, 0, 0);
    c.snapshot("shared-source", 0, 0, L"Rebound A", 0);
    observe("shared-source.refs", p_XImage_GetRefCount(shared_source_frame), ",", p_XImgSrc_GetRefCount(c.sources[0]));
    // Explicit frame destruction invalidates its holds. Clear those handles
    // before asking the renderer to refresh; no stale frame may be released.
    p_XImage_Destroy(shared_source_frame);
    check(p_XObj_GetType(shared_source_frame) == -1, "forced frame destruction");
    need(p_XAdListView_Item_SetImage(c.adapter, 0, 0, 0, nullptr) != FALSE, "clear forcibly destroyed cell");
    p_XListView_RefreshItem(c.list, 0, 0);
    c.snapshot("forced-destroy-cleared", 0, 0, L"Rebound A", -1);
    c.refs("forced-destroy");
    const std::vector<std::uint32_t> temporary_pixels(256, colors[2]);
    auto temporary = p_XImage_LoadFromData(temporary_pixels.data(), 16, 16);
    need(temporary != nullptr, "default auto-destroy image");
    const auto temporary_source = p_XImage_GetImageSrc(temporary);
    need(p_XAdListView_Item_SetImage(c.adapter, 0, 0, 0, temporary) != FALSE, "refs-zero caller transfer");
    p_XListView_RefreshItem(c.list, 0, 0);
    c.snapshot("auto-destroy-held", 0, 0, L"Rebound A", 2);
    observe("auto-destroy.refs-held", p_XImage_GetRefCount(temporary));
    need(p_XAdListView_Item_SetImage(c.adapter, 0, 0, 0, temporary) != FALSE, "same frame while template holds it");
    p_XListView_RefreshItem(c.list, 0, 0);
    c.snapshot("auto-destroy-same-frame", 0, 0, L"Rebound A", 2);
    need(p_XAdListView_Item_SetImage(c.adapter, 0, 0, 0, nullptr) != FALSE, "drop data hold");
    observe("auto-destroy.template-only", p_XImage_GetRefCount(temporary));
    check(p_XObj_GetType(temporary) == XC_IMAGE_FRAME, "old template holds live frame");
    p_XListView_RefreshItem(c.list, 0, 0);
    c.snapshot("auto-destroy-cleared", 0, 0, L"Rebound A", -1);
    observe("auto-destroy.types-after-clear", p_XObj_GetType(temporary), ",", p_XObj_GetType(temporary_source));
    check(p_XObj_GetType(temporary) == -1 && p_XObj_GetType(temporary_source) == -1, "last template hold releases frame and source");
    p_XAdListView_DeleteAll(c.adapter); c.redraw(); c.refs("delete-all");

    // Real default-template controls exercise explicit adapter destruction and
    // final Release independently of the main control's window-owned hold.
    for (int method = 0; method < 2; ++method) {
        auto extra = p_XListView_CreateEx(16, 300, 300, 120, c.window); need(extra != nullptr, "lifetime ListView");
        auto data = p_XListView_GetAdapter(extra); need(data != nullptr, "lifetime bound adapter");
        need(p_XAdListView_Group_AddItemText(data, L"Lifetime", -1) == 0, "lifetime group");
        need(p_XAdListView_Item_AddItemImage(data, 0, c.frames[0], -1) == 0, "lifetime image item");
        c.redraw();
        const auto shape = p_XListView_GetTemplateObject(extra, 0, 0, 1);
        check(p_XObj_GetType(shape) == 63, "lifetime real picture shape");
        observe("adapter-destroy" + std::to_string(method) + ".before", p_XImage_GetRefCount(c.frames[0]));
        if (method == 0) p_XAd_Destroy(data); else p_XAd_Release(data);
        c.redraw();
        observe("adapter-destroy" + std::to_string(method) + ".after", p_XObj_GetType(data), ",", p_XObj_GetType(shape), ",", p_XImage_GetRefCount(c.frames[0]));
        check(p_XObj_GetType(data) == -1 && p_XObj_GetType(shape) == -1, "adapter destruction clears live template");
        p_XEle_Destroy(extra);
    }
}

static void receipt(const std::filesystem::path& output, const std::wstring& mode, bool unloaded) {
    std::ofstream out(output / "receipt.json");
    std::string mode_name;
    for (auto ch : mode) mode_name += static_cast<char>(ch);
    out << "{\n  \"schema\": 1, \"case\": \"" << mode_name << "\",\n"
        << "  \"status\": \"" << (failures ? "FAIL" : "PASS") << "\", \"checks\": " << checks
        << ", \"failures\": " << failures << ", \"unloaded\": " << (unloaded ? "true" : "false") << ",\n  \"calls\": {";
    bool first = true;
    for (const auto& call : calls) { out << (first ? "" : ",") << "\n    \"" << call.first << "\": " << call.second; first = false; }
    out << "\n  },\n  \"observations\": {"; first = true;
    for (const auto& row : observations) { out << (first ? "" : ",") << "\n    \"" << row.first << "\": \"" << row.second << "\""; first = false; }
    out << "\n  },\n  \"diagnostics\": {"; first = true;
    for (const auto& row : diagnostics) { out << (first ? "" : ",") << "\n    \"" << row.first << "\": \"" << row.second << "\""; first = false; }
    out << "\n  }\n}\n";
    need(bool(out), "write receipt");
}
int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    HMODULE module = nullptr;
    bool initialized = false, unloaded = false;
    bool consumer_com = false;
    std::intptr_t retained_wic = 0;
    Context c;
    std::wstring mode = argc > 3 ? argv[3] : L"gdi";
    try {
        need(argc == 3 || argc == 4, "<absolute-dll> <evidence-dir> [case/backend]");
        const std::filesystem::path path(argv[1]); c.output = std::filesystem::absolute(argv[2]);
        need(path.is_absolute(), "absolute DLL path");
        std::filesystem::create_directories(c.output);
        const bool original = _wcsicmp(path.filename().c_str(), L"XCGUI.dll") == 0;
        if (original) need(test_support::digest_file(path) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "fixed original integrity gate");
        need(test_support::absent(original ? L"XCGUI_rebuilt.dll" : L"XCGUI.dll"), "isolated process");
        module = LoadLibraryW(path.c_str()); need(module != nullptr, "load target");
#define LOAD(name) p_##name.fn = reinterpret_cast<decltype(p_##name.fn)>(GetProcAddress(module, #name)); need(p_##name.fn != nullptr, "missing " #name);
        APIS(LOAD)
#undef LOAD
        if (original) {
            auto suppress = reinterpret_cast<decltype(&::XC_EnableErrorMessageBox)>(GetProcAddress(module, "XC_EnableErrorMessageBox"));
            need(suppress != nullptr, "oracle diagnostics"); suppress(FALSE);
            diagnostic_shape_rect = reinterpret_cast<decltype(diagnostic_shape_rect)>(GetProcAddress(module, "XShape_GetRect"));
        }
        need(mode == L"gdi" || mode == L"wic" || mode == L"default-gdi" || mode == L"default-wic", "known mode");
        const bool wic = mode.find(L"wic") != std::wstring::npos;
        c.defaults = mode.find(L"default") == 0;
        ImmDisableIME(GetCurrentThreadId());
        need(InitializeImageConsumerCom(), "consumer COM"); consumer_com = true;
        need(p_XInitXCGUI(wic ? TRUE : FALSE) != FALSE, "initialize native backend"); initialized = true;
        const int baseline = p_XC_GetHandleCount();
        run_contract(c);
        if (wic) {
            retained_wic = p_XImgSrc_GetWicBitMap(c.sources[0]); need(retained_wic != 0, "retained WIC native source");
            RetainImageWic(retained_wic);
        }
        p_XWnd_DestroyWindow(c.window); c.window = nullptr; pump();
        observe("window.destroyed", IsWindow(c.hwnd) == FALSE, ",", p_XObj_GetType(c.list), ",", p_XAd_GetRefCount(c.adapter));
        check(!IsWindow(c.hwnd) && p_XObj_GetType(c.list) == -1 && p_XAd_GetRefCount(c.adapter) == 1, "window releases live templates and adapter");
        p_XAd_Release(c.adapter); c.adapter = nullptr;
        c.refs("after-window-adapter");
        for (int i = 0; i < 3; ++i) { p_XImage_Release(c.frames[i]); c.frames[i] = nullptr; p_XImgSrc_Release(c.sources[i]); c.sources[i] = nullptr; }
        observe("handles.delta", p_XC_GetHandleCount() - baseline);
        check(p_XC_GetHandleCount() == baseline, "all handles recover");
    } catch (const std::exception& error) {
        ++failures; std::printf("ERROR|%s\n", error.what());
    }
    // Also close and unload on RED; an assertion never turns cleanup into a fake observation.
    if (c.window && p_XWnd_DestroyWindow.fn) { p_XWnd_DestroyWindow(c.window); c.window = nullptr; pump(); }
    if (c.adapter && p_XAd_Release.fn) p_XAd_Release(c.adapter);
    for (int i = 0; i < 3; ++i) {
        if (c.frames[i] && p_XImage_Release.fn) p_XImage_Release(c.frames[i]);
        if (c.sources[i] && p_XImgSrc_Release.fn) p_XImgSrc_Release(c.sources[i]);
    }
    if (initialized) p_XExitXCGUI();
    if (module) {
        const auto name = std::filesystem::path(argv[1]).filename().wstring();
        const auto released = FreeLibrary(module);
        unloaded = released && test_support::absent(name.c_str());
        check(unloaded, "real DLL unload");
    }
    if (retained_wic) {
        const auto pixels = ReadImagePixels(0, retained_wic);
        const bool readable = pixels.width == 16 && pixels.height == 16 && pixels.pixels.size() == 256 &&
                              std::all_of(pixels.pixels.begin(), pixels.pixels.end(), [](auto value) { return value == colors[0]; });
        observe("wic.readable-after-unload", readable);
        check(readable && unloaded, "retained WIC survives source, frame and actual module unload");
        const auto refs = ReleaseImageWic(retained_wic);
        observe("wic.final-native-release", refs);
        check(refs == 0, "retained WIC native refs recover");
    }
    if (consumer_com) UninitializeImageConsumerCom();
    std::printf("UNLOAD|%d\n", unloaded);
    for (const auto& call : calls) std::printf("CALL|%s|%u\n", call.first.c_str(), call.second);
    std::printf("RESULT=%s|checks=%u|failures=%u\n", failures ? "FAIL" : "PASS", checks, failures);
    if (!c.output.empty()) receipt(c.output, mode, unloaded);
    return failures ? 1 : 0;
}
