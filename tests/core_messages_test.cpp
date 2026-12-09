// Shared real-window contract test. Only the isolated oracle loads the original.
#include "xcgui_rebuild.h"
#include "oracle_support.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <thread>
#include <type_traits>
#include <vector>

static_assert(std::is_same_v<decltype(&XC_SendMessage), LRESULT (WINAPI*)(HWINDOW, UINT, WPARAM, LPARAM)>);
static_assert(std::is_same_v<decltype(&XC_PostMessage), BOOL (WINAPI*)(HWINDOW, UINT, WPARAM, LPARAM)>);
static_assert(std::is_same_v<decltype(&XC_PostQuitMessage), void (WINAPI*)(int)>);

#define MESSAGES(X) X(XC_SendMessage) X(XC_PostMessage) X(XC_PostQuitMessage)
#define SUPPORT(X) X(XInitXCGUI) X(XExitXCGUI) X(XWnd_Create) X(XWnd_DestroyWindow) X(XWnd_GetHWND)
#define DECLARE(name) decltype(&::name) p_##name = nullptr;
MESSAGES(DECLARE)
SUPPORT(DECLARE)
#undef DECLARE
std::atomic<unsigned> calls_XC_SendMessage{0}, calls_XC_PostMessage{0}, calls_XC_PostQuitMessage{0};
#define CALL(name, ...) (++calls_##name, p_##name(__VA_ARGS__))

namespace {
using test_support::require;
namespace fs = std::filesystem;
unsigned checks = 0, failures = 0;
constexpr UINT sync_negative = WM_APP + 71, sync_positive = WM_APP + 72,
    posted = WM_APP + 73, outer = WM_APP + 74, inner = WM_APP + 75,
    cross_send = WM_APP + 76, cross_post = WM_APP + 77, destroy_message = WM_APP + 78;
constexpr WPARAM high_w = 0xfedcba9876543210ULL;
constexpr LPARAM high_l = static_cast<LPARAM>(0x87654321abcdef01ULL);
constexpr LRESULT negative_result = static_cast<LRESULT>(0xf123456789abcdefULL);
constexpr LRESULT positive_result = 0x12345678fedcba98LL;
constexpr wchar_t property[] = L"xcgui.messages.test.fixture";

void check(bool value, const char* text) {
    ++checks;
    if (!value) { ++failures; std::fprintf(stderr, "FAIL %s\n", text); }
}
struct Record { UINT message; WPARAM w; LPARAM l; DWORD thread; };
struct Window;
LRESULT CALLBACK subclass(HWND hwnd, UINT message, WPARAM w, LPARAM l);

struct Window {
    HWINDOW window = p_XWnd_Create(20, 20, 120, 80, L"message-contract", nullptr, 0);
    HWND hwnd = window ? p_XWnd_GetHWND(window) : nullptr;
    WNDPROC previous = nullptr;
    DWORD owner = GetCurrentThreadId();
    bool live = true;
    LRESULT nested_result = 0;
    std::vector<Record> records;
    Window() {
        require(window && IsWindow(hwnd), "XWnd_Create(style0) creates a real HWND");
        require(SetPropW(hwnd, property, this) != FALSE, "attach test-owned subclass context");
        previous = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hwnd, GWLP_WNDPROC,
            reinterpret_cast<LONG_PTR>(&subclass)));
        require(previous != nullptr, "preserve underlying WndProc");
    }
    ~Window() {
        // Never modify a destroyed HWND (it might already have been reused).
        if (live && IsWindow(hwnd)) {
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previous));
            RemovePropW(hwnd, property);
        }
        if (live) p_XWnd_DestroyWindow(window);
    }
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
};

LRESULT CALLBACK subclass(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    auto* state = static_cast<Window*>(GetPropW(hwnd, property));
    if (message >= sync_negative && message <= destroy_message) {
        state->records.push_back({message, w, l, GetCurrentThreadId()});
        if (message == outer) {
            state->nested_result = CALL(XC_SendMessage, state->window, inner, high_w, high_l);
            return positive_result;
        }
        if (message == destroy_message) {
            state->live = false;
            p_XWnd_DestroyWindow(state->window);
            return negative_result;
        }
        return message == sync_positive ? positive_result : negative_result;
    }
    return CallWindowProcW(state->previous, hwnd, message, w, l);
}

void record(Window& window, std::size_t index, UINT message, WPARAM w, LPARAM l, const char* label) {
    require(index < window.records.size(), "handler record exists");
    const auto& value = window.records[index];
    check(value.message == message && value.w == w && value.l == l && value.thread == window.owner,
        "exact message/64-bit payload and owner thread");
    std::printf("OBS|%s|msg=%u|w=%016llx|l=%016llx|owner=%d\n", label, value.message,
        static_cast<unsigned long long>(value.w), static_cast<unsigned long long>(value.l), value.thread == window.owner);
}

void drain() {
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        require(message.message != WM_QUIT, "no unexpected quit in UI pump");
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

struct Event {
    HANDLE handle = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    Event() { require(handle != nullptr, "create synchronization event"); }
    ~Event() { CloseHandle(handle); }
};

[[noreturn]] void fail_worker(const char* name, const char* reason) {
    std::fprintf(stderr, "RESULT=FAIL worker=%s %s\n", name, reason);
    std::fflush(stderr);
    std::fflush(stdout);
    // This standalone test owns the process. A blocked worker cannot be joined
    // or safely detached from its stack-backed fixture; avoid DLL/CRT teardown.
    TerminateProcess(GetCurrentProcess(), 1);
    std::_Exit(1);
}

template<typename Work, typename Observe>
void run_worker(const char* name, Work&& work, Observe&& observe) {
    std::thread worker([&] {
        try {
            work();
        } catch (const std::exception& error) {
            fail_worker(name, error.what());
        } catch (...) {
            fail_worker(name, "unknown worker exception");
        }
    });
    try {
        observe();
        // Wait for the thread itself, not just a completion notification: only
        // a signaled native thread handle makes the subsequent join bounded.
        const DWORD result = WaitForSingleObject(worker.native_handle(), 5000);
        if (result == WAIT_TIMEOUT) fail_worker(name, "worker did not exit within 5000 ms");
        if (result != WAIT_OBJECT_0) fail_worker(name, "worker exit wait failed");
        worker.join();
    } catch (const std::exception& error) {
        // Preserve require()/pump diagnostics before a joinable destructor can
        // call terminate. The observer may have failed while the worker blocks.
        fail_worker(name, error.what());
    } catch (...) {
        fail_worker(name, "unknown observer exception");
    }
}

void pump_until(HANDLE completed) {
    const ULONGLONG deadline = GetTickCount64() + 5000;
    for (;;) {
        const ULONGLONG now = GetTickCount64();
        require(now < deadline, "cross-thread send did not complete within 5000 ms");
        const DWORD result = MsgWaitForMultipleObjects(1, &completed, FALSE,
            static_cast<DWORD>(deadline - now), QS_ALLINPUT);
        if (result == WAIT_OBJECT_0) return;
        require(result != WAIT_TIMEOUT, "cross-thread send did not complete within 5000 ms");
        require(result == WAIT_OBJECT_0 + 1, "UI message wait failed");
        drain();
    }
}

void test_messages() {
    Window window;
    const LRESULT negative = CALL(XC_SendMessage, window.window, sync_negative, high_w, high_l);
    check(window.records.size() == 1 && negative == negative_result, "send completes synchronously with signed high-bit64 result");
    record(window, 0, sync_negative, high_w, high_l, "sync-negative");
    const LRESULT positive = CALL(XC_SendMessage, window.window, sync_positive, 0x12345678abcdef90ULL, -17);
    check(window.records.size() == 2 && positive == positive_result, "send returns exact positive64 result");
    record(window, 1, sync_positive, 0x12345678abcdef90ULL, -17, "sync-positive");
    std::printf("OBS|sync-results|negative=%016llx|positive=%016llx|calls=%zu\n",
        static_cast<unsigned long long>(negative), static_cast<unsigned long long>(positive), window.records.size());

    const BOOL first = CALL(XC_PostMessage, window.window, posted, high_w, high_l);
    const BOOL second = CALL(XC_PostMessage, window.window, posted, high_w - 1, high_l + 1);
    check(first == TRUE && second == TRUE && window.records.size() == 2, "posts enqueue without immediate callback");
    std::printf("OBS|post-enqueued|first=%d|second=%d|before=%zu\n", first, second, window.records.size());
    drain();
    check(window.records.size() == 4, "both posts delivered exactly once");
    record(window, 2, posted, high_w, high_l, "post-first");
    record(window, 3, posted, high_w - 1, high_l + 1, "post-second");
    drain();
    check(window.records.size() == 4, "second drain has no duplicate posts");

    const LRESULT nested = CALL(XC_SendMessage, window.window, outer, 19, -23);
    check(nested == positive_result && window.nested_result == negative_result && window.records.size() == 6,
        "nested send reenters safely and preserves both results");
    record(window, 4, outer, 19, -23, "nested-outer");
    record(window, 5, inner, high_w, high_l, "nested-inner");
    std::printf("OBS|nested-results|outer=%016llx|inner=%016llx\n",
        static_cast<unsigned long long>(nested), static_cast<unsigned long long>(window.nested_result));

    Event entered, completed;
    LRESULT worker_result = 0;
    DWORD worker_thread = 0;
    bool blocked = false;
    run_worker("sender", [&] {
        worker_thread = GetCurrentThreadId();
        SetEvent(entered.handle);
        worker_result = CALL(XC_SendMessage, window.window, cross_send, high_w, high_l);
        SetEvent(completed.handle);
    }, [&] {
        require(WaitForSingleObject(entered.handle, 5000) == WAIT_OBJECT_0, "sender did not reach call boundary within 5000 ms");
        blocked = WaitForSingleObject(completed.handle, 0) == WAIT_TIMEOUT;
        check(blocked && window.records.size() == 6, "worker send cannot complete before owner pumps");
        pump_until(completed.handle);
    });
    check(worker_thread != window.owner && worker_result == negative_result && window.records.size() == 7,
        "cross-thread send executes once on owner and returns result to caller");
    record(window, 6, cross_send, high_w, high_l, "cross-send");
    std::printf("OBS|cross-send-result|blocked=%d|result=%016llx|different-thread=%d\n", blocked,
        static_cast<unsigned long long>(worker_result), worker_thread != window.owner);

    BOOL cross_first = FALSE, cross_second = FALSE;
    run_worker("poster", [&] {
        cross_first = CALL(XC_PostMessage, window.window, cross_post, 0x8000000000000001ULL, -31);
        cross_second = CALL(XC_PostMessage, window.window, cross_post, 0x8000000000000002ULL, -32);
    }, [] {}); // No UI pump until both enqueue results have been observed.
    check(cross_first == TRUE && cross_second == TRUE && window.records.size() == 7,
        "cross-thread posts enqueue without worker callback");
    std::printf("OBS|cross-post-enqueued|first=%d|second=%d|before=%zu\n", cross_first, cross_second, window.records.size());
    drain();
    check(window.records.size() == 9, "cross-thread posts delivered once in order");
    record(window, 7, cross_post, 0x8000000000000001ULL, -31, "cross-post-first");
    record(window, 8, cross_post, 0x8000000000000002ULL, -32, "cross-post-second");

    const LRESULT destroyed = CALL(XC_SendMessage, window.window, destroy_message, high_w, high_l);
    check(destroyed == negative_result && !IsWindow(window.hwnd) && window.records.size() == 10,
        "handler destroys window and send returns without post-callback object access");
    record(window, 9, destroy_message, high_w, high_l, "destroy-handler");
    std::printf("OBS|destroy-result|result=%016llx|live=%d\n", static_cast<unsigned long long>(destroyed), IsWindow(window.hwnd));

#ifndef XCGUI_ORIGINAL_ORACLE
    // Deliberate existing safe-invalid contract; excluded from oracle equivalence.
    const HWINDOW invalids[]{nullptr, reinterpret_cast<HWINDOW>(std::uintptr_t{0x7ffffffe}), window.window};
    for (HWINDOW invalid : invalids) {
        check(p_XC_SendMessage(invalid, posted, high_w, high_l) == 0, "invalid send returns zero");
        check(p_XC_PostMessage(invalid, posted, high_w, high_l) == FALSE, "invalid post returns FALSE");
    }
    MSG message{};
    check(!PeekMessageW(&message, nullptr, posted, posted, PM_REMOVE), "invalid posts never create thread messages");
    std::printf("SAFETY|invalid=null,forged,stale|send=0|post=0|queued=0\n");
#endif
    // Original destruction can post WM_QUIT; drain that lifecycle effect before quit fixtures.
    MSG quit{};
    while (PeekMessageW(&quit, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE)) {}
}

void test_quit() {
    drain();
    for (const int code : {0, 37, -123456789}) {
        CALL(XC_PostQuitMessage, code);
        MSG peek{}, received{};
        require(PeekMessageW(&peek, nullptr, WM_QUIT, WM_QUIT, PM_NOREMOVE) != FALSE, "calling UI queue has WM_QUIT");
        const BOOL got = GetMessageW(&received, nullptr, 0, 0);
        check(got == 0 && received.message == WM_QUIT && received.hwnd == nullptr && received.lParam == 0 &&
            static_cast<std::uint32_t>(received.wParam) == static_cast<std::uint32_t>(code), "GetMessage0 carries supplied32 exit-code bits");
        std::printf("OBS|quit-%d|get=%d|msg=%u|code32=%08x|hwnd-null=%d|l=%lld\n", code, got, received.message,
            static_cast<unsigned>(received.wParam), received.hwnd == nullptr, static_cast<long long>(received.lParam));
        check(!PeekMessageW(&peek, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE), "expected quit consumed exactly once");
    }
    Event queued, consume;
    MSG worker_message{};
    BOOL worker_get = -1;
    DWORD worker = 0;
    BOOL leaked = FALSE;
    run_worker("quitter", [&] {
        MSG init{};
        PeekMessageW(&init, nullptr, 0, 0, PM_NOREMOVE); // Materialize this worker queue.
        worker = GetCurrentThreadId();
        CALL(XC_PostQuitMessage, -1);
        SetEvent(queued.handle);
        if (WaitForSingleObject(consume.handle, 5000) != WAIT_OBJECT_0)
            fail_worker("quitter", "UI did not release quit consumption within 5000 ms");
        MSG pending{};
        if (!PeekMessageW(&pending, nullptr, WM_QUIT, WM_QUIT, PM_NOREMOVE) || pending.message != WM_QUIT)
            fail_worker("quitter", "missing WM_QUIT before GetMessage");
        worker_get = GetMessageW(&worker_message, nullptr, 0, 0);
    }, [&] {
        require(WaitForSingleObject(queued.handle, 5000) == WAIT_OBJECT_0, "worker did not report queued quit within 5000 ms");
        MSG main_message{};
        leaked = PeekMessageW(&main_message, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE);
        SetEvent(consume.handle);
    });
    check(!leaked && worker != GetCurrentThreadId() && worker_get == 0 && worker_message.message == WM_QUIT &&
        static_cast<std::uint32_t>(worker_message.wParam) == 0xffffffffU, "worker quit stays in calling thread queue");
    std::printf("OBS|quit-worker|get=%d|msg=%u|code32=%08x|ui-quit=%d|different-thread=%d\n", worker_get,
        worker_message.message, static_cast<unsigned>(worker_message.wParam), leaked, worker != GetCurrentThreadId());
}

void check_ordinals(HMODULE module) {
    const struct { const char* name; WORD ordinal; } entries[]{
        {"XC_SendMessage", 388}, {"XC_PostMessage", 383}, {"XC_PostQuitMessage", 384}};
    for (const auto& entry : entries) {
        const FARPROC named = GetProcAddress(module, entry.name);
        check(named && named == GetProcAddress(module, MAKEINTRESOURCEA(entry.ordinal)), "exact original ordinal/name lookup");
        std::printf("ORDINAL|%s|%u|equal=%d\n", entry.name, entry.ordinal,
            named && named == GetProcAddress(module, MAKEINTRESOURCEA(entry.ordinal)));
    }
}
} // namespace

int wmain() {
    HMODULE original = nullptr;
    HANDLE pinned = INVALID_HANDLE_VALUE;
    try {
        require(test_support::absent(L"XCGUI.dll"), "original initially absent");
#ifdef XCGUI_ORIGINAL_ORACLE
        require(test_support::absent(L"XCGUI_rebuilt.dll"), "rebuilt absent in isolated oracle");
        const fs::path path(XCGUI_ORIGINAL_DLL_PATH);
        require(path.is_absolute(), "original path is absolute");
        pinned = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        require(pinned != INVALID_HANDLE_VALUE, "pin original read-only before hashing/loading");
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
        MESSAGES(BIND)
        SUPPORT(BIND)
#undef BIND
        check_ordinals(original ? original : GetModuleHandleW(L"XCGUI_rebuilt.dll"));
        require(p_XInitXCGUI(FALSE) != FALSE, "initialize real library");
        test_messages();
        test_quit();
        p_XExitXCGUI();
        check(calls_XC_SendMessage == 6 && calls_XC_PostMessage == 4 && calls_XC_PostQuitMessage == 4, "all three APIs actually invoked");
        std::printf("CALL|XC_SendMessage|count=%u\nCALL|XC_PostMessage|count=%u\nCALL|XC_PostQuitMessage|count=%u\n",
            calls_XC_SendMessage.load(), calls_XC_PostMessage.load(), calls_XC_PostQuitMessage.load());
#ifdef XCGUI_ORIGINAL_ORACLE
        require(test_support::absent(L"XCGUI_rebuilt.dll"), "oracle never loaded rebuilt image");
        require(FreeLibrary(original) != FALSE, "unload original"); original = nullptr;
        CloseHandle(pinned); pinned = INVALID_HANDLE_VALUE;
#endif
        require(test_support::absent(L"XCGUI.dll"), "original absent at process exit");
        std::printf("RESULT=%s checks=%u failures=%u\n", failures ? "FAIL" : "PASS", checks, failures);
        return failures ? 1 : 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "RESULT=FAIL %s\n", error.what());
        if (original) FreeLibrary(original);
        if (pinned != INVALID_HANDLE_VALUE) CloseHandle(pinned);
        return 1;
    }
}
