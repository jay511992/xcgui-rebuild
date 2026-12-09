// Shared internal layout for the rebuilt animation objects.
//
// XAnima_Create allocates an AnimationSequence; the item creators in anima_items.cpp
// append to the same object, and anima_engine.cpp drives the real clock scheduler,
// so all three translation units must agree on one layout.
#ifndef XCGUI_REBUILD_ANIMA_INTERNAL_H
#define XCGUI_REBUILD_ANIMA_INTERNAL_H

#include "xcgui_rebuild.h"

#include "object_model.h"

#include <cstddef>

namespace xcgui {

// Item kinds. Internal to this build; the original distinguishes them by vftable,
// which is not part of the public ABI.
enum class ItemKind : int {
    alpha = 1,
    alpha_pair = 2,
    color = 3,
    delay = 4,
    delay_ex = 5,
    show = 6,
    destroy_object_ui = 7,
    rotate = 8,
    move = 9,
    move_pair = 10,
    scale = 11,
    scale_size = 12,
    rotate_pair = 13,
    color_pair = 14,
    layout_width = 15,
    layout_height = 16,
    layout_size = 17,
};

// Move, rotate and scale setters each require the matching item subtype.
constexpr int kSubtypeNone = 0;
constexpr int kSubtypeMove = 1;
constexpr int kSubtypeRotate = 2;
constexpr int kSubtypeScale = 3;

struct AnimationItem {
    ObjectHeader header;
    HXCGUI handle;               // handle this item is registered under
    ItemKind item_kind;
    int subtype;                 // kSubtype* discriminator used by the setters
    UINT duration;
    float first;
    float second;
    BYTE from_alpha;
    BYTE to_alpha;
    COLORREF color;
    BOOL show;
    int loop_count;
    int ease_flag;
    BOOL go_back;
    // Extra slots for the paired/layout kinds; generic because the SDK exposes no
    // getter, so their values are not part of any observable contract.
    int payload_a;
    int payload_b;
    funAnimationItem callback;
    vint user_data;
    BOOL auto_destroy;
    BOOL complete_release;
    BOOL released;               // handle was withdrawn after completion
    int move_flags;              // animation_move_ bits for move items
    float center_x;
    float center_y;
    BOOL center_offset;
    int scale_position;          // position_flag_ for scale items
};

// Created by XAnima_Create (type 131) and filled by the item creators.
struct AnimationSequence {
    ObjectHeader header;
    HXCGUI handle;
    HXCGUI object_ui;
    int loop_count;
    vint user_data;
    BOOL auto_destroy;
    BOOL ended;
    AnimationItem** items;
    std::size_t item_count;
    std::size_t item_capacity;
    // Scheduler state. XAnima_Start clears stop_flag; Stop and Run update it.
    funAnimation callback;
    HXCGUI redraw_ui;
    int stop_flag;
    BOOL running;
    BOOL paused;
    BOOL started;
    int current_item;
    int current_loop;
    double item_elapsed_ms;
    double last_tick_ms;
};

// Created by XAnimaGroup_Create (type 132): an ordered list of sequences/groups.
struct AnimationGroup {
    ObjectHeader header;
    HXCGUI handle;
    int loop_count;
    HXCGUI* members;
    std::size_t member_count;
    std::size_t member_capacity;
    funAnimation callback;
    int stop_flag;
    BOOL running;
    BOOL paused;
    BOOL started;
    BOOL ended;
    std::size_t current_member;
    int current_loop;
    double last_tick_ms;
};

// Resolves a handle to a sequence, or nullptr when it is not a type-131 object.
inline AnimationSequence* AsSequence(HXCGUI handle) {
    ObjectHeader* header = LookupObject(FromHandle(handle));
    if (header == nullptr || header->type != kTypeAnimation) {
        return nullptr;
    }
    return reinterpret_cast<AnimationSequence*>(header);
}

// Resolves a handle to a group, or nullptr when it is not a type-132 object.
inline AnimationGroup* AsGroup(HXCGUI handle) {
    ObjectHeader* header = LookupObject(FromHandle(handle));
    if (header == nullptr || header->type != kTypeAnimationGroup) {
        return nullptr;
    }
    return reinterpret_cast<AnimationGroup*>(header);
}

// Resolves a handle to an animation item, or nullptr when it is not type 133.
inline AnimationItem* AsItem(HXCGUI handle) {
    ObjectHeader* header = LookupObject(FromHandle(handle));
    if (header == nullptr || header->type != kTypeAnimationItem) {
        return nullptr;
    }
    return reinterpret_cast<AnimationItem*>(header);
}

// Resolves a type-133 item and checks that its subtype matches the setter.
inline AnimationItem* AsItemOfSubtype(HXCGUI handle, int subtype) {
    AnimationItem* item = AsItem(handle);
    if (item == nullptr || item->subtype != subtype) {
        return nullptr;
    }
    return item;
}

// --- animation engine (anima_engine.cpp) --------------------------------------
// Every entry point is thread safe: the scheduler owns a real clock thread and
// the exports may be called from the caller's thread at any time.
HXCGUI CreateAnimationGroup(int loop_count);
void AddAnimationGroupMember(HXCGUI group, HXCGUI animation);
void RunAnimationObject(HXCGUI animation, HXCGUI redraw_ui);
void StartAnimationObject(HXCGUI animation);
void StopAnimationObject(HXCGUI animation);
void PauseAnimationObject(HXCGUI animation);
int ReleaseAnimationsForObject(HXCGUI object_ui, BOOL end);
void SetAnimationObjectCallback(HXCGUI animation, funAnimation callback);
void ReleaseAnimationObject(HXCGUI animation, BOOL end);

vint GetAnimationItemUserData(HXCGUI item);
void SetAnimationItemUserData(HXCGUI item, vint value);
void SetAnimationItemAutoDestroy(HXCGUI item, BOOL enable);
void SetAnimationItemCompleteRelease(HXCGUI item, BOOL enable);
void SetAnimationItemCallback(HXCGUI item, funAnimationItem callback);
void SetAnimationItemMoveFlag(HXCGUI item, int flags);
void SetAnimationItemRotateCenter(HXCGUI item, float x, float y, BOOL offset);
void SetAnimationItemScalePosition(HXCGUI item, int position);

// Stops the scheduler thread; called from DllMain(DLL_PROCESS_DETACH).
void ShutdownAnimationEngine();

} // namespace xcgui

#endif // XCGUI_REBUILD_ANIMA_INTERNAL_H
