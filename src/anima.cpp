// Independent implementation of the XCGUI animation-sequence exports.
//
// Evidence (local decompiled artifacts, all under decompiled/0001):
//   XAnima_Create              0x180015de0  allocates the object, type 131 at +8,
//                                           base type -1 at +12, hObjectUI at +144,
//                                           loop count at +156, then registers a handle
//   XAnima_GetObjectUI         0x180017450  type 131 -> *(handle + 144)
//   XAnima_GetUserData         0x1800175b0  type 131 -> *(handle + 176)
//   XAnima_SetUserData         0x180017540  type 131 -> *(handle + 176) = value
//   XAnima_EnableAutoDestroy   0x1800173e0  type 131 -> *(handle + 104) = enable
//   XAnima_Release             0x180015b80  rejects handles outside 131/132, keeps the slot
//
// Measured against the isolated original DLL:
//   Create -> handle 1, live count 1, GetType 131, GetTypeBase -1, GetTypeEx 0,
//   IsHELE/IsHWINDOW/IsShape all FALSE, GetObjectUI echoes the argument,
//   GetUserData starts at 0, Release returns TRUE and keeps the handle resolvable
//   with the live count unchanged, Release rejects 0 / out-of-range handles.
//
// XAnima_ReleaseEx is deliberately NOT exported by this build. The original returned
// 0 for an animation created with that same object UI, so its matching rule is an
// attachment list filled by the Run/Start path, which is not reconstructed yet.
// Deriving it from the creation argument would have produced a wrong fixed value.
//
// The original's invalid-handle branch funnels through an internal debug print that
// terminates the process in a non-interactive host, so those paths are implemented
// as safe failures here and are deliberately excluded from the oracle comparison.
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
