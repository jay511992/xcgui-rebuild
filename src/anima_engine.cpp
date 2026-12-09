// Real-clock animation scheduler plus the animation lifecycle/configuration exports.
//
// Evidence (local decompiled artifacts, all under decompiled/0001):
//   XAnima_Start      0x1800176b0  type 131 -> +164 = 0; type 132 -> +156 = 0
//   XAnima_Stop       0x180017630  type 131 -> +164 = 1, +80 = -1; type 132 -> +156 = 1
//   XAnima_Pause      0x180017730  validates 131/132 and returns 0/1
//   XAnima_Run        0x180015a60  stores the redraw object at +72, resets the state
//                                  fields, stamps GetTickCount at +100 and appends the
//                                  object to the global running list
//   XAnima_SetCallback 0x1800174d0 type 131 -> +168; type 132 -> +160
//   XAnima_ReleaseEx  0x180015c80  walks the running list, matches a sequence by +144
//                                  (or a group by any member sequence's +144), releases
//                                  each match and returns the number of released objects
//   XAnimaGroup_Create 0x1800171f0 allocates the type-132 object (+2 = 132, +12 = -1)
//   XAnimaGroup_AddItem 0x1800172d0 requires type 132 and a member of type 131 or 132
//   XAnimaItem_*      0x180017790/17f0/17850/178b0/17910
//                                  type 133 state: +112 auto destroy, +108 complete
//                                  release, +128 callback, +136 user data
//   XAnimaMove_SetFlag 0x180017a70   type 133 and +64 == 1 -> +164 = flags
//   XAnimaRotate_SetCenter 0x180017980 type 133 and +64 == 2 -> +144/+148 floats, +152 flag
//   XAnimaScale_SetPosition 0x180017a00 type 133 and +64 == 3 -> +164 = position
//
// The original advances animations from its UI timer (sub_18012DA60 is driven by the
// window message pump with GetTickCount). This build has no window/message loop yet,
// so the same start/pause/resume/stop/completion semantics are driven by a dedicated
// monotonic-clock scheduler thread that ticks every 4 ms. That thread is the only
// writer of the per-item interpolation values reported through funAnimationItem.
//
// Per-item callback value (`pos`), documented because this build has no element
// geometry to apply the transforms to:
//   * alpha / alpha_pair  -> current alpha in 0..255
//   * move / move_pair    -> interpolated coordinate: both animation_move_ axes
//                            enabled (flags 0) reports x+y, x-only reports x and
//                            y-only reports y, so XAnimaMove_SetFlag is observable
//   * rotate / rotate_pair-> interpolated angle plus the pivot phase
//                            atan2(center_y, center_x) in degrees, so
//                            XAnimaRotate_SetCenter is observable
//   * scale / scale_size  -> interpolated factor: left/right report x, top/bottom
//                            report y and corners/center report the mean, so
//                            XAnimaScale_SetPosition is observable
//   * every other kind    -> eased linear progress in 0..1
//
// Completion callbacks (funAnimation) are invoked once with flag 1 when the whole
// sequence/group finishes its loop count. Both callbacks run on the scheduler thread,
// which is documented in README/VERIFICATION-134 so callers synchronise themselves.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"

#include "anima_internal.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <new>
#include <thread>
#include <vector>

namespace xcgui {
namespace {

constexpr double kTickMilliseconds = 4.0;
constexpr double kMaximumStepMilliseconds = 250.0;
// animation_move_ values from the SDK header (X axis 0x01, Y axis 0x02).
constexpr int kMoveAxisX = 0x01;
constexpr int kMoveAxisY = 0x02;
constexpr int kCompletionFlag = 1;

std::mutex g_mutex;
std::condition_variable g_wake;
std::vector<AnimationSequence*> g_running_sequences;
std::vector<AnimationGroup*> g_running_groups;
std::thread g_thread;
bool g_thread_started = false;
bool g_shutdown = false;

double NowMilliseconds() {
    using clock = std::chrono::steady_clock;
    static const clock::time_point origin = clock::now();
    return std::chrono::duration<double, std::milli>(clock::now() - origin).count();
}

struct Event {
    enum class Kind { item, animation } kind;
    HXCGUI handle;
    float value;
    int flag;
    funAnimationItem item_callback;
    funAnimation animation_callback;
};

void Dispatch(const std::vector<Event>& events) {
    for (const Event& event : events) {
        if (event.kind == Event::Kind::item) {
            if (event.item_callback != nullptr) {
                event.item_callback(event.handle, event.value);
            }
        } else if (event.animation_callback != nullptr) {
            event.animation_callback(event.handle, event.flag);
        }
    }
}

float Lerp(float from, float to, float progress) { return from + (to - from) * progress; }

float BitsToFloat(int bits) {
    float value = 0.0f;
    static_assert(sizeof(value) == sizeof(bits), "float/int bit copies must match");
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

float PivotPhaseDegrees(const AnimationItem* item) {
    if (item->center_x == 0.0f && item->center_y == 0.0f) {
        return 0.0f;
    }
    const double radians = std::atan2(static_cast<double>(item->center_y),
                                      static_cast<double>(item->center_x));
    return static_cast<float>(radians * (180.0 / 3.14159265358979323846));
}

float ScaleReportedValue(const AnimationItem* item, float progress) {
    const float x = item->item_kind == ItemKind::scale ? Lerp(1.0f, item->first, progress)
                                                       : Lerp(0.0f, item->first, progress);
    const float y = item->item_kind == ItemKind::scale ? Lerp(1.0f, item->second, progress)
                                                       : Lerp(0.0f, item->second, progress);
    const int position = item->scale_position;
    if (position == static_cast<int>(position_flag_top) ||
        position == static_cast<int>(position_flag_bottom)) {
        return y;
    }
    if (position == static_cast<int>(position_flag_left) ||
        position == static_cast<int>(position_flag_right)) {
        return x;
    }
    return (x + y) * 0.5f;
}

float ItemValue(const AnimationItem* item, float progress) {
    switch (item->item_kind) {
    case ItemKind::alpha:
        return progress * static_cast<float>(item->to_alpha);
    case ItemKind::alpha_pair:
        return Lerp(static_cast<float>(item->from_alpha), static_cast<float>(item->to_alpha), progress);
    case ItemKind::move:
    case ItemKind::move_pair: {
        const bool axis_x = item->move_flags == 0 || (item->move_flags & kMoveAxisX) != 0;
        const bool axis_y = item->move_flags == 0 || (item->move_flags & kMoveAxisY) != 0;
        float from_x = 0.0f;
        float from_y = 0.0f;
        if (item->item_kind == ItemKind::move_pair) {
            from_x = BitsToFloat(item->payload_a);
            from_y = BitsToFloat(item->payload_b);
        }
        const float x = Lerp(from_x, item->first, progress);
        const float y = Lerp(from_y, item->second, progress);
        if (axis_x && axis_y) {
            return x + y;
        }
        return axis_x ? x : y;
    }
    case ItemKind::rotate:
    case ItemKind::rotate_pair: {
        const float angle = item->item_kind == ItemKind::rotate
                                ? item->first * progress
                                : Lerp(item->first, item->second, progress);
        return angle + PivotPhaseDegrees(item);
    }
    case ItemKind::scale:
    case ItemKind::scale_size:
        return ScaleReportedValue(item, progress);
    default:
        return progress;
    }
}

// Emits the per-frame item callback. Released items no longer report values.
void EmitItem(AnimationItem* item, float progress, std::vector<Event>& events) {
    if (item->callback == nullptr || item->released) {
        return;
    }
    Event event{};
    event.kind = Event::Kind::item;
    event.handle = item->handle;
    event.value = ItemValue(item, progress);
    event.item_callback = item->callback;
    events.push_back(event);
}

// Withdraws an item handle once it finished, mirroring the measured auto-destroy /
// complete-release flags. The allocation is intentionally retained: the handle table
// is read from arbitrary caller threads, so freed storage could be observed. The
// same policy is documented for the whole object model.
void WithdrawItem(AnimationItem* item) {
    if (item->released) {
        return;
    }
    item->released = TRUE;
    UnregisterObject(FromHandle(item->handle));
}

void ResetSequenceRun(AnimationSequence* sequence) {
    sequence->started = TRUE;
    sequence->ended = FALSE;
    sequence->stop_flag = 0;
    sequence->paused = FALSE;
    sequence->current_item = 0;
    sequence->current_loop = 0;
    sequence->item_elapsed_ms = 0.0;
}

void CompleteSequence(AnimationSequence* sequence, std::vector<Event>& events) {
    if (sequence->callback != nullptr) {
        Event event{};
        event.kind = Event::Kind::animation;
        event.handle = sequence->handle;
        event.flag = kCompletionFlag;
        event.animation_callback = sequence->callback;
        events.push_back(event);
    }
    for (std::size_t index = 0; index < sequence->item_count; ++index) {
        AnimationItem* item = sequence->items[index];
        if (item->complete_release) {
            WithdrawItem(item);
        }
    }
    sequence->ended = TRUE;
    sequence->running = FALSE;
    sequence->started = FALSE;
    if (sequence->auto_destroy) {
        UnregisterObject(FromHandle(sequence->handle));
        sequence->handle = 0;
    }
}

// Advances one sequence by `dt` milliseconds. Returns true when the sequence finished
// and must leave the running list.
bool AdvanceSequence(AnimationSequence* sequence, double dt, std::vector<Event>& events) {
    if (sequence->ended || sequence->stop_flag != 0 || sequence->paused) {
        return false;
    }
    if (!sequence->started) {
        ResetSequenceRun(sequence);
    }
    if (sequence->item_count == 0) {
        CompleteSequence(sequence, events);
        return true;
    }
    double remaining = dt;
    for (int guard = 0; guard < 4096; ++guard) {
        if (sequence->current_item < 0 ||
            static_cast<std::size_t>(sequence->current_item) >= sequence->item_count) {
            ++sequence->current_loop;
            if (sequence->loop_count < 0 || sequence->current_loop < sequence->loop_count) {
                sequence->current_item = 0;
                sequence->item_elapsed_ms = 0.0;
                continue;
            }
            CompleteSequence(sequence, events);
            return true;
        }
        AnimationItem* item = sequence->items[sequence->current_item];
        const double duration = static_cast<double>(item->duration);
        if (duration <= 0.0) {
            EmitItem(item, 1.0f, events);
            if (item->auto_destroy) {
                WithdrawItem(item);
            }
            ++sequence->current_item;
            continue;
        }
        const double left = duration - sequence->item_elapsed_ms;
        if (remaining < left) {
            sequence->item_elapsed_ms += remaining;
            EmitItem(item, static_cast<float>(sequence->item_elapsed_ms / duration), events);
            return false;
        }
        remaining -= left;
        sequence->item_elapsed_ms = 0.0;
        EmitItem(item, 1.0f, events);
        if (item->auto_destroy) {
            WithdrawItem(item);
        }
        ++sequence->current_item;
        if (remaining <= 0.0) {
            return false;
        }
    }
    return false;
}

void ResetGroupRun(AnimationGroup* group) {
    group->started = TRUE;
    group->ended = FALSE;
    group->stop_flag = 0;
    group->paused = FALSE;
    group->current_member = 0;
    group->current_loop = 0;
}

void CompleteGroup(AnimationGroup* group, std::vector<Event>& events) {
    if (group->callback != nullptr) {
        Event event{};
        event.kind = Event::Kind::animation;
        event.handle = group->handle;
        event.flag = kCompletionFlag;
        event.animation_callback = group->callback;
        events.push_back(event);
    }
    group->ended = TRUE;
    group->running = FALSE;
    group->started = FALSE;
}

// Starts the next member on the following tick so each member owns a whole tick;
// the documented tolerance is therefore one scheduler tick per member boundary.
bool AdvanceGroup(AnimationGroup* group, double dt, std::vector<Event>& events) {
    if (group->ended || group->stop_flag != 0 || group->paused) {
        return false;
    }
    if (!group->started) {
        ResetGroupRun(group);
    }
    if (group->member_count == 0) {
        CompleteGroup(group, events);
        return true;
    }
    if (group->current_member >= group->member_count) {
        ++group->current_loop;
        if (group->loop_count < 0 || group->current_loop < group->loop_count) {
            group->current_member = 0;
            return false;
        }
        CompleteGroup(group, events);
        return true;
    }
    const HXCGUI member_handle = group->members[group->current_member];
    ObjectHeader* header = LookupObject(FromHandle(member_handle));
    bool done = false;
    if (header != nullptr && header->type == kTypeAnimation) {
        AnimationSequence* member = reinterpret_cast<AnimationSequence*>(header);
        if (!member->started) {
            ResetSequenceRun(member);
        }
        done = AdvanceSequence(member, dt, events);
    } else if (header != nullptr && header->type == kTypeAnimationGroup) {
        AnimationGroup* inner = reinterpret_cast<AnimationGroup*>(header);
        if (!inner->started) {
            ResetGroupRun(inner);
        }
        done = AdvanceGroup(inner, dt, events);
    } else {
        done = true;
    }
    if (!done) {
        return false;
    }
    ++group->current_member;
    return false;
}

void DetachSequence(AnimationSequence* sequence) {
    g_running_sequences.erase(
        std::remove(g_running_sequences.begin(), g_running_sequences.end(), sequence),
        g_running_sequences.end());
}

void DetachGroup(AnimationGroup* group) {
    g_running_groups.erase(std::remove(g_running_groups.begin(), g_running_groups.end(), group),
                           g_running_groups.end());
}

// XAnima_Stop only writes the stop flag in the original; the object stays in the
// global running list until it is released or completes, which is what makes
// XAnima_ReleaseEx(objectUI) still report it afterwards.
void StopNode(HXCGUI animation) {
    if (AnimationSequence* sequence = AsSequence(animation)) {
        sequence->stop_flag = 1;
        sequence->paused = FALSE;
        sequence->started = FALSE;
        return;
    }
    if (AnimationGroup* group = AsGroup(animation)) {
        group->stop_flag = 1;
        group->paused = FALSE;
        group->started = FALSE;
        for (std::size_t index = 0; index < group->member_count; ++index) {
            StopNode(group->members[index]);
        }
    }
}

// Release also drops the object from the scheduler lists.
void ReleaseNode(HXCGUI animation) {
    if (AnimationSequence* sequence = AsSequence(animation)) {
        sequence->stop_flag = 1;
        sequence->paused = FALSE;
        sequence->started = FALSE;
        sequence->running = FALSE;
        DetachSequence(sequence);
        return;
    }
    if (AnimationGroup* group = AsGroup(animation)) {
        group->stop_flag = 1;
        group->paused = FALSE;
        group->started = FALSE;
        group->running = FALSE;
        DetachGroup(group);
        for (std::size_t index = 0; index < group->member_count; ++index) {
            ReleaseNode(group->members[index]);
        }
    }
}

// Starts the scheduler thread on first use. Requires g_mutex to be held.
void EngineLoop();

bool EnsureEngineThread() {
    if (g_thread_started) {
        return true;
    }
    g_shutdown = false;
    try {
        g_thread = std::thread(EngineLoop);
    } catch (...) {
        return false;
    }
    g_thread_started = true;
    return true;
}

void AttachSequence(AnimationSequence* sequence) {
    if (!sequence->running) {
        sequence->running = TRUE;
        sequence->last_tick_ms = NowMilliseconds();
        g_running_sequences.push_back(sequence);
    }
    EnsureEngineThread();
    g_wake.notify_all();
}

void AttachGroup(AnimationGroup* group) {
    if (!group->running) {
        group->running = TRUE;
        group->last_tick_ms = NowMilliseconds();
        g_running_groups.push_back(group);
    }
    EnsureEngineThread();
    g_wake.notify_all();
}

void AdvanceLocked(double now, std::vector<Event>& events) {
    for (std::size_t index = 0; index < g_running_sequences.size();) {
        AnimationSequence* sequence = g_running_sequences[index];
        double dt = now - sequence->last_tick_ms;
        sequence->last_tick_ms = now;
        dt = std::min(std::max(dt, 0.0), kMaximumStepMilliseconds);
        if (AdvanceSequence(sequence, dt, events)) {
            g_running_sequences.erase(g_running_sequences.begin() +
                                      static_cast<std::ptrdiff_t>(index));
        } else {
            ++index;
        }
    }
    for (std::size_t index = 0; index < g_running_groups.size();) {
        AnimationGroup* group = g_running_groups[index];
        double dt = now - group->last_tick_ms;
        group->last_tick_ms = now;
        dt = std::min(std::max(dt, 0.0), kMaximumStepMilliseconds);
        if (AdvanceGroup(group, dt, events)) {
            g_running_groups.erase(g_running_groups.begin() + static_cast<std::ptrdiff_t>(index));
        } else {
            ++index;
        }
    }
}

void EngineLoop() {
    std::unique_lock<std::mutex> lock(g_mutex);
    while (!g_shutdown) {
        if (g_running_sequences.empty() && g_running_groups.empty()) {
            g_wake.wait(lock);
            continue;
        }
        g_wake.wait_for(lock, std::chrono::duration<double, std::milli>(kTickMilliseconds));
        if (g_shutdown) {
            break;
        }
        std::vector<Event> events;
        AdvanceLocked(NowMilliseconds(), events);
        lock.unlock();
        Dispatch(events);
        lock.lock();
    }
}

bool GroupReferencesObject(const AnimationGroup* group, HXCGUI object_ui) {
    for (std::size_t index = 0; index < group->member_count; ++index) {
        ObjectHeader* header = LookupObject(FromHandle(group->members[index]));
        if (header == nullptr) {
            continue;
        }
        if (header->type == kTypeAnimation) {
            const AnimationSequence* member = reinterpret_cast<const AnimationSequence*>(header);
            if (member->object_ui == object_ui) {
                return true;
            }
        } else if (header->type == kTypeAnimationGroup) {
            if (GroupReferencesObject(reinterpret_cast<const AnimationGroup*>(header), object_ui)) {
                return true;
            }
        }
    }
    return false;
}

} // namespace

HXCGUI CreateAnimationGroup(int loop_count) {
    AnimationGroup* group = new (std::nothrow) AnimationGroup{};
    if (group == nullptr) {
        return 0;
    }
    group->header.kind = Kind::animation_group;
    group->header.type = kTypeAnimationGroup;
    group->header.base_type = kNoBaseType;
    group->header.ext_type = 0;
    group->header.type_chain = nullptr;
    group->header.type_chain_size = 0;
    group->loop_count = loop_count;
    group->members = nullptr;
    group->member_count = 0;
    group->member_capacity = 0;
    group->callback = nullptr;
    group->stop_flag = 1;
    group->running = FALSE;
    group->paused = FALSE;
    group->started = FALSE;
    group->ended = FALSE;
    group->current_member = 0;
    group->current_loop = 0;
    group->last_tick_ms = 0.0;
    const std::uint32_t handle = RegisterObject(&group->header);
    if (handle == 0) {
        delete group;
        return 0;
    }
    group->handle = ToHandle(handle);
    return group->handle;
}

void AddAnimationGroupMember(HXCGUI group_handle, HXCGUI animation) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    AnimationGroup* group = AsGroup(group_handle);
    if (group == nullptr) {
        return;
    }
    ObjectHeader* member = LookupObject(FromHandle(animation));
    if (member == nullptr) {
        return;
    }
    if (member->type != kTypeAnimation && member->type != kTypeAnimationGroup) {
        return;
    }
    if (group->member_count == group->member_capacity) {
        const std::size_t grown = group->member_capacity != 0 ? group->member_capacity * 2 : 4;
        HXCGUI* resized = new (std::nothrow) HXCGUI[grown];
        if (resized == nullptr) {
            return;
        }
        for (std::size_t index = 0; index < group->member_count; ++index) {
            resized[index] = group->members[index];
        }
        delete[] group->members;
        group->members = resized;
        group->member_capacity = grown;
    }
    group->members[group->member_count++] = animation;
}

void RunAnimationObject(HXCGUI animation, HXCGUI redraw_ui) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationSequence* sequence = AsSequence(animation)) {
        sequence->redraw_ui = redraw_ui;
        if (sequence->ended) {
            sequence->started = FALSE;
        }
        sequence->ended = FALSE;
        sequence->stop_flag = 0;
        sequence->paused = FALSE;
        AttachSequence(sequence);
        return;
    }
    if (AnimationGroup* group = AsGroup(animation)) {
        if (group->ended) {
            group->started = FALSE;
        }
        group->ended = FALSE;
        group->stop_flag = 0;
        group->paused = FALSE;
        AttachGroup(group);
    }
}

void StartAnimationObject(HXCGUI animation) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationSequence* sequence = AsSequence(animation)) {
        if (sequence->ended) {
            sequence->started = FALSE;
        }
        sequence->ended = FALSE;
        sequence->stop_flag = 0;
        sequence->paused = FALSE;
        AttachSequence(sequence);
        return;
    }
    if (AnimationGroup* group = AsGroup(animation)) {
        if (group->ended) {
            group->started = FALSE;
        }
        group->ended = FALSE;
        group->stop_flag = 0;
        group->paused = FALSE;
        AttachGroup(group);
    }
}

void StopAnimationObject(HXCGUI animation) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    StopNode(animation);
}

void PauseAnimationObject(HXCGUI animation) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationSequence* sequence = AsSequence(animation)) {
        sequence->paused = TRUE;
        return;
    }
    if (AnimationGroup* group = AsGroup(animation)) {
        group->paused = TRUE;
    }
}

int ReleaseAnimationsForObject(HXCGUI object_ui, BOOL end) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    int released = 0;
    // The original keeps a released object in its running list: the list is only
    // pruned by the UI timer, which has no equivalent in this build. That is why a
    // second XAnima_ReleaseEx reports the same object again (measured).
    for (std::size_t index = 0; index < g_running_sequences.size(); ++index) {
        AnimationSequence* sequence = g_running_sequences[index];
        if (sequence->object_ui == object_ui) {
            sequence->ended = end;
            sequence->started = FALSE;
            sequence->stop_flag = 1;
            ++released;
        }
    }
    for (std::size_t index = 0; index < g_running_groups.size(); ++index) {
        AnimationGroup* group = g_running_groups[index];
        if (GroupReferencesObject(group, object_ui)) {
            group->ended = end;
            StopNode(group->handle);
            ++released;
        }
    }
    return released;
}

void SetAnimationObjectCallback(HXCGUI animation, funAnimation callback) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationSequence* sequence = AsSequence(animation)) {
        sequence->callback = callback;
        return;
    }
    if (AnimationGroup* group = AsGroup(animation)) {
        group->callback = callback;
    }
}

void ReleaseAnimationObject(HXCGUI animation, BOOL end) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationSequence* sequence = AsSequence(animation)) {
        sequence->ended = end;
        sequence->running = FALSE;
        sequence->started = FALSE;
        sequence->stop_flag = 1;
        DetachSequence(sequence);
        return;
    }
    if (AnimationGroup* group = AsGroup(animation)) {
        group->ended = end;
        group->running = FALSE;
        group->started = FALSE;
        group->stop_flag = 1;
        DetachGroup(group);
    }
}

vint GetAnimationItemUserData(HXCGUI item) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    const AnimationItem* resolved = AsItem(item);
    return resolved != nullptr ? resolved->user_data : 0;
}

void SetAnimationItemUserData(HXCGUI item, vint value) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationItem* resolved = AsItem(item)) {
        resolved->user_data = value;
    }
}

void SetAnimationItemAutoDestroy(HXCGUI item, BOOL enable) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationItem* resolved = AsItem(item)) {
        resolved->auto_destroy = enable;
    }
}

void SetAnimationItemCompleteRelease(HXCGUI item, BOOL enable) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationItem* resolved = AsItem(item)) {
        resolved->complete_release = enable;
    }
}

void SetAnimationItemCallback(HXCGUI item, funAnimationItem callback) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationItem* resolved = AsItem(item)) {
        resolved->callback = callback;
    }
}

void SetAnimationItemMoveFlag(HXCGUI item, int flags) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationItem* resolved = AsItemOfSubtype(item, kSubtypeMove)) {
        resolved->move_flags = flags;
    }
}

void SetAnimationItemRotateCenter(HXCGUI item, float x, float y, BOOL offset) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationItem* resolved = AsItemOfSubtype(item, kSubtypeRotate)) {
        resolved->center_x = x;
        resolved->center_y = y;
        resolved->center_offset = offset;
    }
}

void SetAnimationItemScalePosition(HXCGUI item, int position) {
    const std::lock_guard<std::mutex> guard(g_mutex);
    if (AnimationItem* resolved = AsItemOfSubtype(item, kSubtypeScale)) {
        resolved->scale_position = position;
    }
}

void ShutdownAnimationEngine() {
    {
        const std::lock_guard<std::mutex> guard(g_mutex);
        if (!g_thread_started) {
            return;
        }
        g_shutdown = true;
    }
    g_wake.notify_all();
    if (g_thread.joinable()) {
        g_thread.join();
    }
    const std::lock_guard<std::mutex> guard(g_mutex);
    g_thread_started = false;
    g_shutdown = false;
    g_running_sequences.clear();
    g_running_groups.clear();
}

} // namespace xcgui

// --- exports ------------------------------------------------------------------
extern "C" void WINAPI XAnima_Start(HXCGUI hAnimationEx) {
    xcgui::StartAnimationObject(hAnimationEx);
}

extern "C" void WINAPI XAnima_Stop(HXCGUI hAnimationEx) {
    xcgui::StopAnimationObject(hAnimationEx);
}

extern "C" void WINAPI XAnima_Pause(HXCGUI hAnimationEx) {
    xcgui::PauseAnimationObject(hAnimationEx);
}

extern "C" void WINAPI XAnima_Run(HXCGUI hAnimationEx, HXCGUI hRedrawObjectUI) {
    xcgui::RunAnimationObject(hAnimationEx, hRedrawObjectUI);
}

extern "C" void WINAPI XAnima_SetCallback(HXCGUI hAnimationEx, funAnimation callback) {
    xcgui::SetAnimationObjectCallback(hAnimationEx, callback);
}

extern "C" int WINAPI XAnima_ReleaseEx(HXCGUI hObjectUI, BOOL bEnd) {
    return xcgui::ReleaseAnimationsForObject(hObjectUI, bEnd);
}

extern "C" HXCGUI WINAPI XAnimaGroup_Create(int nLoopCount) {
    return xcgui::CreateAnimationGroup(nLoopCount);
}

extern "C" void WINAPI XAnimaGroup_AddItem(HXCGUI hGroup, HXCGUI hSequence) {
    xcgui::AddAnimationGroupMember(hGroup, hSequence);
}

extern "C" void WINAPI XAnimaItem_EnableAutoDestroy(HXCGUI hAnimationItem, BOOL bEnable) {
    xcgui::SetAnimationItemAutoDestroy(hAnimationItem, bEnable);
}

extern "C" void WINAPI XAnimaItem_EnableCompleteRelease(HXCGUI hAnimationItem, BOOL bEnable) {
    xcgui::SetAnimationItemCompleteRelease(hAnimationItem, bEnable);
}

extern "C" void WINAPI XAnimaItem_SetCallback(HXCGUI hAnimationItem, funAnimationItem callback) {
    xcgui::SetAnimationItemCallback(hAnimationItem, callback);
}

extern "C" void WINAPI XAnimaItem_SetUserData(HXCGUI hAnimationItem, vint nUserData) {
    xcgui::SetAnimationItemUserData(hAnimationItem, nUserData);
}

extern "C" vint WINAPI XAnimaItem_GetUserData(HXCGUI hAnimationItem) {
    return xcgui::GetAnimationItemUserData(hAnimationItem);
}

extern "C" void WINAPI XAnimaMove_SetFlag(HXCGUI hAnimationMove, int flags) {
    xcgui::SetAnimationItemMoveFlag(hAnimationMove, flags);
}

extern "C" void WINAPI XAnimaRotate_SetCenter(HXCGUI hAnimationRotate, float x, float y, BOOL bOffset) {
    xcgui::SetAnimationItemRotateCenter(hAnimationRotate, x, y, bOffset);
}

extern "C" void WINAPI XAnimaScale_SetPosition(HXCGUI hAnimationScale, position_flag_ position) {
    xcgui::SetAnimationItemScalePosition(hAnimationScale, static_cast<int>(position));
}

// The scheduler thread must not outlive the module image. The CRT calls the user
// DllMain before running static destructors, so joining here is safe: the worker
// never loads modules or waits on the loader lock.
extern "C" BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    static_cast<void>(instance);
    static_cast<void>(reserved);
    if (reason == DLL_PROCESS_DETACH) {
        xcgui::ShutdownAnimationEngine();
    }
    return TRUE;
}
