// Internal handle/object model shared by the rebuilt exports.
//
// Semantics measured against the isolated original DLL:
//   * handles start at 1; 1000 slots is the initial allocation, not a limit;
//     the original 0x26510 grows the table while preserving existing handles;
//   * every slot starts empty, XC_GetHandleCount() reports the live slot count;
//   * out-of-range handles and empty slots make the type queries return -1
//     (0xFFFFFFFF == XC_ERROR) and the type predicates return FALSE;
//   * XAnima_Release does not release the slot: the handle stays resolvable and
//     the live count is unchanged.
#ifndef XCGUI_REBUILD_OBJECT_MODEL_H
#define XCGUI_REBUILD_OBJECT_MODEL_H

#include <cstddef>
#include <cstdint>

namespace xcgui {

// Initial allocation. Lookup/unregister bounds follow the current table size.
constexpr std::uint32_t kHandleFirst = 1;
constexpr std::size_t kInitialHandleSlots = 1000;
constexpr int kInvalidType = -1;

// HXCGUI is a struct pointer in the SDK; the runtime value is a small index.
// These two helpers are the only sanctioned conversions.
inline HXCGUI ToHandle(std::uint32_t index) {
    return reinterpret_cast<HXCGUI>(static_cast<std::uintptr_t>(index));
}
inline std::uint32_t FromHandle(HXCGUI handle) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(handle));
}
// Object types this build can currently create. The numeric values are the ones
// the original reports through XC_GetObjectType.
constexpr int kTypeAnimation = 131;
// Animation groups report 132 and own a list of sequences/groups (measured).
constexpr int kTypeAnimationGroup = 132;
// Animation *items* report 133 (measured).
constexpr int kTypeAnimationItem = 133;
// Objects that do not belong to an element/window/shape hierarchy report -1.
constexpr int kNoBaseType = -1;
// Fonts report both type and base type 84 (measured).
constexpr int kTypeFont = 84;
// Windows report type and base type 1; XC_IsHWINDOW() tests base_type == XC_WINDOW (1).
constexpr int kTypeWindow = 1;
// Draw canvases (HDRAW) report type 83 and no base type (measured).
constexpr int kTypeDraw = 83;
constexpr int kTypeAdapter = 102;
constexpr int kTypeAdapterTable = 103;
constexpr int kTypeAdapterMap = 106;
enum class Kind : std::uint32_t {
    none = 0,
    animation = 1,
    animation_group = 2,
    animation_item = 3,
    font = 4,
    window = 5,
    draw = 6,
    adapter_map = 7,
    adapter_table = 8,
    image_source = 9,
    image_frame = 10,
    adapter_listview = 11,
    element = 12,
    shape = 13,
};

// Common prefix of every object registered in the handle table. The three type
// fields are exactly what XObj_GetType / GetTypeBase / GetTypeEx expose, and the
// chain is what XC_IsHXCGUI scans (the original keeps it as an int array).
struct ObjectHeader {
    Kind kind;
    int type;                    // XObj_GetType / XC_GetObjectType
    int base_type;               // XObj_GetTypeBase
    int ext_type;                // XObj_GetTypeEx / XObj_SetTypeEx
    const int* type_chain;       // XC_IsHXCGUI search range, may be empty
    std::size_t type_chain_size;
};

// Registers an object, growing as needed. Returns 0 if storage cannot grow;
// on failure all existing slots and the live count remain unchanged.
std::uint32_t RegisterObject(ObjectHeader* object);
// Clears the slot. Returns false for unknown or already empty handles.
bool UnregisterObject(std::uint32_t handle);
// Resolves a handle to its header, or nullptr when invalid.
ObjectHeader* LookupObject(std::uint32_t handle);
// Live object count reported by XC_GetHandleCount.
std::uint32_t LiveObjectCount();
// True when `type` appears in the object's chain.
bool HasTypeInChain(const ObjectHeader* object, int type);
// Calls `visit` for every live object; stops early when it returns false.
void ForEachObject(bool (*visit)(ObjectHeader* object, void* context), void* context);

} // namespace xcgui

#endif // XCGUI_REBUILD_OBJECT_MODEL_H

