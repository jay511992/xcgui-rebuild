// Both ExtractIcon entry points: real native images, type63 consumption, file lifetime and unload.
#include "oracle_support.h"
#include "image_native_test.h"
#include <imm.h>
#include <cstdio>
#include <map>
#include <sstream>

namespace fs = std::filesystem;
using test_support::require;
int ReadInputFormat(std::intptr_t gp);
#define APIS(X) \
 X(XInitXCGUI) X(XExitXCGUI) X(XC_IsEnableD2D) X(XC_GetHandleCount) X(XObj_GetType) \
 X(XImgSrc_LoadFromExtractIcon) X(XImage_LoadFromExtractIcon) X(XImgSrc_GetFile) \
 X(XImgSrc_AddRef) X(XImgSrc_Release) X(XImgSrc_Destroy) X(XImgSrc_GetRefCount) \
 X(XImgSrc_GetWidth) X(XImgSrc_GetHeight) X(XImgSrc_GetGdiplusBitmap) X(XImgSrc_GetWicBitMap) \
 X(XImage_LoadSrc) X(XImage_AddRef) X(XImage_Release) X(XImage_Destroy) X(XImage_GetRefCount) \
 X(XImage_GetWidth) X(XImage_GetHeight) X(XImage_GetImageSrc) X(XImage_GetDrawType) X(XImage_IsCenter) \
 X(XWnd_Create) X(XWnd_GetHWND) X(XWnd_DestroyWindow) X(XWnd_Redraw) X(XWnd_SetDPI) \
 X(XAdListView_Create) X(XAd_AddRef) X(XAd_Release) X(XAdListView_Group_AddColumn) \
 X(XAdListView_Item_AddColumn) X(XAdListView_Group_AddItemText) \
 X(XAdListView_Item_AddItemImage) X(XAdListView_Item_SetImage) \
 X(XListView_Create) X(XListView_BindAdapter) X(XListView_SetItemSize) X(XListView_SetGroupHeight) \
 X(XListView_SetItemTemplate) X(XListView_GetTemplateObject) X(XListView_RefreshItem) \
 X(XListView_RefreshData) X(XListView_EnableTemplateReuse) X(XSView_GetViewPosV) \
 X(XTemp_Create) X(XTemp_CreateNode) X(XTemp_SetNodeAttribute) X(XTemp_AddNode) X(XTemp_AddNodeRoot) \
 X(XEle_GetRect) X(XEle_SetRect)
static std::map<std::string, unsigned> calls;
template<class F> struct Tracked {
    const char* name;
    F fn;
    template<class... A> auto operator()(A... args) const -> decltype(fn(args...)) {
        ++calls[name]; return fn(args...);
    }
};
#ifdef IMAGE_EXTRACT_ICON_LINKED
#define DECLARE(name) static Tracked<decltype(&::name)> p_##name{#name, &::name};
#else
#define DECLARE(name) static Tracked<decltype(&::name)> p_##name{#name, nullptr};
#endif
APIS(DECLARE)
#undef DECLARE
static decltype(&::XShape_GetRect) shape_rect = nullptr;
static std::map<std::string, std::string> observations;
static unsigned checks = 0, failures = 0;
static void check(bool value, const std::string& name) {
    ++checks;
    if (!value) { ++failures; std::printf("FAIL|%s\n", name.c_str()); }
}
template<class... A> static void observe(const std::string& key, A... args) {
    std::ostringstream text; ((text << args), ...);
    require(observations.emplace(key, text.str()).second, "unique observation");
    std::printf("OBS|%s|%s\n", key.c_str(), text.str().c_str());
}
static std::string rect_text(RECT r) {
    std::ostringstream out; out << r.left << ',' << r.top << ',' << r.right << ',' << r.bottom; return out.str();
}
static std::string file_text(const wchar_t* file) {
    if (!file) return "NULL";
    std::ostringstream text;
    for (; *file; ++file) { char hex[16]{}; sprintf_s(hex, "%04x,", static_cast<unsigned>(*file)); text << hex; }
    return text.str().empty() ? "EMPTY" : text.str();
}
static void pump() {
    MSG msg{}; const auto until = GetTickCount64() + 35;
    do {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
            if (msg.message != WM_QUIT) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        Sleep(1);
    } while (GetTickCount64() < until);
}
static void capture(HWND hwnd, const fs::path& path) {
    RECT rect{}; require(GetClientRect(hwnd, &rect) != FALSE, "client rectangle");
    BITMAPINFO info{}; info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = rect.right; info.bmiHeader.biHeight = -rect.bottom;
    info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
    HDC dc = CreateCompatibleDC(nullptr); void* bits = nullptr;
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    require(dc && bitmap && bits, "capture DIB"); auto old = SelectObject(dc, bitmap);
    const auto captured = PrintWindow(hwnd, dc, PW_CLIENTONLY); GdiFlush();
    BITMAPFILEHEADER header{}; header.bfType = 0x4d42;
    header.bfOffBits = sizeof(header) + sizeof(BITMAPINFOHEADER);
    header.bfSize = header.bfOffBits + rect.right * rect.bottom * 4;
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(&header), sizeof(header));
    out.write(reinterpret_cast<const char*>(&info.bmiHeader), sizeof(info.bmiHeader));
    out.write(static_cast<const char*>(bits), static_cast<std::streamsize>(rect.right) * rect.bottom * 4);
    SelectObject(dc, old); DeleteObject(bitmap); DeleteDC(dc);
    require(captured != FALSE && bool(out), "full client PrintWindow BMP");
}
static HTEMP item_template() {
    auto temp = p_XTemp_Create(listItemTemp_type_listView_item);
    auto root = p_XTemp_CreateNode(XC_ELE_LAYOUT), picture = p_XTemp_CreateNode(XC_SHAPE_PICTURE);
    require(temp && root && picture, "real picture template");
    const auto attr = [](void* node, const wchar_t* key, const wchar_t* value) {
        require(p_XTemp_SetNodeAttribute(node, key, value) != FALSE, "template attribute");
    };
    attr(root, L"itemID", L"100"); attr(root, L"layout.width", L"fill"); attr(root, L"layout.height", L"fill");
    attr(picture, L"itemID", L"101"); attr(picture, L"layout.width", L"64"); attr(picture, L"layout.height", L"48");
    attr(picture, L"image", L"{binding field=icon}");
    require(p_XTemp_AddNode(root, picture) && p_XTemp_AddNodeRoot(temp, root), "attach picture");
    return temp;
}
struct Image {
    HIMAGE frame = nullptr, source = nullptr;
    std::string name, provenance;
    ImagePixels native;
};
struct Context {
    HWINDOW window = nullptr; HWND hwnd = nullptr; HELE list = nullptr; HXCGUI adapter = nullptr;
    bool wic = false; int dpi = 96;
    fs::path output, fixtures, modules;
    std::vector<Image> images;
    void state(const std::string& name, const Image& image) {
        const auto actual = ReadImagePixels(p_XImgSrc_GetGdiplusBitmap(image.source), p_XImgSrc_GetWicBitMap(image.source));
        observe(name + ".state", static_cast<int>(p_XImage_GetDrawType(image.frame)), ",", p_XImage_IsCenter(image.frame));
        observe(name + ".dimensions", p_XImage_GetWidth(image.frame), ",", p_XImage_GetHeight(image.frame), ";",
                p_XImgSrc_GetWidth(image.source), ",", p_XImgSrc_GetHeight(image.source));
        observe(name + ".refs", p_XImage_GetRefCount(image.frame), ",", p_XImgSrc_GetRefCount(image.source));
        observe(name + ".native-format", ReadInputFormat(p_XImgSrc_GetGdiplusBitmap(image.source)));
        observe(name + ".source-file", file_text(p_XImgSrc_GetFile(image.source)));
        const bool same = actual.pixels == image.native.pixels && actual.width == image.native.width &&
                          actual.height == image.native.height && actual.premultiplied == image.native.premultiplied;
        observe(name + ".native-unchanged", same); check(same, name + " native unchanged");
        check(file_text(p_XImgSrc_GetFile(image.source)) == image.provenance, name + " provenance unchanged");
    }
    void replace(const Image& image) {
        require(p_XAdListView_Item_SetImage(adapter, 0, 0, 0, image.frame) != FALSE, "replace bound image");
        p_XListView_RefreshItem(list, 0, 0);
    }
    void screenshot(const std::string& name, const Image& image, bool clipped) {
        p_XWnd_Redraw(window, TRUE); pump(); state(name, image);
        const auto root = p_XListView_GetTemplateObject(list, 0, 0, 100);
        const auto picture = p_XListView_GetTemplateObject(list, 0, 0, 101);
        check(p_XObj_GetType(root) == 53 && p_XObj_GetType(picture) == 63, "real layout/picture consumer");
        RECT r{}, p{}, l{};
        p_XEle_GetRect(reinterpret_cast<HELE>(root), &r); shape_rect(picture, &p); p_XEle_GetRect(list, &l);
        check(p.right - p.left == 64 && p.bottom - p.top == 48, "full picture geometry");
        if (clipped) {
            check(l.right - l.left == 48 && l.bottom - l.top == 55, "actual small viewport");
            check(l.left + r.left + p.right > l.right && l.top + r.top + p.bottom > l.bottom,
                  "picture crosses both parent viewport edges");
        }
        observe(name + ".root-rect", rect_text(r)); observe(name + ".picture-rect", rect_text(p));
        observe(name + ".list-rect", rect_text(l)); observe(name + ".dpi", dpi);
        observe(name + ".scroll", p_XSView_GetViewPosV(list)); observe(name + ".item", 0);
        const RECT sample{MulDiv(l.left + r.left + p.left, dpi, 96), MulDiv(l.top + r.top + p.top, dpi, 96),
                          MulDiv(l.left + r.left + p.right, dpi, 96), MulDiv(l.top + r.top + p.bottom, dpi, 96)};
        observe(name + ".sample", rect_text(sample));
        capture(hwnd, output / (name + ".bmp"));
    }
};
#include "image_extract_icon_cases.h"
#include "image_extract_icon_main.h"
