#define XCGUI_REBUILD_IMPLEMENTATION
#include "adapter_model.h"

using namespace xcgui::adapters;
namespace {
constexpr int map_chain[] = {xcgui::kTypeAdapter, xcgui::kTypeAdapterMap};
void dispose_map(AdapterObject* object) { delete static_cast<MapObject*>(object); }
}
extern "C" HXCGUI WINAPI XAdMap_Create() {
    auto map = std::make_unique<MapObject>();
    map->header = {xcgui::Kind::adapter_map, xcgui::kTypeAdapterMap, xcgui::kTypeAdapter, 0, map_chain, 2};
    map->dispose = dispose_map;
    const auto handle = RegisterAdapter(map.get());
    if (handle) map.release();
    return handle;
}
extern "C" BOOL WINAPI XAdMap_AddItemText(HXCGUI hAdapter, const wchar_t* pName, const wchar_t* pValue) {
    auto* map = LookupMap(hAdapter);
    if (!map || !pName) return FALSE;
    auto found = map->values.find(pName);
    if (found != map->values.end()) {
        auto* text = std::get_if<std::wstring>(found->second.get());
        if (!text) return FALSE;
        *text = pValue ? pValue : L"";
    } else {
        map->values.emplace(pName, std::make_unique<Cell>(std::wstring(pValue ? pValue : L"")));
    }
    return TRUE;
}
extern "C" BOOL WINAPI XAdMap_SetItemText(HXCGUI hAdapter, const wchar_t* pName, const wchar_t* pValue) {
    auto* map = LookupMap(hAdapter);
    if (!map || !pName) return FALSE;
    auto found = map->values.find(pName);
    if (found == map->values.end()) return FALSE;
    auto* text = std::get_if<std::wstring>(found->second.get());
    if (!text) return TRUE;
    *text = pValue ? pValue : L"";
    return TRUE;
}
extern "C" const wchar_t* WINAPI XAdMap_GetItemText(HXCGUI hAdapter, const wchar_t* pName) {
    auto* map = LookupMap(hAdapter);
    if (!map || !pName) return L"";
    const auto found = map->values.find(pName);
    return found == map->values.end() ? L"" : CellText(found->second.get());
}
extern "C" BOOL WINAPI XAdMap_DeleteItem(HXCGUI hAdapter, const wchar_t* pName) {
    auto* map = LookupMap(hAdapter);
    if (!map || !pName) return FALSE;
    const auto found = map->values.find(pName);
    if (found == map->values.end()) return FALSE;
    // 0x180059D40 erases the node without releasing its image. Free our cell
    // storage normally, while preserving that observable reference count.
    if (auto* image = std::get_if<ImageCell>(found->second.get())) image->LeaveReference();
    map->values.erase(found);
    return TRUE;
}
extern "C" int WINAPI XAdMap_GetCount(HXCGUI hAdapter) {
    const auto* map = LookupMap(hAdapter);
    return map ? static_cast<int>(map->values.size()) : 0;
}
extern "C" BOOL WINAPI XAdMap_AddItemImage(HXCGUI hAdapter, const wchar_t* pName, HIMAGE hImage) {
    auto* map = LookupMap(hAdapter);
    if (!map || !pName) return FALSE;
    try {
        auto found = map->values.find(pName);
        if (found != map->values.end()) {
            auto* image = std::get_if<ImageCell>(found->second.get());
            if (!image) return FALSE;
            image->Set(hImage);
        } else {
            auto cell = std::make_unique<Cell>(std::in_place_type<ImageCell>);
            const auto inserted = map->values.emplace(pName, std::move(cell));
            std::get<ImageCell>(*inserted.first->second).Set(hImage);
        }
        return TRUE;
    } catch (const std::bad_alloc&) { return FALSE; }
}
extern "C" HIMAGE WINAPI XAdMap_GetItemImage(HXCGUI hAdapter, const wchar_t* pName) {
    auto* map = LookupMap(hAdapter);
    if (!map || !pName) return nullptr;
    const auto found = map->values.find(pName);
    return found == map->values.end() ? nullptr : CellImage(found->second.get());
}
extern "C" BOOL WINAPI XAdMap_SetItemImage(HXCGUI hAdapter, const wchar_t* pName, HIMAGE hImage) {
    auto* map = LookupMap(hAdapter);
    if (!map || !pName) return FALSE;
    try {
        const auto found = map->values.find(pName);
        if (found == map->values.end()) return FALSE;
        if (auto* image = std::get_if<ImageCell>(found->second.get())) image->Set(hImage);
        // Original Set reports an existing key even if its typed setter declines.
        return TRUE;
    } catch (const std::bad_alloc&) { return FALSE; }
}
