// Template-level exports: create, destroy, clone and type query.
#include "temp_internal.h"

namespace {

using xcgui::rebuild::Template;
using xcgui::rebuild::as_template;
using xcgui::rebuild::is_valid_template_type;
using xcgui::rebuild::registry;

}  // namespace

extern "C" HTEMP WINAPI XTemp_Create(listItemTemp_type_ nType) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        const int type = static_cast<int>(nType);
        if (!is_valid_template_type(type)) {
            return nullptr;
        }
        return new Template(type);
    } catch (...) {
        return nullptr;
    }
}

extern "C" BOOL WINAPI XTemp_Destroy(HTEMP hTemp) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        Template* temp = as_template(hTemp);
        if (temp == nullptr) {
            return FALSE;
        }
        registry().templates.erase(temp);
        delete temp;
        return TRUE;
    } catch (...) {
        return FALSE;
    }
}

extern "C" HTEMP WINAPI XTemp_Clone(HTEMP hTemp) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        const Template* temp = as_template(hTemp);
        if (temp == nullptr) {
            return nullptr;
        }
        return temp->clone().release();
    } catch (...) {
        return nullptr;
    }
}

extern "C" listItemTemp_type_ WINAPI XTemp_GetType(HTEMP hTemp) {
    try {
        std::lock_guard<std::mutex> lock(registry().mutex);
        const Template* temp = as_template(hTemp);
        // A null/invalid handle is a safe extension: return the non-type 0
        // instead of dereferencing arbitrary memory as the original did.
        return temp == nullptr ? static_cast<listItemTemp_type_>(0)
                               : static_cast<listItemTemp_type_>(temp->type());
    } catch (...) {
        return static_cast<listItemTemp_type_>(0);
    }
}
