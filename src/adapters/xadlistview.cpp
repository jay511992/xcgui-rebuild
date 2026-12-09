#define XCGUI_REBUILD_IMPLEMENTATION
#include "adapter_model.h"
#include "../widgets/listview_model.h"

using namespace xcgui::adapters;
namespace {
constexpr int listview_chain[] = {xcgui::kTypeAdapter, XC_ADAPTER_LISTVIEW};
void dispose_listview(AdapterObject* object) {
    auto* adapter = static_cast<ListViewObject*>(object);
    // 51fa0 -> 52070 clears live controllers even for explicit destruction,
    // final Release, and a sole-owner adapter released during re-binding.
    adapter->groups.clear();
    adapter->group_columns.clear();
    adapter->item_columns.clear();
    if (adapter->bound_control) xcgui::ui::ClearControlGroups(adapter->bound_control);
    delete adapter;
}

// Group and item columns are independent, case-sensitive sequences. Unlike
// TableObject, they accept duplicate/empty names; Ex APIs use the first match.
int find_column(const std::vector<std::wstring>& columns, const wchar_t* name) {
    if (!name) return -1;
    for (std::size_t i = 0; i < columns.size(); ++i) {
        if (columns[i] == name) return static_cast<int>(i);
    }
    return -1;
}
ListViewGroup* find_group(ListViewObject* adapter, int group) {
    if (!adapter || group < 0 || group >= static_cast<int>(adapter->groups.size())) return nullptr;
    return &adapter->groups[group];
}
Row* find_item(ListViewObject* adapter, int group, int item) {
    auto* owner = find_group(adapter, group);
    if (!owner || item < 0 || item >= static_cast<int>(owner->items.size())) return nullptr;
    return &owner->items[item];
}
BOOL set_text(Row* row, int column, const wchar_t* value) {
    if (!row || column < 0 || column >= static_cast<int>(row->size())) return FALSE;
    // Each cell owns its storage. Moving columns/rows/groups never relocates it.
    (*row)[column] = std::make_unique<Cell>(std::wstring(value ? value : L""));
    return TRUE;
}
HIMAGE get_image(const Row* row, int column) {
    return CellImage(row && column >= 0 && column < static_cast<int>(row->size()) ?
                     (*row)[column].get() : nullptr);
}
BOOL set_image(Row* row, int column, HIMAGE value, bool group_cell) {
    if (!row || column < 0 || column >= static_cast<int>(row->size())) return FALSE;
    try {
        auto cell = std::make_unique<Cell>(std::in_place_type<ImageCell>);
        if (group_cell) {
            // Group replacement retains the incoming frame before releasing the
            // old cell. Item replacement releases its old cell first, including
            // the original's observable sole-owner same-frame destruction.
            std::get<ImageCell>(*cell).Set(value);
            (*row)[column] = std::move(cell);
        } else {
            (*row)[column] = std::move(cell);
            std::get<ImageCell>(*(*row)[column]).Set(value);
        }
        return TRUE;
    } catch (const std::bad_alloc&) { return FALSE; }
}
int insert_group_image(ListViewObject* adapter, int column, HIMAGE value, int position) {
    if (!adapter || column < 0 || column >= static_cast<int>(adapter->group_columns.size())) return -1;
    if (position < 0) position = static_cast<int>(adapter->groups.size());
    if (position > static_cast<int>(adapter->groups.size())) return -1;
    bool inserted = false;
    try {
        ListViewGroup group;
        group.cells.resize(adapter->group_columns.size());
        group.cells[column] = std::make_unique<Cell>(std::in_place_type<ImageCell>);
        adapter->groups.insert(adapter->groups.begin() + position, std::move(group));
        inserted = true;
        if (adapter->bound_control) xcgui::ui::InsertControlGroup(adapter->bound_control, position);
        // Commit all potentially allocating storage, including the controller,
        // before taking ownership of a caller's zero-reference frame.
        std::get<ImageCell>(*adapter->groups[position].cells[column]).Set(value);
        return position;
    } catch (const std::bad_alloc&) {
        if (inserted) adapter->groups.erase(adapter->groups.begin() + position);
        return -1;
    }
}
int insert_item_image(ListViewObject* adapter, int group, int column, HIMAGE value, int position) {
    auto* owner = find_group(adapter, group);
    if (!owner || column < 0 || column >= static_cast<int>(adapter->item_columns.size())) return -1;
    if (position < 0) position = static_cast<int>(owner->items.size());
    if (position > static_cast<int>(owner->items.size())) return -1;
    bool inserted = false;
    try {
        Row row(adapter->item_columns.size());
        row[column] = std::make_unique<Cell>(std::in_place_type<ImageCell>);
        owner->items.insert(owner->items.begin() + position, std::move(row));
        inserted = true;
        if (adapter->bound_control) xcgui::ui::InsertControlItem(adapter->bound_control, group, position);
        std::get<ImageCell>(*owner->items[position][column]).Set(value);
        return position;
    } catch (const std::bad_alloc&) {
        if (inserted) owner->items.erase(owner->items.begin() + position);
        return -1;
    }
}
int insert_group(ListViewObject* adapter, int column, const wchar_t* value, int position) {
    if (!adapter || column < 0 || column >= static_cast<int>(adapter->group_columns.size())) return -1;
    if (position < 0) position = static_cast<int>(adapter->groups.size());
    if (position > static_cast<int>(adapter->groups.size())) return -1;
    ListViewGroup group;
    group.cells.resize(adapter->group_columns.size());
    group.cells[column] = std::make_unique<Cell>(std::wstring(value ? value : L""));
    adapter->groups.insert(adapter->groups.begin() + position, std::move(group));
    if (adapter->bound_control) xcgui::ui::InsertControlGroup(adapter->bound_control, position);
    return position;
}
int insert_item(ListViewObject* adapter, int group, int column, const wchar_t* value, int position) {
    auto* owner = find_group(adapter, group);
    if (!owner || column < 0 || column >= static_cast<int>(adapter->item_columns.size())) return -1;
    if (position < 0) position = static_cast<int>(owner->items.size());
    if (position > static_cast<int>(owner->items.size())) return -1;
    Row row(adapter->item_columns.size());
    row[column] = std::make_unique<Cell>(std::wstring(value ? value : L""));
    owner->items.insert(owner->items.begin() + position, std::move(row));
    if (adapter->bound_control) xcgui::ui::InsertControlItem(adapter->bound_control, group, position);
    return position;
}
}

extern "C" HXCGUI WINAPI XAdListView_Create() {
    try {
    auto adapter = std::make_unique<ListViewObject>();
    adapter->header = {xcgui::Kind::adapter_listview, XC_ADAPTER_LISTVIEW, xcgui::kTypeAdapter, 0, listview_chain, 2};
    adapter->dispose = dispose_listview;
    const auto handle = RegisterAdapter(adapter.get());
    if (handle) adapter.release();
    return handle;
    } catch (...) { return nullptr; }
}
extern "C" int WINAPI XAdListView_Group_AddColumn(HXCGUI hAdapter, const wchar_t* pName) {
    auto* adapter = LookupListView(hAdapter);
    if (!adapter || !pName) return -1;
    const int column = static_cast<int>(adapter->group_columns.size());
    adapter->group_columns.emplace_back(pName);
    for (auto& group : adapter->groups) group.cells.emplace_back();
    return column;
}
extern "C" int WINAPI XAdListView_Item_AddColumn(HXCGUI hAdapter, const wchar_t* pName) {
    auto* adapter = LookupListView(hAdapter);
    if (!adapter || !pName) return -1;
    const int column = static_cast<int>(adapter->item_columns.size());
    adapter->item_columns.emplace_back(pName);
    for (auto& group : adapter->groups) for (auto& row : group.items) row.emplace_back();
    return column;
}
extern "C" int WINAPI XAdListView_Group_AddItemText(HXCGUI hAdapter, const wchar_t* pValue, int iPos) {
    return insert_group(LookupListView(hAdapter), 0, pValue, iPos);
}
extern "C" int WINAPI XAdListView_Group_AddItemTextEx(HXCGUI hAdapter, const wchar_t* pName, const wchar_t* pValue, int iPos) {
    auto* adapter = LookupListView(hAdapter);
    return insert_group(adapter, adapter ? find_column(adapter->group_columns, pName) : -1, pValue, iPos);
}
extern "C" int WINAPI XAdListView_Item_AddItemText(HXCGUI hAdapter, int iGroup, const wchar_t* pValue, int iPos) {
    return insert_item(LookupListView(hAdapter), iGroup, 0, pValue, iPos);
}
extern "C" int WINAPI XAdListView_Item_AddItemTextEx(HXCGUI hAdapter, int iGroup, const wchar_t* pName, const wchar_t* pValue, int iPos) {
    auto* adapter = LookupListView(hAdapter);
    return insert_item(adapter, iGroup, adapter ? find_column(adapter->item_columns, pName) : -1, pValue, iPos);
}
extern "C" int WINAPI XAdListView_Group_AddItemImage(HXCGUI hAdapter, HIMAGE hImage, int iPos) {
    return insert_group_image(LookupListView(hAdapter), 0, hImage, iPos);
}
extern "C" int WINAPI XAdListView_Group_AddItemImageEx(HXCGUI hAdapter, const wchar_t* pName, HIMAGE hImage, int iPos) {
    auto* adapter = LookupListView(hAdapter);
    return insert_group_image(adapter, adapter ? find_column(adapter->group_columns, pName) : -1, hImage, iPos);
}
extern "C" int WINAPI XAdListView_Item_AddItemImage(HXCGUI hAdapter, int iGroup, HIMAGE hImage, int iPos) {
    return insert_item_image(LookupListView(hAdapter), iGroup, 0, hImage, iPos);
}
extern "C" int WINAPI XAdListView_Item_AddItemImageEx(HXCGUI hAdapter, int iGroup, const wchar_t* pName, HIMAGE hImage, int iPos) {
    auto* adapter = LookupListView(hAdapter);
    return insert_item_image(adapter, iGroup, adapter ? find_column(adapter->item_columns, pName) : -1, hImage, iPos);
}
extern "C" HIMAGE WINAPI XAdListView_Group_GetImage(HXCGUI hAdapter, int iGroup, int iColumn) {
    const auto* group = find_group(LookupListView(hAdapter), iGroup);
    return get_image(group ? &group->cells : nullptr, iColumn);
}
extern "C" HIMAGE WINAPI XAdListView_Group_GetImageEx(HXCGUI hAdapter, int iGroup, const wchar_t* pName) {
    auto* adapter = LookupListView(hAdapter);
    const auto* group = find_group(adapter, iGroup);
    return get_image(group ? &group->cells : nullptr, adapter ? find_column(adapter->group_columns, pName) : -1);
}
extern "C" HIMAGE WINAPI XAdListView_Item_GetImage(HXCGUI hAdapter, int iGroup, int iItem, int iColumn) {
    return get_image(find_item(LookupListView(hAdapter), iGroup, iItem), iColumn);
}
extern "C" HIMAGE WINAPI XAdListView_Item_GetImageEx(HXCGUI hAdapter, int iGroup, int iItem, const wchar_t* pName) {
    auto* adapter = LookupListView(hAdapter);
    return get_image(find_item(adapter, iGroup, iItem), adapter ? find_column(adapter->item_columns, pName) : -1);
}
extern "C" BOOL WINAPI XAdListView_Group_SetImage(HXCGUI hAdapter, int iGroup, int iColumn, HIMAGE hImage) {
    auto* group = find_group(LookupListView(hAdapter), iGroup);
    return set_image(group ? &group->cells : nullptr, iColumn, hImage, true);
}
extern "C" BOOL WINAPI XAdListView_Group_SetImageEx(HXCGUI hAdapter, int iGroup, const wchar_t* pName, HIMAGE hImage) {
    auto* adapter = LookupListView(hAdapter);
    auto* group = find_group(adapter, iGroup);
    return set_image(group ? &group->cells : nullptr, adapter ? find_column(adapter->group_columns, pName) : -1, hImage, true);
}
extern "C" BOOL WINAPI XAdListView_Item_SetImage(HXCGUI hAdapter, int iGroup, int iItem, int iColumn, HIMAGE hImage) {
    return set_image(find_item(LookupListView(hAdapter), iGroup, iItem), iColumn, hImage, false);
}
extern "C" BOOL WINAPI XAdListView_Item_SetImageEx(HXCGUI hAdapter, int iGroup, int iItem, const wchar_t* pName, HIMAGE hImage) {
    auto* adapter = LookupListView(hAdapter);
    return set_image(find_item(adapter, iGroup, iItem), adapter ? find_column(adapter->item_columns, pName) : -1, hImage, false);
}
extern "C" BOOL WINAPI XAdListView_Group_SetText(HXCGUI hAdapter, int iGroup, int iColumn, const wchar_t* pValue) {
    auto* group = find_group(LookupListView(hAdapter), iGroup);
    return set_text(group ? &group->cells : nullptr, iColumn, pValue);
}
extern "C" BOOL WINAPI XAdListView_Group_SetTextEx(HXCGUI hAdapter, int iGroup, const wchar_t* pName, const wchar_t* pValue) {
    auto* adapter = LookupListView(hAdapter);
    auto* group = find_group(adapter, iGroup);
    return set_text(group ? &group->cells : nullptr, adapter ? find_column(adapter->group_columns, pName) : -1, pValue);
}
extern "C" BOOL WINAPI XAdListView_Item_SetText(HXCGUI hAdapter, int iGroup, int iItem, int iColumn, const wchar_t* pValue) {
    return set_text(find_item(LookupListView(hAdapter), iGroup, iItem), iColumn, pValue);
}
extern "C" BOOL WINAPI XAdListView_Item_SetTextEx(HXCGUI hAdapter, int iGroup, int iItem, const wchar_t* pName, const wchar_t* pValue) {
    auto* adapter = LookupListView(hAdapter);
    return set_text(find_item(adapter, iGroup, iItem), adapter ? find_column(adapter->item_columns, pName) : -1, pValue);
}
extern "C" const wchar_t* WINAPI XAdListView_Group_GetText(HXCGUI hAdapter, int iGroup, int iColumn) {
    auto* group = find_group(LookupListView(hAdapter), iGroup);
    if (!group || iColumn < 0 || iColumn >= static_cast<int>(group->cells.size())) return nullptr;
    const auto* cell = group->cells[iColumn].get();
    // The original AVs on an unfilled valid group cell. That input has no valid
    // text result to reproduce; return null and keep it outside parity claims.
    return cell ? CellText(cell) : nullptr;
}
extern "C" const wchar_t* XAdListView_Group_GetTextEx(HXCGUI hAdapter, int iGroup, const wchar_t* pName) {
    auto* adapter = LookupListView(hAdapter);
    const int column = adapter ? find_column(adapter->group_columns, pName) : -1;
    return XAdListView_Group_GetText(hAdapter, iGroup, column);
}
extern "C" const wchar_t* WINAPI XAdListView_Item_GetText(HXCGUI hAdapter, int iGroup, int iItem, int iColumn) {
    auto* row = find_item(LookupListView(hAdapter), iGroup, iItem);
    return CellText(row && iColumn >= 0 && iColumn < static_cast<int>(row->size()) ? (*row)[iColumn].get() : nullptr);
}
extern "C" const wchar_t* WINAPI XAdListView_Item_GetTextEx(HXCGUI hAdapter, int iGroup, int iItem, const wchar_t* pName) {
    auto* adapter = LookupListView(hAdapter);
    const int column = adapter ? find_column(adapter->item_columns, pName) : -1;
    auto* row = find_item(adapter, iGroup, iItem);
    return CellText(row && column >= 0 ? (*row)[column].get() : nullptr);
}
extern "C" int WINAPI XAdListView_Group_GetCount(HXCGUI hAdapter) {
    const auto* adapter = LookupListView(hAdapter);
    return adapter ? static_cast<int>(adapter->groups.size()) : 0;
}
extern "C" int WINAPI XAdListView_Item_GetCount(HXCGUI hAdapter, int iGroup) {
    const auto* group = find_group(LookupListView(hAdapter), iGroup);
    return group ? static_cast<int>(group->items.size()) : -1;
}
extern "C" BOOL WINAPI XAdListView_Group_DeleteItem(HXCGUI hAdapter, int iGroup) {
    auto* adapter = LookupListView(hAdapter);
    if (!find_group(adapter, iGroup)) return FALSE;
    adapter->groups.erase(adapter->groups.begin() + iGroup);
    return adapter->bound_control ? xcgui::ui::DeleteControlGroup(adapter->bound_control, iGroup) : TRUE;
}
extern "C" BOOL WINAPI XAdListView_Item_DeleteItem(HXCGUI hAdapter, int iGroup, int iItem) {
    auto* adapter = LookupListView(hAdapter);
    auto* group = find_group(adapter, iGroup);
    if (!group || iItem < 0 || iItem >= static_cast<int>(group->items.size())) return FALSE;
    group->items.erase(group->items.begin() + iItem);
    return adapter->bound_control ? xcgui::ui::DeleteControlItem(adapter->bound_control, iGroup, iItem) : TRUE;
}
extern "C" void WINAPI XAdListView_Group_DeleteAllChildItem(HXCGUI hAdapter, int iGroup) {
    auto* adapter = LookupListView(hAdapter);
    if (auto* group = find_group(adapter, iGroup)) {
        const auto count = group->items.size();
        group->items.clear();
        if (adapter->bound_control) for (std::size_t i = 0; i < count; ++i)
            xcgui::ui::DeleteControlItem(adapter->bound_control, iGroup, 0);
    }
}
extern "C" void WINAPI XAdListView_DeleteAllItem(HXCGUI hAdapter) {
    if (auto* adapter = LookupListView(hAdapter)) {
        for (int group = 0; group < static_cast<int>(adapter->groups.size()); ++group)
            XAdListView_Group_DeleteAllChildItem(hAdapter, group);
    }
}
extern "C" void WINAPI XAdListView_DeleteAllGroup(HXCGUI hAdapter) {
    if (auto* adapter = LookupListView(hAdapter)) {
        adapter->groups.clear();
        if (adapter->bound_control) xcgui::ui::ClearControlGroups(adapter->bound_control);
    }
}
extern "C" void WINAPI XAdListView_DeleteAll(HXCGUI hAdapter) {
    if (auto* adapter = LookupListView(hAdapter)) {
        adapter->groups.clear();
        adapter->group_columns.clear();
        adapter->item_columns.clear();
        if (adapter->bound_control) xcgui::ui::ClearControlGroups(adapter->bound_control);
    }
}
extern "C" void WINAPI XAdListView_DeleteColumnGroup(HXCGUI hAdapter, int iColumn) {
    auto* adapter = LookupListView(hAdapter);
    if (!adapter || iColumn < 0 || iColumn >= static_cast<int>(adapter->group_columns.size())) return;
    adapter->group_columns.erase(adapter->group_columns.begin() + iColumn);
    for (auto& group : adapter->groups) group.cells.erase(group.cells.begin() + iColumn);
}
extern "C" void WINAPI XAdListView_DeleteColumnItem(HXCGUI hAdapter, int iColumn) {
    auto* adapter = LookupListView(hAdapter);
    if (!adapter || iColumn < 0 || iColumn >= static_cast<int>(adapter->item_columns.size())) return;
    adapter->item_columns.erase(adapter->item_columns.begin() + iColumn);
    for (auto& group : adapter->groups) {
        for (auto& row : group.items) row.erase(row.begin() + iColumn);
    }
}
