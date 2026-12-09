#include "image_file_inputs_probe.h"
#include <windowsx.h>

namespace file_probe {
namespace {
void pump() {
    MSG message{}; const auto until = GetTickCount64() + 35;
    do {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            if (message.message != WM_QUIT) { TranslateMessage(&message); DispatchMessageW(&message); }
        Sleep(1);
    } while (GetTickCount64() < until);
}
std::string rectangle(RECT value) {
    std::ostringstream out; out << value.left << ',' << value.top << ',' << value.right << ',' << value.bottom;
    return out.str();
}
struct CursorOutside {
    POINT previous{};
    CursorOutside() {
        need(GetCursorPos(&previous) != FALSE, "save cursor");
        need(SetCursorPos(1, 1) != FALSE, "pointer outside capture windows");
    }
    ~CursorOutside() { SetCursorPos(previous.x, previous.y); }
};
HTEMP picture_template(const file_inputs::Scene& scene) {
    auto temp = p_XTemp_Create(listItemTemp_type_listView_item);
    auto root = p_XTemp_CreateNode(XC_ELE_LAYOUT);
    need(temp && root, "picture template root");
    const auto attr = [](void* node, const wchar_t* key, const std::wstring& value) {
        need(p_XTemp_SetNodeAttribute(node, key, value.c_str()) != FALSE, "picture attribute");
    };
    attr(root, L"itemID", L"100"); attr(root, L"layout.width", L"fill"); attr(root, L"layout.height", L"fill");
    // A vertical row leaves the later opaque guard inside the cut viewport.
    attr(root, L"layout.horizon", L"false"); attr(root, L"layout.vertical", L"true");
    for (int id : {101,102,103}) {
        auto picture = p_XTemp_CreateNode(XC_SHAPE_PICTURE); need(picture != nullptr, "picture node");
        attr(picture, L"itemID", std::to_wstring(id));
        attr(picture, L"layout.width", std::to_wstring(id == 101 ? scene.width : id == 102 ? 35 : 19));
        attr(picture, L"layout.height", std::to_wstring(id == 101 ? scene.height : id == 102 ? 27 : 23));
        attr(picture, L"image", id == 101 ? L"{binding field=icon}" : id == 102 ? L"{binding field=peer}" : L"{binding field=guard}");
        need(p_XTemp_AddNode(root, picture) != FALSE, "attach picture");
    }
    need(p_XTemp_AddNodeRoot(temp, root) != FALSE, "template root transfer"); return temp;
}
struct Window {
    HWINDOW window = nullptr;
    HWND hwnd = nullptr;
    HELE list = nullptr;
    HXCGUI adapter = nullptr;
    ~Window() {
        if (window) { p_XWnd_DestroyWindow(window); pump(); }
        if (adapter) p_XAd_Release(adapter);
    }
    void create(const Pair& pair, const Pair& guard, const file_inputs::Scene& scene) {
        adapter = p_XAdListView_Create(); need(adapter != nullptr, "adapter"); p_XAd_AddRef(adapter);
        need(p_XAdListView_Group_AddColumn(adapter, L"title") == 0 && p_XAdListView_Item_AddColumn(adapter, L"icon") == 0 &&
             p_XAdListView_Item_AddColumn(adapter, L"peer") == 1 && p_XAdListView_Item_AddColumn(adapter, L"guard") == 2,
             "picture adapter columns");
        need(p_XAdListView_Group_AddItemText(adapter, L"", -1) == 0, "blank group");
        need(p_XAdListView_Item_AddItemImage(adapter, 0, pair.frame, -1) == 0 &&
             p_XAdListView_Item_SetImage(adapter, 0, 0, 1, pair.peer) && p_XAdListView_Item_SetImage(adapter, 0, 0, 2, guard.frame),
             "three simultaneous bindings");
        window = p_XWnd_Create(80, 80, 360, 260, L"Image file inputs", nullptr, 0); need(window != nullptr, "real window");
        hwnd = p_XWnd_GetHWND(window); need(IsWindow(hwnd) != FALSE, "real HWND");
        list = p_XListView_Create(scene.origin, scene.origin, 240, 180, window); need(list != nullptr, "listview");
        auto group = p_XTemp_Create(listItemTemp_type_listView_group); auto root = p_XTemp_CreateNode(XC_ELE_LAYOUT);
        need(group && root && p_XTemp_SetNodeAttribute(root, L"layout.width", L"fill") &&
             p_XTemp_SetNodeAttribute(root, L"layout.height", L"fill") && p_XTemp_AddNodeRoot(group, root), "blank group template");
        need(p_XListView_SetItemTemplate(list, group) && p_XListView_SetItemTemplate(list, picture_template(scene)), "install templates");
        p_XListView_SetGroupHeight(list, 24); p_XListView_SetItemSize(list, 150, 100);
        p_XListView_BindAdapter(list, adapter); p_XWnd_SetDPI(window, scene.dpi);
        if (scene.clip) {
            RECT viewport{scene.origin, scene.origin, scene.origin+48, scene.origin+140};
            p_XEle_SetRect(list, &viewport, TRUE, adjustLayout_all, 0);
        }
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    }
    void capture(const Paths& paths, const std::string& key, const file_inputs::Scene& scene) {
        need(SetCursorPos(1, 1) != FALSE, "pointer outside before capture");
        pump();
        SendMessageW(hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(1, 1));
        SendMessageW(hwnd, WM_MOUSELEAVE, 0, 0);
        p_XWnd_Redraw(window, TRUE);
        pump();
        auto root = p_XListView_GetTemplateObject(list, 0, 0, 100);
        auto picture = p_XListView_GetTemplateObject(list, 0, 0, 101);
        need(root && picture, "realized root and picture");
        check(p_XObj_GetType(root) == 53 && p_XObj_GetType(picture) == 63, "real type53/type63");
        RECT r{}, p{}, l{}, client{};
        p_XEle_GetRect(reinterpret_cast<HELE>(root), &r); shape_rect(picture, &p); p_XEle_GetRect(list, &l);
        need(GetClientRect(hwnd, &client) != FALSE, "complete client geometry");
        check(client.left == 0 && client.top == 0 && client.right == 360 && client.bottom == 260, "fixed full client");
        check(p.right-p.left == scene.width && p.bottom-p.top == scene.height, "full 65x35 picture");
        observe(key + ".root-rect", rectangle(r)); observe(key + ".picture-rect", rectangle(p));
        observe(key + ".list-rect", rectangle(l)); observe(key + ".client-rect", rectangle(client));
        observe(key + ".dpi", scene.dpi); observe(key + ".scroll", p_XSView_GetViewPosV(list));
        for (int id : {102,103}) {
            auto next = p_XListView_GetTemplateObject(list, 0, 0, id); need(next != nullptr, "later picture exists");
            check(p_XObj_GetType(next) == 63, "later type63"); RECT n{}; shape_rect(next, &n);
            observe(key + ".neighbor-" + std::to_string(id), rectangle(n));
        }
        if (scene.clip) check(l.left+r.left+p.right > l.right, "main picture crosses real parent clip");
        BITMAPINFO info{}; info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = client.right; info.bmiHeader.biHeight = -client.bottom;
        info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
        HDC dc = CreateCompatibleDC(nullptr); void* bits = nullptr;
        HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!dc || !bitmap || !bits) { if (bitmap) DeleteObject(bitmap); if (dc) DeleteDC(dc); need(false, "capture DIB"); }
        const auto previous = SelectObject(dc, bitmap);
        const BOOL copied = PrintWindow(hwnd, dc, PW_CLIENTONLY); GdiFlush();
        const auto bytes = static_cast<std::size_t>(client.right)*client.bottom*4;
        std::vector<unsigned char> pixels(static_cast<unsigned char*>(bits), static_cast<unsigned char*>(bits)+bytes);
        SelectObject(dc, previous); DeleteObject(bitmap); DeleteDC(dc); need(copied != FALSE, "PrintWindow");
        BITMAPFILEHEADER header{}; header.bfType = 0x4d42; header.bfOffBits = 54; header.bfSize = static_cast<DWORD>(54+bytes);
        std::ofstream file(paths.output / (key + ".bmp"), std::ios::binary);
        file.write(reinterpret_cast<const char*>(&header), sizeof(header));
        file.write(reinterpret_cast<const char*>(&info.bmiHeader), sizeof(info.bmiHeader));
        file.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
        need(bool(file), "whole RGB client capture saved");
    }
};
} // namespace

void paint_file_lock(Pair& pair, const std::string& key) {
    const CursorOutside cursor;
    pair.share(); p_XImage_SetDrawType(pair.frame, image_draw_type_stretch);
    p_XImage_SetDrawType(pair.peer, image_draw_type_stretch);
    const std::array<std::uint32_t, 6> data{0xff193b6du,0xffd28113u,0xff3a9547u,0xffcf3156u,0xff1f68acu,0xff9b52c1u};
    Pair guard; guard.source = p_XImgSrc_LoadFromData(data.data(), 3, 2);
    need(guard.source != nullptr, "lock paint guard"); p_XImgSrc_AddRef(guard.source);
    guard.frame = p_XImage_LoadSrc(guard.source); need(guard.frame != nullptr, "lock paint guard frame"); p_XImage_AddRef(guard.frame);
    const auto scene = file_inputs::scenes(false).front();
    Window window; window.create(pair, guard, scene); pump(); p_XWnd_Redraw(window.window, TRUE); pump();
    const auto picture = p_XListView_GetTemplateObject(window.list, 0, 0, 101);
    observe(key + ".first.paint-type", picture ? p_XObj_GetType(picture) : 0);
    check(picture && p_XObj_GetType(picture) == 63, key + " actual first paint");
}

void render_file_scene(const Paths& paths, const file_inputs::Scene& scene) {
    const CursorOutside cursor;
    const auto file = paths.a / "paint.png"; file_copy(paths.fixtures / "initial.png", file);
    p_XRes_EnableDelayLoad(scene.delayed); callback_mode(scene.retry ? 0 : 1);
    Pair pair; mark("paint.load"); pair.load(scene.loader, file); need(pair.source && pair.frame, "paint source and frame"); pair.share();
    // No size query or native sampling before the actual first paint. Even the
    // observer-only native path is tested separately in the delay suite.
    observe("paint.first-consumer", "real-type63;no-public-size-or-native-read");
    if (scene.loader != 2) p_XImage_SetDrawType(pair.frame, image_draw_type_stretch);
    p_XImage_SetDrawType(pair.peer, image_draw_type_stretch);
    Pair guard;
    const std::array<std::uint32_t, 6> guard_data{0xff193b6du,0xffd28113u,0xff3a9547u,0xffcf3156u,0xff1f68acu,0xff9b52c1u};
    guard.source = p_XImgSrc_LoadFromData(guard_data.data(), 3, 2); need(guard.source != nullptr, "independent opaque guard");
    p_XImgSrc_AddRef(guard.source); guard.frame = p_XImage_LoadSrc(guard.source); need(guard.frame != nullptr, "guard frame");
    p_XImage_AddRef(guard.frame); p_XImage_SetDrawType(guard.frame, image_draw_type_stretch);
    Window window; mark("paint.first"); window.create(pair, guard, scene); window.capture(paths, "first", scene);
    observe("paint.first.events-after", callbacks.size()); raw_native("paint.after-first", pair.source, pair.frame);
    if (scene.retry) {
        callback_mode(1); mark("paint.retry"); window.capture(paths, "retry", scene);
        observe("paint.retry.events-after", callbacks.size()); raw_native("paint.after-retry", pair.source, pair.frame);
    }
    // Replacement is attempted through the real file API; locked files retain
    // their original contents and error code in the frozen observation.
    mark("paint.replace"); SetLastError(0);
    const auto replaced = CopyFileW((paths.fixtures / "changed.png").c_str(), file.c_str(), FALSE);
    observe("paint.replace.result", replaced, ',', replaced ? 0 : GetLastError());
    window.capture(paths, "replaced", scene); raw_native("paint.after-replace", pair.source, pair.frame);
    pair.modify(false, "paint.source-modify"); window.capture(paths, "source-modified", scene);
    pair.modify(true, "paint.frame-modify"); window.capture(paths, "frame-modified", scene);
    p_XImage_SetScaleSize(pair.peer, 23, 19); p_XImage_SetSplitEqual(pair.peer, 2, 1);
    p_XImage_SetRotateAngle(pair.peer, 27.0f); p_XImage_EnableCenter(pair.peer, TRUE);
    p_XImage_SetTranColorEx(pair.peer, RGB(23,57,91), BYTE{255}); p_XImage_EnableTranColor(pair.peer, TRUE);
    mark("paint.peer-properties"); window.capture(paths, "peer-properties", scene);
    dimensions("paint.final", pair.source, pair.frame);
    observe("paint.final.peer-size", p_XImage_GetWidth(pair.peer), ',', p_XImage_GetHeight(pair.peer));
    observe("paint.final.same-source", p_XImage_GetImageSrc(pair.peer) == pair.source);
}
} // namespace file_probe
