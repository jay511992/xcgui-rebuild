#define XCGUI_REBUILD_IMPLEMENTATION
#include "element_model.h"
#include "widgets/listview_model.h"
#include "window_core.h"
#include "window_ui.h"
#include "images/natural_renderer.h"
#include "images/image_model.h"
#include "font_native.h"
#include <algorithm>
#include <cstdio>
#include <windowsx.h>

namespace xcgui::ui {
namespace {
constexpr UINT WM_XCGUI_DEFERRED_WIDGET_DESTROY = WM_APP + 0x37a;
constexpr int element_chain[] = {19,20,21};
constexpr int layout_chain[] = {19,20,21,53};
constexpr int list_chain[] = {19,20,21,26,29};
constexpr int text_chain[] = {19,20,61,62};
constexpr int picture_chain[] = {19,20,61,63};
constexpr int button_chain[] = {19,20,21,22};
HELE ElementHandle(const Widget& widget) { return reinterpret_cast<HELE>(ToHandle(widget.handle)); }
void SetChain(Widget& widget, int type) {
    auto& h = widget.header;
    h.kind = type >= 61 ? Kind::shape : Kind::element;
    h.type = type; h.base_type = type >= 61 ? 61 : 21;
    h.type_chain = element_chain; h.type_chain_size = 3;
    if (type == 53) { h.type_chain = layout_chain; h.type_chain_size = 4; }
    if (type == 29) { h.type_chain = list_chain; h.type_chain_size = 5; }
    if (type == 62) { h.type_chain = text_chain; h.type_chain_size = 4; }
    if (type == 63) { h.type_chain = picture_chain; h.type_chain_size = 4; }
    if (type == 22) { h.type_chain = button_chain; h.type_chain_size = 4; }
}
COLORREF RGBColor(COLORREF color) { return color & 0xffffff; }
void PaintPicture(const Widget& widget, HDC dc, POINT origin, int width, int height, POINT draw_origin) {
    if (!widget.image || XObj_GetTypeBase(widget.image) != XC_IMAGE_FRAME) return;
    const auto source = XImage_GetImageSrc(widget.image);
    if (!source || XObj_GetType(source) != XC_IMAGE_TEXTURE) return;
    const auto pixels = images::GetImagePixelsForDraw(reinterpret_cast<std::intptr_t>(source));
    const int image_width = pixels.width, image_height = pixels.height;
    if (image_width <= 0 || image_height <= 0) return;
    const bool wic = pixels.d2d;
    const auto native = pixels.native;
    if (!native) return;
    const auto state = images::GetImageDrawState(reinterpret_cast<std::intptr_t>(widget.image));
    RECT canvas{};
    GetClientRect(XWnd_GetHWND(widget.window), &canvas);
    const int saved = SaveDC(dc);
    if (!saved) return;
    if (wic && state.type != 3 &&
        IntersectClipRect(dc, origin.x, origin.y, origin.x + width, origin.y + height) == ERROR) {
        RestoreDC(dc, saved);
        return;
    }
    const auto result = images::DrawImageModes(reinterpret_cast<std::intptr_t>(dc), native, wic != 0,
        state, image_width, image_height, origin.x, origin.y, width, height, draw_origin.x, draw_origin.y,
        canvas.right, canvas.bottom, XC_GetD2dFactory(), widget.rect.left, widget.rect.top);
    RestoreDC(dc, saved);
    if (FAILED(result)) {
        char message[96]{};
        std::snprintf(message, sizeof(message), "PaintPicture native renderer failed: HRESULT=0x%08lx", result);
        XDebug_Print(1, message);
    }
}
}
Widget::Widget() = default;
Widget::~Widget() {
    if (image && XObj_GetTypeBase(image) == XC_IMAGE_FRAME) XImage_Release(image);
}
void SetWidgetImage(Widget& widget, HIMAGE image) {
    if (image && XObj_GetTypeBase(image) != XC_IMAGE_FRAME) image = nullptr;
    if (widget.image == image) return;
    if (image) XImage_AddRef(image);
    const auto previous = widget.image;
    widget.image = image;
    if (previous && XObj_GetTypeBase(previous) == XC_IMAGE_FRAME) XImage_Release(previous);
}
void SetWidgetFont(Widget& widget, HFONTX font) {
    if (font && XObj_GetTypeBase(font) != XC_FONT) return;
    if (widget.font == font) return;
    if (font) XFont_AddRef(font);
    const auto previous = widget.font;
    widget.font = font;
    if (previous) XFont_Release(previous);
}
Widget* LookupWidget(HXCGUI handle) {
    auto* h = LookupObject(FromHandle(handle));
    if (!h || (h->kind != Kind::element && h->kind != Kind::shape)) return nullptr;
    return reinterpret_cast<Widget*>(h);
}
HXCGUI CreateWidget(int type, RECT rect, HXCGUI parent, bool invalidate) {
    try {
    auto widget = std::make_unique<Widget>();
    SetChain(*widget, type);
    widget->rect = rect; widget->parent = parent;
    if (parent) {
        if (auto* p = LookupWidget(parent)) widget->window = p->window;
        else {
            auto* parent_header = LookupObject(FromHandle(parent));
            if (!parent_header || parent_header->kind != Kind::window) return nullptr;
            widget->window = reinterpret_cast<HWINDOW>(parent);
        }
    }
    if (type == 29) widget->list = std::make_unique<ListViewState>();
    std::uint32_t h = 0;
    try { h = RegisterObject(&widget->header); }
    catch (...) { return nullptr; }
    if (!h) return nullptr;
    widget->handle = h;
    const auto handle = ToHandle(h);
    try {
        if (auto* p = LookupWidget(parent)) p->children.push_back(handle);
        else if (parent && !AttachWindowChild(widget->window, handle)) { UnregisterObject(h); return nullptr; }
    } catch (...) { UnregisterObject(h); throw; }
    if (invalidate) InvalidateWidget(*widget);
    widget.release();
    return handle;
    } catch (...) { return nullptr; }
}
void DestroyWidget(HXCGUI handle) {
    auto* widget = LookupWidget(handle);
    if (!widget || widget->destroying) return;
    if (widget->callback_depth > 0) {
        widget->destroy_pending = true;
        if (widget->window) {
            const auto hwnd = XWnd_GetHWND(widget->window);
            if (hwnd) PostMessageW(hwnd, WM_XCGUI_DEFERRED_WIDGET_DESTROY,
                                   static_cast<WPARAM>(widget->handle), 0);
        }
        return;
    }
    widget->destroying = true;
    widget->destroy_pending = false;
    if (widget->window && XWnd_GetFocusEle(widget->window)==handle) XWnd_SetFocusEle(widget->window,nullptr);
    if (widget->list) ReleaseListView(*widget);
    for (;;) {
        const auto child = widget->children.empty() ? nullptr : widget->children.back();
        if (!child) break;
        DestroyWidget(child);
    }
    SetWidgetFont(*widget, nullptr);
    if (auto* parent = LookupWidget(widget->parent)) {
        auto& siblings = parent->children;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), handle), siblings.end());
    } else if (widget->parent) DetachWindowChild(widget->window, handle);
    InvalidateWidget(*widget);
    UnregisterObject(widget->handle);
    delete widget;
}
bool HasActiveWidgetCallback(HXCGUI handle) {
    auto* widget = LookupWidget(handle);
    if (!widget) return false;
    if (widget->callback_depth > 0) return true;
    return std::any_of(widget->children.begin(), widget->children.end(),
        [](HXCGUI child) { return HasActiveWidgetCallback(child); });
}
void InvalidateWidget(const Widget& widget, bool immediate) {
    auto hwnd = widget.window ? XWnd_GetHWND(widget.window) : nullptr;
    if (hwnd) { InvalidateRect(hwnd, nullptr, FALSE); if (immediate) UpdateWindow(hwnd); }
}
void SetWidgetRect(Widget& widget, const RECT& rect) {
    widget.rect = rect;
    if (widget.list) widget.list->dirty = true;
}
int SendWidgetEvent(HXCGUI handle, int event, WPARAM wparam, LPARAM lparam) {
    auto* widget = LookupWidget(handle);
    if (!widget) return 0;
    ++widget->callback_depth;
    struct CallbackScope {
        Widget& widget;
        ~CallbackScope() { --widget.callback_depth; }
    } callback_scope{*widget};
    const auto handlers = widget->handlers;
    BOOL handled = FALSE;
    int result = 0;
    for (const auto& h : handlers) {
        if (h.event != event) continue;
        if (event == XE_LISTVIEW_TEMP_CREATE || event == XE_LISTVIEW_TEMP_CREATE_END || event == XE_LISTVIEW_TEMP_DESTROY) {
            auto* item = reinterpret_cast<listView_item_*>(wparam);
            if (h.include_handle) result = reinterpret_cast<int(CALLBACK*)(HELE,listView_item_*,int,BOOL*)>(h.callback)(reinterpret_cast<HELE>(handle),item,static_cast<int>(lparam),&handled);
            else result = reinterpret_cast<int(CALLBACK*)(listView_item_*,int,BOOL*)>(h.callback)(item,static_cast<int>(lparam),&handled);
        } else if (event == XE_LISTVIEW_DRAWITEM) {
            if (h.include_handle) result = reinterpret_cast<int(CALLBACK*)(HELE,HDRAW,listView_item_*,BOOL*)>(h.callback)(reinterpret_cast<HELE>(handle),reinterpret_cast<HDRAW>(wparam),reinterpret_cast<listView_item_*>(lparam),&handled);
            else result = reinterpret_cast<int(CALLBACK*)(HDRAW,listView_item_*,BOOL*)>(h.callback)(reinterpret_cast<HDRAW>(wparam),reinterpret_cast<listView_item_*>(lparam),&handled);
        } else if (event == XE_LISTVIEW_SELECT || event == XE_LISTVIEW_EXPAND) {
            if (h.include_handle) result = reinterpret_cast<int(CALLBACK*)(HELE,int,int,BOOL*)>(h.callback)(reinterpret_cast<HELE>(handle),static_cast<int>(wparam),static_cast<int>(lparam),&handled);
            else result = reinterpret_cast<int(CALLBACK*)(int,int,BOOL*)>(h.callback)(static_cast<int>(wparam),static_cast<int>(lparam),&handled);
        } else if (event == XE_SETFOCUS || event == XE_KILLFOCUS) {
            if(h.include_handle)result=reinterpret_cast<int(CALLBACK*)(HELE,BOOL*)>(h.callback)(reinterpret_cast<HELE>(handle),&handled);
            else result=reinterpret_cast<int(CALLBACK*)(BOOL*)>(h.callback)(&handled);
        } else {
            if (h.include_handle) result = reinterpret_cast<int(CALLBACK*)(HELE,WPARAM,LPARAM,BOOL*)>(h.callback)(reinterpret_cast<HELE>(handle),wparam,lparam,&handled);
            else result = reinterpret_cast<int(CALLBACK*)(WPARAM,LPARAM,BOOL*)>(h.callback)(wparam,lparam,&handled);
        }
        if (handled || !LookupWidget(handle) || widget->destroy_pending ||
            (widget->list && widget->list->model_sync_pending)) break;
    }
    return result;
}
void PaintWidget(HXCGUI handle, HDC dc, POINT parent_origin, POINT draw_origin) {
    auto* widget = LookupWidget(handle);
    if (!widget || !widget->visible) return;
    POINT origin{parent_origin.x + widget->rect.left, parent_origin.y + widget->rect.top};
    const int width = widget->rect.right - widget->rect.left, height = widget->rect.bottom - widget->rect.top;
    if (widget->list) { PaintListView(*widget, dc, origin); return; }
    if (widget->header.type == 62) {
        RECT rect{origin.x + widget->text_offset.x,origin.y + widget->text_offset.y,
                  origin.x + width + widget->text_offset.x,origin.y + height + widget->text_offset.y};
        const auto selected_font = widget->font ? widget->font : XC_GetDefaultFont();
        const auto native = fonts::GetNativeView(selected_font);
        if (native.gdiplus || native.format) {
            const float dpi = widget->window ? static_cast<float>(XWnd_GetDPI(widget->window)) : 96.0f;
            // Original type62 painter 16eb80 adds two logical pixels only on D2D.
            if (XC_IsEnableD2D()) rect.left += 2;
            const auto result = fonts::DrawNativeText(native, dc, widget->text.c_str(), static_cast<int>(widget->text.size()),
                                                        rect, widget->text_align, RGBColor(widget->text_color), dpi);
            if (FAILED(result)) {
                char message[96]{};
                std::snprintf(message, sizeof(message), "Text renderer failed: HRESULT=0x%08lx", result);
                XDebug_Print(1, message);
            }
        } else {
            LOGFONTW logfont{};
            if (!widget->font || !XFont_GetLOGFONTW(widget->font, dc, &logfont)) {
                logfont.lfHeight = -12; logfont.lfWeight = FW_NORMAL;
                wcscpy_s(logfont.lfFaceName, L"微软雅黑");
            }
            HFONT font = CreateFontIndirectW(&logfont);
            auto old_font = SelectObject(dc, font);
            const int old_mode = SetBkMode(dc, TRANSPARENT);
            const auto old_color = SetTextColor(dc, RGBColor(widget->text_color));
            DrawTextW(dc, widget->text.c_str(), static_cast<int>(widget->text.size()), &rect, widget->text_align);
            SetTextColor(dc, old_color); SetBkMode(dc, old_mode); SelectObject(dc, old_font); DeleteObject(font);
        }
    } else if (widget->header.type == 63) {
        PaintPicture(*widget, dc, origin, width, height, draw_origin);
    } else if (widget->header.type == 22) {
        const int x = origin.x + width / 2, y = origin.y + height / 2;
        auto pen = CreatePen(PS_SOLID,1,RGB(128,128,128)); auto old = SelectObject(dc,pen);
        MoveToEx(dc,x-3,y,nullptr);LineTo(dc,x+3,y);
        if (!widget->checked) { MoveToEx(dc,x,y-3,nullptr);LineTo(dc,x,y+3); }
        SelectObject(dc,old);DeleteObject(pen);
    }
    const auto children = widget->children;
    for (auto child : children) PaintWidget(child,dc,origin,draw_origin);
}
bool HandleDeferredWidgetDestroy(UINT message, WPARAM wparam) {
    if (message != WM_XCGUI_DEFERRED_WIDGET_DESTROY) return false;
    const auto handle = ToHandle(static_cast<std::uint32_t>(wparam));
    auto* widget = LookupWidget(handle);
    if (widget && widget->destroy_pending && widget->callback_depth == 0) DestroyWidget(handle);
    return true;
}
namespace {
void CollectListControls(HXCGUI handle, std::vector<HXCGUI>& controls) {
    auto* widget = LookupWidget(handle);
    if (!widget) return;
    if (widget->list) controls.push_back(handle);
    for (auto child : widget->children) CollectListControls(child, controls);
}
struct ListDispatchScope {
    std::vector<HXCGUI> controls;
    bool nested_paint = false;
    explicit ListDispatchScope(const std::vector<HXCGUI>& roots, UINT message) {
        for (auto root : roots) CollectListControls(root, controls);
        for (auto handle : controls) {
            auto* widget = LookupWidget(handle);
            if (!widget || !widget->list) continue;
            if (widget->dispatch_depth > 0 && message == WM_PAINT) {
                widget->dispatch_pending = true;
                nested_paint = true;
            }
            ++widget->dispatch_depth;
        }
    }
    ~ListDispatchScope() {
        for (auto handle : controls) {
            auto* widget = LookupWidget(handle);
            if (!widget || !widget->list || widget->dispatch_depth == 0) continue;
            --widget->dispatch_depth;
            if (widget->dispatch_depth == 0) FinishListViewDispatch(*widget);
        }
    }
};
}
bool DispatchWindow(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam, LRESULT& result) {
    if (HandleDeferredWidgetDestroy(message, wparam)) { result = 0; return true; }
    auto window = WindowFromNative(hwnd);
    if (!window) return false;
    const auto children = WindowChildren(window);
    if (children.empty()) return false;
    ListDispatchScope list_dispatch(children, message);
    if (list_dispatch.nested_paint) {
        PAINTSTRUCT ps{};
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        result = 0;
        return true;
    }
    if (message == WM_PAINT || message == WM_PRINTCLIENT) {
        PAINTSTRUCT ps{};
        HDC dc = message == WM_PAINT ? BeginPaint(hwnd,&ps) : reinterpret_cast<HDC>(wparam);
        const int saved = SaveDC(dc);
        RECT client{}; GetClientRect(hwnd,&client); FillRect(dc,&client,static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
        const int dpi = XWnd_GetDPI(window);
        SetMapMode(dc,MM_ANISOTROPIC); SetWindowExtEx(dc,96,96,nullptr); SetViewportExtEx(dc,dpi,dpi,nullptr);
        for (auto child : children) PaintWidget(child,dc,{0,0});
        RestoreDC(dc,saved);
        if (message == WM_PAINT) EndPaint(hwnd,&ps);
        result=0; return true;
    }
    if (message == WM_ERASEBKGND) { result=1; return true; }
    if (message == WM_SIZE) {
        for (auto child : children) if (auto* w = LookupWidget(child)) if (w->list) w->list->dirty=true;
        InvalidateRect(hwnd,nullptr,FALSE);
    }
    if (message == WM_KEYDOWN || message == WM_KEYUP) {
        auto focus=XWnd_GetFocusEle(window);
        if(auto* widget=LookupWidget(focus)) {
            SendWidgetEvent(focus,message==WM_KEYDOWN?XE_KEYDOWN:XE_KEYUP,wparam,lparam);
            widget = LookupWidget(focus);
            if (!widget || widget->destroy_pending) { result=0; return true; }
            if(widget->list && InputListView(*widget,message,wparam,{0,0})){result=0;return true;}
        }
    }
    if (message == WM_LBUTTONDOWN || message == WM_LBUTTONUP || message == WM_LBUTTONDBLCLK || message == WM_MOUSEWHEEL || message==WM_MOUSEMOVE) {
        POINT point{GET_X_LPARAM(lparam),GET_Y_LPARAM(lparam)};
        if (message==WM_MOUSEWHEEL) ScreenToClient(hwnd,&point);
        const int dpi=XWnd_GetDPI(window);
        point.x=MulDiv(point.x,96,dpi);point.y=MulDiv(point.y,96,dpi);
        const auto dispatch=[&](auto&& self,const std::vector<HXCGUI>& nodes,POINT at)->bool{
            for(auto i=nodes.rbegin();i!=nodes.rend();++i){
                auto* w=LookupWidget(*i);if(!w || !w->visible || !PtInRect(&w->rect,at))continue;
                POINT local{at.x-w->rect.left,at.y-w->rect.top};
                if(w->list){
                    if(message==WM_LBUTTONDOWN && w->focus_enabled)XWnd_SetFocusEle(window,reinterpret_cast<HELE>(*i));
                    if(InputListView(*w,message,wparam,local))return true;
                } else if(self(self,w->children,local))return true;
            }
            return false;
        };
        if(dispatch(dispatch,children,point)){result=0;return true;}
    }
    return false;
}
}

bool xcgui::HandleDeferredWidgetDestroyMessage(UINT message, WPARAM wparam) {
    return ui::HandleDeferredWidgetDestroy(message, wparam);
}

using namespace xcgui::ui;
extern "C" HELE WINAPI XEle_Create(int x,int y,int cx,int cy,HXCGUI parent) {
    return reinterpret_cast<HELE>(CreateWidget(21,{x,y,x+cx,y+cy},parent));
}
extern "C" HELE WINAPI XLayout_Create(int x,int y,int cx,int cy,HXCGUI parent) {
    return reinterpret_cast<HELE>(CreateWidget(53,{x,y,x+cx,y+cy},parent));
}
extern "C" void WINAPI XEle_Destroy(HELE handle) { DestroyWidget(handle); }
extern "C" void WINAPI XEle_EnableFocus(HELE handle,BOOL enable){if(auto* w=LookupWidget(handle))w->focus_enabled=enable!=FALSE;}
extern "C" void WINAPI XEle_GetRect(HELE handle,RECT* rect) {
    if (auto* w = LookupWidget(handle)) if (rect) {
        *rect = w->rect;
        if (auto* parent = LookupWidget(w->parent)) if (parent->list)
            OffsetRect(rect, 0, -parent->list->scroll_y);
    }
}
extern "C" int WINAPI XEle_SetRect(HELE handle,RECT* rect,BOOL redraw,int flags,UINT adjust) {
    auto* w=LookupWidget(handle);if(!w||!rect)return 0;
    if(rect->left>rect->right || rect->top>rect->bottom)return 0;
    RECT actual=*rect;
    if(auto* parent=LookupWidget(w->parent))if(parent->list)OffsetRect(&actual,0,parent->list->scroll_y);
    if(EqualRect(&w->rect,&actual))return 0;
    bool resized=w->rect.right-w->rect.left!=actual.right-actual.left || w->rect.bottom-w->rect.top!=actual.bottom-actual.top;
    SetWidgetRect(*w,actual);
    if(resized)SendWidgetEvent(handle,XE_SIZE,flags,adjust);
    if(redraw)if(auto* live=LookupWidget(handle))InvalidateWidget(*live);
    return resized?2:1;
}
namespace {
BOOL RegisterEvent(HELE handle,int event,void* fun,bool include_handle) {
    auto* w=LookupWidget(handle);if(!w||!fun)return FALSE;
    for(const auto& h:w->handlers)if(h.event==event&&h.callback==fun)return FALSE;
    w->handlers.push_back({event,fun,include_handle});return TRUE;
}
}
extern "C" BOOL WINAPI XEle_RegEventC(HELE h,int event,void* fun){return RegisterEvent(h,event,fun,false);}
extern "C" BOOL WINAPI XEle_RegEventC1(HELE h,int event,void* fun){return RegisterEvent(h,event,fun,true);}
extern "C" BOOL WINAPI XEle_RemoveEventC(HELE handle,int event,void* fun){
    auto* w=LookupWidget(handle);if(!w)return FALSE;
    auto i=std::find_if(w->handlers.begin(),w->handlers.end(),[&](const auto& h){return h.event==event&&h.callback==fun;});
    if(i==w->handlers.end())return FALSE;w->handlers.erase(i);return TRUE;
}
extern "C" HXCGUI WINAPI XWidget_GetParent(HXCGUI handle){auto* w=LookupWidget(handle);return w?w->parent:nullptr;}
extern "C" HWND WINAPI XWidget_GetHWND(HXCGUI handle){auto* w=LookupWidget(handle);return w&&w->window?XWnd_GetHWND(w->window):nullptr;}
extern "C" HWINDOW WINAPI XWidget_GetHWINDOW(HXCGUI handle){auto* w=LookupWidget(handle);return w?w->window:nullptr;}
extern "C" void WINAPI XWnd_Redraw(HWINDOW window,BOOL immediate){auto hwnd=XWnd_GetHWND(window);if(hwnd){InvalidateRect(hwnd,nullptr,FALSE);if(immediate)UpdateWindow(hwnd);}}
extern "C" void WINAPI XEle_Redraw(HELE handle,BOOL immediate){if(auto* w=LookupWidget(handle))InvalidateWidget(*w,immediate!=FALSE);}
extern "C" HXCGUI WINAPI XShapeText_Create(int x,int y,int cx,int cy,const wchar_t* name,HXCGUI parent){
    auto h=CreateWidget(62,{x,y,x+cx,y+cy},parent);if(auto* w=LookupWidget(h))w->text=name?name:L"";return h;
}
extern "C" const wchar_t* WINAPI XShapeText_GetText(HXCGUI h){auto* w=LookupWidget(h);return w&&w->header.type==62?w->text.c_str():nullptr;}
extern "C" void WINAPI XShapeText_SetText(HXCGUI h,const wchar_t* text){if(auto* w=LookupWidget(h)){w->text=text?text:L"";InvalidateWidget(*w);}}
extern "C" void WINAPI XShapeText_SetTextColor(HXCGUI h,COLORREF color){if(auto* w=LookupWidget(h)){w->text_color=color;InvalidateWidget(*w);}}
