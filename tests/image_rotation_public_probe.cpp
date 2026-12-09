// One render case per isolated process; state/extremes never create a window.
#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include "image_native_test.h"
#include "image_rotation_cases.h"
#include <imm.h>
#include <algorithm>
#include <cstdio>
#include <iomanip>
#include <map>
#include <sstream>
#include <type_traits>
#include <cstring>

static_assert(std::is_same_v<decltype(&XImage_SetRotateAngle), float (WINAPI*)(HIMAGE, float)>);
#define APIS(X) \
 X(XInitXCGUI) X(XExitXCGUI) X(XC_GetHandleCount) X(XObj_GetType) \
 X(XImage_SetRotateAngle) X(XImage_SetScaleSize) X(XImage_SetSplitEqual) X(XImage_EnableCenter) X(XImage_IsCenter) \
 X(XImage_SetDrawType) X(XImage_SetDrawTypeAdaptive) X(XImage_GetDrawType) \
 X(XImgSrc_LoadFromData) X(XImgSrc_AddRef) X(XImgSrc_Release) X(XImgSrc_GetRefCount) \
 X(XImgSrc_GetWidth) X(XImgSrc_GetHeight) X(XImgSrc_GetGdiplusBitmap) X(XImgSrc_GetWicBitMap) X(XImgSrc_ModifyData) \
 X(XImage_LoadSrc) X(XImage_AddRef) X(XImage_Release) X(XImage_GetRefCount) X(XImage_ModifyData) \
 X(XImage_GetWidth) X(XImage_GetHeight) X(XImage_GetImageSrc) X(XImage_GetGdiplusBitmap) X(XImage_GetWicBitMap) \
 X(XWnd_Create) X(XWnd_GetHWND) X(XWnd_DestroyWindow) X(XWnd_Redraw) X(XWnd_SetDPI) \
 X(XAdListView_Create) X(XAd_AddRef) X(XAd_Release) X(XAdListView_Group_AddColumn) \
 X(XAdListView_Item_AddColumn) X(XAdListView_Group_AddItemText) X(XAdListView_Item_AddItemImage) X(XAdListView_Item_SetImage) \
 X(XListView_Create) X(XListView_BindAdapter) X(XListView_SetItemTemplate) X(XListView_SetGroupHeight) \
 X(XListView_SetItemSize) X(XListView_RefreshItem) X(XListView_RefreshData) X(XListView_GetTemplateObject) \
 X(XTemp_Create) X(XTemp_CreateNode) X(XTemp_SetNodeAttribute) X(XTemp_AddNode) X(XTemp_AddNodeRoot) \
 X(XEle_GetRect) X(XEle_SetRect) X(XSView_GetViewPosV)

static std::map<std::string, unsigned> calls;
static std::map<std::string, std::string> observations;
static unsigned checks = 0, failures = 0;
template<class F> struct Tracked {
    const char* name;
    F fn = nullptr;
    template<class... A> auto operator()(A... args) const -> decltype(fn(args...)) {
        ++calls[name]; return fn(args...);
    }
};
#ifdef IMAGE_ROTATION_LINKED
#define DECLARE(name) static Tracked<decltype(&::name)> p_##name{#name, &::name};
#else
#define DECLARE(name) static Tracked<decltype(&::name)> p_##name{#name};
#endif
APIS(DECLARE)
#undef DECLARE
static decltype(&::XShape_GetRect) shape_rect = nullptr;
static void need(bool value, const char* message) { test_support::require(value, message); }
static void check(bool value, const std::string& message) {
    ++checks;
    if (!value) { ++failures; std::printf("FAIL|%s\n", message.c_str()); }
}
template<class... A> static void observe(const std::string& key, A... args) {
    std::ostringstream text; ((text << args), ...);
    need(observations.emplace(key, text.str()).second, "unique observation");
    std::printf("OBS|%s|%s\n", key.c_str(), text.str().c_str());
}
static std::string rect_text(RECT value) {
    std::ostringstream out;
    out << value.left << ',' << value.top << ',' << value.right << ',' << value.bottom;
    return out.str();
}
static std::string pixel_text(const ImagePixels& native) {
    std::ostringstream out; out << std::hex << std::setfill('0');
    for (auto pixel : native.pixels) out << std::setw(8) << pixel;
    return out.str();
}
static std::vector<std::uint32_t> read_fixture(const std::filesystem::path& directory, const Fixture& fixture) {
    std::ifstream input(directory/(std::string(fixture.name)+".bgra"), std::ios::binary|std::ios::ate);
    need(bool(input), "raw BGRA fixture exists");
    const auto size = static_cast<std::size_t>(fixture.width*fixture.height);
    need(input.tellg() == static_cast<std::streamoff>(size*4), "exact fixture size");
    std::vector<std::uint32_t> data(size); input.seekg(0);
    input.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(size*4));
    need(bool(input), "complete fixture read"); return data;
}
static void mode(HIMAGE frame, int value) {
    const BOOL result = value == 2 ? p_XImage_SetDrawTypeAdaptive(frame, 1, 1, 1, 2) :
        p_XImage_SetDrawType(frame, static_cast<image_draw_type_>(value));
    check(result == TRUE && static_cast<int>(p_XImage_GetDrawType(frame)) == value, "mode accepted");
}
struct Pair {
    HIMAGE source = nullptr, frame = nullptr, peer = nullptr;
    ImagePixels native;
    int width = 0, height = 0;
    ~Pair() {
        if (peer) p_XImage_Release(peer);
        if (frame) p_XImage_Release(frame);
        if (source) p_XImgSrc_Release(source);
    }
    void load(const std::filesystem::path& directory, const Fixture& fixture) {
        const auto data = read_fixture(directory, fixture);
        source = p_XImgSrc_LoadFromData(data.data(), fixture.width, fixture.height);
        need(source != nullptr, "source created");
        check(p_XImgSrc_GetRefCount(source) == 0, "initial source refs0");
        p_XImgSrc_AddRef(source);
        frame = p_XImage_LoadSrc(source); need(frame != nullptr, "frame created");
        check(p_XImage_GetRefCount(frame) == 0, "initial frame refs0"); p_XImage_AddRef(frame);
        peer = p_XImage_LoadSrc(source); need(peer != nullptr, "shared peer created"); p_XImage_AddRef(peer);
        width = fixture.width; height = fixture.height;
        native = ReadImagePixels(p_XImgSrc_GetGdiplusBitmap(source), p_XImgSrc_GetWicBitMap(source));
    }
    void state(const std::string& stage, HIMAGE image, int expected_width, int expected_height) {
        const int w = p_XImage_GetWidth(image), h = p_XImage_GetHeight(image);
        observe(stage+".frame-size", w, ',', h);
        observe(stage+".source-size", p_XImgSrc_GetWidth(source), ',', p_XImgSrc_GetHeight(source));
        observe(stage+".mode-center", static_cast<int>(p_XImage_GetDrawType(image)), ',', p_XImage_IsCenter(image));
        observe(stage+".refs", p_XImage_GetRefCount(image), ',', p_XImgSrc_GetRefCount(source));
        check(w == expected_width && h == expected_height, stage+" static size contract");
        check(p_XImage_GetImageSrc(image) == source, stage+" shared source identity");
        check(p_XImgSrc_GetWidth(source) == width && p_XImgSrc_GetHeight(source) == height, stage+" source dimensions");
        const auto actual = ReadImagePixels(p_XImage_GetGdiplusBitmap(image), p_XImage_GetWicBitMap(image));
        observe(stage+".native-size", actual.width, ',', actual.height, ',', actual.premultiplied);
        observe(stage+".native-pixels", pixel_text(actual));
        check(actual.width == static_cast<unsigned>(width) && actual.height == static_cast<unsigned>(height) &&
            actual.pixels == native.pixels, stage+" full native source unchanged");
    }
    void modify(const std::filesystem::path& directory, const Fixture& fixture, bool via_frame) {
        const auto data = read_fixture(directory, fixture);
        const BOOL result = via_frame ? p_XImage_ModifyData(frame, data.data(), fixture.width, fixture.height) :
            p_XImgSrc_ModifyData(source, data.data(), fixture.width, fixture.height);
        check(result == TRUE, "ModifyData accepted"); width = fixture.width; height = fixture.height;
        native = ReadImagePixels(p_XImgSrc_GetGdiplusBitmap(source), p_XImgSrc_GetWicBitMap(source));
    }
};

static unsigned bits(float value) {
    unsigned result = 0; std::memcpy(&result, &value, sizeof(result)); return result;
}
static float from_bits(unsigned value) {
    float result = 0; std::memcpy(&result, &value, sizeof(result)); return result;
}
static void angle(HIMAGE frame, float next, float previous, const std::string& name) {
    const float old = p_XImage_SetRotateAngle(frame, next);
    observe(name, bits(old), ',', bits(next));
    check(bits(old) == bits(previous), name+" exact old float XMM0 bits");
}
static void state_contract(const std::filesystem::path& directory) {
    for (const auto& fixture : fixtures) {
        Pair pair; pair.load(directory, fixture);
        const std::string prefix(fixture.name);
        float previous = 0.0f;
        int sequence = 0;
        for (unsigned value : {0x42b40000u, 0xc2340000u, 0x43b40000u, 0u, 0x41b40000u,
                               0x80000000u, 0x7f800000u, 0xff800000u, 0x7fc12345u, 0x7f7fffffu, 0u}) {
            const float next = from_bits(value);
            angle(pair.frame, next, previous, prefix+".chain-"+std::to_string(sequence++)); previous = next;
            pair.state(prefix+".unchanged-"+std::to_string(sequence), pair.frame, pair.width, pair.height);
            angle(pair.peer, 0.0f, 0.0f, prefix+".peer-"+std::to_string(sequence));
        }
        angle(pair.frame, 22.5f, 0.0f, prefix+".finite-main");
        angle(pair.peer, -45.0f, 0.0f, prefix+".independent-peer");
        p_XImage_SetSplitEqual(pair.frame, 2, 1); p_XImage_SetScaleSize(pair.frame, 13, 11);
        for (int type = 0; type <= 5; ++type) {
            mode(pair.frame, type);
            angle(pair.frame, 22.5f, 22.5f, prefix+".mode-main-"+std::to_string(type));
            angle(pair.peer, -45.0f, -45.0f, prefix+".mode-peer-"+std::to_string(type));
            pair.state(prefix+".mode-size-"+std::to_string(type), pair.frame, type ? 13 : pair.width/2, type ? 11 : pair.height);
        }
        for (bool via_frame : {true,false}) {
            pair.modify(directory, fixtures[via_frame ? 1 : 0], via_frame);
            const auto label = prefix+(via_frame ? ".frame-modify" : ".source-modify");
            angle(pair.frame, 22.5f, 22.5f, label+".main"); angle(pair.peer, -45.0f, -45.0f, label+".peer");
            pair.state(label+".main-size", pair.frame, 13,11); pair.state(label+".peer-size",pair.peer,pair.width,pair.height);
        }
        check(p_XImgSrc_GetRefCount(pair.source) == 3 && p_XImage_GetRefCount(pair.frame) == 1 &&
            p_XImage_GetRefCount(pair.peer) == 1, "rotation and ModifyData preserve holds");
    }
    const auto empty = p_XImage_LoadSrc(reinterpret_cast<HIMAGE>(static_cast<std::uintptr_t>(999999)));
    need(empty != nullptr, "valid empty frame"); p_XImage_AddRef(empty);
    angle(empty, 90.0f, 0.0f, "empty.set"); angle(empty, 0.0f, 90.0f, "empty.restore");
    check(p_XImage_GetWidth(empty)==0 && p_XImage_GetHeight(empty)==0, "empty source remains empty");
    p_XImage_Release(empty);
}

static void pump() {
    MSG message{}; const auto until = GetTickCount64()+35;
    do {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            if (message.message != WM_QUIT) { TranslateMessage(&message); DispatchMessageW(&message); }
        Sleep(1);
    } while (GetTickCount64() < until);
}
static HTEMP picture_template(const RenderCase& scene) {
    auto result = p_XTemp_Create(listItemTemp_type_listView_item);
    auto root = p_XTemp_CreateNode(XC_ELE_LAYOUT), picture = p_XTemp_CreateNode(XC_SHAPE_PICTURE);
    need(result && root && picture, "type63 template allocation");
    const auto attr = [](void* node, const wchar_t* key, const wchar_t* value) {
        need(p_XTemp_SetNodeAttribute(node, key, value) != FALSE, "template attribute");
    };
    attr(root, L"itemID", L"100"); attr(root, L"layout.width", L"fill"); attr(root, L"layout.height", L"fill");
    attr(picture, L"itemID", L"101");
    attr(picture, L"layout.width", std::to_wstring(scene.width).c_str());
    attr(picture, L"layout.height", std::to_wstring(scene.height).c_str());
    attr(picture, L"image", L"{binding field=icon}");
    need(p_XTemp_AddNode(root, picture) != FALSE, "attach main picture");
    for (int id : {102,103}) {
        auto neighbor = p_XTemp_CreateNode(XC_SHAPE_PICTURE); need(neighbor != nullptr, "neighbor picture allocated");
        attr(neighbor, L"itemID", std::to_wstring(id).c_str());
        attr(neighbor, L"layout.width", id == 102 ? L"35" : L"19");
        attr(neighbor, L"layout.height", id == 102 ? L"27" : L"23");
        attr(neighbor, L"image", L"{binding field=peer}");
        need(p_XTemp_AddNode(root, neighbor) != FALSE, "attach simultaneous unrotated neighbor");
    }
    need(p_XTemp_AddNodeRoot(result, root) != FALSE, "attach picture template");
    return result;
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
    void create(HIMAGE frame, HIMAGE peer, const RenderCase& scene) {
        adapter = p_XAdListView_Create(); need(adapter != nullptr, "adapter created"); p_XAd_AddRef(adapter);
        need(p_XAdListView_Group_AddColumn(adapter, L"title") == 0 &&
             p_XAdListView_Item_AddColumn(adapter, L"icon") == 0 &&
             p_XAdListView_Item_AddColumn(adapter, L"peer") == 1, "columns created");
        need(p_XAdListView_Group_AddItemText(adapter, L"", -1) == 0, "group created");
        need(p_XAdListView_Item_AddItemImage(adapter, 0, frame, -1) == 0, "frame binding");
        need(p_XAdListView_Item_SetImage(adapter, 0, 0, 1, peer) != FALSE, "neighbor binding");
        window = p_XWnd_Create(80, 80, 360, 260, L"Image rotation", nullptr, 0); need(window != nullptr, "window created");
        hwnd = p_XWnd_GetHWND(window); need(IsWindow(hwnd) != FALSE, "real HWND");
        list = p_XListView_Create(scene.origin, scene.origin, 240, 180, window); need(list != nullptr, "real ListView");
        auto group = p_XTemp_Create(listItemTemp_type_listView_group);
        auto group_root = p_XTemp_CreateNode(XC_ELE_LAYOUT);
        need(group && group_root && p_XTemp_SetNodeAttribute(group_root, L"layout.width", L"fill") &&
             p_XTemp_SetNodeAttribute(group_root, L"layout.height", L"fill") &&
             p_XTemp_AddNodeRoot(group, group_root), "blank group template");
        need(p_XListView_SetItemTemplate(list, group) != FALSE, "explicit blank group chrome");
        need(p_XListView_SetItemTemplate(list, picture_template(scene)) != FALSE, "template transferred");
        p_XListView_SetGroupHeight(list, 24); p_XListView_SetItemSize(list, 150, 80);
        p_XListView_BindAdapter(list, adapter); p_XWnd_SetDPI(window, scene.dpi);
        if (scene.clip) {
            RECT viewport{scene.origin, scene.origin, scene.origin+48, scene.origin+60};
            p_XEle_SetRect(list, &viewport, TRUE, adjustLayout_all, 0);
        }
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    }
    void capture(const std::filesystem::path& output, const std::string& name, const RenderCase& scene) {
        p_XWnd_Redraw(window, TRUE); pump();
        auto root = p_XListView_GetTemplateObject(list, 0, 0, 100);
        auto picture = p_XListView_GetTemplateObject(list, 0, 0, 101);
        need(root && picture, "realized picture row");
        check(p_XObj_GetType(root) == 53 && p_XObj_GetType(picture) == 63, "actual type53/type63");
        RECT r{}, p{}, l{}, client{};
        p_XEle_GetRect(reinterpret_cast<HELE>(root), &r); shape_rect(picture, &p); p_XEle_GetRect(list, &l);
        need(GetClientRect(hwnd, &client) != FALSE, "complete client geometry");
        observe(name+".root-rect", rect_text(r)); observe(name+".picture-rect", rect_text(p));
        observe(name+".list-rect", rect_text(l)); observe(name+".client-rect", rect_text(client));
        observe(name+".dpi", scene.dpi); observe(name+".scroll", p_XSView_GetViewPosV(list));
        check(p.right-p.left == scene.width && p.bottom-p.top == scene.height, "complete picture dimensions");
        for (int id : {102,103}) {
            auto neighbor = p_XListView_GetTemplateObject(list, 0, 0, id);
            need(neighbor != nullptr, "simultaneous neighboring picture realized");
            check(p_XObj_GetType(neighbor) == 63, "neighbor actual type63");
            RECT n{}; shape_rect(neighbor, &n);
            observe(name+".neighbor-"+std::to_string(id), rect_text(n));
        }
        if (scene.clip) {
            check(l.left+r.left+p.right > l.right && l.top+r.top+p.bottom > l.bottom,
                  "picture crosses right and bottom parent viewport");
        }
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
        BITMAPFILEHEADER header{}; header.bfType = 0x4d42; header.bfOffBits = 54;
        header.bfSize = static_cast<DWORD>(54+bytes);
        std::ofstream file(output/(name+".bmp"), std::ios::binary);
        file.write(reinterpret_cast<const char*>(&header), sizeof(header));
        file.write(reinterpret_cast<const char*>(&info.bmiHeader), sizeof(info.bmiHeader));
        file.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
        need(bool(file), "complete client BMP written");
    }
};

struct CursorOutside {
    POINT previous{};
    bool moved = false;
    explicit CursorOutside(bool render) {
        if (render) {
            need(GetCursorPos(&previous) != FALSE, "save cursor position");
            need(SetCursorPos(1, 1) != FALSE, "keep cursor outside fixture windows");
            moved = true;
        }
    }
    ~CursorOutside() { if (moved) SetCursorPos(previous.x, previous.y); }
};

static void render(const std::filesystem::path& directory, const std::filesystem::path& output, const RenderCase& scene) {
    Pair pair; pair.load(directory, fixtures[scene.fixture]);
    observe(scene.name+".input", fixtures[scene.fixture].name, ';', scene.mode, ';', scene.count, ',', scene.index, ';',
        scene.scale_width, ',', scene.scale_height, ';', scene.dpi, ';', scene.origin, ';', scene.center, ';', scene.clip,
        ';', scene.width, ',', scene.height, ';', bits(scene.angle));
    p_XImage_SetScaleSize(pair.frame, scene.scale_width, scene.scale_height);
    if (scene.count) p_XImage_SetSplitEqual(pair.frame, scene.count, scene.index);
    if (scene.mode == 5 && !scene.blank) mode(pair.frame, 2);
    mode(pair.frame, scene.mode); p_XImage_EnableCenter(pair.frame, scene.center ? TRUE : FALSE);
    angle(pair.frame, scene.angle, 0.0f, scene.name+".set-angle");
    Window window; window.create(pair.frame, pair.peer, scene);
    const auto snapshot = [&](const std::string& stage) {
        window.capture(output, stage, scene);
        const bool scaled = scene.mode && scene.scale_width > 0 && scene.scale_height > 0;
        pair.state(stage, pair.frame, scaled ? scene.scale_width : pair.width/(scene.count ? scene.count : 1),
                   scaled ? scene.scale_height : pair.height);
        pair.state(stage+".peer", pair.peer, pair.width, pair.height);
        angle(pair.frame, scene.angle, scene.angle, stage+".angle");
        angle(pair.peer, 0.0f, 0.0f, stage+".peer-angle");
    };
    snapshot(scene.name);
    if (scene.modify) {
        pair.modify(directory, fixtures[3], true); p_XListView_RefreshData(window.list);
        snapshot(scene.name+"-frame-modify");
        pair.modify(directory, fixtures[2], false); p_XListView_RefreshData(window.list);
        snapshot(scene.name+"-source-modify");
    }
    if (scene.restore) {
        angle(pair.frame, 0.0f, scene.angle, scene.name+".reset-zero");
        p_XListView_RefreshItem(window.list, 0, 0);
        window.capture(output, scene.name+"-reset", scene);
        angle(pair.frame, 0.0f, 0.0f, scene.name+".after-zero");
    }
}

static void write_receipt(const std::filesystem::path& output, const std::string& role, const std::string& suite,
                          bool wic, bool unloaded) {
    if (output.empty()) return;
    std::ofstream file(output/"receipt.json");
    file << "{\n\"status\":\"" << (failures ? "FAIL" : "PASS") << "\",\"role\":\"" << role
         << "\",\"suite\":\"" << suite << "\",\"backend\":\"" << (wic ? "wic" : "gdi")
         << "\",\"checks\":" << checks << ",\"failures\":" << failures << ",\"unloaded\":"
         << (unloaded ? "true" : "false") << ",\n\"observations\":{";
    bool first = true;
    for (const auto& item : observations) {
        file << (first ? "" : ",") << "\n\"" << item.first << "\":\"" << item.second << "\""; first = false;
    }
    file << "\n},\"calls\":{"; first = true;
    for (const auto& item : calls) {
        file << (first ? "" : ",") << "\n\"" << item.first << "\":" << item.second; first = false;
    }
    file << "\n}}\n"; need(bool(file), "receipt written");
}
int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc == 2 && std::wstring(argv[1]) == L"--inventory") {
        for (const auto& scene : render_cases()) std::printf("CASE|%s\n", scene.name.c_str());
        return 0;
    }
    HMODULE module = nullptr;
    bool initialized = false, com = false, wic = false, unloaded = false;
    std::filesystem::path output, path;
    std::string role = "rebuilt", suite;
    try {
        need(argc == 6 || argc == 7, "<absolute-dll> <evidence-dir> <gdi|wic> <fixtures> <state|render> [case-name]");
        path = argv[1]; need(path.is_absolute(), "absolute DLL path");
        const auto requested_output = std::filesystem::absolute(argv[2]);
        need(!std::filesystem::exists(requested_output), "preserve existing output");
        std::filesystem::create_directories(requested_output); output = requested_output;
        const std::wstring backend(argv[3]); need(backend == L"gdi" || backend == L"wic", "known backend");
        wic = backend == L"wic";
        suite = std::filesystem::path(argv[5]).string();
        need((suite == "state" && argc == 6) || (suite.size() == 5 && suite.substr(0,4) == "mode" &&
              suite[4] >= '0' && suite[4] <= '5' && argc == 6) || (suite == "render" && argc == 7), "explicit suite");
        const CursorOutside cursor(suite != "state");
        const bool original = _wcsicmp(path.filename().c_str(), L"XCGUI.dll") == 0;
#ifdef IMAGE_ROTATION_LINKED
        need(!original && test_support::absent(L"XCGUI.dll"), "linked rebuilt isolation");
        role = "linked"; module = GetModuleHandleW(L"XCGUI_rebuilt.dll");
        wchar_t actual[32768]{};
        need(GetModuleFileNameW(module, actual, 32768) != 0 && std::filesystem::equivalent(path, actual), "linked package path");
#else
        need(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "isolated process");
        if (original) {
            role = "original";
            need(test_support::digest_file(path) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "fixed original gate");
            std::puts("ORIGINAL_LOAD|sha256=fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d");
        }
        module = LoadLibraryW(path.c_str()); need(module != nullptr, "target DLL loaded");
#endif
        std::printf("ROLE|%s\n", role.c_str());
        for (const auto& entry : {std::pair<const char*, int>{"XImage_SetRotateAngle", 983}}) {
            auto symbol = GetProcAddress(module, entry.first); need(symbol != nullptr, entry.first);
            check(symbol == GetProcAddress(module, MAKEINTRESOURCEA(entry.second)), "original ordinal");
            std::printf("ORDINAL|%s|%d\n", entry.first, entry.second);
        }
#ifndef IMAGE_ROTATION_LINKED
#define LOAD(name) p_##name.fn = reinterpret_cast<decltype(p_##name.fn)>(GetProcAddress(module, #name)); need(p_##name.fn != nullptr, "missing " #name);
        APIS(LOAD)
#undef LOAD
#endif
        if (original) {
            shape_rect = reinterpret_cast<decltype(shape_rect)>(GetProcAddress(module, "XShape_GetRect"));
            auto suppress = reinterpret_cast<decltype(&::XC_EnableErrorMessageBox)>(GetProcAddress(module, "XC_EnableErrorMessageBox"));
            need(shape_rect && suppress, "original observation APIs"); suppress(FALSE);
        } else shape_rect = reinterpret_cast<decltype(shape_rect)>(p_XEle_GetRect.fn);
        ImmDisableIME(GetCurrentThreadId()); need(InitializeImageConsumerCom(), "consumer COM"); com = true;
        need(p_XInitXCGUI(wic ? TRUE : FALSE) != FALSE, "native backend initialized"); initialized = true;
        const int baseline = p_XC_GetHandleCount();
        if (suite == "state") state_contract(argv[4]);
        else if (suite.substr(0,4) == "mode") {
            for (const auto& scene : render_cases()) if (scene.mode == suite[4]-'0') render(argv[4], output, scene);
        }
        else {
            const auto scenes = render_cases(); const std::string name = std::filesystem::path(argv[6]).string();
            const auto found = std::find_if(scenes.begin(), scenes.end(), [&](const auto& scene) { return scene.name == name; });
            need(found != scenes.end(), "known positive-size render scene"); render(argv[4], output, *found);
        }
        observe("cleanup.registry-delta", p_XC_GetHandleCount()-baseline);
        check(p_XC_GetHandleCount() == baseline, "all source/frame/window handles recovered");
    } catch (const std::exception& error) { ++failures; std::printf("ERROR|%s\n", error.what()); }
    if (initialized) p_XExitXCGUI();
#ifdef IMAGE_ROTATION_LINKED
    check(module && !test_support::absent(L"XCGUI_rebuilt.dll"), "linked import still mapped");
#else
    if (module) {
        unloaded = FreeLibrary(module) && test_support::absent(path.filename().c_str());
        check(unloaded, "actual target DLL unload");
    }
#endif
    if (com) UninitializeImageConsumerCom();
    std::printf("UNLOAD|%d\n", unloaded);
    for (const auto& item : calls) std::printf("CALL|%s|%u\n", item.first.c_str(), item.second);
    write_receipt(output, role, suite, wic, unloaded);
    std::printf("RESULT=%s|checks=%u|failures=%u\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
