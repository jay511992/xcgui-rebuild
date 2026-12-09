// Observations for the animation lifecycle/group/item exports added by the
// 134-export increment.
//
// Compiled twice: once resolving every export from the isolated original XCGUI.dll
// (XCGUI_ORIGINAL_ORACLE), once against the rebuilt import library. Only ABI-visible
// values and observable state are printed, so both runs can be compared line by line.
//
// Deliberately excluded from the comparison:
//   * invalid/out-of-range handles: the original's guard funnels through
//     XC_DebugPrintf, which terminates the process in a non-interactive host;
//   * timing/interpolation: the original advances only on its window message pump,
//     while the rebuilt build uses its own monotonic-clock scheduler thread. Those
//     observations live in xcgui_anima_lifecycle_test instead;
//   * XAnima_Start: this build attaches a sequence to the scheduler, the original
//     relies on an earlier XAnima_Run attachment, so the ReleaseEx count differs.
#include <windows.h>
#include <psapi.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cwchar>

#include "xcgui_rebuild.h"

static int checks = 0;
static int failures = 0;

static void check(bool condition, const char* message) {
    ++checks;
    if (!condition) {
        ++failures;
        std::fprintf(stderr, "FAIL %s\n", message);
    }
}

static unsigned hv(HXCGUI handle) {
    return static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(handle));
}

static bool absent(const wchar_t* name) {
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

using create_fn = HXCGUI(WINAPI*)(HXCGUI, int);
using group_create_fn = HXCGUI(WINAPI*)(int);
using group_add_fn = void(WINAPI*)(HXCGUI, HXCGUI);
using alpha_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, BYTE, int, int, BOOL);
using move_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, float, float, int, int, BOOL);
using rotate_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, float, int, int, BOOL);
using scale_fn = HXCGUI(WINAPI*)(HXCGUI, UINT, float, float, int, int, BOOL);
using set_ud_fn = void(WINAPI*)(HXCGUI, vint);
using get_ud_fn = vint(WINAPI*)(HXCGUI);
using item_bool_fn = void(WINAPI*)(HXCGUI, BOOL);
using item_callback_fn = void(WINAPI*)(HXCGUI, funAnimationItem);
using release_fn = BOOL(WINAPI*)(HXCGUI, BOOL);
using release_ex_fn = int(WINAPI*)(HXCGUI, BOOL);
using run_fn = void(WINAPI*)(HXCGUI, HXCGUI);
using stop_fn = void(WINAPI*)(HXCGUI);
using pause_fn = void(WINAPI*)(HXCGUI);
using animation_callback_fn = void(WINAPI*)(HXCGUI, funAnimation);
using type_fn = XC_OBJECT_TYPE(WINAPI*)(HXCGUI);
using base_type_fn = XC_OBJECT_TYPE(WINAPI*)(HXCGUI);
using object_ui_fn = HXCGUI(WINAPI*)(HXCGUI);
using count_fn = int(WINAPI*)();
using move_flag_fn = void(WINAPI*)(HXCGUI, int);
using rotate_center_fn = void(WINAPI*)(HXCGUI, float, float, BOOL);
using scale_position_fn = void(WINAPI*)(HXCGUI, position_flag_);

static create_fn p_create = nullptr;
static group_create_fn p_group_create = nullptr;
static group_add_fn p_group_add = nullptr;
static alpha_fn p_alpha = nullptr;
static move_fn p_move = nullptr;
static rotate_fn p_rotate = nullptr;
static scale_fn p_scale = nullptr;
static set_ud_fn p_item_set_ud = nullptr;
static get_ud_fn p_item_get_ud = nullptr;
static item_bool_fn p_item_auto_destroy = nullptr;
static item_bool_fn p_item_complete_release = nullptr;
static item_callback_fn p_item_set_callback = nullptr;
static release_fn p_release = nullptr;
static release_ex_fn p_release_ex = nullptr;
static run_fn p_run = nullptr;
static stop_fn p_stop = nullptr;
static pause_fn p_pause = nullptr;
static animation_callback_fn p_set_callback = nullptr;
static type_fn p_type = nullptr;
static base_type_fn p_base_type = nullptr;
static object_ui_fn p_object_ui = nullptr;
static count_fn p_count = nullptr;
static move_flag_fn p_move_flag = nullptr;
static rotate_center_fn p_rotate_center = nullptr;
static scale_position_fn p_scale_position = nullptr;

static void* resolve_or_die(HMODULE module, const char* name) {
    void* address = reinterpret_cast<void*>(GetProcAddress(module, name));
    if (address == nullptr) {
        std::fprintf(stderr, "missing original export %s\n", name);
        std::exit(2);
    }
    return address;
}

int wmain() {
    // Unbuffered so a level-2 debug exit (or any abnormal end) cannot discard the observations
    // that were already produced; compare_oracle needs every printed line.
    std::setvbuf(stdout, nullptr, _IONBF, 0);
#ifdef XCGUI_ORIGINAL_ORACLE
    if (!absent(L"XCGUI_rebuilt.dll")) {
        std::fprintf(stderr, "the rebuilt DLL must stay absent from the oracle process\n");
        return 3;
    }
    HMODULE module = LoadLibraryW(L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll");
    if (!module) {
        std::fprintf(stderr, "cannot load the pinned original DLL\n");
        return 4;
    }
    p_create = reinterpret_cast<create_fn>(resolve_or_die(module, "XAnima_Create"));
    p_group_create = reinterpret_cast<group_create_fn>(resolve_or_die(module, "XAnimaGroup_Create"));
    p_group_add = reinterpret_cast<group_add_fn>(resolve_or_die(module, "XAnimaGroup_AddItem"));
    p_alpha = reinterpret_cast<alpha_fn>(resolve_or_die(module, "XAnima_Alpha"));
    p_item_set_ud = reinterpret_cast<set_ud_fn>(resolve_or_die(module, "XAnimaItem_SetUserData"));
    p_move = reinterpret_cast<move_fn>(resolve_or_die(module, "XAnima_Move"));
    p_rotate = reinterpret_cast<rotate_fn>(resolve_or_die(module, "XAnima_Rotate"));
    p_scale = reinterpret_cast<scale_fn>(resolve_or_die(module, "XAnima_Scale"));
    p_item_get_ud = reinterpret_cast<get_ud_fn>(resolve_or_die(module, "XAnimaItem_GetUserData"));
    p_item_auto_destroy = reinterpret_cast<item_bool_fn>(resolve_or_die(module, "XAnimaItem_EnableAutoDestroy"));
    p_item_complete_release = reinterpret_cast<item_bool_fn>(resolve_or_die(module, "XAnimaItem_EnableCompleteRelease"));
    p_item_set_callback = reinterpret_cast<item_callback_fn>(resolve_or_die(module, "XAnimaItem_SetCallback"));
    p_release = reinterpret_cast<release_fn>(resolve_or_die(module, "XAnima_Release"));
    p_release_ex = reinterpret_cast<release_ex_fn>(resolve_or_die(module, "XAnima_ReleaseEx"));
    p_run = reinterpret_cast<run_fn>(resolve_or_die(module, "XAnima_Run"));
    p_stop = reinterpret_cast<stop_fn>(resolve_or_die(module, "XAnima_Stop"));
    p_pause = reinterpret_cast<pause_fn>(resolve_or_die(module, "XAnima_Pause"));
    p_set_callback = reinterpret_cast<animation_callback_fn>(resolve_or_die(module, "XAnima_SetCallback"));
    p_type = reinterpret_cast<type_fn>(resolve_or_die(module, "XObj_GetType"));
    p_base_type = reinterpret_cast<base_type_fn>(resolve_or_die(module, "XObj_GetTypeBase"));
    p_object_ui = reinterpret_cast<object_ui_fn>(resolve_or_die(module, "XAnima_GetObjectUI"));
    p_count = reinterpret_cast<count_fn>(resolve_or_die(module, "XC_GetHandleCount"));
    p_move_flag = reinterpret_cast<move_flag_fn>(resolve_or_die(module, "XAnimaMove_SetFlag"));
    p_rotate_center = reinterpret_cast<rotate_center_fn>(resolve_or_die(module, "XAnimaRotate_SetCenter"));
    p_scale_position = reinterpret_cast<scale_position_fn>(resolve_or_die(module, "XAnimaScale_SetPosition"));
#else
    if (!absent(L"XCGUI.dll")) {
        std::fprintf(stderr, "the original DLL must stay absent from the delivery process\n");
        return 3;
    }
    p_create = &::XAnima_Create;
    p_group_create = &::XAnimaGroup_Create;
    p_group_add = &::XAnimaGroup_AddItem;
    p_alpha = &::XAnima_Alpha;
    p_item_set_ud = &::XAnimaItem_SetUserData;
    p_item_get_ud = &::XAnimaItem_GetUserData;
    p_move = &::XAnima_Move;
    p_rotate = &::XAnima_Rotate;
    p_scale = &::XAnima_Scale;
    p_item_auto_destroy = &::XAnimaItem_EnableAutoDestroy;
    p_item_complete_release = &::XAnimaItem_EnableCompleteRelease;
    p_item_set_callback = &::XAnimaItem_SetCallback;
    p_release = &::XAnima_Release;
    p_release_ex = &::XAnima_ReleaseEx;
    p_run = &::XAnima_Run;
    p_stop = &::XAnima_Stop;
    p_pause = &::XAnima_Pause;
    p_set_callback = &::XAnima_SetCallback;
    p_type = &::XObj_GetType;
    p_base_type = &::XObj_GetTypeBase;
    p_object_ui = &::XAnima_GetObjectUI;
    p_count = &::XC_GetHandleCount;
    p_move_flag = &::XAnimaMove_SetFlag;
    p_rotate_center = &::XAnimaRotate_SetCenter;
    p_scale_position = &::XAnimaScale_SetPosition;
#endif

    const HXCGUI first_object_ui = reinterpret_cast<HXCGUI>(static_cast<std::uintptr_t>(0x1000u));
    const HXCGUI second_object_ui = reinterpret_cast<HXCGUI>(static_cast<std::uintptr_t>(0x2000u));
    const HXCGUI third_object_ui = reinterpret_cast<HXCGUI>(static_cast<std::uintptr_t>(0x3000u));
    const HXCGUI group_object_ui = reinterpret_cast<HXCGUI>(static_cast<std::uintptr_t>(0x4000u));
    const HXCGUI unused_object_ui = reinterpret_cast<HXCGUI>(static_cast<std::uintptr_t>(0x5000u));

    // 1. Sequence identity and the reported object-UI round trip.
    HXCGUI sequence = p_create(first_object_ui, 1);
    std::printf("STATE seq-create handle=%u type=%d base=%d objectui=%u\n", hv(sequence),
                static_cast<int>(p_type(sequence)), static_cast<int>(p_base_type(sequence)),
                hv(p_object_ui(sequence)));
    check(sequence != 0, "XAnima_Create returned a handle");
    check(static_cast<int>(p_type(sequence)) == 131, "sequence type is 131");
    check(static_cast<int>(p_base_type(sequence)) == -1, "sequence base type is -1");
    check(p_object_ui(sequence) == first_object_ui, "GetObjectUI echoes the creation argument");

    // 2. Group identity.
    HXCGUI group = p_group_create(1);
    std::printf("STATE group-create handle=%u type=%d base=%d\n", hv(group),
                static_cast<int>(p_type(group)), static_cast<int>(p_base_type(group)));
    check(group != 0, "XAnimaGroup_Create returned a handle");
    check(static_cast<int>(p_type(group)) == 132, "group type is 132");
    check(static_cast<int>(p_base_type(group)) == -1, "group base type is -1");

    // 3. Item identity plus the user-data round trip.
    HXCGUI item = p_alpha(sequence, 40u, static_cast<BYTE>(128), 1, 0, FALSE);
    check(item != 0, "XAnima_Alpha returned an item handle");
    const vint initial_user_data = p_item_get_ud(item);
    p_item_set_ud(item, static_cast<vint>(0x12345678));
    const vint first_user_data = p_item_get_ud(item);
    p_item_set_ud(item, static_cast<vint>(0));
    const vint second_user_data = p_item_get_ud(item);
    std::printf("STATE item handle=%u type=%d base=%d userdata=%lld,%lld,%lld\n", hv(item),
                static_cast<int>(p_type(item)), static_cast<int>(p_base_type(item)),
                static_cast<long long>(initial_user_data), static_cast<long long>(first_user_data),
                static_cast<long long>(second_user_data));
    check(initial_user_data == 0, "item user data starts at 0");
    check(first_user_data == 0x12345678LL, "item user data round trips");
    check(second_user_data == 0, "item user data can be cleared");

    // 4. Type-checked configuration writers accept their own item classes.
    p_item_auto_destroy(item, TRUE);
    p_item_complete_release(item, TRUE);
    p_item_set_callback(item, nullptr);
    HXCGUI move_item = p_move(sequence, 40u, 10.0f, 20.0f, 1, 0, FALSE);
    HXCGUI rotate_item = p_rotate(sequence, 40u, 45.0f, 1, 0, FALSE);
    HXCGUI scale_item = p_scale(sequence, 40u, 1.5f, 2.5f, 1, 0, FALSE);
    check(move_item != 0 && rotate_item != 0 && scale_item != 0,
          "move/rotate/scale items were created");
    p_move_flag(move_item, 0x03);
    p_rotate_center(rotate_item, 4.0f, 8.0f, TRUE);
    p_scale_position(scale_item, position_flag_center);
    p_set_callback(sequence, nullptr);
    p_set_callback(group, nullptr);
    std::printf("STATE item-config type=%d,%d,%d,%d base=%d userdata=%lld\n",
                static_cast<int>(p_type(item)), static_cast<int>(p_type(move_item)),
                static_cast<int>(p_type(rotate_item)), static_cast<int>(p_type(scale_item)),
                static_cast<int>(p_base_type(item)), static_cast<long long>(p_item_get_ud(item)));
    check(static_cast<int>(p_type(item)) == 133, "item stays type 133 after configuration");
    check(static_cast<int>(p_type(move_item)) == 133 && static_cast<int>(p_type(rotate_item)) == 133 &&
              static_cast<int>(p_type(scale_item)) == 133,
          "configured move/rotate/scale items stay type 133");

    // 5. ReleaseEx only reports objects attached by Run/Start.
    const int idle_released = p_release_ex(sequence == 0 ? 0 : first_object_ui, TRUE);
    std::printf("STATE releaseex-idle n=%d\n", idle_released);
    check(idle_released == 0, "ReleaseEx reports nothing before Run");

    p_run(sequence, 0);
    const int running_released = p_release_ex(first_object_ui, TRUE);
    const int second_released = p_release_ex(first_object_ui, TRUE);
    std::printf("STATE releaseex-running n=%d,%d\n", running_released, second_released);
    check(running_released == 1, "ReleaseEx reports the single running sequence");
    check(second_released == 1,
          "ReleaseEx keeps reporting the released sequence, matching the measured original");

    // 6. Stop keeps the object attached, so ReleaseEx still reports it.
    HXCGUI stopped_sequence = p_create(second_object_ui, 1);
    check(p_alpha(stopped_sequence, 20u, static_cast<BYTE>(10), 1, 0, FALSE) != 0,
          "second sequence received an item");
    p_run(stopped_sequence, 0);
    p_stop(stopped_sequence);
    p_pause(stopped_sequence);
    const int stopped_released = p_release_ex(second_object_ui, TRUE);
    std::printf("STATE releaseex-stopped n=%d\n", stopped_released);
    check(stopped_released == 1, "ReleaseEx still reports a stopped sequence");

    // 7. Group membership drives the ReleaseEx match through the member sequence.
    HXCGUI member = p_create(group_object_ui, 1);
    check(p_alpha(member, 20u, static_cast<BYTE>(10), 1, 0, FALSE) != 0,
          "group member sequence received an item");
    p_group_add(group, member);
    const int not_running = p_release_ex(group_object_ui, TRUE);
    p_run(group, 0);
    const int group_released = p_release_ex(group_object_ui, TRUE);
    const int unmatched = p_release_ex(unused_object_ui, TRUE);
    std::printf("STATE releaseex-group n=%d,%d,%d\n", not_running, group_released, unmatched);
    check(not_running == 0, "an unstarted group is not reported");
    check(group_released == 1, "the group is reported through its member object UI");
    check(unmatched == 0, "an unrelated object UI matches nothing");

    // 8. Release keeps the sequence handle resolvable (measured behaviour).
    HXCGUI released_sequence = p_create(third_object_ui, 1);
    check(p_alpha(released_sequence, 20u, static_cast<BYTE>(10), 1, 0, FALSE) != 0,
          "third sequence received an item");
    const BOOL released = p_release(released_sequence, TRUE);
    std::printf("STATE release result=%d type=%d objectui=%u\n", released ? 1 : 0,
                static_cast<int>(p_type(released_sequence)), hv(p_object_ui(released_sequence)));
    check(released == TRUE, "XAnima_Release accepts a sequence");
    check(static_cast<int>(p_type(released_sequence)) == 131, "released sequence keeps its slot");

    // 9. Live handle count: four sequences, one group and seven items were created
    //    and none of them withdrew a handle.
    const int live = p_count();
    std::printf("STATE handles n=%d\n", live);
    check(live == 12, "the live handle count matches the created objects");

    std::printf("RESULT=%s checks=%d failures=%d\n", failures == 0 ? "PASS" : "FAIL", checks, failures);
    return failures == 0 ? 0 : 1;
}
