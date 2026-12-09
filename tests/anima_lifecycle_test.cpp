// Real-clock behaviour of the animation exports added by the 134-export increment.
//
// Every observation uses elapsed wall-clock time: the scheduler ticks on a
// monotonic clock, so the assertions below poll real state and document a
// tolerance of one 4 ms tick (plus the polling granularity) instead of assuming
// fixed sleeps. This test links the rebuilt import library and never loads the
// original XCGUI.dll.
#include <windows.h>
#include <psapi.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <thread>

#include "xcgui_rebuild.h"


// windows.h still defines the legacy `near`/`far` macros; the helper below needs
// the identifier `near` removed from the macro namespace.
#undef near
#undef far
namespace {

int checks = 0;
int failures = 0;

void require(bool condition, const char* message) {
    ++checks;
    if (!condition) {
        ++failures;
        std::printf("FAIL %s\n", message);
    }
}

struct Probe {
    std::atomic<int> count{0};
    std::atomic<float> first{0.0f};
    std::atomic<float> last{0.0f};
};

Probe g_alpha;
Probe g_progress;
Probe g_stop;
Probe g_move;
Probe g_rotate;
Probe g_scale;
Probe g_group_member;
Probe g_completion;
Probe g_group_completion;

void reset(Probe& probe) {
    probe.count.store(0);
    probe.first.store(0.0f);
    probe.last.store(0.0f);
}

void record(Probe& probe, float value) {
    const int previous = probe.count.load();
    if (previous == 0) {
        probe.first.store(value);
    }
    probe.last.store(value);
    probe.count.store(previous + 1);
}

template <typename Predicate>
bool wait_until(Predicate predicate, int timeout_ms) {
    const auto start = std::chrono::steady_clock::now();
    while (true) {
        if (predicate()) {
            return true;
        }
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                                 std::chrono::steady_clock::now() - start)
                                 .count();
        if (elapsed >= timeout_ms) {
            return predicate();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

void sleep_ms(int milliseconds) {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

bool near(float value, float expected, float tolerance) {
    return std::fabs(value - expected) <= tolerance;
}

// --- callback probes ---------------------------------------------------------
void CALLBACK cb_alpha(HXCGUI, float pos) { record(g_alpha, pos); }
void CALLBACK cb_progress(HXCGUI, float pos) { record(g_progress, pos); }
void CALLBACK cb_stop(HXCGUI, float pos) { record(g_stop, pos); }
void CALLBACK cb_move(HXCGUI, float pos) { record(g_move, pos); }
void CALLBACK cb_rotate(HXCGUI, float pos) { record(g_rotate, pos); }
void CALLBACK cb_scale(HXCGUI, float pos) { record(g_scale, pos); }
void CALLBACK cb_group_member(HXCGUI, float pos) { record(g_group_member, pos); }

std::atomic<int> g_completion_flag{-1};
void CALLBACK cb_completion(HXCGUI, int flag) {
    g_completion_flag.store(flag);
    g_completion.count.store(g_completion.count.load() + 1);
}

std::atomic<int> g_group_order[4]{{0}, {0}, {0}, {0}};
std::atomic<int> g_group_order_count{0};
void push_order(int value) {
    const int index = g_group_order_count.load();
    if (index < 4) {
        g_group_order[index].store(value);
    }
    g_group_order_count.store(index + 1);
}
void CALLBACK cb_member_one(HXCGUI, int) { push_order(1); }
void CALLBACK cb_member_two(HXCGUI, int) { push_order(2); }
void CALLBACK cb_group_done(HXCGUI, int flag) {
    g_group_completion.count.store(g_group_completion.count.load() + 1);
    g_group_completion.last.store(static_cast<float>(flag));
}

bool absent(const wchar_t* name) {
    if (GetModuleHandleW(name)) {
        return false;
    }
    HMODULE modules[1024]{};
    DWORD needed = 0;
    if (!EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &needed) ||
        needed > sizeof(modules)) {
        return false;
    }
    for (std::size_t index = 0; index < needed / sizeof(HMODULE); ++index) {
        wchar_t path[32768]{};
        if (!GetModuleFileNameW(modules[index], path, 32768)) {
            return false;
        }
        const wchar_t* base = std::wcsrchr(path, L'\\');
        if (_wcsicmp(base ? base + 1 : path, name) == 0) {
            return false;
        }
    }
    return true;
}

HXCGUI as_handle(std::uintptr_t value) {
    return reinterpret_cast<HXCGUI>(value);
}

// Creates a one-item sequence, runs it through the real scheduler and returns the
// last value the item callback reported.
template <typename MakeItem>
float run_single(MakeItem make_item, funAnimationItem callback, Probe& probe,
                 void (*configure)(HXCGUI) = nullptr) {
    reset(probe);
    reset(g_completion);
    g_completion_flag.store(-1);
    HXCGUI sequence = XAnima_Create(as_handle(0x6000), 1);
    HXCGUI item = make_item(sequence);
    XAnimaItem_SetCallback(item, callback);
    if (configure != nullptr) {
        configure(item);
    }
    XAnima_SetCallback(sequence, cb_completion);
    XAnima_Run(sequence, 0);
    const bool done = wait_until([] { return g_completion.count.load() == 1; }, 3000);
    require(done, "single-item sequence completed within three seconds");
    return probe.last.load();
}

void configure_move_x(HXCGUI item) { XAnimaMove_SetFlag(item, 0x01); }
void configure_move_y(HXCGUI item) { XAnimaMove_SetFlag(item, 0x02); }
void configure_rotate_center(HXCGUI item) { XAnimaRotate_SetCenter(item, 0.0f, 10.0f, FALSE); }
void configure_scale_top(HXCGUI item) { XAnimaScale_SetPosition(item, position_flag_top); }

} // namespace

int wmain() {
    if (!absent(L"XCGUI.dll")) {
        std::printf("FAIL the original XCGUI.dll must not be loaded by the delivery test\n");
        return 3;
    }

    // 1. Progression, pause, resume and a single completion callback.
    {
        HXCGUI sequence = XAnima_Create(as_handle(0x1000), 1);
        HXCGUI item = XAnima_Alpha(sequence, 240u, static_cast<BYTE>(200), 1, 0, FALSE);
        require(sequence != 0 && item != 0, "sequence and item handles were created");
        XAnimaItem_SetCallback(item, cb_alpha);
        XAnima_SetCallback(sequence, cb_completion);
        reset(g_alpha);
        reset(g_completion);
        g_completion_flag.store(-1);
        XAnima_Run(sequence, 0);
        require(wait_until([] { return g_alpha.count.load() >= 3; }, 2000),
                "the item callback reports frames");
        const float early = g_alpha.last.load();
        sleep_ms(80);
        const float later = g_alpha.last.load();
        require(later > early, "the interpolated value rises with elapsed time");
        require(early > 0.0f && later <= 200.5f, "the value stays inside the alpha range");

        XAnima_Pause(sequence);
        sleep_ms(20);
        const int frozen_count = g_alpha.count.load();
        const float frozen_value = g_alpha.last.load();
        sleep_ms(100);
        require(g_alpha.count.load() == frozen_count, "pause stops scheduler frames");
        require(g_alpha.last.load() == frozen_value, "pause freezes the interpolated value");

        XAnima_Start(sequence);
        require(wait_until([] { return g_completion.count.load() == 1; }, 3000),
                "completion callback fires after resume");
        require(g_completion_flag.load() == 1, "the completion flag is 1");
        require(near(g_alpha.last.load(), 200.0f, 0.01f), "the final alpha equals the target");
        require(g_alpha.count.load() > frozen_count, "resume produced new frames");
        sleep_ms(200);
        require(g_completion.count.load() == 1, "the completion callback fires exactly once");
    }

    // 2. Stop halts progression and suppresses completion; Start restarts it.
    {
        HXCGUI sequence = XAnima_Create(as_handle(0x2000), 1);
        HXCGUI item = XAnima_Alpha(sequence, 120u, static_cast<BYTE>(90), 1, 0, FALSE);
        XAnimaItem_SetCallback(item, cb_stop);
        XAnima_SetCallback(sequence, cb_completion);
        reset(g_stop);
        reset(g_completion);
        XAnima_Run(sequence, 0);
        require(wait_until([] { return g_stop.count.load() >= 2; }, 2000),
                "the stopped sequence first reports frames");
        XAnima_Stop(sequence);
        const int stopped_count = g_stop.count.load();
        sleep_ms(400);
        require(g_stop.count.load() == stopped_count, "stop halts scheduler frames");
        require(g_completion.count.load() == 0, "a stopped sequence does not complete");

        XAnima_Start(sequence);
        require(wait_until([] { return g_completion.count.load() == 1; }, 3000),
                "start after stop runs the sequence to completion");
    }

    // 3. Item auto-destroy, item complete-release and sequence auto-destroy.
    {
        HXCGUI sequence = XAnima_Create(as_handle(0x3000), 1);
        HXCGUI first = XAnima_Alpha(sequence, 80u, static_cast<BYTE>(40), 1, 0, FALSE);
        HXCGUI second = XAnima_Alpha(sequence, 80u, static_cast<BYTE>(80), 1, 0, FALSE);
        XAnimaItem_EnableAutoDestroy(first, TRUE);
        XAnimaItem_EnableCompleteRelease(second, TRUE);
        XAnima_EnableAutoDestroy(sequence, TRUE);
        reset(g_completion);
        XAnima_SetCallback(sequence, cb_completion);
        XAnima_Run(sequence, 0);
        require(wait_until([] { return g_completion.count.load() == 1; }, 3000),
                "the auto-destroyed sequence completed");
        require(static_cast<int>(XObj_GetType(sequence)) == -1,
                "the auto-destroyed sequence handle is withdrawn");
        require(static_cast<int>(XObj_GetType(first)) == -1,
                "the auto-destroyed item handle is withdrawn");
        require(static_cast<int>(XObj_GetType(second)) == -1,
                "the complete-release item handle is withdrawn after completion");
    }

    // 4. A group runs its members in insertion order and reports one completion.
    {
        HXCGUI group = XAnimaGroup_Create(1);
        HXCGUI first = XAnima_Create(as_handle(0x4000), 1);
        HXCGUI second = XAnima_Create(as_handle(0x5000), 1);
        HXCGUI first_item = XAnima_Alpha(first, 100u, static_cast<BYTE>(50), 1, 0, FALSE);
        HXCGUI second_item = XAnima_Alpha(second, 100u, static_cast<BYTE>(60), 1, 0, FALSE);
        require(group != 0 && first_item != 0 && second_item != 0, "group and members exist");
        XAnimaItem_SetCallback(first_item, cb_group_member);
        XAnimaItem_SetCallback(second_item, nullptr);
        XAnima_SetCallback(first, cb_member_one);
        XAnima_SetCallback(second, cb_member_two);
        XAnima_SetCallback(group, cb_group_done);
        XAnimaGroup_AddItem(group, first);
        XAnimaGroup_AddItem(group, second);
        g_group_order_count.store(0);
        reset(g_group_completion);
        XAnima_Run(group, 0);
        require(wait_until([] { return g_group_completion.count.load() == 1; }, 4000),
                "the group completed");
        require(g_group_order_count.load() == 2, "both members completed");
        require(g_group_order[0].load() == 1 && g_group_order[1].load() == 2,
                "group members complete in insertion order");
        require(near(g_group_completion.last.load(), 1.0f, 0.01f),
                "the group completion flag is 1");
    }

    // 5. Move flag, rotate centre and scale position change the reported value.
    {
        const auto make_move = [](HXCGUI sequence) {
            return XAnima_Move(sequence, 120u, 100.0f, 40.0f, 1, 0, FALSE);
        };
        const float both = run_single(make_move, cb_move, g_move, nullptr);
        const float x_only = run_single(make_move, cb_move, g_move, configure_move_x);
        const float y_only = run_single(make_move, cb_move, g_move, configure_move_y);
        require(near(both, 140.0f, 0.05f), "default move reports both axes");
        require(near(x_only, 100.0f, 0.05f), "x-only move reports the x axis");
        require(near(y_only, 40.0f, 0.05f), "y-only move reports the y axis");

        const auto make_rotate = [](HXCGUI sequence) {
            return XAnima_Rotate(sequence, 120u, 90.0f, 1, 0, FALSE);
        };
        const float plain = run_single(make_rotate, cb_rotate, g_rotate, nullptr);
        const float centred = run_single(make_rotate, cb_rotate, g_rotate, configure_rotate_center);
        require(near(plain, 90.0f, 0.05f), "a rotate item without a centre reports its angle");
        require(near(centred, 180.0f, 0.05f), "the rotate centre adds its pivot phase");

        const auto make_scale = [](HXCGUI sequence) {
            return XAnima_Scale(sequence, 120u, 2.0f, 3.0f, 1, 0, FALSE);
        };
        const float left = run_single(make_scale, cb_scale, g_scale, nullptr);
        const float top = run_single(make_scale, cb_scale, g_scale, configure_scale_top);
        require(near(left, 2.0f, 0.05f), "a left-extending scale reports the x factor");
        require(near(top, 3.0f, 0.05f), "a top-extending scale reports the y factor");
    }

    // 6. Start alone drives a sequence that was never Run.
    {
        reset(g_progress);
        reset(g_completion);
        HXCGUI sequence = XAnima_Create(as_handle(0x7000), 1);
        HXCGUI item = XAnima_Alpha(sequence, 80u, static_cast<BYTE>(30), 1, 0, FALSE);
        XAnimaItem_SetCallback(item, cb_progress);
        XAnima_SetCallback(sequence, cb_completion);
        XAnima_Start(sequence);
        require(wait_until([] { return g_completion.count.load() == 1; }, 3000),
                "Start drives a sequence without a prior Run");
        require(g_progress.count.load() >= 3, "Start produced real interpolation frames");
    }

    // 7. Invalid handles, wrong object types and NULL callbacks are safe no-ops.
    {
        const HXCGUI zero = as_handle(0);
        const HXCGUI out_of_range = as_handle(0x7fffffff);
        XAnima_Start(zero);
        XAnima_Start(out_of_range);
        XAnima_Stop(zero);
        XAnima_Stop(out_of_range);
        XAnima_Pause(zero);
        XAnima_Pause(out_of_range);
        XAnima_Run(zero, 0);
        XAnima_SetCallback(zero, nullptr);
        XAnima_SetCallback(out_of_range, cb_completion);
        XAnimaGroup_AddItem(zero, zero);
        XAnimaItem_EnableAutoDestroy(zero, TRUE);
        XAnimaItem_EnableCompleteRelease(out_of_range, TRUE);
        XAnimaItem_SetCallback(zero, nullptr);
        XAnimaItem_SetUserData(zero, 1);
        require(XAnimaItem_GetUserData(zero) == 0, "an invalid item reports zero user data");
        require(XAnimaItem_GetUserData(out_of_range) == 0,
                "an out-of-range item reports zero user data");
        XAnimaMove_SetFlag(zero, 1);
        XAnimaRotate_SetCenter(out_of_range, 1.0f, 2.0f, TRUE);
        XAnimaScale_SetPosition(zero, position_flag_center);
        require(XAnima_ReleaseEx(zero, TRUE) == 0, "ReleaseEx on an invalid object reports zero");

        // Wrong families: a sequence is not an item, an item is not a sequence,
        // and a move item is not a rotate item.
        HXCGUI sequence = XAnima_Create(as_handle(0x8000), 1);
        HXCGUI move_item = XAnima_Move(sequence, 100u, 10.0f, 20.0f, 1, 0, FALSE);
        require(XAnimaItem_GetUserData(sequence) == 0, "a sequence is not an animation item");
        XAnimaItem_SetCallback(sequence, nullptr);
        XAnimaItem_SetUserData(sequence, 5);
        XAnima_Start(move_item);
        XAnimaGroup_AddItem(move_item, sequence);
        XAnimaGroup_AddItem(sequence, move_item);
        XAnimaRotate_SetCenter(move_item, 5.0f, 5.0f, FALSE);
        XAnimaScale_SetPosition(move_item, position_flag_top);
        require(XAnima_ReleaseEx(as_handle(0x8000), FALSE) == 0,
                "ReleaseEx does not report an animation that never ran");

        // The rejected rotate/scale writers must not leak into the move item.
        reset(g_move);
        reset(g_completion);
        XAnimaItem_SetCallback(move_item, cb_move);
        XAnima_SetCallback(sequence, cb_completion);
        XAnima_Run(sequence, 0);
        require(wait_until([] { return g_completion.count.load() == 1; }, 3000),
                "the mismatched-configuration sequence still completes");
        require(near(g_move.last.load(), 30.0f, 0.05f),
                "rejected rotate/scale configuration leaves the move value untouched");
    }

    // 8. The initial 1000-slot allocation grows; group creation is a direct
    // consumer of the same registry used by image sources/frames.
    {
        const int before = XC_GetHandleCount();
        HXCGUI first = nullptr, last = nullptr;
        for (int i = 0; i < 2001; ++i) {
            last = XAnimaGroup_Create(1);
            require(last != nullptr, "group creation grows beyond initial registry capacity");
            if (i == 0) { first = last; }
        }
        require(XC_GetHandleCount() == before + 2001, "all new groups counted after growth");
        require(static_cast<int>(XObj_GetType(first)) == 132 && static_cast<int>(XObj_GetType(last)) == 132,
                "early and high group handles resolve after growth");
        std::printf("REGISTRY_GROWTH groups=2001\n");
    }

    std::printf("RESULT=%s checks=%d failures=%d\n", failures == 0 ? "PASS" : "FAIL", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
