#pragma once
#include "xcgui_rebuild.h"
#include "object_model.h"
#include <memory>
#include <string>
#include <vector>

namespace xcgui::ui {
struct ListViewState;
struct EventHandler { int event; void* callback; bool include_handle; };
struct Widget {
    ObjectHeader header{};
    std::uint32_t handle = 0;
    HXCGUI parent = nullptr;
    HWINDOW window = nullptr;
    RECT rect{};
    std::vector<HXCGUI> children;
    std::vector<EventHandler> handlers;
    bool destroying = false;
    bool destroy_pending = false;
    int callback_depth = 0;
    int dispatch_depth = 0;
    bool control_sync_pending = false;
    bool dispatch_pending = false;
    bool visible = true;
    bool mouse_through = false;
    bool canvas = true;
    bool draw_border = true;
    bool focus_enabled = false;
    int item_id = 0;
    std::wstring text;
    HIMAGE image = nullptr;
    COLORREF text_color = 0xff000000;
    HFONTX font = nullptr;
    int text_align = 0x8024;
    POINT text_offset{};
    bool checked = false;
    std::unique_ptr<ListViewState> list;
    Widget();
    ~Widget();
};
Widget* LookupWidget(HXCGUI handle);
HXCGUI CreateWidget(int type, RECT rect, HXCGUI parent, bool invalidate = true);
void DestroyWidget(HXCGUI handle);
void InvalidateWidget(const Widget& widget, bool immediate = false);
void PaintWidget(HXCGUI handle, HDC dc, POINT parent_origin, POINT draw_origin = {});
bool DispatchWindow(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam, LRESULT& result);
int SendWidgetEvent(HXCGUI handle, int event, WPARAM wparam, LPARAM lparam);
bool HandleDeferredWidgetDestroy(UINT message, WPARAM wparam);
bool HasActiveWidgetCallback(HXCGUI handle);
void FinishListViewDispatch(Widget& widget);
void SetWidgetRect(Widget& widget, const RECT& rect);
void SetWidgetImage(Widget& widget, HIMAGE image);
void SetWidgetFont(Widget& widget, HFONTX font);
}
