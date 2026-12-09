// Animation sequence creation and state. A sequence has type 131, preserves
// its creation-time UI handle, and starts with zero user data. Explicit release
// marks the sequence released but leaves its handle resolvable. Invalid handles
// fail without ending the process.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"

#include "anima_internal.h"

#include <cstdint>
#include <new>

extern "C" HXCGUI WINAPI XAnima_Create(HXCGUI hObjectUI, int nLoopCount) {
    xcgui::AnimationSequence* sequence = new (std::nothrow) xcgui::AnimationSequence{};
    if (sequence == nullptr) {
        return 0;
    }
    sequence->header.kind = xcgui::Kind::animation;
    sequence->header.type = xcgui::kTypeAnimation;
    sequence->header.base_type = xcgui::kNoBaseType;
    sequence->header.ext_type = 0;
    sequence->header.type_chain = nullptr;
    sequence->header.type_chain_size = 0;
    sequence->handle = 0;
    sequence->object_ui = hObjectUI;
    sequence->loop_count = nLoopCount;
    sequence->user_data = 0;
    sequence->auto_destroy = FALSE;
    sequence->ended = FALSE;
    sequence->items = nullptr;
    sequence->item_count = 0;
    sequence->item_capacity = 0;
    sequence->callback = nullptr;
    sequence->redraw_ui = 0;
    sequence->stop_flag = 1;
    sequence->running = FALSE;
    sequence->paused = FALSE;
    sequence->started = FALSE;
    sequence->current_item = 0;
    sequence->current_loop = 0;
    sequence->item_elapsed_ms = 0.0;
    sequence->last_tick_ms = 0.0;
    const std::uint32_t handle = xcgui::RegisterObject(&sequence->header);
    if (handle == 0) {
        delete sequence;
        return 0;
    }
    sequence->handle = xcgui::ToHandle(handle);
    return sequence->handle;
}

extern "C" BOOL WINAPI XAnima_Release(HXCGUI hAnimationEx, BOOL bEnd) {
    if (xcgui::AsSequence(hAnimationEx) == nullptr && xcgui::AsGroup(hAnimationEx) == nullptr) {
        return FALSE;
    }
    // Matches the measured behaviour: the object stays registered, so the handle
    // remains resolvable and the live count is unchanged.
    xcgui::ReleaseAnimationObject(hAnimationEx, bEnd);
    return TRUE;
}

extern "C" HXCGUI WINAPI XAnima_GetObjectUI(HXCGUI hAnimationEx) {
    const xcgui::AnimationSequence* sequence = xcgui::AsSequence(hAnimationEx);
    return sequence ? sequence->object_ui : 0;
}

extern "C" vint WINAPI XAnima_GetUserData(HXCGUI hAnimationEx) {
    const xcgui::AnimationSequence* sequence = xcgui::AsSequence(hAnimationEx);
    return sequence ? sequence->user_data : 0;
}

extern "C" void WINAPI XAnima_SetUserData(HXCGUI hAnimationEx, vint nUserData) {
    xcgui::AnimationSequence* sequence = xcgui::AsSequence(hAnimationEx);
    if (sequence) {
        sequence->user_data = nUserData;
    }
}

extern "C" void WINAPI XAnima_EnableAutoDestroy(HXCGUI hAnimationEx, BOOL bEnable) {
    xcgui::AnimationSequence* sequence = xcgui::AsSequence(hAnimationEx);
    if (sequence) {
        sequence->auto_destroy = bEnable;
    }
}
