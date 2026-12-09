#pragma once
// Shared adapter storage and lifetime contract. AdapterObject starts with the
// registry header; each family derives from AdapterObject without virtual methods.
// UI-thread ownership follows the SDK. Returned text belongs to its cell and
// survives changes to other cells/rows/columns, until replaced or destroyed.
#include "xcgui_rebuild.h"
#include "../object_model.h"
#include <map>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace xcgui::adapters {
struct AdapterObject {
    ObjectHeader header{};
    std::uint32_t handle = 0;
    int references = 0;
    BOOL auto_destroy = TRUE;
    void (*dispose)(AdapterObject*) = nullptr;
};

// An empty image is still a typed cell (index 3). Acquire only after the
// containing cell/row/map node has been allocated and committed.
struct ImageCell {
    HIMAGE image = nullptr;
    ImageCell() = default;
    ImageCell(const ImageCell&) = delete;
    ImageCell& operator=(const ImageCell&) = delete;
    ImageCell(ImageCell&& other) noexcept;
    ImageCell& operator=(ImageCell&& other) noexcept;
    ~ImageCell();
    void Set(HIMAGE value);
    // Original Map erase relinquishes the cell without releasing its image.
    void LeaveReference() noexcept { image = nullptr; }
};
using Cell = std::variant<int, float, std::wstring, ImageCell>;
using Row = std::vector<std::unique_ptr<Cell>>;
struct MapObject : AdapterObject {
    std::map<std::wstring, std::unique_ptr<Cell>> values;
};
struct TableObject : AdapterObject {
    std::vector<std::wstring> columns;
    std::vector<Row> rows;
};

struct ListViewGroup {
    Row cells;
    std::vector<Row> items;
};
struct ListViewObject : AdapterObject {
    std::vector<std::wstring> group_columns;
    std::vector<std::wstring> item_columns;
    std::vector<ListViewGroup> groups;
    HELE bound_control = nullptr;
};
ListViewObject* LookupListView(HXCGUI handle);
AdapterObject* LookupAdapter(HXCGUI handle);
MapObject* LookupMap(HXCGUI handle);
TableObject* LookupTable(HXCGUI handle);
// Takes ownership on success. The caller retains ownership on registry failure.
HXCGUI RegisterAdapter(AdapterObject* adapter);
void DestroyAdapter(AdapterObject* adapter);
int FindColumn(const TableObject& table, const wchar_t* name);
Cell* FindCell(TableObject& table, int row, int column);
const wchar_t* CellText(const Cell* cell);
HIMAGE CellImage(const Cell* cell);
adapter_date_type_ CellType(const Cell* cell);
} // namespace xcgui::adapters
