#define XCGUI_REBUILD_IMPLEMENTATION
#include "adapter_model.h"
#include <algorithm>

using namespace xcgui::adapters;
namespace {
constexpr int table_chain[] = {xcgui::kTypeAdapter, xcgui::kTypeAdapterTable};
void dispose_table(AdapterObject* object) { delete static_cast<TableObject*>(object); }
bool valid_position(const TableObject* table, int row, int column) {
    return table && row >= 0 && row < static_cast<int>(table->rows.size()) &&
        column >= 0 && column < static_cast<int>(table->columns.size());
}
int insert_text(TableObject* table, int row, int column, const wchar_t* value) {
    if (!table || row < 0 || row > static_cast<int>(table->rows.size()) ||
        column < 0 || column >= static_cast<int>(table->columns.size())) return -1;
    Row cells(table->columns.size());
    cells[column] = std::make_unique<Cell>(std::wstring(value ? value : L""));
    table->rows.insert(table->rows.begin() + row, std::move(cells));
    return row;
}
template<class T> BOOL set_cell(TableObject* table, int row, int column, T value) {
    if (!valid_position(table, row, column)) return FALSE;
    table->rows[row][column] = std::make_unique<Cell>(std::move(value));
    return TRUE;
}
int insert_image(TableObject* table, int row, int column, HIMAGE value) {
    if (!table || row < 0 || row > static_cast<int>(table->rows.size()) ||
        column < 0 || column >= static_cast<int>(table->columns.size())) return -1;
    try {
        Row cells(table->columns.size());
        cells[column] = std::make_unique<Cell>(std::in_place_type<ImageCell>);
        table->rows.insert(table->rows.begin() + row, std::move(cells));
        // No allocations after acquiring the caller's zero-reference frame.
        std::get<ImageCell>(*table->rows[row][column]).Set(value);
        return row;
    } catch (const std::bad_alloc&) { return -1; }
}
BOOL set_image(TableObject* table, int row, int column, HIMAGE value) {
    if (!valid_position(table, row, column)) return FALSE;
    try {
        auto cell = std::make_unique<Cell>(std::in_place_type<ImageCell>);
        std::get<ImageCell>(*cell).Set(value);
        table->rows[row][column] = std::move(cell);
        return TRUE;
    } catch (const std::bad_alloc&) { return FALSE; }
}
template<class T> BOOL get_number(TableObject* table, int row, int column, T* output) {
    const auto* cell = table ? FindCell(*table, row, column) : nullptr;
    const auto* value = cell ? std::get_if<T>(cell) : nullptr;
    if (!value || !output) return FALSE;
    *output = *value;
    return TRUE;
}
}
extern "C" HXCGUI WINAPI XAdTable_Create() {
    auto table = std::make_unique<TableObject>();
    table->header = {xcgui::Kind::adapter_table, xcgui::kTypeAdapterTable, xcgui::kTypeAdapter, 0, table_chain, 2};
    table->dispose = dispose_table;
    const auto handle = RegisterAdapter(table.get());
    if (handle) table.release();
    return handle;
}
extern "C" int WINAPI XAdTable_AddColumn(HXCGUI hAdapter, const wchar_t* pName) {
    auto* table = LookupTable(hAdapter);
    if (!table || !pName || !*pName || FindColumn(*table, pName) != -1) return -1;
    const int column = static_cast<int>(table->columns.size());
    table->columns.emplace_back(pName);
    for (auto& row : table->rows) row.emplace_back();
    return column;
}
extern "C" int WINAPI XAdTable_SetColumn(HXCGUI hAdapter, const wchar_t* pColName) {
    auto* table = LookupTable(hAdapter);
    if (!table || !pColName) return 0;
    // Own the input before releasing old cells: a caller may pass cell text.
    const std::wstring input(pColName);
    table->rows.clear();
    table->columns.clear();
    int parts = 0;
    std::size_t start = 0;
    for (;;) {
        const auto comma = input.find(L',', start);
        std::wstring name = input.substr(start, comma == std::wstring::npos ? comma : comma - start);
        // 0039C0 trims ASCII spaces only when at least two non-space characters
        // remain. One-character and all-space tokens are intentionally retained.
        const auto first = name.find_first_not_of(L' '), last = name.find_last_not_of(L' ');
        if (first != std::wstring::npos && first < last) name = name.substr(first, last - first + 1);
        XAdTable_AddColumn(hAdapter, name.c_str());
        ++parts;
        if (comma == std::wstring::npos) break;
        start = comma + 1;
    }
    return parts;
}
extern "C" int WINAPI XAdTable_AddRowText(HXCGUI hAdapter, const wchar_t* pValue) {
    auto* table = LookupTable(hAdapter);
    return insert_text(table, table ? static_cast<int>(table->rows.size()) : 0, 0, pValue);
}
extern "C" int WINAPI XAdTable_AddRowTextEx(HXCGUI hAdapter, const wchar_t* pName, const wchar_t* pValue) {
    auto* table = LookupTable(hAdapter);
    if (!table || !pValue) return -1;
    return insert_text(table, static_cast<int>(table->rows.size()), FindColumn(*table, pName), pValue);
}
extern "C" int WINAPI XAdTable_InsertRowText(HXCGUI hAdapter, int iRow, const wchar_t* pValue) {
    return insert_text(LookupTable(hAdapter), iRow, 0, pValue);
}
extern "C" int WINAPI XAdTable_InsertRowTextEx(HXCGUI hAdapter, int iRow, const wchar_t* pName, const wchar_t* pValue) {
    auto* table = LookupTable(hAdapter);
    return insert_text(table, iRow, table ? FindColumn(*table, pName) : -1, pValue);
}
extern "C" BOOL WINAPI XAdTable_SetItemText(HXCGUI hAdapter, int iRow, int iColumn, const wchar_t* pValue) {
    return set_cell(LookupTable(hAdapter), iRow, iColumn, pValue ? pValue : L"");
}
extern "C" BOOL WINAPI XAdTable_SetItemTextEx(HXCGUI hAdapter, int iRow, const wchar_t* pName, const wchar_t* pValue) {
    auto* table = LookupTable(hAdapter);
    return set_cell(table, iRow, table ? FindColumn(*table, pName) : -1, pValue ? pValue : L"");
}
extern "C" BOOL WINAPI XAdTable_SetItemInt(HXCGUI hAdapter, int iRow, int iColumn, int nValue) {
    return set_cell(LookupTable(hAdapter), iRow, iColumn, nValue);
}
extern "C" BOOL WINAPI XAdTable_SetItemIntEx(HXCGUI hAdapter, int iRow, const wchar_t* pName, int nValue) {
    auto* table = LookupTable(hAdapter);
    return set_cell(table, iRow, table ? FindColumn(*table, pName) : -1, nValue);
}
extern "C" BOOL WINAPI XAdTable_SetItemFloat(HXCGUI hAdapter, int iRow, int iColumn, float nValue) {
    return set_cell(LookupTable(hAdapter), iRow, iColumn, nValue);
}
extern "C" BOOL WINAPI XAdTable_SetItemFloatEx(HXCGUI hAdapter, int iRow, const wchar_t* pName, float nValue) {
    auto* table = LookupTable(hAdapter);
    return set_cell(table, iRow, table ? FindColumn(*table, pName) : -1, nValue);
}
extern "C" BOOL WINAPI XAdTable_GetItemInt(HXCGUI hAdapter, int iRow, int iColumn, int* pOutValue) {
    return get_number(LookupTable(hAdapter), iRow, iColumn, pOutValue);
}
extern "C" BOOL WINAPI XAdTable_GetItemIntEx(HXCGUI hAdapter, int iRow, const wchar_t* pName, int* pOutValue) {
    auto* table = LookupTable(hAdapter);
    return get_number(table, iRow, table ? FindColumn(*table, pName) : -1, pOutValue);
}
extern "C" BOOL WINAPI XAdTable_GetItemFloat(HXCGUI hAdapter, int iRow, int iColumn, float* pOutValue) {
    return get_number(LookupTable(hAdapter), iRow, iColumn, pOutValue);
}
extern "C" BOOL WINAPI XAdTable_GetItemFloatEx(HXCGUI hAdapter, int iRow, const wchar_t* pName, float* pOutValue) {
    auto* table = LookupTable(hAdapter);
    return get_number(table, iRow, table ? FindColumn(*table, pName) : -1, pOutValue);
}
extern "C" const wchar_t* WINAPI XAdTable_GetItemText(HXCGUI hAdapter, int iRow, int iColumn) {
    auto* table = LookupTable(hAdapter);
    return CellText(table ? FindCell(*table, iRow, iColumn) : nullptr);
}
extern "C" const wchar_t* WINAPI XAdTable_GetItemTextEx(HXCGUI hAdapter, int iRow, const wchar_t* pName) {
    auto* table = LookupTable(hAdapter);
    return CellText(table ? FindCell(*table, iRow, FindColumn(*table, pName)) : nullptr);
}
extern "C" adapter_date_type_ WINAPI XAdTable_GetItemDataType(HXCGUI hAdapter, int iRow, int iColumn) {
    auto* table = LookupTable(hAdapter);
    return CellType(table ? FindCell(*table, iRow, iColumn) : nullptr);
}
extern "C" adapter_date_type_ WINAPI XAdTable_GetItemDataTypeEx(HXCGUI hAdapter, int iRow, const wchar_t* pName) {
    auto* table = LookupTable(hAdapter);
    return CellType(table ? FindCell(*table, iRow, FindColumn(*table, pName)) : nullptr);
}
extern "C" int WINAPI XAdTable_GetCountRow(HXCGUI hAdapter) {
    const auto* table = LookupTable(hAdapter);
    return table ? static_cast<int>(table->rows.size()) : 0;
}
extern "C" int WINAPI XAdTable_GetCountColumn(HXCGUI hAdapter) {
    const auto* table = LookupTable(hAdapter);
    return table ? static_cast<int>(table->columns.size()) : 0;
}
extern "C" BOOL WINAPI XAdTable_DeleteRowEx(HXCGUI hAdapter, int iRow, int nCount) {
    auto* table = LookupTable(hAdapter);
    if (!table || nCount < 1 || iRow < 0 || iRow >= static_cast<int>(table->rows.size())) return FALSE;
    const int end = static_cast<int>(static_cast<unsigned>(iRow) + static_cast<unsigned>(nCount));
    if (end < iRow) return FALSE;
    const int stop = (std::min)(end, static_cast<int>(table->rows.size()));
    table->rows.erase(table->rows.begin() + iRow, table->rows.begin() + stop);
    return TRUE;
}
extern "C" BOOL WINAPI XAdTable_DeleteRow(HXCGUI hAdapter, int iRow) {
    return XAdTable_DeleteRowEx(hAdapter, iRow, 1);
}
extern "C" void WINAPI XAdTable_DeleteRowAll(HXCGUI hAdapter) {
    if (auto* table = LookupTable(hAdapter)) table->rows.clear();
}
extern "C" void WINAPI XAdTable_DeleteColumnAll(HXCGUI hAdapter) {
    if (auto* table = LookupTable(hAdapter)) {
        table->rows.clear();
        table->columns.clear();
    }
}
extern "C" int WINAPI XAdTable_AddRowImage(HXCGUI hAdapter, HIMAGE hImage) {
    auto* table = LookupTable(hAdapter);
    return insert_image(table, table ? static_cast<int>(table->rows.size()) : 0, 0, hImage);
}
extern "C" int WINAPI XAdTable_AddRowImageEx(HXCGUI hAdapter, const wchar_t* pName, HIMAGE hImage) {
    auto* table = LookupTable(hAdapter);
    if (!table || !hImage) return -1;
    return insert_image(table, static_cast<int>(table->rows.size()), FindColumn(*table, pName), hImage);
}
extern "C" int WINAPI XAdTable_InsertRowImage(HXCGUI hAdapter, int iRow, HIMAGE hImage) {
    return insert_image(LookupTable(hAdapter), iRow, 0, hImage);
}
extern "C" int WINAPI XAdTable_InsertRowImageEx(HXCGUI hAdapter, int iRow, const wchar_t* pName, HIMAGE hImage) {
    auto* table = LookupTable(hAdapter);
    return insert_image(table, iRow, table ? FindColumn(*table, pName) : -1, hImage);
}
extern "C" BOOL WINAPI XAdTable_SetItemImage(HXCGUI hAdapter, int iRow, int iColumn, HIMAGE hImage) {
    return set_image(LookupTable(hAdapter), iRow, iColumn, hImage);
}
extern "C" BOOL WINAPI XAdTable_SetItemImageEx(HXCGUI hAdapter, int iRow, const wchar_t* pName, HIMAGE hImage) {
    auto* table = LookupTable(hAdapter);
    if (!hImage) return FALSE;
    return set_image(table, iRow, table ? FindColumn(*table, pName) : -1, hImage);
}
extern "C" HIMAGE WINAPI XAdTable_GetItemImage(HXCGUI hAdapter, int iRow, int iColumn) {
    auto* table = LookupTable(hAdapter);
    return CellImage(table ? FindCell(*table, iRow, iColumn) : nullptr);
}
extern "C" HIMAGE WINAPI XAdTable_GetItemImageEx(HXCGUI hAdapter, int iRow, const wchar_t* pName) {
    auto* table = LookupTable(hAdapter);
    return CellImage(table ? FindCell(*table, iRow, FindColumn(*table, pName)) : nullptr);
}
