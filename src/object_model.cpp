// Independent implementation of the XCGUI handle table and its type queries.
//
// Evidence (local decompiled artifacts):
//   XObj_GetType / XC_GetObjectType  0x180018f20  slot[handle]->type      @ +8
//   XObj_GetTypeBase                 0x180022ad0  slot[handle]->base_type @ +12
//   XObj_GetTypeEx                   0x180022b10  slot[handle]->ext_type  @ +16
//   XObj_SetTypeEx                   0x180022b50  writes +16; the SDK declares void
//   XC_IsHELE                        0x180018950  base_type == 21 (XC_ELE)
//   XC_IsHWINDOW                     0x180018990  base_type == 1  (XC_WINDOW)
//   XC_IsShape                       0x1800189d0  base_type == 61 (XC_SHAPE)
//   XC_IsHXCGUI                      0x180018a10  linear search over an int array at +32/+40
//   XC_GetHandleCount                0x180019400  live object counter
// Handle bounds, the -1 sentinel, the empty-slot results and the
// "Release keeps the slot" behaviour were also measured against the isolated
// original DLL.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"

#include "object_model.h"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <mutex>
#include <new>
#include <vector>

namespace xcgui {
namespace {
std::vector<ObjectHeader*> g_slots(kInitialHandleSlots, nullptr);
std::uint32_t g_live_count = 0;
// The animation scheduler resolves and unregisters objects from its own thread,
// so the handle table, including growth and bounds checks, is guarded. Object
// owners synchronize the lifetime of pointers returned by LookupObject; the
// table mutex alone does not keep an object alive after lookup returns.
std::mutex g_registry_mutex;
} // namespace

std::uint32_t RegisterObject(ObjectHeader* object) {
    if (object == nullptr) {
        return 0;
    }
    const std::lock_guard<std::mutex> guard(g_registry_mutex);
    for (std::size_t index = 0; index < g_slots.size(); ++index) {
        if (g_slots[index] == nullptr) {
            g_slots[index] = object;
            ++g_live_count;
            return static_cast<std::uint32_t>(index) + kHandleFirst;
        }
    }
    const std::size_t index = g_slots.size();
    const std::size_t max_slots = (std::numeric_limits<std::uint32_t>::max)();
    if (index == max_slots) { return 0; }
    // Pointer-vector growth leaves registered object addresses unchanged. A
    // failed allocation has vector's strong guarantee and publishes nothing.
    const std::size_t increment = (std::min)(index, max_slots - index);
    try {
        g_slots.resize(index + increment, nullptr);
    } catch (const std::bad_alloc&) {
        return 0;
    }
    g_slots[index] = object;
    ++g_live_count;
    return static_cast<std::uint32_t>(index) + kHandleFirst;
}

bool UnregisterObject(std::uint32_t handle) {
    const std::lock_guard<std::mutex> guard(g_registry_mutex);
    if (handle < kHandleFirst || static_cast<std::size_t>(handle - kHandleFirst) >= g_slots.size()) {
        return false;
    }
    ObjectHeader*& slot = g_slots[handle - kHandleFirst];
    if (slot == nullptr) {
        return false;
    }
    slot = nullptr;
    --g_live_count;
    return true;
}

ObjectHeader* LookupObject(std::uint32_t handle) {
    const std::lock_guard<std::mutex> guard(g_registry_mutex);
    if (handle < kHandleFirst || static_cast<std::size_t>(handle - kHandleFirst) >= g_slots.size()) {
        return nullptr;
    }
    return g_slots[handle - kHandleFirst];
}

std::uint32_t LiveObjectCount() {
    const std::lock_guard<std::mutex> guard(g_registry_mutex);
    return g_live_count;
}

bool HasTypeInChain(const ObjectHeader* object, int type) {
    if (object == nullptr || object->type_chain == nullptr) {
        return false;
    }
    for (std::size_t index = 0; index < object->type_chain_size; ++index) {
        if (object->type_chain[index] == type) {
            return true;
        }
    }
    return false;
}
void ForEachObject(bool (*visit)(ObjectHeader* object, void* context), void* context) {
    const std::lock_guard<std::mutex> guard(g_registry_mutex);
    for (std::size_t index = 0; index < g_slots.size(); ++index) {
        if (g_slots[index] != nullptr && !visit(g_slots[index], context)) {
            return;
        }
    }
}

} // namespace xcgui


extern "C" XC_OBJECT_TYPE WINAPI XObj_GetType(HXCGUI hXCGUI) {
    const xcgui::ObjectHeader* object = xcgui::LookupObject(xcgui::FromHandle(hXCGUI));
    return static_cast<XC_OBJECT_TYPE>(object ? object->type : xcgui::kInvalidType);
}

// The original exports this single body under both names.
extern "C" XC_OBJECT_TYPE WINAPI XC_GetObjectType(HXCGUI hXCGUI) {
    const xcgui::ObjectHeader* object = xcgui::LookupObject(xcgui::FromHandle(hXCGUI));
    return static_cast<XC_OBJECT_TYPE>(object ? object->type : xcgui::kInvalidType);
}

extern "C" XC_OBJECT_TYPE WINAPI XObj_GetTypeBase(HXCGUI hXCGUI) {
    const xcgui::ObjectHeader* object = xcgui::LookupObject(xcgui::FromHandle(hXCGUI));
    return static_cast<XC_OBJECT_TYPE>(object ? object->base_type : xcgui::kInvalidType);
}

extern "C" XC_OBJECT_TYPE_EX WINAPI XObj_GetTypeEx(HXCGUI hXCGUI) {
    const xcgui::ObjectHeader* object = xcgui::LookupObject(xcgui::FromHandle(hXCGUI));
    return static_cast<XC_OBJECT_TYPE_EX>(object ? object->ext_type : xcgui::kInvalidType);
}

extern "C" void WINAPI XObj_SetTypeEx(HXCGUI hXCGUI, XC_OBJECT_TYPE_EX nType) {
    xcgui::ObjectHeader* object = xcgui::LookupObject(xcgui::FromHandle(hXCGUI));
    if (object) {
        object->ext_type = static_cast<int>(nType);
    }
}

extern "C" BOOL WINAPI XC_IsHELE(HXCGUI hEle) {
    const xcgui::ObjectHeader* object = xcgui::LookupObject(xcgui::FromHandle(hEle));
    return (object && object->base_type == static_cast<int>(XC_ELE)) ? TRUE : FALSE;
}

extern "C" BOOL WINAPI XC_IsHWINDOW(HXCGUI hWindow) {
    const xcgui::ObjectHeader* object = xcgui::LookupObject(xcgui::FromHandle(hWindow));
    return (object && object->base_type == static_cast<int>(XC_WINDOW)) ? TRUE : FALSE;
}

extern "C" BOOL WINAPI XC_IsShape(HXCGUI hShape) {
    const xcgui::ObjectHeader* object = xcgui::LookupObject(xcgui::FromHandle(hShape));
    return (object && object->base_type == static_cast<int>(XC_SHAPE)) ? TRUE : FALSE;
}

extern "C" BOOL WINAPI XC_IsHXCGUI(HXCGUI hXCGUI, XC_OBJECT_TYPE nType) {
    const xcgui::ObjectHeader* object = xcgui::LookupObject(xcgui::FromHandle(hXCGUI));
    return xcgui::HasTypeInChain(object, static_cast<int>(nType)) ? TRUE : FALSE;
}

extern "C" int WINAPI XC_GetHandleCount() {
    return static_cast<int>(xcgui::LiveObjectCount());
}
