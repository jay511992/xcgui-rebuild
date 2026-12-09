// Same public-SDK consumer in rebuilt, isolated oracle, and package processes.
#include "xcgui_rebuild.h"
#include "oracle_support.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <type_traits>
#include <vector>

static_assert(std::is_same_v<decltype(&XWnd_SetTimer), UINT (WINAPI*)(HWINDOW, UINT, UINT)>);
static_assert(std::is_same_v<decltype(&XWnd_KillTimer), BOOL (WINAPI*)(HWINDOW, UINT)>);
#define TIMERS(X) X(XWnd_SetTimer) X(XWnd_KillTimer)
#define SUPPORT(X) X(XInitXCGUI) X(XExitXCGUI) X(XWnd_Create) X(XWnd_DestroyWindow) X(XWnd_GetHWND) X(XC_GetHandleCount)
#define DECLARE(name) decltype(&::name) p_##name = nullptr;
TIMERS(DECLARE)
SUPPORT(DECLARE)
#undef DECLARE
unsigned calls_XWnd_SetTimer = 0, calls_XWnd_KillTimer = 0;
#define CALL(name, ...) (++calls_##name, p_##name(__VA_ARGS__))

namespace {
using test_support::require;
namespace fs = std::filesystem;
unsigned checks = 0, failures = 0, thread_timers = 0;
constexpr wchar_t property[] = L"xcgui.timer.test.fixture";
void check(bool value, const char* reason) {
    ++checks;
    if (!value) { ++failures; std::fprintf(stderr, "FAIL %s\n", reason); }
}

struct Record { HWND hwnd; WPARAM id; LPARAM callback; DWORD thread; };
struct Window;
LRESULT CALLBACK subclass(HWND hwnd, UINT message, WPARAM w, LPARAM l);
struct Window {
    HWINDOW window = p_XWnd_Create(20, 20, 120, 80, L"timer-contract", nullptr, 0);
    HWND hwnd = window ? p_XWnd_GetHWND(window) : nullptr;
    WNDPROC previous = nullptr;
    DWORD owner = GetCurrentThreadId();
    bool live = true;
    enum Action { none, cancel, destroy } action = none;
    BOOL callback_cancel = -1;
    std::vector<Record> records;
    Window() {
        require(window && IsWindow(hwnd), "XWnd_Create(style0) creates real HWND");
        require(SetPropW(hwnd, property, this) != FALSE, "attach test-owned context");
        previous = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hwnd, GWLP_WNDPROC,
            reinterpret_cast<LONG_PTR>(&subclass)));
        require(previous != nullptr, "preserve underlying WndProc");
    }
    ~Window() {
        if (live && IsWindow(hwnd)) {
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previous));
            RemovePropW(hwnd, property);
        }
        if (live) p_XWnd_DestroyWindow(window);
    }
    std::size_t count(UINT id) const {
        return static_cast<std::size_t>(std::count_if(records.begin(), records.end(),
            [id](const Record& record) { return record.id == static_cast<WPARAM>(id); }));
    }
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
};

LRESULT CALLBACK subclass(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    auto* state = static_cast<Window*>(GetPropW(hwnd, property));
    if (message == WM_TIMER) {
        state->records.push_back({hwnd, w, l, GetCurrentThreadId()});
        if (state->action == Window::cancel) {
            state->action = Window::none;
            state->callback_cancel = CALL(XWnd_KillTimer, state->window, static_cast<UINT>(w));
        } else if (state->action == Window::destroy) {
            state->action = Window::none;
            state->live = false;
            p_XWnd_DestroyWindow(state->window);
        }
        return 0; // Test owns timer delivery, including ID0; no library handler consumes it.
    }
    return CallWindowProcW(state->previous, hwnd, message, w, l);
}

void drain() {
    const auto deadline = GetTickCount64() + 1000;
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        require(GetTickCount64() < deadline, "queue drain exceeded 1000ms (message storm)");
        if (message.message == WM_QUIT) continue; // Original last-window lifecycle.
        if (message.message == WM_TIMER && !message.hwnd) ++thread_timers;
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

template<class Predicate>
void until(Predicate predicate, DWORD timeout, const char* reason) {
    const auto deadline = GetTickCount64() + timeout;
    while (!predicate()) {
        require(GetTickCount64() < deadline, reason);
        drain();
        if (predicate()) break;
        const DWORD wait = MsgWaitForMultipleObjectsEx(0, nullptr, 10, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        require(wait == WAIT_TIMEOUT || wait == WAIT_OBJECT_0, "message wait failed");
    }
}

void pump_for(DWORD duration) {
    const auto end = GetTickCount64() + duration;
    until([&] { return GetTickCount64() >= end; }, duration + 1500, "quiet-window pump deadline");
    drain();
}

void validate_records(const Window& window) {
    check(!window.records.empty(), "at least one real WM_TIMER handler record");
    for (const auto& record : window.records)
        check(record.hwnd == window.hwnd && record.thread == window.owner && record.callback == 0 &&
            record.id <= 0xffffffffULL, "WM_TIMER exact HWND/owner/UINT ID and NULL TIMERPROC");
}

void test_ids() {
    Window window;
    for (const UINT id : {42U, 0U, 0x80000001U, 0xffffffffU}) {
        const UINT result = CALL(XWnd_SetTimer, window.window, id, 30);
        check(result == (id ? id : 1U), "SetTimer UINT result matches measured original, including ID0 result1");
        until([&] { return window.count(id) > 0; }, 3000, "ordinary/zero/high UINT ID was not delivered in 3000ms");
        const BOOL killed = CALL(XWnd_KillTimer, window.window, id);
        check(killed == TRUE, "cancel active ID succeeds");
        drain(); // Consume any already-generated messages before testing new production.
        const auto before = window.records.size();
        pump_for(120);
        check(window.records.size() == before, "cancelled ID produces no new WM_TIMER");
        std::printf("OBS|id-%08x|return=%08x|delivered=1|kill=%d|new=0|owner=1|hwnd=1|id32=1\n", id, result, killed);
    }
    validate_records(window);
    const BOOL missing = CALL(XWnd_KillTimer, window.window, 1234567U);
    const BOOL twice = CALL(XWnd_KillTimer, window.window, 0xffffffffU);
    check(missing == FALSE && twice == FALSE, "absent and second cancellation match original FALSE");
    std::printf("OBS|absent|missing=%d|second=%d\n", missing, twice);
}

void test_replace_and_independence() {
    Window first, second;
    const UINT long_result = CALL(XWnd_SetTimer, first.window, 77, 60000);
    pump_for(80);
    check(first.records.empty(), "long timer not due before replacement");
    const UINT short_result = CALL(XWnd_SetTimer, first.window, 77, 20);
    until([&] { return first.count(77) > 0; }, 3000, "same ID long-to-short replacement not delivered in 3000ms");
    const BOOL replaced_kill = CALL(XWnd_KillTimer, first.window, 77);
    drain();
    const auto replaced_count = first.records.size();
    pump_for(120);
    check(first.records.size() == replaced_count && replaced_kill == TRUE, "one kill cancels replacement");
    std::printf("OBS|replace|long=%u|short=%u|delivered=1|kill=%d|new=0\n", long_result, short_result, replaced_kill);

    const UINT a = CALL(XWnd_SetTimer, first.window, 101, 20);
    const UINT b = CALL(XWnd_SetTimer, second.window, 101, 20);
    const UINT c = CALL(XWnd_SetTimer, first.window, 102, 20);
    until([&] { return first.count(101) && first.count(102) && second.count(101); }, 3000,
        "two windows / different IDs not independently delivered in 3000ms");
    std::printf("OBS|parallel|a=%u|b=%u|c=%u|all-delivered=1\n", a, b, c);
    const BOOL kill_a = CALL(XWnd_KillTimer, first.window, 101);
    drain();
    const auto stopped = first.count(101), live_b = second.count(101), live_c = first.count(102);
    until([&] { return second.count(101) > live_b && first.count(102) > live_c; }, 3000,
        "cancelling one window/ID stopped independent timers");
    check(first.count(101) == stopped, "cancelled window/ID stays stopped while others fire");
    const BOOL kill_b = CALL(XWnd_KillTimer, second.window, 101);
    const BOOL kill_c = CALL(XWnd_KillTimer, first.window, 102);
    check(kill_a == TRUE && kill_b == TRUE && kill_c == TRUE, "all independent timers cancel");
    std::printf("OBS|independence|stopped=1|other-window=1|other-id=1|kills=%d,%d,%d\n", kill_a, kill_b, kill_c);
    validate_records(first); validate_records(second);
}

void test_queued_and_callbacks() {
    Window window;
    const UINT result = CALL(XWnd_SetTimer, window.window, 201, 20);
    MSG queued{};
    const auto deadline = GetTickCount64() + 3000;
    // PM_NOREMOVE forces WM_TIMER generation but deliberately does not dispatch it.
    while (!PeekMessageW(&queued, window.hwnd, WM_TIMER, WM_TIMER, PM_NOREMOVE)) {
        require(GetTickCount64() < deadline, "WM_TIMER not generated for pending-message fixture in 3000ms");
        Sleep(1);
    }
    check(queued.hwnd == window.hwnd && queued.wParam == 201 && window.records.empty(), "pending timer not yet dispatched");
    const BOOL killed = CALL(XWnd_KillTimer, window.window, 201);
    MSG retained{};
    const BOOL got = PeekMessageW(&retained, window.hwnd, WM_TIMER, WM_TIMER, PM_REMOVE);
    check(got && retained.wParam == 201 && retained.hwnd == window.hwnd, "KillTimer retains already-generated message");
    if (got) DispatchMessageW(&retained);
    check(window.count(201) == 1, "retained timer dispatches once after cancellation");
    std::printf("OBS|queued|return=%u|kill=%d|retained=%d|dispatched=1\n", result, killed, got);
    drain();
    const auto before = window.records.size();
    pump_for(160);
    check(window.records.size() == before, "after pending message consumption no new timer is generated");
    std::printf("OBS|cancel-new|new=0\n");

    window.action = Window::cancel;
    const UINT cancel_result = CALL(XWnd_SetTimer, window.window, 202, 20);
    until([&] { return window.count(202) > 0; }, 3000, "callback cancellation not reached in 3000ms");
    drain();
    const auto after_cancel = window.records.size();
    pump_for(160);
    check(window.callback_cancel == TRUE && window.records.size() == after_cancel, "callback cancellation stops new messages");
    std::printf("OBS|callback-cancel|return=%u|kill=%d|new=0\n", cancel_result, window.callback_cancel);

    window.action = Window::destroy;
    const UINT destroy_result = CALL(XWnd_SetTimer, window.window, 203, 20);
    const UINT pending_result = CALL(XWnd_SetTimer, window.window, 204, 1000);
    until([&] { return !window.live; }, 3000, "callback destruction not reached in 3000ms");
    check(!IsWindow(window.hwnd), "callback destroys real HWND");
    drain();
    const auto after_destroy = window.records.size();
    pump_for(1200); // Covers the second timer's due time after its HWND was destroyed.
    check(window.records.size() == after_destroy && window.count(204) == 0, "destroyed HWND produces no new timers");
    std::printf("OBS|callback-destroy|return=%u|pending=%u|live=0|new=0\n", destroy_result, pending_result);
    validate_records(window);
#ifndef XCGUI_ORIGINAL_ORACLE
    for (HWINDOW invalid : {static_cast<HWINDOW>(nullptr), reinterpret_cast<HWINDOW>(std::uintptr_t{0x7ffffffe}), window.window}) {
        check(p_XWnd_SetTimer(invalid, 0xf1234567U, 10) == 0, "invalid SetTimer returns zero");
        check(p_XWnd_KillTimer(invalid, 0xf1234567U) == FALSE, "invalid KillTimer returns FALSE");
    }
    pump_for(120);
    check(thread_timers == 0, "invalid windows never create thread timers");
    std::printf("SAFETY|invalid=null,forged,stale|set=0|kill=0|thread-timers=0\n");
#endif
}

void check_ordinals(HMODULE module) {
    const struct { const char* name; WORD ordinal; } entries[]{
        {"XWnd_SetTimer", 1958}, {"XWnd_KillTimer", 1924}};
    for (const auto& entry : entries) {
        const FARPROC named = GetProcAddress(module, entry.name);
        const bool equal = named && named == GetProcAddress(module, MAKEINTRESOURCEA(entry.ordinal));
        check(equal, "exact original ordinal/name lookup");
        std::printf("ORDINAL|%s|%u|equal=%d\n", entry.name, entry.ordinal, equal);
    }
}
} // namespace

int wmain() {
    HMODULE original = nullptr;
#ifdef XCGUI_ORIGINAL_ORACLE
    HANDLE pinned = INVALID_HANDLE_VALUE;
#endif
    try {
        require(test_support::absent(L"XCGUI.dll"), "original initially absent");
#ifdef XCGUI_ORIGINAL_ORACLE
        require(test_support::absent(L"XCGUI_rebuilt.dll"), "rebuilt absent in isolated oracle");
        const fs::path path(XCGUI_ORIGINAL_DLL_PATH);
        require(path.is_absolute(), "original path is absolute");
        pinned = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        require(pinned != INVALID_HANDLE_VALUE, "pin original read-only before identity/load");
        const auto hash = test_support::digest_file(path);
        require(hash == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "pinned original SHA256");
        original = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        wchar_t loaded[32768]{};
        require(original && GetModuleFileNameW(original, loaded, 32768) && fs::equivalent(path, loaded), "load exact original absolute path");
        std::printf("ORIGINAL_LOAD|sha256=%s|path=%s\n", hash.c_str(), path.u8string().c_str());
#define BIND(name) p_##name = reinterpret_cast<decltype(&::name)>(GetProcAddress(original, #name)); require(p_##name != nullptr, "resolve " #name);
#else
#define BIND(name) p_##name = &::name;
#endif
        TIMERS(BIND)
        SUPPORT(BIND)
#undef BIND
        check_ordinals(original ? original : GetModuleHandleW(L"XCGUI_rebuilt.dll"));
        require(p_XInitXCGUI(FALSE) != FALSE, "initialize real library");
        { Window warmup; } // Account for lazy per-process window setup before resource baseline.
        drain();
        const auto handles = p_XC_GetHandleCount();
        const DWORD users = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        DWORD process_handles = 0;
        require(GetProcessHandleCount(GetCurrentProcess(), &process_handles) != FALSE, "process handle baseline");
        test_ids();
        test_replace_and_independence();
        test_queued_and_callbacks();
        drain();
        DWORD final_handles = 0;
        require(GetProcessHandleCount(GetCurrentProcess(), &final_handles) != FALSE, "process handle final");
        const bool xc_restored = p_XC_GetHandleCount() == handles;
        const bool user_restored = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS) == users;
        const bool process_restored = final_handles == process_handles;
        check(xc_restored && user_restored && process_restored && thread_timers == 0, "all work ended and XC/USER/process handles restored");
        std::printf("OBS|cleanup|xc=%d|user=%d|process=%d|thread-timers=%u\n", xc_restored, user_restored, process_restored, thread_timers);
        p_XExitXCGUI();
        check(calls_XWnd_SetTimer == 13 && calls_XWnd_KillTimer == 12, "both APIs actually invoked in every shared scenario");
        std::printf("CALL|XWnd_SetTimer|count=%u\nCALL|XWnd_KillTimer|count=%u\n", calls_XWnd_SetTimer, calls_XWnd_KillTimer);
#ifdef XCGUI_ORIGINAL_ORACLE
        require(test_support::absent(L"XCGUI_rebuilt.dll"), "oracle never loaded rebuilt image");
        require(FreeLibrary(original) != FALSE, "unload original"); original = nullptr;
        CloseHandle(pinned); pinned = INVALID_HANDLE_VALUE;
#endif
        require(test_support::absent(L"XCGUI.dll"), "original absent at process exit");
        std::printf("RESULT=%s checks=%u failures=%u\n", failures ? "FAIL" : "PASS", checks, failures);
        return failures ? 1 : 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "RESULT=FAIL window-timers %s (win32=%lu)\n", error.what(), GetLastError());
        // This standalone fixture owns the process. Avoid failure-path library teardown.
        std::fflush(stdout); std::fflush(stderr);
        TerminateProcess(GetCurrentProcess(), 1);
        return 1;
    }
}
