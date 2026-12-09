// List-root exports. These operate only on list_head / list_item templates,
// matching the original type checks.
#include "temp_internal.h"

namespace {

using xcgui::rebuild::Template;
using xcgui::rebuild::as_node;
using xcgui::rebuild::as_template;
using xcgui::rebuild::registry;

Template* list_template(HTEMP handle) {
    Template* temp = as_template(handle);
    return temp != nullptr && temp->is_list() ? temp : nullptr;
}

}  // namespace

extern "C" BOOL WINAPI XTemp_List_InsertNode(HTEMP hTemp, int index, void* pNode) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        Template* temp = list_template(hTemp);
        xcgui::rebuild::Node* node = as_node(pNode);
        if (temp == nullptr || node == nullptr || index < 0 || node->attached()) {
            return FALSE;
        }
        const std::size_t position = static_cast<std::size_t>(index);
        if (position > temp->root_count()) {
            return FALSE;
        }
        return temp->insert_root(position, node) ? TRUE : FALSE;
    } catch (...) {
        return FALSE;
    }
}

extern "C" BOOL WINAPI XTemp_List_DeleteNode(HTEMP hTemp, int index) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        Template* temp = list_template(hTemp);
        if (temp == nullptr || index < 0) {
            return FALSE;
        }
        const std::size_t position = static_cast<std::size_t>(index);
        if (position >= temp->root_count()) {
            return FALSE;
        }
        temp->erase_root(position);
        return TRUE;
    } catch (...) {
        return FALSE;
    }
}

extern "C" int WINAPI XTemp_List_GetCount(HTEMP hTemp) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        const Template* temp = list_template(hTemp);
        return temp == nullptr ? 0 : static_cast<int>(temp->root_count());
    } catch (...) {
        return 0;
    }
}

extern "C" void* WINAPI XTemp_List_GetNode(HTEMP hTemp, int index) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        const Template* temp = list_template(hTemp);
        if (temp == nullptr || index < 0 || static_cast<std::size_t>(index) >= temp->root_count()) {
            return nullptr;
        }
        return temp->root_at(static_cast<std::size_t>(index));
    } catch (...) {
        return nullptr;
    }
}

extern "C" BOOL WINAPI XTemp_List_MoveColumn(HTEMP hTemp, int iColSrc, int iColDest) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        Template* temp = list_template(hTemp);
        if (temp == nullptr) {
            return FALSE;
        }
        const int count = static_cast<int>(temp->root_count());
        if (iColSrc < 0 || iColSrc >= count || iColDest < 0 || iColDest > count ||
            iColSrc == iColDest) {
            return FALSE;
        }
        temp->move_root(static_cast<std::size_t>(iColSrc), static_cast<std::size_t>(iColDest));
        return TRUE;
    } catch (...) {
        return FALSE;
    }
}
