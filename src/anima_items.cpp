// Independent implementation of the XCGUI animation-item exports.
//
// Evidence (local decompiled artifacts, all under decompiled/0001):
//   XAnima_Alpha             0x180016850  -> shared 0x1800168d0
//   XAnima_AlphaEx           0x180016890  -> shared 0x1800168d0
//   XAnima_Color             0x180016a00  -> shared 0x180016a80
//   XAnima_Delay             0x180016d90
//   XAnima_DelayEx           0x180016ea0
//   XAnima_Show              0x180016fc0
//   XAnima_DestroyObjectUI   0x1800170e0
//   XAnima_Rotate            0x1800163d0
//
// Every creator follows the same measured shape: the sequence handle must resolve to
// an object whose type is 131, otherwise the original reports a debug error; on
// success it allocates an item, appends it to the sequence's item vector
// (sequence +120 .. +136), registers a handle and returns it.
//
// Measured against the isolated original DLL (sequence already at handle 1):
//   Alpha(...)    -> handle 3, live count 3, type 133, base type -1
//   the remaining seven creators -> handles 4..10, live count 10, all type 133
//   every handle distinct and strictly ascending.
//
// The original's invalid-sequence branch funnels through XC_DebugPrintf, which
// terminates the process in a non-interactive host (measured), so that path is
// implemented as a safe zero return and is excluded from the oracle comparison.
//
// The per-kind payload (duration, alpha pair, colour, angle, show flag, ...) is
// stored in the item, but the SDK exposes no getter for it yet, so only the created
// structure - handle, live count, object type - is compared against the original.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"

#include "anima_internal.h"

#include <cstdint>
#include <new>

namespace {

// Class discriminator measured at +64 in the original item objects. The three
// configuration exports accept exactly one of these values.
int subtype_of(xcgui::ItemKind kind) {
    switch (kind) {
    case xcgui::ItemKind::move:
    case xcgui::ItemKind::move_pair:
        return xcgui::kSubtypeMove;
    case xcgui::ItemKind::rotate:
    case xcgui::ItemKind::rotate_pair:
        return xcgui::kSubtypeRotate;
    case xcgui::ItemKind::scale:
    case xcgui::ItemKind::scale_size:
        return xcgui::kSubtypeScale;
    default:
        return xcgui::kSubtypeNone;
    }
}

xcgui::AnimationItem* make_item(HXCGUI hSequence, xcgui::ItemKind kind, UINT duration) {
    if (xcgui::AsSequence(hSequence) == nullptr) {
        return nullptr;
    }
    xcgui::AnimationItem* item = new (std::nothrow) xcgui::AnimationItem{};
    if (item == nullptr) {
        return nullptr;
    }
    item->header.kind = xcgui::Kind::animation_item;
    item->header.type = xcgui::kTypeAnimationItem;
    item->header.base_type = xcgui::kNoBaseType;
    item->header.ext_type = 0;
    item->header.type_chain = nullptr;
    item->header.type_chain_size = 0;
    item->handle = 0;
    item->item_kind = kind;
    item->subtype = subtype_of(kind);
    item->duration = duration;
    item->first = 0.0f;
    item->second = 0.0f;
    item->from_alpha = 0;
    item->to_alpha = 0;
    item->color = 0;
    item->show = FALSE;
    item->loop_count = 1;
    item->ease_flag = 0;
    item->go_back = FALSE;
    item->payload_a = 0;
    item->payload_b = 0;
    item->callback = nullptr;
    item->user_data = 0;
    item->auto_destroy = FALSE;
    item->complete_release = FALSE;
    item->released = FALSE;
    item->move_flags = 0;
    item->center_x = 0.0f;
    item->center_y = 0.0f;
    item->center_offset = FALSE;
    item->scale_position = static_cast<int>(position_flag_left);
    return item;
}

// Appends the item to the sequence and registers its handle.
HXCGUI publish(HXCGUI hSequence, xcgui::AnimationItem* item) {
    xcgui::AnimationSequence* sequence = xcgui::AsSequence(hSequence);
    if (sequence == nullptr) {
        delete item;
        return 0;
    }
    if (sequence->item_count == sequence->item_capacity) {
        const std::size_t grown = sequence->item_capacity ? sequence->item_capacity * 2 : 4;
        xcgui::AnimationItem** resized = new (std::nothrow) xcgui::AnimationItem*[grown];
        if (resized == nullptr) {
            delete item;
            return 0;
        }
        for (std::size_t index = 0; index < sequence->item_count; ++index) {
            resized[index] = sequence->items[index];
        }
        delete[] sequence->items;
        sequence->items = resized;
        sequence->item_capacity = grown;
    }
    sequence->items[sequence->item_count++] = item;
    const std::uint32_t handle = xcgui::RegisterObject(&item->header);
    if (handle == 0) {
        --sequence->item_count;
        delete item;
        return 0;
    }
    item->handle = xcgui::ToHandle(handle);
    return item->handle;
}

} // namespace

extern "C" HXCGUI WINAPI XAnima_Alpha(HXCGUI hSequence, UINT duration, BYTE alpha, int nLoopCount,
                                      int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::alpha, duration);
    if (item == nullptr) {
        return 0;
    }
    item->to_alpha = alpha;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_AlphaEx(HXCGUI hSequence, UINT duration, BYTE from_alpha, BYTE to_alpha,
                                        int nLoopCount, int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::alpha_pair, duration);
    if (item == nullptr) {
        return 0;
    }
    item->from_alpha = from_alpha;
    item->to_alpha = to_alpha;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_Color(HXCGUI hSequence, UINT duration, COLORREF color, int nLoopCount,
                                      int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::color, duration);
    if (item == nullptr) {
        return 0;
    }
    item->color = color;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_Delay(HXCGUI hSequence, float duration) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::delay, 0);
    if (item == nullptr) {
        return 0;
    }
    item->first = duration;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_DelayEx(HXCGUI hSequence, float duration, int nLoopCount, int ease_flag,
                                        BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::delay_ex, 0);
    if (item == nullptr) {
        return 0;
    }
    item->first = duration;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_Show(HXCGUI hSequence, float duration, BOOL bShow) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::show, 0);
    if (item == nullptr) {
        return 0;
    }
    item->first = duration;
    item->show = bShow;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_DestroyObjectUI(HXCGUI hSequence, float duration) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::destroy_object_ui, 0);
    if (item == nullptr) {
        return 0;
    }
    item->first = duration;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_Rotate(HXCGUI hSequence, UINT duration, float angle, int nLoopCount,
                                       int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::rotate, duration);
    if (item == nullptr) {
        return 0;
    }
    item->first = angle;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}
// --- remaining item creators -------------------------------------------------

extern "C" HXCGUI WINAPI XAnima_Move(HXCGUI hSequence, UINT duration, float x, float y, int nLoopCount,
                                     int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::move, duration);
    if (item == nullptr) {
        return 0;
    }
    item->first = x;
    item->second = y;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_MoveEx(HXCGUI hSequence, UINT duration, float from_x, float from_y,
                                       float to_x, float to_y, int nLoopCount, int ease_flag,
                                       BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::move_pair, duration);
    if (item == nullptr) {
        return 0;
    }
    // Only two float slots exist per item; the pair keeps the destination and the
    // origin is recorded in the generic payload slots.
    item->first = to_x;
    item->second = to_y;
    union { float f; int i; } lo{}, hi{};
    lo.f = from_x;
    hi.f = from_y;
    item->payload_a = lo.i;
    item->payload_b = hi.i;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_Scale(HXCGUI hSequence, UINT duration, float scaleX, float scaleY,
                                      int nLoopCount, int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::scale, duration);
    if (item == nullptr) {
        return 0;
    }
    item->first = scaleX;
    item->second = scaleY;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_ScaleSize(HXCGUI hSequence, UINT duration, float width, float height,
                                          int nLoopCount, int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::scale_size, duration);
    if (item == nullptr) {
        return 0;
    }
    item->first = width;
    item->second = height;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_RotateEx(HXCGUI hSequence, UINT duration, float from, float to,
                                         int nLoopCount, int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::rotate_pair, duration);
    if (item == nullptr) {
        return 0;
    }
    item->first = from;
    item->second = to;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_ColorEx(HXCGUI hSequence, UINT duration, COLORREF from, COLORREF to,
                                        int nLoopCount, int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::color_pair, duration);
    if (item == nullptr) {
        return 0;
    }
    item->color = to;
    item->payload_a = static_cast<int>(from);
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_LayoutWidth(HXCGUI hSequence, UINT duration, layout_size_ nType,
                                            float width, int nLoopCount, int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::layout_width, duration);
    if (item == nullptr) {
        return 0;
    }
    item->payload_a = static_cast<int>(nType);
    item->first = width;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_LayoutHeight(HXCGUI hSequence, UINT duration, layout_size_ nType,
                                             float height, int nLoopCount, int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::layout_height, duration);
    if (item == nullptr) {
        return 0;
    }
    item->payload_a = static_cast<int>(nType);
    item->first = height;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}

extern "C" HXCGUI WINAPI XAnima_LayoutSize(HXCGUI hSequence, UINT duration, layout_size_ nWidthType,
                                           float width, layout_size_ nHeightType, float height,
                                           int nLoopCount, int ease_flag, BOOL bGoBack) {
    xcgui::AnimationItem* item = make_item(hSequence, xcgui::ItemKind::layout_size, duration);
    if (item == nullptr) {
        return 0;
    }
    item->payload_a = static_cast<int>(nWidthType);
    item->payload_b = static_cast<int>(nHeightType);
    item->first = width;
    item->second = height;
    item->loop_count = nLoopCount;
    item->ease_flag = ease_flag;
    item->go_back = bGoBack;
    return publish(hSequence, item);
}
