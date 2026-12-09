#pragma once
#include "../element_model.h"
#include "../template_snapshot.h"
#include <map>

namespace xcgui::ui {
struct ListInstance {
    int group = -1;
    int item = -1;
    RECT rect{};
    HXCGUI root = nullptr;
    HTEMP temp = nullptr;
    TemplateDefinition definition;
    std::map<int, HXCGUI> objects;
    std::map<HXCGUI, std::wstring> bindings;
};
struct ListItem {
    vint user_data = 0;
    RECT rect{};
    std::unique_ptr<ListInstance> instance;
};
struct ListGroup {
    BOOL expanded = TRUE;
    vint user_data = 0;
    int virtual_count = 0;
    RECT rect{};
    std::vector<ListItem> items;
    std::unique_ptr<ListInstance> instance;
};
enum class ControlMutationKind { insert_group, delete_group, insert_item, delete_item, clear };
struct ControlMutation {
    ControlMutationKind kind;
    int group = -1;
    int item = -1;
};
struct ListViewState {
    HXCGUI adapter = nullptr;
    HTEMP group_template = nullptr;
    HTEMP item_template = nullptr;
    std::vector<ListGroup> groups;
    std::vector<std::unique_ptr<ListInstance>> cache;
    std::vector<ControlMutation> pending_mutations;
    int item_width = 100, item_height = 100, group_height = 26;
    int column_space = 5, row_space = 5;
    int scroll_y = 0, total_height = 0;
    int line_height = 20;
    int columns = 1;
    int selected_group = -1, selected_item = -1;
    int visible_range[6] = {-1,-1,-1,-1,-1,-1};
    bool reuse = false, virtual_table = false, dirty = true;
    bool model_sync_pending = false, layout_active = false, refresh_pending = false;
    bool multi_select = true;
    bool vertical_scrollbar = false;
    bool pressed = false;
    bool mouse_inside = false;
};
Widget* LookupListControl(HELE handle);
void ReleaseListView(Widget& widget);
void LayoutListView(Widget& widget);
void PaintListView(Widget& widget, HDC dc, POINT origin);
bool InputListView(Widget& widget, UINT message, WPARAM wparam, POINT point);
void InsertControlGroup(HELE control, int position);
void InsertControlItem(HELE control, int group, int position);
BOOL DeleteControlGroup(HELE control, int group);
BOOL DeleteControlItem(HELE control, int group, int item);
void ClearControlGroups(HELE control);
}
