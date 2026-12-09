#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include <imm.h>
#include <cstdio>
#include <map>
#include <string>
static std::map<std::string, unsigned> calls;
template<class F> struct Tracked {
    const char* name; F fn = nullptr;
    template<class... A> auto operator()(A... args) const -> decltype(fn(args...)) {
        ++calls[name]; return fn(args...);
    }
};
static const std::map<std::string, int> ordinals = {
    {"XEle_EnableFocus", 800},
    {"XWnd_SetFocusEle", 1946},
    {"XWnd_GetFocusEle", 1900},

    {"XEle_Create", 789},
    {"XLayout_Create", 1029},
    {"XEle_RegEventC", 861},
    {"XEle_Redraw", 859},
    {"XWidget_GetHWINDOW", 1827},
    {"XShapeText_Create", 1545},
    {"XShapeText_SetText", 1552},
    {"XAdListView_DeleteColumnGroup", 87},
    {"XAdListView_DeleteColumnItem", 88},
    {"XDraw_GetHDC", 576},
    {"XDraw_FillRectColor", 539},

    {"XListView_SetSelectItem", 1191},
    {"XListView_GetSelectItem", 1137},
    {"XListView_ExpandGroup", 1127},
    {"XListView_RefreshItem", 1176},
    {"XListView_RefreshData", 1175},
    {"XAdListView_Group_SetText", 103},
    {"XAdListView_Item_SetText", 118},
    {"XEle_SetRect", 883},
    {"XEle_Destroy", 790},
    {"XWidget_GetParent", 1831},
    {"XWidget_GetHWND", 1828},
    {"XListView_GetItemTemplate", 1133},
    {"XListView_GetItemTemplateGroup", 1134},
    {"XWnd_SetDPI", 1944},
    {"XSView_ScrollPosV", 1500},
    {"XSView_GetViewPosV", 1492},
    {"XListView_CreateEx", 1118},
    {"XListView_CreateAdapter", 1117},
    {"XAd_EnableAutoDestroy", 199},
    {"XAd_Destroy", 198},
    {"XTemp_Destroy", 1702},

    {"XInitXCGUI", 1013},
    {"XExitXCGUI", 896},
    {"XC_GetHandleCount", 332},
    {"XC_EnableErrorMessageBox", 323},
    {"XObj_GetType", 1399},
    {"XAdListView_Create", 83},
    {"XAd_AddRef", 197},
    {"XAd_Release", 201},
    {"XAd_GetRefCount", 200},
    {"XAdListView_Group_AddColumn", 89},
    {"XAdListView_Item_AddColumn", 105},
    {"XAdListView_Group_AddItemText", 92},
    {"XAdListView_Item_AddItemText", 108},
    {"XTemp_Create", 1700},
    {"XTemp_CreateNode", 1701},
    {"XTemp_SetNodeAttribute", 1723},
    {"XTemp_AddNode", 1696},
    {"XTemp_AddNodeRoot", 1697},
    {"XWnd_Create", 1865},
    {"XWnd_GetHWND", 1903},
    {"XWnd_DestroyWindow", 1869},
    {"XWnd_Redraw", 1929},
    {"XListView_Create", 1116},
    {"XListView_SetItemTemplate", 1183},
    {"XListView_BindAdapter", 1114},
    {"XListView_GetAdapter", 1128},
    {"XListView_SetItemSize", 1182},
    {"XListView_SetGroupHeight", 1180},
    {"XListView_GetTemplateObject", 1139},
    {"XListView_GetTemplateObjectGroup", 1140},
    {"XListView_GetItemIDFromHXCGUI", 1131},
    {"XListView_GetVisibleItemRange", 1141},
    {"XListView_HitTest", 1158},
    {"XEle_GetRect", 823},
    {"XShapeText_GetText", 1547},
    {"XShapeText_SetTextColor", 1554},
    {"XAdListView_Group_AddItemTextEx", 93},
    {"XAdListView_Item_AddItemTextEx", 109},
    {"XAdListView_Group_DeleteItem", 95},
    {"XAdListView_Item_DeleteItem", 110},
    {"XAdListView_Group_DeleteAllChildItem", 94},
    {"XAdListView_DeleteAllItem", 86},
    {"XAdListView_DeleteAllGroup", 85},
    {"XAdListView_DeleteAll", 84},
    {"XAdListView_Group_GetCount", 96},
    {"XAdListView_Item_GetCount", 111},
    {"XAdListView_Group_GetText", 99},
    {"XAdListView_Item_GetText", 114},
    {"XEle_RegEventC1", 862},
    {"XEle_RemoveEventC", 864},
    {"XListView_EnableTemplateReuse", 1125},
    {"XListView_EnableVirtualTable", 1126},
};
#define APIS(X) X(XInitXCGUI) X(XExitXCGUI) X(XC_GetHandleCount) \
 X(XObj_GetType) X(XAdListView_Create) X(XAd_AddRef) X(XAd_Release) X(XAd_GetRefCount) \
 X(XAdListView_Group_AddColumn) X(XAdListView_Item_AddColumn) X(XAdListView_Group_AddItemText) X(XAdListView_Item_AddItemText) \
 X(XTemp_Create) X(XTemp_CreateNode) X(XTemp_SetNodeAttribute) X(XTemp_AddNode) X(XTemp_AddNodeRoot) \
 X(XWnd_Create) X(XWnd_GetHWND) X(XWnd_DestroyWindow) X(XWnd_Redraw) \
 X(XListView_Create) X(XListView_SetItemTemplate) X(XListView_BindAdapter) X(XListView_GetAdapter) \
 X(XListView_SetItemSize) X(XListView_SetGroupHeight) X(XListView_GetTemplateObject) X(XListView_GetTemplateObjectGroup) \
 X(XListView_GetItemIDFromHXCGUI) X(XListView_GetVisibleItemRange) X(XListView_HitTest) \
 X(XEle_GetRect) X(XShapeText_GetText) X(XShapeText_SetTextColor)
#define MORE_APIS(X) X(XAdListView_Group_AddItemTextEx) X(XAdListView_Item_AddItemTextEx) \
 X(XAdListView_Group_DeleteItem) X(XAdListView_Item_DeleteItem) X(XAdListView_Group_DeleteAllChildItem) \
 X(XAdListView_DeleteAllItem) X(XAdListView_DeleteAllGroup) X(XAdListView_DeleteAll) \
 X(XAdListView_Group_GetCount) X(XAdListView_Item_GetCount) X(XAdListView_Group_GetText) X(XAdListView_Item_GetText) \
 X(XEle_RegEventC1) X(XEle_RemoveEventC) X(XListView_EnableTemplateReuse) X(XListView_EnableVirtualTable)
#define EXTRA_APIS(X) X(XListView_SetSelectItem) X(XListView_GetSelectItem) X(XListView_ExpandGroup) X(XListView_RefreshItem) X(XListView_RefreshData) X(XAdListView_Group_SetText) X(XAdListView_Item_SetText) X(XEle_SetRect) X(XEle_Destroy) X(XWidget_GetParent) X(XWidget_GetHWND) X(XListView_GetItemTemplate) X(XListView_GetItemTemplateGroup) X(XWnd_SetDPI) X(XSView_ScrollPosV) X(XSView_GetViewPosV) X(XListView_CreateEx) X(XListView_CreateAdapter) X(XAd_EnableAutoDestroy) X(XAd_Destroy) X(XTemp_Destroy)
#define CONDITION_APIS(X) X(XEle_EnableFocus) X(XWnd_SetFocusEle) X(XWnd_GetFocusEle) X(XEle_Create) X(XLayout_Create) X(XEle_RegEventC) X(XEle_Redraw) X(XWidget_GetHWINDOW) X(XShapeText_Create) X(XShapeText_SetText) X(XAdListView_DeleteColumnGroup) X(XAdListView_DeleteColumnItem) X(XDraw_GetHDC) X(XDraw_FillRectColor)
#define DECLARE(name) Tracked<decltype(&::name)> p_##name{#name};
APIS(DECLARE)
MORE_APIS(DECLARE)
EXTRA_APIS(DECLARE)
CONDITION_APIS(DECLARE)
#undef DECLARE
using test_support::require;
static unsigned created = 0, updated = 0, destroyed = 0;
static int CALLBACK on_create(HELE, listView_item_* item, int flag, BOOL*) {
    ++created; std::printf("EVENT|create=%d,%d|flag=%d|layout-type=%d\n", item->iGroup, item->iItem, flag, p_XObj_GetType(item->hLayout)); return 0;
}
static int CALLBACK on_updated(HELE, listView_item_* item, int flag, BOOL*) {
    ++updated; std::printf("EVENT|updated=%d,%d|flag=%d|layout-type=%d\n", item->iGroup, item->iItem, flag, p_XObj_GetType(item->hLayout)); return 0;
}
static int CALLBACK on_destroy(HELE, listView_item_* item, int flag, BOOL*) {
    ++destroyed; std::printf("EVENT|destroy=%d,%d|flag=%d|layout-type=%d\n", item->iGroup, item->iItem, flag, p_XObj_GetType(item->hLayout)); return 0;
}

static int CALLBACK on_select(HELE, int group, int item, BOOL*) {
    std::printf("EVENT|select=%d,%d\n", group, item); return 0;
}
static int CALLBACK on_expand(HELE, int group, BOOL expand, BOOL*) {
    std::printf("EVENT|expand=%d,%d\n", group, expand); return 0;
}
static unsigned draw_events = 0, c_events = 0;
static bool draw_valid = true;
static int CALLBACK on_draw(HELE, HDRAW draw, listView_item_* item, BOOL*) {
    ++draw_events;
    draw_valid = draw_valid && p_XObj_GetType(draw)==83 && p_XDraw_GetHDC(draw)!=nullptr && p_XObj_GetType(item->hLayout)==53;
    RECT marker{item->rcItem.left+3,item->rcItem.top+3,item->rcItem.left+8,item->rcItem.top+8};
    p_XDraw_FillRectColor(draw,&marker,0xff0000ff);
    return 0;
}
static int CALLBACK on_select_c(int,int,BOOL*) { ++c_events; return 0; }
static void attribute(void* node, const wchar_t* key, const wchar_t* value) {
    require(p_XTemp_SetNodeAttribute(node, key, value) != FALSE, "template attribute");
}
static HTEMP make_template(bool group) {
    auto temp = p_XTemp_Create(group ? listItemTemp_type_listView_group : listItemTemp_type_listView_item);
    auto root = p_XTemp_CreateNode(XC_ELE_LAYOUT);
    auto text = p_XTemp_CreateNode(XC_SHAPE_TEXT);
    require(temp && root && text, "real template tree");
    attribute(root, L"itemID", group ? L"500" : L"600");
    attribute(root, L"layout.width", L"fill"); attribute(root, L"layout.height", L"fill");
    attribute(text, L"itemID", group ? L"501" : L"601");
    attribute(text, L"layout.width", L":1"); attribute(text, L"layout.height", L"fill");
    attribute(text, L"content", L"{binding field=title}");
    require(p_XTemp_AddNode(root, text) != FALSE, "attach text node");
    require(p_XTemp_AddNodeRoot(temp, root) != FALSE, "attach template root");
    return temp;
}
static void pump() {
    MSG message{};
    const auto until = GetTickCount64() + 250;
    do {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message != WM_QUIT) { TranslateMessage(&message); DispatchMessageW(&message); }
        }
        Sleep(5);
    } while (GetTickCount64() < until);
}
static void save_capture(HWND hwnd, const std::filesystem::path& file) {
    RECT rect{}; require(GetClientRect(hwnd, &rect) != FALSE, "capture client rect");
    const int width = rect.right, height = rect.bottom;
    BITMAPINFO info{}; info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width; info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32; info.bmiHeader.biCompression = BI_RGB;
    auto dc = CreateCompatibleDC(nullptr); void* pixels = nullptr;
    auto bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    require(dc && bitmap && pixels, "capture DIB");
    auto previous = SelectObject(dc, bitmap);
    require(PrintWindow(hwnd, dc, PW_CLIENTONLY) != FALSE, "actual window PrintWindow");
    GdiFlush();
    BITMAPFILEHEADER header{}; header.bfType = 0x4d42;
    header.bfOffBits = sizeof(header) + sizeof(BITMAPINFOHEADER);
    header.bfSize = header.bfOffBits + static_cast<DWORD>(width * height * 4);
    std::ofstream stream(file, std::ios::binary);
    stream.write(reinterpret_cast<const char*>(&header), sizeof(header));
    stream.write(reinterpret_cast<const char*>(&info.bmiHeader), sizeof(BITMAPINFOHEADER));
    stream.write(static_cast<const char*>(pixels), static_cast<std::streamsize>(width) * height * 4);
    require(bool(stream), "capture saved");
    SelectObject(dc, previous); DeleteObject(bitmap); DeleteDC(dc);
}
static void snapshot(HELE list, int group, int item, const wchar_t* expected) {
    const bool is_group = item < 0;
    auto layout = is_group ? p_XListView_GetTemplateObjectGroup(list, group, 500) : p_XListView_GetTemplateObject(list, group, item, 600);
    auto text = is_group ? p_XListView_GetTemplateObjectGroup(list, group, 501) : p_XListView_GetTemplateObject(list, group, item, 601);
    require(layout && text, "actual template layout and text objects");
    const auto value = p_XShapeText_GetText(text);
    require(value && wcscmp(value, expected) == 0, "template consumed adapter text");
    p_XShapeText_SetTextColor(text, 0xff000000);
    require(p_XObj_GetType(layout) == XC_ELE_LAYOUT, "template root is a layout element");
    RECT rect{}; p_XEle_GetRect(static_cast<HELE>(layout), &rect);
    require(rect.right > rect.left && rect.bottom > rect.top, "nonempty live layout rectangle");
    int actual_group = -99, actual_item = -99;
    const auto mapped = p_XListView_GetItemIDFromHXCGUI(list, text, &actual_group, &actual_item);
    std::printf("OBS|instance=%d,%d|type=%d,%d|rect=%ld,%ld,%ld,%ld|map=%d,%d,%d|text=", group, item,
                p_XObj_GetType(layout), p_XObj_GetType(text), rect.left, rect.top, rect.right, rect.bottom,
                mapped, actual_group, actual_item);
    for (auto at = value; *at; ++at) std::printf("%04x,", static_cast<unsigned>(*at));
    std::printf("\n");
}
int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout,nullptr,_IONBF,0);
    try {
        const bool oracle = argc == 5 && std::wstring(argv[1]) == L"--original";
        require(argc == (oracle ? 5 : 4), "DLL, output and case; optional --original");
        const int arg = oracle ? 2 : 1;
        const std::filesystem::path original(argv[arg]), output(argv[arg + 1]);
        const std::wstring mode = argv[arg + 2];
        require(original.is_absolute(), "absolute DLL path");
        if (oracle) {
            require(test_support::digest_file(original) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "pinned original");
            require(test_support::absent(L"XCGUI_rebuilt.dll"), "no rebuilt");
        } else require(test_support::absent(L"XCGUI.dll"), "no original");
        auto module = LoadLibraryW(original.c_str()); require(module != nullptr, "load target");
        std::printf("LOADED|%s\n", oracle ? "original" : "candidate");
        int missing = 0;
#define LOAD(name) p_##name.fn = reinterpret_cast<decltype(p_##name.fn)>(GetProcAddress(module, #name)); \
        if (!p_##name.fn) { ++missing; std::printf("MISSING|%s\n", #name); } \
        else { require(reinterpret_cast<FARPROC>(p_##name.fn) == GetProcAddress(module, MAKEINTRESOURCEA(ordinals.at(#name))), "exact ordinal " #name); std::printf("ORD|%s|%d\n", #name, ordinals.at(#name)); }
        APIS(LOAD)
        MORE_APIS(LOAD)
        EXTRA_APIS(LOAD)
        if(mode==L"conditions" || mode==L"input") { CONDITION_APIS(LOAD) }
#undef LOAD
        if (missing) {
            require(FreeLibrary(module) != FALSE, "unload missing target");
            std::printf("RESULT=MISSING|count=%d\n", missing); return 2;
        }
        ImmDisableIME(GetCurrentThreadId());
        // Oracle-only UI suppression is harness setup, outside binding coverage.
        if (oracle) {
            auto suppress = reinterpret_cast<decltype(&::XC_EnableErrorMessageBox)>(GetProcAddress(module,"XC_EnableErrorMessageBox"));
            require(suppress != nullptr,"oracle diagnostic suppression");
            suppress(FALSE);
        }
        require(p_XInitXCGUI(FALSE) != FALSE, "GDI initialization");
        const int before = p_XC_GetHandleCount();
        auto adapter = p_XAdListView_Create(); require(adapter != nullptr, "adapter");
        p_XAd_AddRef(adapter);
        require(p_XAdListView_Group_AddColumn(adapter, L"title") == 0, "group title column");
        require(p_XAdListView_Item_AddColumn(adapter, L"title") == 0, "item title column");
        for (int group = 0; group < 2; ++group) {
            require(p_XAdListView_Group_AddItemText(adapter, group ? L"Group B" : L"Group A", -1) == group, "group text");
            require(p_XAdListView_Item_AddItemText(adapter, group, L"Item one", -1) == 0, "first item");
            require(p_XAdListView_Item_AddItemText(adapter, group, L"Item two", -1) == 1, "second item");
        }
        auto window = p_XWnd_Create(80, 80, 640, 480, L"ListView original binding probe", nullptr, 0);
        require(window != nullptr, "real window");
        auto hwnd = p_XWnd_GetHWND(window); require(IsWindow(hwnd) != FALSE, "real HWND");
        auto list = p_XListView_Create(16, 16, 480, 320, window); require(list != nullptr, "real ListView");
        p_XListView_EnableTemplateReuse(list, TRUE);
        require(p_XEle_RegEventC1(list, XE_LISTVIEW_TEMP_CREATE, reinterpret_cast<void*>(&on_create)) != FALSE, "register create event");
        require(p_XEle_RegEventC1(list, XE_LISTVIEW_TEMP_CREATE_END, reinterpret_cast<void*>(&on_updated)) != FALSE, "register update event");
        require(p_XEle_RegEventC1(list, XE_LISTVIEW_TEMP_DESTROY, reinterpret_cast<void*>(&on_destroy)) != FALSE, "register destroy event");
        require(p_XListView_SetItemTemplate(list, make_template(true)) != FALSE, "group template ownership transfer");
        require(p_XListView_SetItemTemplate(list, make_template(false)) != FALSE, "item template ownership transfer");
        p_XListView_SetGroupHeight(list, 28); p_XListView_SetItemSize(list, 120, 36);
        p_XListView_BindAdapter(list, adapter);
        require(p_XListView_GetAdapter(list) == adapter, "bound actual adapter");
        std::printf("OBS|bound|list-type=%d|adapter-ref=%d\n", p_XObj_GetType(list), p_XAd_GetRefCount(adapter));
        ShowWindow(hwnd, SW_SHOWNOACTIVATE); p_XWnd_Redraw(window, TRUE); pump();
        for (int group = 0; group < 2; ++group) {
            snapshot(list, group, -1, group ? L"Group B" : L"Group A");
            snapshot(list, group, 0, L"Item one"); snapshot(list, group, 1, L"Item two");
        }
        p_XWnd_Redraw(window, TRUE); pump(); save_capture(hwnd, output / "p0.bmp");
        int g1 = -99, g2 = -99, sg = -99, si = -99, eg = -99, ei = -99;
        p_XListView_GetVisibleItemRange(list, &g1, &g2, &sg, &si, &eg, &ei);
        std::printf("OBS|visible=%d,%d;%d,%d;%d,%d\n", g1, g2, sg, si, eg, ei);
        POINT point{10, 40}; int hg = -99, hi = -99;
        const auto hit = p_XListView_HitTest(list, &point, &hg, &hi);
        std::printf("OBS|hit=%d;%d,%d\n", hit, hg, hi);
        struct Mutation { const char* name; int operation; };
        const Mutation mutations[] = {
            {"group-insert", 0}, {"group-insert-ex", 1}, {"item-insert", 2}, {"item-insert-ex", 3},
            {"group-delete", 4}, {"item-delete", 5}, {"group-clear-children", 6},
            {"clear-all-items", 7}, {"clear-all-groups", 8}, {"clear-all", 9},
        };
        if (mode == L"mutations") for (const auto& mutation : mutations) {
            int result = -99;
            switch (mutation.operation) {
            case 0: result = p_XAdListView_Group_AddItemText(adapter, L"Inserted group", 0); break;
            case 1: result = p_XAdListView_Group_AddItemTextEx(adapter, L"title", L"Named group", 1); break;
            case 2: result = p_XAdListView_Item_AddItemText(adapter, 2, L"Inserted item", 0); break;
            case 3: result = p_XAdListView_Item_AddItemTextEx(adapter, 2, L"title", L"Named item", 1); break;
            case 4: result = p_XAdListView_Group_DeleteItem(adapter, 1); break;
            case 5: result = p_XAdListView_Item_DeleteItem(adapter, 1, 1); break;
            case 6: p_XAdListView_Group_DeleteAllChildItem(adapter, 1); break;
            case 7: p_XAdListView_DeleteAllItem(adapter); break;
            case 8: p_XAdListView_DeleteAllGroup(adapter); break;
            case 9:
                require(p_XAdListView_Group_AddItemText(adapter, L"Before clear", -1) == 0, "repopulate before clear");
                require(p_XAdListView_Item_AddItemText(adapter, 0, L"Before clear item", -1) == 0, "repopulate item before clear");
                p_XAdListView_DeleteAll(adapter); break;
            }
            std::printf("OBS|mutation=%s|result=%d|events-return=%u,%u,%u\n", mutation.name, result, created, updated, destroyed);
            p_XWnd_Redraw(window, TRUE); pump();
            const int groups = p_XAdListView_Group_GetCount(adapter);
            for (int group = 0; group < groups; ++group) {
                snapshot(list, group, -1, p_XAdListView_Group_GetText(adapter, group, 0));
                const int items = p_XAdListView_Item_GetCount(adapter, group);
                for (int item = 0; item < items; ++item) snapshot(list, group, item, p_XAdListView_Item_GetText(adapter, group, item, 0));
            }
            std::printf("OBS|mutation-painted=%s|groups=%d|events=%u,%u,%u\n", mutation.name, groups, created, updated, destroyed);
            save_capture(hwnd, output / (std::string(mutation.name) + ".bmp"));
        }

        if (mode == L"p2") {
            require(p_XEle_RegEventC1(list, XE_LISTVIEW_SELECT, reinterpret_cast<void*>(&on_select)), "select callback");
            require(p_XEle_RegEventC1(list, XE_LISTVIEW_EXPAND, reinterpret_cast<void*>(&on_expand)), "expand callback");
            auto selection = [&](const char* stage) {
                int group=-99, item=-99; const auto ok=p_XListView_GetSelectItem(list,&group,&item);
                std::printf("OBS|selection=%s|result=%d|index=%d,%d\n",stage,ok,group,item);
            };
            selection("initial");
            std::printf("OBS|select-set=%d\n",p_XListView_SetSelectItem(list,0,1)); selection("set");
            std::printf("OBS|select-same=%d\n",p_XListView_SetSelectItem(list,0,1));
            std::printf("OBS|select-invalid-item=%d\n",p_XListView_SetSelectItem(list,0,99)); selection("invalid-item");
            // Native input traverses the actual window's element hit-testing path.
            SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(26,56));
            SendMessageW(hwnd,WM_LBUTTONUP,0,MAKELPARAM(26,56)); selection("native-click");
            std::printf("OBS|collapse=%d\n",p_XListView_ExpandGroup(list,0,FALSE));
            p_XWnd_Redraw(window,TRUE); pump(); snapshot(list,1,-1,L"Group B");
            std::printf("OBS|expand=%d\n",p_XListView_ExpandGroup(list,0,TRUE));
            p_XWnd_Redraw(window,TRUE); pump(); snapshot(list,0,0,L"Item one");
            p_XAdListView_Group_SetText(adapter,0,0,L"新组🙂"); p_XAdListView_Item_SetText(adapter,0,0,0,L"新项🙂");
            snapshot(list,0,-1,L"Group A"); snapshot(list,0,0,L"Item one");
            p_XListView_RefreshItem(list,0,-1); p_XListView_RefreshItem(list,0,0);
            p_XWnd_Redraw(window,TRUE); pump(); snapshot(list,0,-1,L"新组🙂"); snapshot(list,0,0,L"新项🙂");
            p_XListView_RefreshData(list); p_XWnd_Redraw(window,TRUE); pump();
            snapshot(list,1,0,L"Item one");
            for(int i=2;i<32;++i) p_XAdListView_Item_AddItemText(adapter,0,L"scroll item",-1);
            RECT size{16,16,256,156}; p_XEle_SetRect(list,&size,TRUE,adjustLayout_all,0); p_XWnd_Redraw(window,TRUE); pump();
            auto range = [&](const char* stage) {
                int a,b,c,d,e,f;p_XListView_GetVisibleItemRange(list,&a,&b,&c,&d,&e,&f);
                std::printf("OBS|scroll-range=%s|pos=%d|range=%d,%d;%d,%d;%d,%d\n",stage,p_XSView_GetViewPosV(list),a,b,c,d,e,f);
            };
            range("top");std::printf("OBS|scroll-set=%d\n",p_XSView_ScrollPosV(list,260));
            p_XWnd_Redraw(window,TRUE);pump();range("down");save_capture(hwnd,output/"scroll.bmp");
            p_XSView_ScrollPosV(list,0);p_XWnd_Redraw(window,TRUE);pump();range("return");snapshot(list,0,0,L"新项🙂");
            require(p_XEle_RemoveEventC(list,XE_LISTVIEW_SELECT,reinterpret_cast<void*>(&on_select)),"remove select");
            require(p_XEle_RemoveEventC(list,XE_LISTVIEW_EXPAND,reinterpret_cast<void*>(&on_expand)),"remove expand");
        }
        if (mode == L"p3") {
            std::printf("OBS|parents=%d,%d|native=%d\n",p_XWidget_GetParent(list)==window,
                p_XWidget_GetParent(p_XListView_GetTemplateObject(list,0,0,600))==list,p_XWidget_GetHWND(list)==hwnd);
            auto replacement=make_template(false); require(p_XListView_SetItemTemplate(list,replacement),"replace template");
            require(p_XListView_GetItemTemplate(list)==replacement,"installed replacement");
            require(p_XListView_GetItemTemplateGroup(list)!=nullptr,"installed group template");
            p_XListView_RefreshData(list); p_XWnd_Redraw(window,TRUE);pump();snapshot(list,0,0,L"Item one");
            p_XWnd_SetDPI(window,144);p_XWnd_Redraw(window,TRUE);pump();snapshot(list,0,0,L"Item one");save_capture(hwnd,output/"dpi144.bmp");
            p_XWnd_SetDPI(window,96);p_XWnd_Redraw(window,TRUE);pump();
            p_XListView_BindAdapter(list,adapter);std::printf("OBS|same-rebind-ref=%d\n",p_XAd_GetRefCount(adapter));
            p_XWnd_Redraw(window,TRUE);pump();
            int a,b,c,d,e,f;p_XListView_GetVisibleItemRange(list,&a,&b,&c,&d,&e,&f);
            std::printf("OBS|same-rebind-range=%d,%d;%d,%d;%d,%d\n",a,b,c,d,e,f);
        }
        if (mode == L"defaults") {
            auto extra=p_XListView_CreateEx(16,340,480,120,window);require(extra!=nullptr,"default CreateEx");
            auto automatic=p_XListView_GetAdapter(extra);require(automatic!=nullptr,"automatic adapter");
            std::printf("OBS|default-adapter|refs=%d|templates=%d,%d\n",p_XAd_GetRefCount(automatic),
                p_XListView_GetItemTemplateGroup(extra)!=nullptr,p_XListView_GetItemTemplate(extra)!=nullptr);
            const int g=p_XAdListView_Group_AddItemText(automatic,L"Default group",-1);
            const int i=p_XAdListView_Item_AddItemText(automatic,g,L"Default item",-1);
            std::printf("OBS|default-add=%d,%d\n",g,i);p_XWnd_Redraw(window,TRUE);pump();
            for(int id=0;id<5;++id) {
                auto go=p_XListView_GetTemplateObjectGroup(extra,0,id),it=p_XListView_GetTemplateObject(extra,0,0,id);
                std::printf("OBS|default-object=%d|types=%d,%d\n",id,p_XObj_GetType(go),p_XObj_GetType(it));
                for(auto h:{go,it})if(p_XObj_GetType(h)==62) {auto text=p_XShapeText_GetText(h);std::printf("OBS|default-text=");for(auto q=text;q&&*q;++q)std::printf("%04x,",static_cast<unsigned>(*q));std::printf("\n");}
            }
            save_capture(hwnd,output/"defaults.bmp");p_XEle_Destroy(extra);
            std::printf("OBS|default-destroy|type=%d|adapter-type=%d\n",p_XObj_GetType(extra),p_XObj_GetType(automatic));
        }

        if (mode == L"conditions") {
            int a=-99,b=-99;
            const auto mapped=p_XListView_GetItemIDFromHXCGUI(list,window,&a,&b);
            std::printf("OBS|failure-map=%d,%d,%d\n",mapped,a,b);
            POINT outside{470,310};a=-99;b=-99;
            auto hit_out=p_XListView_HitTest(list,&outside,&a,&b);
            std::printf("OBS|failure-hit=%d,%d,%d\n",hit_out,a,b);
            auto group_select=p_XListView_SetSelectItem(list,0,-1);p_XListView_GetSelectItem(list,&a,&b);
            std::printf("OBS|group-select=%d,%d,%d\n",group_select,a,b);
            auto clear_select=p_XListView_SetSelectItem(list,-1,-1);p_XListView_GetSelectItem(list,&a,&b);
            std::printf("OBS|clear-select=%d,%d,%d\n",clear_select,a,b);
            p_XListView_SetSelectItem(list,0,1);
            p_XAdListView_Item_AddItemText(adapter,0,L"front",0);p_XListView_GetSelectItem(list,&a,&b);
            std::printf("OBS|insert-selection=%d,%d\n",a,b);
            p_XAdListView_Item_DeleteItem(adapter,0,0);
            std::printf("STAGE|conditions-deleted\n");
            p_XWnd_Redraw(window,TRUE);pump();
            std::printf("STAGE|conditions-painted\n");
            require(p_XEle_RegEventC1(list,XE_LISTVIEW_DRAWITEM,reinterpret_cast<void*>(&on_draw)),"paint callback");
            std::printf("STAGE|conditions-registered-draw\n");
            require(p_XEle_RegEventC(list,XE_LISTVIEW_SELECT,reinterpret_cast<void*>(&on_select_c)),"C callback");
            std::printf("STAGE|conditions-registered-select\n");
            p_XWnd_Redraw(window,TRUE);pump();
            SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(26,56));SendMessageW(hwnd,WM_LBUTTONUP,0,MAKELPARAM(26,56));
            std::printf("OBS|callbacks=%d,%d,%u\n",draw_events>0,draw_valid,c_events);
            save_capture(hwnd,output/"draw-event.bmp");
            require(p_XEle_RemoveEventC(list,XE_LISTVIEW_DRAWITEM,reinterpret_cast<void*>(&on_draw)),"remove draw callback");
            require(p_XEle_RemoveEventC(list,XE_LISTVIEW_SELECT,reinterpret_cast<void*>(&on_select_c)),"remove C callback");
            auto second_remove=p_XEle_RemoveEventC(list,XE_LISTVIEW_SELECT,reinterpret_cast<void*>(&on_select_c));
            std::printf("OBS|remove-absent=%d\n",second_remove);
            auto layout=p_XLayout_Create(505,16,120,220,window);require(layout!=nullptr,"public nested layout");
            auto element=p_XEle_Create(1,1,100,60,layout);require(element!=nullptr,"public element");
            auto label=p_XShapeText_Create(2,2,90,30,L"public text",element);require(label!=nullptr,"public shape");
            p_XShapeText_SetText(label,L"public Unicode 文🙂");p_XShapeText_SetTextColor(label,0xff008000);p_XEle_Redraw(element,TRUE);
            std::printf("OBS|public-tree=%d,%d,%d|parents=%d,%d|window=%d\n",p_XObj_GetType(layout),p_XObj_GetType(element),p_XObj_GetType(label),p_XWidget_GetParent(element)==layout,p_XWidget_GetParent(label)==element,p_XWidget_GetHWINDOW(label)==window);
            require(wcscmp(p_XShapeText_GetText(label),L"public Unicode 文🙂")==0,"public shape text");
            RECT before_rect{};p_XEle_GetRect(element,&before_rect);
            RECT inverted{9,9,1,1};auto bad_rect=p_XEle_SetRect(element,&inverted,FALSE,adjustLayout_all,0);
            RECT after_rect{};p_XEle_GetRect(element,&after_rect);
            std::printf("OBS|rect-invalid=%d,%d\n",bad_rect,EqualRect(&before_rect,&after_rect));
            RECT moved{3,4,102,63};auto move=p_XEle_SetRect(element,&moved,TRUE,adjustLayout_all,13);
            auto same=p_XEle_SetRect(element,&moved,FALSE,adjustLayout_all,14);
            RECT resized{3,4,111,71};auto resize=p_XEle_SetRect(element,&resized,TRUE,adjustLayout_all,15);
            std::printf("OBS|rect-changes=%d,%d,%d\n",move,same,resize);
            p_XWnd_Redraw(window,TRUE);pump();save_capture(hwnd,output/"public-tree.bmp");
            p_XEle_Destroy(layout);
            std::printf("OBS|public-destroy=%d,%d,%d\n",p_XObj_GetType(layout),p_XObj_GetType(element),p_XObj_GetType(label));
            // Empty-first binding uses custom template fields through CreateAdapter.
            auto empty=p_XListView_Create(16,340,480,120,window);require(empty!=nullptr,"empty list");
            require(p_XListView_SetItemTemplate(empty,make_template(true)),"empty group template");
            require(p_XListView_SetItemTemplate(empty,make_template(false)),"empty item template");
            auto empty_ad=p_XListView_CreateAdapter(empty);require(empty_ad!=nullptr,"field-derived adapter");
            p_XAd_EnableAutoDestroy(empty_ad,FALSE);
            auto empty_group=p_XAdListView_Group_AddItemTextEx(empty_ad,L"title",L"Empty-first group",-1);
            auto empty_item=p_XAdListView_Item_AddItemTextEx(empty_ad,0,L"title",L"Empty-first item",-1);
            std::printf("OBS|empty-first=%d,%d|refs=%d\n",empty_group,empty_item,p_XAd_GetRefCount(empty_ad));
            p_XListView_SetItemSize(empty,120,36);p_XWnd_Redraw(window,TRUE);pump();
            snapshot(empty,0,-1,L"Empty-first group");snapshot(empty,0,0,L"Empty-first item");
            auto wrong=p_XTemp_Create(listItemTemp_type_listBox);require(wrong!=nullptr,"valid wrong-family template");
            auto wrong_root=p_XTemp_CreateNode(XC_ELE_LAYOUT);p_XTemp_AddNodeRoot(wrong,wrong_root);
            auto installed=p_XListView_GetItemTemplate(empty);auto rejected=p_XListView_SetItemTemplate(empty,wrong);
            std::printf("OBS|wrong-template=%d,%d\n",rejected,p_XListView_GetItemTemplate(empty)==installed);p_XTemp_Destroy(wrong);
            // Removing columns changes data; existing instances retain text until refresh.
            p_XAdListView_DeleteColumnGroup(empty_ad,0);p_XAdListView_DeleteColumnItem(empty_ad,0);
            snapshot(empty,0,-1,L"Empty-first group");snapshot(empty,0,0,L"Empty-first item");
            p_XListView_RefreshData(empty);p_XWnd_Redraw(window,TRUE);pump();
            auto gt=p_XShapeText_GetText(p_XListView_GetTemplateObjectGroup(empty,0,501));
            auto it=p_XShapeText_GetText(p_XListView_GetTemplateObject(empty,0,0,601));
            std::printf("OBS|deleted-column-text=%d,%d\n",gt&&!*gt,it&&!*it);
            p_XEle_Destroy(empty);
            std::printf("OBS|autodestroy-disabled=%d,%d\n",p_XObj_GetType(empty_ad),p_XAd_GetRefCount(empty_ad));
            p_XAd_Destroy(empty_ad);
            // One adapter has a single reverse binding; the second view receives additions.
            auto shared=p_XListView_Create(16,340,480,120,window);
            require(p_XListView_SetItemTemplate(shared,make_template(true)),"shared group template");
            require(p_XListView_SetItemTemplate(shared,make_template(false)),"shared item template");
            p_XListView_SetItemSize(shared,120,36);p_XListView_BindAdapter(shared,adapter);
            std::printf("OBS|shared-refs=%d\n",p_XAd_GetRefCount(adapter));
            p_XAdListView_Item_AddItemText(adapter,0,L"shared new",-1);p_XWnd_Redraw(window,TRUE);pump();
            std::printf("OBS|shared-notify=%d,%d\n",p_XListView_GetTemplateObject(list,0,2,601)!=nullptr,p_XListView_GetTemplateObject(shared,0,2,601)!=nullptr);
            p_XEle_Destroy(shared);std::printf("OBS|shared-after-destroy=%d\n",p_XAd_GetRefCount(adapter));
        }
        if(mode==L"input") {
            SetFocus(hwnd);p_XEle_EnableFocus(list,TRUE);p_XWnd_SetFocusEle(window,list);std::printf("OBS|explicit-focus=%d\n",p_XWnd_GetFocusEle(window)==list);
            require(p_XEle_RegEventC1(list,XE_LISTVIEW_SELECT,reinterpret_cast<void*>(&on_select)),"key select callback");
            require(p_XEle_RegEventC1(list,XE_LISTVIEW_EXPAND,reinterpret_cast<void*>(&on_expand)),"input expand callback");
            SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(26,56));SendMessageW(hwnd,WM_LBUTTONUP,0,MAKELPARAM(26,56));
            auto selected=[&](const char* stage){int g=-99,i=-99;auto r=p_XListView_GetSelectItem(list,&g,&i);std::printf("OBS|input-select=%s,%d,%d,%d\n",stage,r,g,i);};
            for(auto key:{VK_RIGHT,VK_DOWN,VK_LEFT,VK_UP}){SendMessageW(hwnd,WM_KEYDOWN,key,0);SendMessageW(hwnd,WM_KEYUP,key,0);selected(key==VK_RIGHT?"right":key==VK_DOWN?"down":key==VK_LEFT?"left":"up");}
            SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(26,30));SendMessageW(hwnd,WM_LBUTTONUP,0,MAKELPARAM(26,30));
            p_XWnd_Redraw(window,TRUE);pump();selected("group-click");
            std::printf("OBS|group-click-item-visible=%d\n",p_XListView_GetTemplateObject(list,0,0,601)!=nullptr);
            require(p_XEle_RemoveEventC(list,XE_LISTVIEW_SELECT,reinterpret_cast<void*>(&on_select)),"remove key callback");
            require(p_XEle_RemoveEventC(list,XE_LISTVIEW_EXPAND,reinterpret_cast<void*>(&on_expand)),"remove expand callback");
            p_XListView_ExpandGroup(list,0,TRUE);
            p_XListView_EnableTemplateReuse(list,FALSE);
            for(int i=2;i<20;++i)p_XAdListView_Item_AddItemText(adapter,0,L"wheel text",-1);
            RECT small{16,16,256,156};p_XEle_SetRect(list,&small,TRUE,adjustLayout_all,0);p_XWnd_Redraw(window,TRUE);pump();
            SendMessageW(hwnd,WM_MOUSEMOVE,0,MAKELPARAM(40,55));
            POINT screen{40,55};ClientToScreen(hwnd,&screen);
            SendMessageW(hwnd,WM_MOUSEWHEEL,MAKEWPARAM(0,static_cast<WORD>(-WHEEL_DELTA)),MAKELPARAM(screen.x,screen.y));p_XWnd_Redraw(window,TRUE);pump();
            std::printf("OBS|wheel-position=%d\n",p_XSView_GetViewPosV(list));
            p_XSView_ScrollPosV(list,0);p_XWnd_Redraw(window,TRUE);pump();
            p_XSView_ScrollPosV(list,1);p_XWnd_Redraw(window,TRUE);pump();
            std::printf("OBS|scroll-unit=%d\n",p_XSView_GetViewPosV(list));
            p_XWnd_SetDPI(window,120);p_XWnd_Redraw(window,TRUE);pump();save_capture(hwnd,output/"dpi120.bmp");
            p_XWnd_SetDPI(window,96);
        }
        if (mode == L"lifetime") {
            for (int operation=0;operation<3;++operation) {
                auto extra=p_XListView_Create(16,340,480,120,window);
                require(extra!=nullptr,"lifetime extra control");
                require(p_XListView_SetItemTemplate(extra,make_template(true)),"lifetime group template");
                require(p_XListView_SetItemTemplate(extra,make_template(false)),"lifetime item template");
                auto data=p_XListView_CreateAdapter(extra);require(data!=nullptr,"lifetime auto adapter");
                require(p_XAdListView_Group_AddItemText(data,L"Lifetime group",-1)==0,"lifetime group");
                require(p_XAdListView_Item_AddItemText(data,0,L"Lifetime item",-1)==0,"lifetime item");
                p_XWnd_Redraw(window,TRUE);pump();
                auto instance=p_XListView_GetTemplateObject(extra,0,0,600);
                require(instance!=nullptr,"live template before bound destruction");
                if(operation==0)p_XAd_Destroy(data);
                else if(operation==1)p_XAd_Release(data);
                else p_XListView_BindAdapter(extra,data);
                std::printf("OBS|lifetime=%d|adapter-type=%d|binding-same=%d|instance-type=%d|template-present=%d\n",
                    operation,p_XObj_GetType(data),p_XListView_GetAdapter(extra)==data,p_XObj_GetType(instance),
                    p_XListView_GetTemplateObject(extra,0,0,600)!=nullptr);
                p_XWnd_Redraw(window,TRUE);pump();
                p_XEle_Destroy(extra);
                std::printf("OBS|lifetime-after-view=%d|adapter-type=%d\n",operation,p_XObj_GetType(data));
            }
        }
        HXCGUI replacement_adapter = nullptr;
        if (mode == L"item-virtual") {
            const int prior = p_XAdListView_Item_GetCount(adapter, 0);
            p_XListView_EnableVirtualTable(list, TRUE);
            const auto removed = p_XAdListView_Item_DeleteItem(adapter, 0, 0);
            const int after = p_XAdListView_Item_GetCount(adapter, 0);
            std::printf("OBS|item-virtual-delete|return=%d|items=%d,%d\n", removed, prior, after);
            require(after == prior - 1, "item deletion changes data despite controller mode");
        } else if (mode == L"group-rebound") {
            replacement_adapter = p_XAdListView_Create(); require(replacement_adapter != nullptr, "replacement adapter");
            p_XAd_AddRef(replacement_adapter);
            require(p_XAdListView_Group_AddColumn(replacement_adapter, L"title") == 0, "replacement group column");
            require(p_XAdListView_Item_AddColumn(replacement_adapter, L"title") == 0, "replacement item column");
            require(p_XAdListView_Group_AddItemText(replacement_adapter, L"Replacement", -1) == 0, "replacement group");
            p_XListView_BindAdapter(list, replacement_adapter);
            p_XAdListView_DeleteAllGroup(replacement_adapter);
            const int prior = p_XAdListView_Group_GetCount(adapter);
            const auto removed = p_XAdListView_Group_DeleteItem(adapter, 0);
            const int after = p_XAdListView_Group_GetCount(adapter);
            std::printf("OBS|group-rebound-delete|return=%d|groups=%d,%d|refs=%d,%d\n", removed, prior, after,
                        p_XAd_GetRefCount(adapter), p_XAd_GetRefCount(replacement_adapter));
            require(after == prior - 1, "group deletion changes old adapter despite controller mismatch");
        }
        require(created > 0 && updated > 0, "actual template creation events");
        if (mode == L"mutations") require(destroyed > 0, "actual template destruction events");
        require(p_XEle_RemoveEventC(list, XE_LISTVIEW_TEMP_CREATE, reinterpret_cast<void*>(&on_create)) != FALSE, "remove create event");
        require(p_XEle_RemoveEventC(list, XE_LISTVIEW_TEMP_CREATE_END, reinterpret_cast<void*>(&on_updated)) != FALSE, "remove update event");
        require(p_XEle_RemoveEventC(list, XE_LISTVIEW_TEMP_DESTROY, reinterpret_cast<void*>(&on_destroy)) != FALSE, "remove destroy event");
        p_XWnd_DestroyWindow(window); require(IsWindow(hwnd) == FALSE, "native window destroyed");
        std::printf("OBS|after-window-destroy|list-type=%d|adapter-ref=%d\n", p_XObj_GetType(list), p_XAd_GetRefCount(adapter));
        p_XAd_Release(adapter);
        if (replacement_adapter) p_XAd_Release(replacement_adapter);
        std::printf("OBS|cleanup-delta=%d\n", p_XC_GetHandleCount() - before);
        p_XExitXCGUI(); require(FreeLibrary(module) != FALSE, "actual unload");
        require(test_support::absent(original.filename().c_str()), "module actually absent");
        for (const auto& call : calls) std::printf("CALL|%s|%u\n", call.first.c_str(), call.second);
        std::printf("UNLOADED|1\n");
        std::printf("RESULT=PASS checks=%d\n", test_support::checks);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL %s\n", error.what()); return 1;
    }
}
