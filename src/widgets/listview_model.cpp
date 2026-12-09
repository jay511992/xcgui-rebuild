#define XCGUI_REBUILD_IMPLEMENTATION
#include "listview_model.h"
#include "../adapters/adapter_model.h"
#include "../draw_paint.h"
#include "../images/natural_renderer.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>
#include <windowsx.h>

namespace xcgui::ui {
namespace {
constexpr int ScrollBarWidth = 12;
HELE Handle(const Widget& widget) { return reinterpret_cast<HELE>(ToHandle(widget.handle)); }
ListGroup* Group(ListViewState& list, int group) {
    return group >= 0 && group < static_cast<int>(list.groups.size()) ? &list.groups[group] : nullptr;
}
ListInstance* Instance(ListViewState& list, int group, int item) {
    auto* owner = Group(list, group);
    if (!owner) return nullptr;
    if (item == -1) return owner->instance.get();
    return item >= 0 && item < static_cast<int>(owner->items.size()) ? owner->items[item].instance.get() : nullptr;
}
void Dirty(Widget& widget) {
    widget.list->dirty = true;
    InvalidateWidget(widget);
}
void ClearSelection(ListViewState& list) { list.selected_group = list.selected_item = -1; }
listView_item_ ItemInfo(const ListViewState& list, const ListInstance& instance) {
    listView_item_ result{};
    result.iGroup = instance.group;
    result.iItem = instance.item;
    result.rcItem = instance.rect;
    result.hLayout = reinterpret_cast<HELE>(instance.root);
    result.hTemp = instance.temp;
    if (instance.group >= 0 && instance.group < static_cast<int>(list.groups.size())) {
        const auto& group = list.groups[instance.group];
        result.nUserData = instance.item == -1 ? group.user_data :
            instance.item >= 0 && instance.item < static_cast<int>(group.items.size()) ? group.items[instance.item].user_data : 0;
    }
    result.nState = static_cast<list_item_state_>(list.selected_group == instance.group && list.selected_item == instance.item ? 2 : 0);
    return result;
}
void Notify(Widget& widget, ListInstance& instance, int event, int flag) {
    auto info = ItemInfo(*widget.list, instance);
    SendWidgetEvent(ToHandle(widget.handle), event, reinterpret_cast<WPARAM>(&info), flag);
}
void Dispose(std::unique_ptr<ListInstance>& instance) {
    if (instance) DestroyWidget(instance->root);
    instance.reset();
}
void Reindex(ListViewState& list) {
    for (int g = 0; g < static_cast<int>(list.groups.size()); ++g) {
        auto& group = list.groups[g];
        if (group.instance) group.instance->group = g;
        for (int i = 0; i < static_cast<int>(group.items.size()); ++i) {
            if (auto* instance = group.items[i].instance.get()) { instance->group = g; instance->item = i; }
        }
    }
}
std::wstring BindingField(const std::wstring& expression) {
    const std::wstring prefix = L"{binding field=";
    if (expression.compare(0, prefix.size(), prefix) != 0 || expression.back() != L'}') return {};
    return expression.substr(prefix.size(), expression.size() - prefix.size() - 1);
}
TemplateNode Node(int type, int id, const wchar_t* width, const wchar_t* height, const wchar_t* content = L"") {
    TemplateNode node;
    node.type = type;
    node.attributes = {{L"itemID",std::to_wstring(id)}, {L"layout.width",width}, {L"layout.height",height}};
    if (*content) node.attributes.emplace_back(type == 63 ? L"image" : L"content", content);
    return node;
}
TemplateDefinition Definition(ListViewState& list, bool group) {
    TemplateDefinition definition;
    auto temp = group ? list.group_template : list.item_template;
    if (temp && SnapshotTemplate(temp, definition)) return definition;
    definition.type = group ? 16 : 32;
    definition.root = Node(53,0,L"fill",L"fill");
    if (group) definition.root.children.push_back(Node(62,1,L":1",L"fill",L"{binding field=name}"));
    else {
        definition.root.attributes.emplace_back(L"layout.vertical", L"true");
        definition.root.children.push_back(Node(63,1,L"fill",L"65",L"{binding field=name}"));
        auto text = Node(62,2,L"fill",L":1",L"{binding field=name1}");
        text.attributes.emplace_back(L"y", L"2");
        definition.root.children.push_back(std::move(text));
    }
    return definition;
}
int Dimension(const std::wstring& value, int available, int fallback) {
    if (value == L"fill" || (!value.empty() && value.front() == L':')) return available;
    if (value.empty() || value == L"auto") return fallback;
    if (value.back() == L'%') return static_cast<int>(std::wcstod(value.c_str(), nullptr) * available / 100.0);
    return static_cast<int>(std::wcstol(value.c_str(), nullptr, 10));
}
HXCGUI BuildNode(const TemplateNode& node, HXCGUI parent, RECT rect, ListInstance& instance) {
    // The owning layout paints newly realized nodes in the current pass.
    // Scheduling another paint here also repeats failed lazy image loads.
    auto handle = CreateWidget(node.type, rect, parent, false);
    auto* widget = LookupWidget(handle);
    if (!widget) return nullptr;
    widget->item_id = _wtoi(Attribute(node,L"itemID",L"0").c_str());
    instance.objects.emplace(widget->item_id, handle);
    auto content = Attribute(node, node.type == 63 ? L"image" : L"content");
    auto field = BindingField(content);
    if (!field.empty()) instance.bindings.emplace(handle,field);
    else widget->text = content;
    auto color = Attribute(node,L"textColor");
    if (!color.empty()) widget->text_color = static_cast<COLORREF>(std::wcstoul(color.c_str(),nullptr,0));
    auto align = Attribute(node,L"textAlign");
    if (!align.empty()) widget->text_align = _wtoi(align.c_str());
    const int width = rect.right - rect.left, height = rect.bottom - rect.top;
    const bool vertical = Attribute(node,L"layout.vertical") == L"true";
    const int available = vertical ? height : width;
    int fixed = 0, total_weight = 0;
    for (const auto& child : node.children) {
        auto size = Attribute(child, vertical ? L"layout.height" : L"layout.width");
        if (!size.empty() && size.front() == L':') total_weight += std::max(1,_wtoi(size.c_str()+1));
        else fixed += Dimension(size,available,0);
    }
    int offset = 0;
    for (const auto& child : node.children) {
        auto extent = Attribute(child, vertical ? L"layout.height" : L"layout.width");
        int major = Dimension(extent,available,0);
        if (!extent.empty() && extent.front() == L':')
            major = std::max(0,available-fixed) * std::max(1,_wtoi(extent.c_str()+1)) / std::max(1,total_weight);
        const int minor = Dimension(Attribute(child,vertical ? L"layout.width" : L"layout.height"),vertical ? width : height,vertical ? width : height);
        RECT child_rect = vertical ? RECT{0,offset,minor,offset+major} : RECT{offset,0,offset+major,minor};
        auto x = Attribute(child,L"x"), y = Attribute(child,L"y");
        if (!x.empty()) OffsetRect(&child_rect,_wtoi(x.c_str()),0);
        if (!y.empty()) OffsetRect(&child_rect,0,_wtoi(y.c_str()));
        if (!BuildNode(child,handle,child_rect,instance)) { DestroyWidget(handle); return nullptr; }
        offset += major;
    }
    return handle;
}
void ReflowNode(HXCGUI handle,const TemplateNode& node,RECT rect) {
    auto* widget=LookupWidget(handle);if(!widget)return;widget->rect=rect;
    bool vertical=Attribute(node,L"layout.vertical")==L"true";
    int width=rect.right-rect.left,height=rect.bottom-rect.top,available=vertical?height:width;
    int fixed=0,weight=0;
    for(const auto& child:node.children){
        auto extent=Attribute(child,vertical?L"layout.height":L"layout.width");
        if(!extent.empty() && extent.front()==L':')weight+=std::max(1,_wtoi(extent.c_str()+1));
        else fixed+=Dimension(extent,available,0);
    }
    int offset=0;
    for(std::size_t i=0;i<node.children.size() && i<widget->children.size();++i){
        const auto& child=node.children[i];auto extent=Attribute(child,vertical?L"layout.height":L"layout.width");
        int major=Dimension(extent,available,0);
        if(!extent.empty() && extent.front()==L':')major=std::max(0,available-fixed)*std::max(1,_wtoi(extent.c_str()+1))/std::max(1,weight);
        int minor=Dimension(Attribute(child,vertical?L"layout.width":L"layout.height"),vertical?width:height,vertical?width:height);
        RECT child_rect=vertical?RECT{0,offset,minor,offset+major}:RECT{offset,0,offset+major,minor};
        OffsetRect(&child_rect,_wtoi(Attribute(child,L"x",L"0").c_str()),_wtoi(Attribute(child,L"y",L"0").c_str()));
        ReflowNode(widget->children[i],child,child_rect);offset+=major;
    }
}
void Consume(Widget& widget, ListInstance& instance) {
    auto* adapter = adapters::LookupListView(widget.list->adapter);
    if (!adapter || instance.group < 0 || instance.group >= static_cast<int>(adapter->groups.size())) return;
    const auto& group = adapter->groups[instance.group];
    const auto& columns = instance.item < 0 ? adapter->group_columns : adapter->item_columns;
    const adapters::Row* row = instance.item < 0 ? &group.cells :
        instance.item < static_cast<int>(group.items.size()) ? &group.items[instance.item] : nullptr;
    for (const auto& binding : instance.bindings) {
        auto* consumer = LookupWidget(binding.first);
        if (!consumer) continue;
        auto found = std::find(columns.begin(),columns.end(),binding.second);
        const auto column = static_cast<std::size_t>(found-columns.begin());
        const auto* cell = row && found != columns.end() && column < row->size() ? (*row)[column].get() : nullptr;
        if (consumer->header.type == 63) SetWidgetImage(*consumer, adapters::CellImage(cell));
        else consumer->text = adapters::CellText(cell);
    }
}
bool Activate(Widget& widget, std::unique_ptr<ListInstance>& target, int group, int item, RECT rect,
              std::unique_ptr<ListInstance> recycled = {}) {
    try {
    target = recycled ? std::move(recycled) : std::make_unique<ListInstance>();
    auto& instance = *target;
    const int flag = instance.root ? 2 : 1;
    instance.group = group; instance.item = item; instance.rect = rect;
    instance.temp = item < 0 ? widget.list->group_template : widget.list->item_template;
    Notify(widget,instance,XE_LISTVIEW_TEMP_CREATE,flag);
    if (widget.destroy_pending || widget.list->model_sync_pending) return false;
    if (!instance.root) {
        instance.definition = Definition(*widget.list,item<0);
        instance.root = BuildNode(instance.definition.root,ToHandle(widget.handle),rect,instance);
    }
    if (auto* root = LookupWidget(instance.root)) { root->visible = true; root->rect = rect; }
    ReflowNode(instance.root,instance.definition.root,rect);
    Consume(widget,instance);
    Notify(widget,instance,XE_LISTVIEW_TEMP_CREATE_END,flag);
    return !widget.destroy_pending && !widget.list->model_sync_pending;
    } catch (...) {
        Dispose(target);
        return false;
    }
}
bool Intersects(RECT rect, int top, int bottom) { return rect.bottom > top && rect.top < bottom; }
std::unique_ptr<ListInstance> Take(std::vector<std::unique_ptr<ListInstance>>& instances) {
    if (instances.empty()) return {};
    auto instance = std::move(instances.front());
    instances.erase(instances.begin());
    return instance;
}
void Retire(Widget& widget, std::vector<std::unique_ptr<ListInstance>>& outgoing, bool items) {
    auto& list = *widget.list;
    for (auto& instance : outgoing) {
        const bool cache = items && list.reuse && list.cache.size() < static_cast<std::size_t>(list.columns);
        Notify(widget,*instance,XE_LISTVIEW_TEMP_DESTROY,cache ? 1 : 0);
        if (cache) {
            if (auto* root=LookupWidget(instance->root)) root->visible=false;
            instance->group = instance->item = -1;
            list.cache.push_back(std::move(instance));
        } else Dispose(instance);
    }
}
void CollectFields(const TemplateNode& node, std::vector<std::wstring>& fields) {
    for (const auto& attr : node.attributes) {
        auto field=BindingField(attr.second);
        if (!field.empty() && std::find(fields.begin(),fields.end(),field)==fields.end()) fields.push_back(std::move(field));
    }
    for (const auto& child : node.children) CollectFields(child,fields);
}
}

Widget* LookupListControl(HELE handle) {
    auto* widget=LookupWidget(handle);
    return widget && widget->list ? widget : nullptr;
}
void ReleaseListView(Widget& widget) {
    auto& list=*widget.list;
    ClearControlGroups(Handle(widget));
    for(auto& instance:list.cache) Dispose(instance);
    list.cache.clear();
    if(auto* adapter=adapters::LookupListView(list.adapter)) {
        if(adapter->bound_control==Handle(widget)) adapter->bound_control=nullptr;
        XAd_Release(list.adapter);
    }
    list.adapter=nullptr;
    if(list.group_template) XTemp_Destroy(list.group_template);
    if(list.item_template) XTemp_Destroy(list.item_template);
    list.group_template=list.item_template=nullptr;
}
void InsertControlGroup(HELE control,int position) {
    auto* widget=LookupListControl(control);if(!widget)return;
    auto& list=*widget->list;
    if (widget->callback_depth) {
        list.pending_mutations.push_back({ControlMutationKind::insert_group, position});
        list.model_sync_pending = true; Dirty(*widget); return;
    }
    if(position<0)position=static_cast<int>(list.groups.size());
    if(position>static_cast<int>(list.groups.size()))return;
    list.groups.insert(list.groups.begin()+position,ListGroup{});
    ClearSelection(list);Reindex(list);Dirty(*widget);
}
void InsertControlItem(HELE control,int group,int position) {
    auto* widget=LookupListControl(control);if(!widget)return;
    auto& list=*widget->list;auto* owner=Group(list,group);
    if (widget->callback_depth) {
        list.pending_mutations.push_back({ControlMutationKind::insert_item, group, position});
        list.model_sync_pending = true; Dirty(*widget); return;
    }
    if(!owner || list.virtual_table)return;
    if(position<0)position=static_cast<int>(owner->items.size());
    if(position>static_cast<int>(owner->items.size()))return;
    owner->items.insert(owner->items.begin()+position,ListItem{});
    ClearSelection(list);Reindex(list);Dirty(*widget);
}
BOOL DeleteControlGroup(HELE control,int group) {
    auto* widget=LookupListControl(control);if(!widget)return FALSE;
    auto& list=*widget->list;auto* owner=Group(list,group);if(!owner)return FALSE;
    if (widget->callback_depth) {
        list.pending_mutations.push_back({ControlMutationKind::delete_group, group});
        list.model_sync_pending = true; Dirty(*widget); return TRUE;
    }
    for(auto& item:owner->items)if(item.instance){Notify(*widget,*item.instance,XE_LISTVIEW_TEMP_DESTROY,0);Dispose(item.instance);}
    if(owner->instance){Notify(*widget,*owner->instance,XE_LISTVIEW_TEMP_DESTROY,0);Dispose(owner->instance);}
    list.groups.erase(list.groups.begin()+group);
    ClearSelection(list);Reindex(list);Dirty(*widget);return TRUE;
}
BOOL DeleteControlItem(HELE control,int group,int item) {
    auto* widget=LookupListControl(control);if(!widget)return FALSE;
    auto& list=*widget->list;auto* owner=Group(list,group);
    if (widget->callback_depth) {
        list.pending_mutations.push_back({ControlMutationKind::delete_item, group, item});
        list.model_sync_pending = true; Dirty(*widget); return TRUE;
    }
    if(list.virtual_table || !owner || item<0 || item>=static_cast<int>(owner->items.size()))return FALSE;
    auto& instance=owner->items[item].instance;
    if(instance){Notify(*widget,*instance,XE_LISTVIEW_TEMP_DESTROY,0);Dispose(instance);}
    owner->items.erase(owner->items.begin()+item);
    ClearSelection(list);Reindex(list);Dirty(*widget);return TRUE;
}
void ClearControlGroups(HELE control) {
    auto* widget=LookupListControl(control);if(!widget)return;
    auto& list=*widget->list;
    if (widget->callback_depth) {
        list.pending_mutations.push_back({ControlMutationKind::clear});
        list.model_sync_pending = true; Dirty(*widget); return;
    }
    for(auto& group:list.groups){for(auto& item:group.items)Dispose(item.instance);Dispose(group.instance);}
    list.groups.clear();ClearSelection(list);Dirty(*widget);
}
static void LayoutListViewImpl(Widget& widget) {
    auto& list=*widget.list;if(!list.dirty)return;
    list.dirty=false;
    const int width=widget.rect.right-widget.rect.left,height=widget.rect.bottom-widget.rect.top;
    const int item_width=std::max(1,list.item_width),item_height=std::max(1,list.item_height);
    auto positions=[&](bool scrollbar){
        int inner=std::max(1,width-2-(scrollbar?ScrollBarWidth:0));
        list.columns=std::max(1,(inner+list.column_space)/std::max(1,item_width+list.column_space));
        int y=1;
        for(auto& group:list.groups){
            group.rect={1,y,1+inner,y+list.group_height};
            y+=list.group_height+list.row_space;
            if(group.expanded){
                const int count=list.virtual_table?group.virtual_count:static_cast<int>(group.items.size());
                for(int i=0;i<static_cast<int>(group.items.size());++i){
                    int x=1+(i%list.columns)*(item_width+list.column_space),top=y+(i/list.columns)*(item_height+list.row_space);
                    group.items[i].rect={x,top,x+item_width,top+item_height};
                }
                y+=((count+list.columns-1)/list.columns)*(item_height+list.row_space);
            }
        }
        list.total_height=std::max(0,y-1);
    };
    positions(false);list.vertical_scrollbar=list.total_height>std::max(0,height-2);
    if(list.vertical_scrollbar)positions(true);
    list.scroll_y=std::clamp(list.scroll_y,0,std::max(0,list.total_height-height+2));
    const int top=list.scroll_y+1,bottom=list.scroll_y+height-1;
    std::fill(std::begin(list.visible_range),std::end(list.visible_range),-1);
    std::vector<std::unique_ptr<ListInstance>> outgoing_groups,outgoing_items;
    for(int g=0;g<static_cast<int>(list.groups.size());++g){
        auto& group=list.groups[g];
        bool visible=Intersects(group.rect,top,bottom);
        if(visible){if(list.visible_range[0]<0)list.visible_range[0]=g;list.visible_range[1]=g;}
        else if(group.instance)outgoing_groups.push_back(std::move(group.instance));
        for(int i=0;i<static_cast<int>(group.items.size());++i){
            auto& item=group.items[i];
            bool show=group.expanded && !list.virtual_table && Intersects(item.rect,top,bottom);
            if(show){if(list.visible_range[2]<0){list.visible_range[2]=g;list.visible_range[3]=i;}list.visible_range[4]=g;list.visible_range[5]=i;}
            else if(item.instance)outgoing_items.push_back(std::move(item.instance));
        }
    }
    for(int g=0;g<static_cast<int>(list.groups.size());++g){
        auto& group=list.groups[g];
        if(!Intersects(group.rect,top,bottom))continue;
        if (!group.instance) {
            if (!Activate(widget, group.instance, g, -1, group.rect,
                          list.reuse ? Take(outgoing_groups) : nullptr)) return;
        } else {
            group.instance->rect = group.rect;
            ReflowNode(group.instance->root, group.instance->definition.root, group.rect);
        }
    }
    Retire(widget,outgoing_groups,false);
    for(int g=0;g<static_cast<int>(list.groups.size());++g){
        auto& group=list.groups[g];if(!group.expanded || list.virtual_table)continue;
        for(int i=0;i<static_cast<int>(group.items.size());++i){
            auto& item=group.items[i];if(!Intersects(item.rect,top,bottom))continue;
            if(!item.instance){
                std::unique_ptr<ListInstance> recycled;
                if(list.reuse){recycled=Take(outgoing_items);if(!recycled)recycled=Take(list.cache);}
                if(!Activate(widget,item.instance,g,i,item.rect,std::move(recycled))) return;
            } else {item.instance->rect=item.rect;ReflowNode(item.instance->root,item.instance->definition.root,item.rect);}
        }
    }
    Retire(widget,outgoing_items,true);
    while(list.cache.size()>static_cast<std::size_t>(list.columns)){Dispose(list.cache.back());list.cache.pop_back();}
}
static void ReconcileControlModel(Widget& widget) {
    auto& list = *widget.list;
    while (list.model_sync_pending && !widget.destroy_pending) {
        list.model_sync_pending = false;
        while (!list.pending_mutations.empty() && !widget.destroy_pending) {
            const auto mutation = list.pending_mutations.front();
            list.pending_mutations.erase(list.pending_mutations.begin());
            switch (mutation.kind) {
            case ControlMutationKind::insert_group:
                InsertControlGroup(Handle(widget), mutation.group); break;
            case ControlMutationKind::delete_group:
                DeleteControlGroup(Handle(widget), mutation.group); break;
            case ControlMutationKind::insert_item:
                InsertControlItem(Handle(widget), mutation.group, mutation.item); break;
            case ControlMutationKind::delete_item:
                DeleteControlItem(Handle(widget), mutation.group, mutation.item); break;
            case ControlMutationKind::clear:
                ClearControlGroups(Handle(widget)); break;
            }
        }
        if (widget.destroy_pending) return;
        if (list.refresh_pending) {
            list.refresh_pending = false;
            for (auto& group : list.groups) {
                Dispose(group.instance);
                for (auto& item : group.items) Dispose(item.instance);
            }
        }
        for (;;) {
            auto* adapter = adapters::LookupListView(list.adapter);
            if (!adapter) {
                if (!list.groups.empty()) ClearControlGroups(Handle(widget));
                break;
            }
            if (list.groups.size() > adapter->groups.size()) {
                DeleteControlGroup(Handle(widget), static_cast<int>(list.groups.size()) - 1);
                continue;
            }
            if (list.groups.size() < adapter->groups.size()) {
                InsertControlGroup(Handle(widget), static_cast<int>(list.groups.size()));
                continue;
            }
            bool changed = false;
            for (std::size_t group = 0; group < list.groups.size(); ++group) {
                const auto desired = adapter->groups[group].items.size();
                const auto current = list.groups[group].items.size();
                if (current > desired) {
                    DeleteControlItem(Handle(widget), static_cast<int>(group), static_cast<int>(current) - 1);
                    changed = true;
                    break;
                }
                if (current < desired) {
                    InsertControlItem(Handle(widget), static_cast<int>(group), static_cast<int>(current));
                    changed = true;
                    break;
                }
            }
            if (!changed) break;
        }
    }
    list.dirty = true;
}

void LayoutListView(Widget& widget) {
    if (!widget.list || widget.list->layout_active) return;
    auto& list = *widget.list;
    list.layout_active = true;
    LayoutListViewImpl(widget);
    list.layout_active = false;
    if (list.model_sync_pending && !widget.destroy_pending) {
        if (widget.dispatch_depth == 0) ReconcileControlModel(widget);
        else list.dirty = true;
    }
}
void FinishListViewDispatch(Widget& widget) {
    if (!widget.list || widget.destroy_pending) return;
    auto& list = *widget.list;
    if (list.model_sync_pending) ReconcileControlModel(widget);
    if (widget.dispatch_pending) {
        widget.dispatch_pending = false;
        InvalidateWidget(widget);
    }
}

void PaintListView(Widget& widget,HDC dc,POINT origin) {
    LayoutListView(widget);
    if (widget.destroy_pending || widget.list->model_sync_pending) return;
    auto& list=*widget.list;
    int saved=SaveDC(dc),width=widget.rect.right-widget.rect.left,height=widget.rect.bottom-widget.rect.top;
    IntersectClipRect(dc,origin.x,origin.y,origin.x+width,origin.y+height);
    RECT frame{origin.x,origin.y,origin.x+width,origin.y+height};
    // The native ListView border is one device pixel, including at 144 DPI.
    // Drawing it in the anisotropic logical DC thickens its bottom/right edge.
    LPtoDP(dc,reinterpret_cast<POINT*>(&frame),2);
    const int border_saved=SaveDC(dc);
    if (border_saved) {
        SetMapMode(dc,MM_TEXT);SetWindowOrgEx(dc,0,0,nullptr);SetViewportOrgEx(dc,0,0,nullptr);
        auto border=CreateSolidBrush(RGB(200,200,200));FrameRect(dc,&frame,border);DeleteObject(border);
        RestoreDC(dc,border_saved);
    }
    if (!XC_IsEnableD2D()) {
        // The GDI content pass copies the existing canvas a second time,
        // restricted to XSView_GetViewRect (sub_1800CE6D0 / sub_1800412D0).
        // Its source inset and absolute destination are rounded separately.
        // At a fractional origin this also moves the border backdrop under
        // transparent pictures; the scrollbar has its own later pass.
        SIZE window{},viewport{};
        GetWindowExtEx(dc,&window);GetViewportExtEx(dc,&viewport);
        RECT view{origin.x+1,origin.y+1,origin.x+width-1-(list.vertical_scrollbar?ScrollBarWidth:0),origin.y+height-1};
        LPtoDP(dc,reinterpret_cast<POINT*>(&view),2);
        const int dx=frame.left+static_cast<int>(static_cast<float>(viewport.cx)/window.cx+0.5f)-view.left;
        const int dy=frame.top+static_cast<int>(static_cast<float>(viewport.cy)/window.cy+0.5f)-view.top;
        if ((dx || dy) && view.right>view.left && view.bottom>view.top) {
            const int background_saved=SaveDC(dc);
            if (background_saved) {
                SetMapMode(dc,MM_TEXT);SetWindowOrgEx(dc,0,0,nullptr);SetViewportOrgEx(dc,0,0,nullptr);
                BitBlt(dc,view.left,view.top,view.right-view.left,view.bottom-view.top,
                    dc,view.left+dx,view.top+dy,SRCCOPY);
                RestoreDC(dc,background_saved);
            }
        }
    }
    IntersectClipRect(dc,origin.x+1,origin.y+1,origin.x+width-1,origin.y+height-1);
    POINT content{origin.x,origin.y-list.scroll_y};
    auto draw=CreatePaintDraw(widget.window,dc,origin,list.scroll_y);
    auto paint=[&](ListInstance& instance){
        RECT rect=instance.rect;OffsetRect(&rect,content.x,content.y);
        auto info=ItemInfo(list,instance);
        SendWidgetEvent(ToHandle(widget.handle),XE_LISTVIEW_DRAWITEM,reinterpret_cast<WPARAM>(draw),reinterpret_cast<LPARAM>(&info));
        if (widget.destroy_pending || list.model_sync_pending) return;
        bool selected=list.selected_group==instance.group && list.selected_item==instance.item;
        if(instance.item<0 || selected){
            // Item chrome has a one-device-pixel edge. GDI's local canvas
            // transfer truncates its origin after absolute endpoint rounding.
            RECT device_rect=rect;LPtoDP(dc,reinterpret_cast<POINT*>(&device_rect),2);
            if(!XC_IsEnableD2D()){
                SIZE window{},viewport{};POINT window_origin{},viewport_origin{};
                GetWindowExtEx(dc,&window);GetViewportExtEx(dc,&viewport);
                GetWindowOrgEx(dc,&window_origin);GetViewportOrgEx(dc,&viewport_origin);
                POINT rounded=origin;LPtoDP(dc,&rounded,1);
                OffsetRect(&device_rect,
                    static_cast<int>((origin.x-window_origin.x)*static_cast<float>(viewport.cx)/window.cx)+viewport_origin.x-rounded.x,
                    static_cast<int>((origin.y-window_origin.y)*static_cast<float>(viewport.cy)/window.cy)+viewport_origin.y-rounded.y);
            }
            const int item_saved=SaveDC(dc);
            if(item_saved){
                SetMapMode(dc,MM_TEXT);SetWindowOrgEx(dc,0,0,nullptr);SetViewportOrgEx(dc,0,0,nullptr);
                auto brush=CreateSolidBrush(selected?RGB(253,235,168):RGB(245,245,245));FillRect(dc,&device_rect,brush);DeleteObject(brush);
                auto edge=CreateSolidBrush(selected?RGB(220,220,220):RGB(200,200,200));FrameRect(dc,&device_rect,edge);DeleteObject(edge);
                RestoreDC(dc,item_saved);
            }
        }
        PaintWidget(instance.root,dc,content,origin);
    };
    for (auto& group : list.groups) {
        if (group.instance) paint(*group.instance);
        if (widget.destroy_pending || list.model_sync_pending) break;
        for (auto& item : group.items) {
            if (item.instance) paint(*item.instance);
            if (widget.destroy_pending || list.model_sync_pending) break;
        }
        if (widget.destroy_pending || list.model_sync_pending) break;
    }
    if(draw)XDraw_Destroy(draw);
    if(list.vertical_scrollbar){
        // sub_180165560: square arrow buttons, a one-pixel gap, and a
        // minimum 20-unit slider within the available central track.
        const int track_height=height-2,available=std::max(0,track_height-2*ScrollBarWidth-2);
        const int thumb_height=std::min(available,std::max(20,available/3));
        const int offset=static_cast<int>(static_cast<double>(list.scroll_y)/
            std::max(1,list.total_height-track_height)*(available-thumb_height));
        RECT canvas{};GetClientRect(XWnd_GetHWND(widget.window),&canvas);
        if(FAILED(images::DrawVerticalScrollBar(reinterpret_cast<std::intptr_t>(dc),XC_IsEnableD2D()!=FALSE,
            origin.x+width-1-ScrollBarWidth,origin.y+1,ScrollBarWidth,track_height,
            ScrollBarWidth+1+offset,thumb_height,canvas.right,canvas.bottom,XC_GetD2dFactory())))
            OutputDebugStringA("PaintListView native scrollbar renderer failed\n");
    }
    RestoreDC(dc,saved);
}
bool InputListView(Widget& widget,UINT message,WPARAM wparam,POINT point) {
    auto& list=*widget.list;
    if(message==WM_MOUSEMOVE){list.mouse_inside=true;return true;}
    if(message==WM_KEYDOWN && wparam>=VK_LEFT && wparam<=VK_DOWN){
        int group=list.selected_group,item=list.selected_item;
        int direction=(wparam==VK_LEFT || wparam==VK_UP)?-1:1;
        if(group<0){group=0;item=0;direction=1;}
        else item+=direction;
        while(group>=0 && group<static_cast<int>(list.groups.size())){
            auto& owner=list.groups[group];int count=static_cast<int>(owner.items.size());
            if(owner.expanded && item>=0 && item<count)break;
            group+=direction;
            if(group>=0 && group<static_cast<int>(list.groups.size()))item=direction>0?0:static_cast<int>(list.groups[group].items.size())-1;
        }
        if(group>=0 && group<static_cast<int>(list.groups.size()) && XListView_SetSelectItem(Handle(widget),group,item))
            SendWidgetEvent(ToHandle(widget.handle),XE_LISTVIEW_SELECT,group,item);
        return true;
    }
    if(message==WM_MOUSEWHEEL){
        if(!list.mouse_inside)return false;
        LayoutListView(widget);
        int next=std::clamp(list.scroll_y-GET_WHEEL_DELTA_WPARAM(wparam)/WHEEL_DELTA*list.line_height*3,0,
            std::max<int>(0,list.total_height-(widget.rect.bottom-widget.rect.top)+2));
        if(next!=list.scroll_y){list.scroll_y=next;Dirty(widget);}return true;
    }
    if(message==WM_LBUTTONUP){list.pressed=false;return true;}
    if(message!=WM_LBUTTONDOWN)return false;
    list.pressed=true;
    int group=-1,item=-1;
    XListView_HitTest(Handle(widget),&point,&group,&item);
    if(XListView_SetSelectItem(Handle(widget),group,item))SendWidgetEvent(ToHandle(widget.handle),XE_LISTVIEW_SELECT,group,item);
    return true;
}
}

using namespace xcgui::ui;
extern "C" HELE WINAPI XListView_Create(int x,int y,int cx,int cy,HXCGUI parent){
    return reinterpret_cast<HELE>(CreateWidget(29,{x,y,x+cx,y+cy},parent));
}
extern "C" HELE WINAPI XListView_CreateEx(int x,int y,int cx,int cy,HXCGUI parent){
    auto h=XListView_Create(x,y,cx,cy,parent);if(h && !XListView_CreateAdapter(h)){DestroyWidget(h);return nullptr;}return h;
}
extern "C" void WINAPI XListView_BindAdapter(HELE h,HXCGUI adapter){
    auto* widget=LookupListControl(h);if(!widget)return;
    auto& list=*widget->list;
    if(list.adapter)XAd_Release(list.adapter);
    list.adapter=nullptr;
    auto* data=xcgui::adapters::LookupListView(adapter);if(!data)return;
    list.adapter=adapter;data->bound_control=h;
    // Binding appends controllers; it does not clear an earlier binding (oracle P3).
    for(const auto& group:data->groups){
        int index=static_cast<int>(list.groups.size());InsertControlGroup(h,-1);
        for(std::size_t i=0;i<group.items.size();++i)InsertControlItem(h,index,-1);
    }
    XAd_AddRef(adapter);
}
extern "C" HXCGUI WINAPI XListView_CreateAdapter(HELE h){
    auto* widget=LookupListControl(h);if(!widget)return nullptr;
    auto adapter=XAdListView_Create();if(!adapter)return nullptr;
    std::vector<std::wstring> groups,items;
    CollectFields(Definition(*widget->list,true).root,groups);
    CollectFields(Definition(*widget->list,false).root,items);
    for(const auto& name:groups)XAdListView_Group_AddColumn(adapter,name.c_str());
    for(const auto& name:items)XAdListView_Item_AddColumn(adapter,name.c_str());
    XListView_BindAdapter(h,adapter);return adapter;
}
extern "C" HXCGUI WINAPI XListView_GetAdapter(HELE h){auto* w=LookupListControl(h);return w?w->list->adapter:nullptr;}
extern "C" BOOL WINAPI XListView_SetItemTemplate(HELE h,HTEMP temp){
    auto* w=LookupListControl(h);TemplateDefinition def;
    if(!w || !SnapshotTemplate(temp,def) || (def.type!=16 && def.type!=32))return FALSE;
    auto& previous=def.type==16?w->list->group_template:w->list->item_template;
    if(previous && previous!=temp)XTemp_Destroy(previous);previous=temp;return TRUE;
}
extern "C" HTEMP WINAPI XListView_GetItemTemplate(HELE h){auto* w=LookupListControl(h);return w?w->list->item_template:nullptr;}
extern "C" HTEMP WINAPI XListView_GetItemTemplateGroup(HELE h){auto* w=LookupListControl(h);return w?w->list->group_template:nullptr;}
extern "C" HXCGUI WINAPI XListView_GetTemplateObject(HELE h,int group,int item,int id){
    auto* w=LookupListControl(h);auto* instance=w?Instance(*w->list,group,item):nullptr;
    if(!instance)return nullptr;auto found=instance->objects.find(id);return found==instance->objects.end()?nullptr:found->second;
}
extern "C" HXCGUI WINAPI XListView_GetTemplateObjectGroup(HELE h,int group,int id){return XListView_GetTemplateObject(h,group,-1,id);}
extern "C" BOOL WINAPI XListView_GetItemIDFromHXCGUI(HELE h,HXCGUI object,int* group,int* item){
    auto* w=LookupListControl(h);if(!w)return FALSE;
    for(const auto& owner:w->list->groups){
        auto matches=[&](const ListInstance* instance){
            if(!instance)return false;
            auto current=object;
            while(auto* widget=LookupWidget(current)){
                if(current==instance->root){if(group)*group=instance->group;if(item)*item=instance->item;return true;}
                if(current==h)break;current=widget->parent;
            }
            return false;
        };
        if(matches(owner.instance.get()))return TRUE;
        for(const auto& child:owner.items)if(matches(child.instance.get()))return TRUE;
    }
    return FALSE;
}
extern "C" void WINAPI XListView_GetVisibleItemRange(HELE h,int* a,int* b,int* c,int* d,int* e,int* f){
    auto* w=LookupListControl(h);if(!w)return;
    int* outputs[]={a,b,c,d,e,f};for(int i=0;i<6;++i)if(outputs[i])*outputs[i]=w->list->visible_range[i];
}
extern "C" BOOL WINAPI XListView_HitTest(HELE h,POINT* point,int* group,int* item){
    auto* w=LookupListControl(h);if(!w||!point)return FALSE;
    if(group)*group=-1;if(item)*item=-1;
    POINT p=*point;p.y+=w->list->scroll_y;
    for(int g=0;g<static_cast<int>(w->list->groups.size());++g){
        const auto& owner=w->list->groups[g];int index=-2;
        if(PtInRect(&owner.rect,p))index=-1;
        else if(owner.expanded)for(int i=0;i<static_cast<int>(owner.items.size());++i)if(PtInRect(&owner.items[i].rect,p)){index=i;break;}
        if(index!=-2){if(group)*group=g;if(item)*item=index;return TRUE;}
    }
    return FALSE;
}
extern "C" void WINAPI XListView_SetItemSize(HELE h,int width,int height){if(auto* w=LookupListControl(h)){w->list->item_width=width;w->list->item_height=height;Dirty(*w);}}
extern "C" void WINAPI XListView_SetGroupHeight(HELE h,int height){if(auto* w=LookupListControl(h)){w->list->group_height=height;Dirty(*w);}}
extern "C" void WINAPI XListView_EnableTemplateReuse(HELE h,BOOL enable){if(auto* w=LookupListControl(h))w->list->reuse=enable!=FALSE;}
extern "C" void WINAPI XListView_EnableVirtualTable(HELE h,BOOL enable){if(auto* w=LookupListControl(h))w->list->virtual_table=enable!=FALSE;}
extern "C" BOOL WINAPI XListView_SetSelectItem(HELE h,int group,int item){
    auto* w=LookupListControl(h);if(!w)return FALSE;
    auto& list=*w->list;auto* owner=Group(list,group);
    if(!owner){bool changed=list.selected_group>=0;ClearSelection(list);if(changed)InvalidateWidget(*w);return changed;}
    if(item < -1 || item>=static_cast<int>(owner->items.size()) || (list.selected_group==group && list.selected_item==item))return FALSE;
    list.selected_group=group;list.selected_item=item;InvalidateWidget(*w);return TRUE;
}
extern "C" BOOL WINAPI XListView_GetSelectItem(HELE h,int* group,int* item){
    auto* w=LookupListControl(h);if(!w)return FALSE;
    if(group)*group=w->list->selected_group;if(item)*item=w->list->selected_item;
    return w->list->selected_group!=-1;
}
extern "C" BOOL WINAPI XListView_ExpandGroup(HELE h,int group,BOOL expand){
    auto* w=LookupListControl(h);if(!w)return FALSE;auto* owner=Group(*w->list,group);
    if(!owner || owner->expanded==expand)return FALSE;owner->expanded=expand;Dirty(*w);return TRUE;
}
extern "C" void WINAPI XListView_RefreshItem(HELE h,int group,int item){
    auto* w=LookupListControl(h);if(!w)return;auto* owner=Group(*w->list,group);if(!owner)return;
    if (w->callback_depth) { w->list->refresh_pending = true; w->list->model_sync_pending = true; Dirty(*w); return; }
    if(item==-1)Dispose(owner->instance);
    else if(item>=0 && item<static_cast<int>(owner->items.size()))Dispose(owner->items[item].instance);
    Dirty(*w);
}
extern "C" void WINAPI XListView_RefreshData(HELE h){
    auto* w=LookupListControl(h);if(!w)return;
    if (w->callback_depth) { w->list->refresh_pending = true; w->list->model_sync_pending = true; Dirty(*w); return; }
    for(auto& group:w->list->groups){Dispose(group.instance);for(auto& item:group.items)Dispose(item.instance);}
    Dirty(*w);
}
extern "C" int WINAPI XSView_GetViewPosV(HELE h){auto* w=LookupListControl(h);return w?w->list->scroll_y:0;}
extern "C" BOOL WINAPI XSView_ScrollPosV(HELE h,int pos){
    auto* w=LookupListControl(h);if(!w)return FALSE;LayoutListView(*w);
    auto& list=*w->list;
    int maximum=std::max<int>(0,list.total_height-(w->rect.bottom-w->rect.top)+2);
    // XSView delegates to the scrollbar position, measured in line-height units.
    auto requested=static_cast<long long>(pos)*list.line_height;
    int next=static_cast<int>(std::clamp(requested,0LL,static_cast<long long>(maximum)));
    if(next==list.scroll_y)return FALSE;list.scroll_y=next;Dirty(*w);return TRUE;
}
