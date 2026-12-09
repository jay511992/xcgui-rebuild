#define XCGUI_REBUILD_IMPLEMENTATION
#include "adapter_model.h"
#include <type_traits>
#include <utility>

namespace xcgui::adapters {
static_assert(std::is_standard_layout_v<AdapterObject>);
static_assert(offsetof(AdapterObject, header) == 0);

ImageCell::ImageCell(ImageCell&& other) noexcept : image(std::exchange(other.image, nullptr)) {}
ImageCell& ImageCell::operator=(ImageCell&& other) noexcept {
    if (this != &other) {
        Set(nullptr);
        image = std::exchange(other.image, nullptr);
    }
    return *this;
}
ImageCell::~ImageCell() { Set(nullptr); }
void ImageCell::Set(HIMAGE value) {
    if (value == image) return;
    // The original ImgFrame_Attach/destructor checks the frame base type.
    // A caller may have explicitly destroyed the frame while a cell held it.
    if (value && XObj_GetTypeBase(value) != XC_IMAGE_FRAME) value = nullptr;
    if (value) XImage_AddRef(value);
    const auto old = std::exchange(image, value);
    if (old && XObj_GetTypeBase(old) == XC_IMAGE_FRAME) XImage_Release(old);
}

AdapterObject* LookupAdapter(HXCGUI handle) {
    auto* header = LookupObject(FromHandle(handle));
    if (!header || (header->kind != Kind::adapter_map && header->kind != Kind::adapter_table && header->kind != Kind::adapter_listview)) return nullptr;
    return reinterpret_cast<AdapterObject*>(header);
}
MapObject* LookupMap(HXCGUI handle) {
    auto* adapter = LookupAdapter(handle);
    return adapter && adapter->header.kind == Kind::adapter_map ? static_cast<MapObject*>(adapter) : nullptr;
}
TableObject* LookupTable(HXCGUI handle) {
    auto* adapter = LookupAdapter(handle);
    return adapter && adapter->header.kind == Kind::adapter_table ? static_cast<TableObject*>(adapter) : nullptr;
}
ListViewObject* LookupListView(HXCGUI handle) {
    auto* adapter = LookupAdapter(handle);
    return adapter && adapter->header.kind == Kind::adapter_listview ? static_cast<ListViewObject*>(adapter) : nullptr;
}
HXCGUI RegisterAdapter(AdapterObject* adapter) {
    adapter->handle = RegisterObject(&adapter->header);
    return ToHandle(adapter->handle);
}
void DestroyAdapter(AdapterObject* adapter) {
    if (adapter && UnregisterObject(adapter->handle)) adapter->dispose(adapter);
}
int FindColumn(const TableObject& table, const wchar_t* name) {
    if (!name) return -1;
    for (std::size_t i = 0; i < table.columns.size(); ++i) {
        if (table.columns[i] == name) return static_cast<int>(i);
    }
    return -1;
}
Cell* FindCell(TableObject& table, int row, int column) {
    if (row < 0 || row >= static_cast<int>(table.rows.size()) ||
        column < 0 || column >= static_cast<int>(table.columns.size())) return nullptr;
    return table.rows[row][column].get();
}
const wchar_t* CellText(const Cell* cell) {
    const auto* text = cell ? std::get_if<std::wstring>(cell) : nullptr;
    return text ? text->c_str() : L"";
}
adapter_date_type_ CellType(const Cell* cell) {
    return cell ? static_cast<adapter_date_type_>(cell->index()) : adapter_date_type_error;
}
HIMAGE CellImage(const Cell* cell) {
    const auto* image = cell ? std::get_if<ImageCell>(cell) : nullptr;
    return image ? image->image : nullptr;
}
} // namespace xcgui::adapters

using namespace xcgui::adapters;
extern "C" int WINAPI XAd_AddRef(HXCGUI hAdapter) {
    auto* adapter = LookupAdapter(hAdapter);
    if (!adapter) return 0;
    adapter->references = static_cast<int>(static_cast<unsigned>(adapter->references) + 1u);
    return adapter->references;
}
extern "C" int WINAPI XAd_Release(HXCGUI hAdapter) {
    auto* adapter = LookupAdapter(hAdapter);
    if (!adapter) return 0;
    adapter->references = static_cast<int>(static_cast<unsigned>(adapter->references) - 1u);
    if (adapter->auto_destroy && adapter->references <= 0) {
        DestroyAdapter(adapter);
        return 0;
    }
    return adapter->references;
}
extern "C" int WINAPI XAd_GetRefCount(HXCGUI hAdapter) {
    const auto* adapter = LookupAdapter(hAdapter);
    return adapter ? adapter->references : 0;
}
extern "C" void WINAPI XAd_Destroy(HXCGUI hAdapter) {
    DestroyAdapter(LookupAdapter(hAdapter));
}
extern "C" void WINAPI XAd_EnableAutoDestroy(HXCGUI hAdapter, BOOL bEnable) {
    if (auto* adapter = LookupAdapter(hAdapter)) adapter->auto_destroy = bEnable;
}
