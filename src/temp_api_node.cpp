// Node-level exports: factory, tree attachment, lookup, clone and attributes.
#include "temp_internal.h"

namespace {

using xcgui::rebuild::Node;
using xcgui::rebuild::Template;
using xcgui::rebuild::as_node;
using xcgui::rebuild::as_template;
using xcgui::rebuild::registry;

bool is_valid_text(const wchar_t* text) {
    return text != nullptr;
}

}  // namespace

extern "C" void* WINAPI XTemp_CreateNode(XC_OBJECT_TYPE nType) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        return new Node(static_cast<int>(nType));
    } catch (...) {
        return nullptr;
    }
}

extern "C" BOOL WINAPI XTemp_AddNodeRoot(HTEMP hTemp, void* pNode) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        Template* temp = as_template(hTemp);
        Node* node = as_node(pNode);
        if (temp == nullptr || node == nullptr || node->attached()) {
            return FALSE;
        }
        if (!temp->can_add_root()) {
            return FALSE;
        }
        temp->adopt_root(node);
        return TRUE;
    } catch (...) {
        return FALSE;
    }
}

extern "C" BOOL WINAPI XTemp_AddNode(void* pParentNode, void* pNode) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        Node* parent = as_node(pParentNode);
        Node* child = as_node(pNode);
        if (parent == nullptr || child == nullptr || parent == child) {
            return FALSE;
        }
        if (child->attached()) {
            return FALSE;
        }
        // Reject cycles: a node cannot be attached below its own descendant.
        if (child->contains(parent)) {
            return FALSE;
        }
        parent->adopt_child(child);
        return TRUE;
    } catch (...) {
        return FALSE;
    }
}

extern "C" void* WINAPI XTemp_GetNode(void* pNode, int itemID) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        Node* node = as_node(pNode);
        if (node == nullptr) {
            return nullptr;
        }
        return node->find_by_item_id(itemID);
    } catch (...) {
        return nullptr;
    }
}

extern "C" void* WINAPI XTemp_CloneNode(void* pNode) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        const Node* node = as_node(pNode);
        if (node == nullptr) {
            return nullptr;
        }
        return node->clone().release();
    } catch (...) {
        return nullptr;
    }
}

extern "C" BOOL WINAPI XTemp_SetNodeAttribute(void* pNode, const wchar_t* pName, const wchar_t* pAttr) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        Node* node = as_node(pNode);
        if (node == nullptr || !is_valid_text(pName) || !is_valid_text(pAttr)) {
            return FALSE;
        }
        node->set_attribute(pName, pAttr);
        return TRUE;
    } catch (...) {
        return FALSE;
    }
}

extern "C" BOOL WINAPI XTemp_SetNodeAttributeEx(void* pNode, int itemID, const wchar_t* pName, const wchar_t* pAttr) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        Node* node = as_node(pNode);
        if (node == nullptr || !is_valid_text(pName) || !is_valid_text(pAttr)) {
            return FALSE;
        }
        Node* target = node->find_by_item_id(itemID);
        if (target == nullptr) {
            return FALSE;
        }
        target->set_attribute(pName, pAttr);
        return TRUE;
    } catch (...) {
        return FALSE;
    }
}
