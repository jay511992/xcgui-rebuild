#pragma once
#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include "image_file_inputs_native.h"
#include "image_file_inputs_cases.h"
#include <filesystem>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#define FILE_INPUT_APIS(X) \
 X(XInitXCGUI) X(XExitXCGUI) X(XC_IsInit) X(XC_IsEnableD2D) X(XC_GetHandleCount) X(XObj_GetType) \
 X(XC_AddFileSearchPath) X(XRes_EnableDelayLoad) X(XRes_SetLoadFileCallback) \
 X(XImgSrc_LoadFile) X(XImgSrc_LoadFileRect) X(XImgSrc_LoadFromData) X(XImage_LoadFileAdaptive) X(XImage_LoadFileRect) \
 X(XImgSrc_GetWidth) X(XImgSrc_GetHeight) X(XImgSrc_GetFile) X(XImgSrc_GetRefCount) \
 X(XImgSrc_GetGdiplusBitmap) X(XImgSrc_GetWicBitMap) X(XImgSrc_AddRef) X(XImgSrc_Release) X(XImgSrc_ModifyData) \
 X(XImage_LoadSrc) X(XImage_GetWidth) X(XImage_GetHeight) X(XImage_GetImageSrc) \
 X(XImage_GetGdiplusBitmap) X(XImage_GetWicBitMap) X(XImage_AddRef) X(XImage_Release) X(XImage_GetRefCount) \
 X(XImage_ModifyData) X(XImage_SetScaleSize) X(XImage_SetSplitEqual) X(XImage_SetRotateAngle) X(XImage_EnableCenter) \
 X(XImage_SetDrawType) X(XImage_GetDrawType) X(XImage_SetDrawTypeAdaptive) X(XImage_EnableTranColor) X(XImage_SetTranColorEx) \
 X(XTemp_Load) X(XTemp_LoadEx) X(XTemp_List_GetCount) X(XTemp_List_GetNode) X(XTemp_Destroy) \
 X(XWnd_Create) X(XWnd_GetHWND) X(XWnd_DestroyWindow) X(XWnd_Redraw) X(XWnd_SetDPI) \
 X(XAdListView_Create) X(XAd_AddRef) X(XAd_Release) X(XAdListView_Group_AddColumn) X(XAdListView_Item_AddColumn) \
 X(XAdListView_Group_AddItemText) X(XAdListView_Item_AddItemImage) X(XAdListView_Item_SetImage) \
 X(XListView_Create) X(XListView_BindAdapter) X(XListView_SetItemTemplate) X(XListView_SetGroupHeight) X(XListView_SetItemSize) \
 X(XListView_RefreshItem) X(XListView_RefreshData) X(XListView_GetTemplateObject) \
 X(XTemp_Create) X(XTemp_CreateNode) X(XTemp_SetNodeAttribute) X(XTemp_AddNode) X(XTemp_AddNodeRoot) \
 X(XEle_GetRect) X(XEle_SetRect) X(XSView_GetViewPosV)

namespace file_probe {
namespace fs = std::filesystem;
extern std::map<std::string, unsigned> calls;
extern std::map<std::string, std::string> observations;
extern std::string stage;
extern unsigned checks, failures;
extern std::vector<std::string> callbacks;
extern decltype(&::XShape_GetRect) shape_rect;

template<class F> struct Tracked {
    const char* name;
    F fn = nullptr;
    template<class... A> auto operator()(A... args) const -> decltype(fn(args...)) {
        ++calls[name]; return fn(args...);
    }
};
#define DECLARE(name) extern Tracked<decltype(&::name)> p_##name;
FILE_INPUT_APIS(DECLARE)
#undef DECLARE
void need(bool value, const char* message);
void check(bool value, const std::string& message);
std::string utf8(const std::wstring& value);
std::string label(const wchar_t* value);
template<class... A> void observe(const std::string& key, A... args) {
    std::ostringstream out; ((out << args), ...);
    need(observations.emplace(key, out.str()).second, "unique observation");
}
void mark(const std::string& value);
void callback_mode(int mode, const fs::path& source = {}, const fs::path& destination = {});
void callback_alternate();
void callback_clear();
void file_copy(const fs::path& from, const fs::path& to);
void raw_native(const std::string& key, HIMAGE source, HIMAGE frame, bool pixels = true);
void dimensions(const std::string& key, HIMAGE source, HIMAGE frame);

struct Pair {
    HIMAGE source = nullptr, frame = nullptr, peer = nullptr;
    Pair() = default;
    Pair(const Pair&) = delete;
    Pair& operator=(const Pair&) = delete;
    ~Pair();
    void load(int loader, const fs::path& path, int x = 2, int y = 1, int width = 7, int height = 5);
    void share();
    void reset();
    void modify(bool via_frame, const std::string& key);
};
struct Paths {
    fs::path output, fixtures, exe, initial, changed, a, b, callback;
    explicit Paths(const fs::path& out, const fs::path& data);
    void populate(const wchar_t* name, const wchar_t* extension, unsigned mask) const;
};
void render_file_scene(const Paths& paths, const file_inputs::Scene& scene);
void paint_file_lock(Pair& pair, const std::string& key);
} // namespace file_probe
