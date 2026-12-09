// Debug-output observations for the four XDebug_* exports.
//
// Compiled twice: once against the rebuilt import library, once resolving the exports
// from the isolated original XCGUI.dll. Every observation is the exact byte sequence
// that reached the DBWIN debug-output buffer, so both processes can be compared byte
// for byte without a debugger.
//
// Excluded from the comparison (documented in docs/VERIFICATION-138.md):
//   * NULL inputs: the original dereferences them, the rebuilt build returns safely;
//   * the level >= 2 fatal branch: it terminates the process, so it runs only in a
//     child process of the rebuilt build.
#include <windows.h>
#include <psapi.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <deque>
#include <mutex>
#include <string>

#include "xcgui_rebuild.h"
#include "xcgui_undocumented.h"

namespace {

int checks = 0;
int failures = 0;

void check(bool condition, const char* message) {
    ++checks;
    if (!condition) {
        ++failures;
        std::printf("FAIL %s\n", message);
    }
}

std::string to_hex(const std::string& text) {
    static const char* digits = "0123456789abcdef";
    std::string result;
    result.reserve(text.size() * 2);
    for (unsigned char byte : text) {
        result.push_back(digits[byte >> 4]);
        result.push_back(digits[byte & 0x0F]);
    }
    return result;
}

// Minimal DBWIN reader: OutputDebugString writes pid + NUL-terminated bytes into the
// session-wide DBWIN_BUFFER and signals DBWIN_DATA_READY when no debugger is attached.
class DebugCapture {
public:
    bool start() {
        mapping_ = ::CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 4096,
                                        L"DBWIN_BUFFER");
        if (mapping_ == nullptr) {
            return false;
        }
        ready_ = ::CreateEventW(nullptr, FALSE, FALSE, L"DBWIN_BUFFER_READY");
        data_ = ::CreateEventW(nullptr, FALSE, FALSE, L"DBWIN_DATA_READY");
        if (ready_ == nullptr || data_ == nullptr) {
            return false;
        }
        ::SetEvent(ready_);
        thread_ = ::CreateThread(nullptr, 0, &DebugCapture::entry, this, 0, nullptr);
        return thread_ != nullptr;
    }

    std::string take(int timeout_ms) {
        const ULONGLONG start = ::GetTickCount64();
        while (::GetTickCount64() - start < static_cast<ULONGLONG>(timeout_ms)) {
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                if (!queue_.empty()) {
                    std::string message = std::move(queue_.front());
                    queue_.pop_front();
                    return message;
                }
            }
            ::Sleep(2);
        }
        return std::string();
    }

    void drain() {
        const std::lock_guard<std::mutex> lock(mutex_);
        queue_.clear();
    }

private:
    static DWORD WINAPI entry(LPVOID self) {
        return static_cast<DebugCapture*>(self)->run();
    }

    DWORD run() {
        while (!stopping_.load()) {
            if (::WaitForSingleObject(data_, 20) != WAIT_OBJECT_0) {
                continue;
            }
            const char* view = static_cast<const char*>(::MapViewOfFile(mapping_, FILE_MAP_READ, 0, 0, 4096));
            if (view != nullptr) {
                DWORD owner = 0;
                std::memcpy(&owner, view, sizeof(owner));
                // The DBWIN buffer is session wide: ignore other processes' messages.
                if (owner == ::GetCurrentProcessId()) {
                    std::string message(view + sizeof(DWORD));
                    const std::lock_guard<std::mutex> lock(mutex_);
                    queue_.push_back(std::move(message));
                }
                ::UnmapViewOfFile(view);
            }
            ::SetEvent(ready_);
        }
        return 0;
    }

    HANDLE mapping_ = nullptr;
    HANDLE ready_ = nullptr;
    HANDLE data_ = nullptr;
    HANDLE thread_ = nullptr;
    std::mutex mutex_;
    std::deque<std::string> queue_;
    std::atomic<bool> stopping_{false};
};

using debug_a_fn = void(WINAPI*)(const char*);
using debug_w_fn = void(WINAPI*)(const wchar_t*);
using debug_print_fn = DWORD(WINAPI*)(int, const char*);
using debug_flag_fn = void(WINAPI*)(int);

debug_a_fn p_output_a = nullptr;
debug_w_fn p_output_w = nullptr;
debug_print_fn p_print = nullptr;
debug_flag_fn p_set_utf8 = nullptr;

void* resolve_or_die(HMODULE module, const char* name) {
    void* address = reinterpret_cast<void*>(::GetProcAddress(module, name));
    if (address == nullptr) {
        std::fprintf(stderr, "missing original export %s\n", name);
        std::exit(2);
    }
    return address;
}

bool absent(const wchar_t* name) {
    if (::GetModuleHandleW(name)) {
        return false;
    }
    HMODULE modules[1024]{};
    DWORD needed = 0;
    if (!::EnumProcessModules(::GetCurrentProcess(), modules, sizeof(modules), &needed) ||
        needed > sizeof(modules)) {
        return false;
    }
    for (std::size_t index = 0; index < needed / sizeof(HMODULE); ++index) {
        wchar_t path[32768]{};
        if (!::GetModuleFileNameW(modules[index], path, 32768)) {
            return false;
        }
        const wchar_t* base = std::wcsrchr(path, L'\\');
        if (_wcsicmp(base ? base + 1 : path, name) == 0) {
            return false;
        }
    }
    return true;
}
std::string observe(DebugCapture& capture, const char* label, void (*emit)()) {
    capture.drain();
    emit();
    const std::string message = capture.take(2000);
    std::printf("DEBUG|%s|%s\n", label, to_hex(message).c_str());
    return message;
}

#ifndef XCGUI_ORIGINAL_ORACLE
int run_fatal_child(const wchar_t* self) {
    std::wstring command = L"\"";
    command += self;
    command += L"\" --fatal";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!::CreateProcessW(nullptr, &command[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                          &startup, &process)) {
        std::printf("DEBUG|fatal-child|create-failed\n");
        check(false, "the fatal child process was created");
        return 0;
    }
    ::WaitForSingleObject(process.hProcess, 10000);
    DWORD code = 0xFFFFFFFFu;
    ::GetExitCodeProcess(process.hProcess, &code);
    ::CloseHandle(process.hThread);
    ::CloseHandle(process.hProcess);
    check(code == 0, "level >= 2 terminates the process with code 0");
    return 0;
}
#endif

} // namespace

int wmain(int argc, wchar_t** argv) {
    if (!absent(L"XCGUI.dll")) {
        std::printf("FAIL the original XCGUI.dll must not be loaded by the delivery test\n");
        return 3;
    }
#ifdef XCGUI_ORIGINAL_ORACLE
    if (!absent(L"XCGUI_rebuilt.dll")) {
        std::printf("FAIL the rebuilt DLL must stay absent from the oracle process\n");
        return 3;
    }
    HMODULE module = ::LoadLibraryW(L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll");
    if (!module) {
        std::printf("FAIL the pinned original DLL could not be loaded\n");
        return 4;
    }
    p_output_a = reinterpret_cast<debug_a_fn>(resolve_or_die(module, "XDebug_OutputDebugStringA"));
    p_output_w = reinterpret_cast<debug_w_fn>(resolve_or_die(module, "XDebug_OutputDebugStringW"));
    p_print = reinterpret_cast<debug_print_fn>(resolve_or_die(module, "XDebug_Print"));
    p_set_utf8 = reinterpret_cast<debug_flag_fn>(resolve_or_die(module, "XDebug_Set_OutputDebugString_UTF8"));
#else
    if (argc > 1 && std::wcscmp(argv[1], L"--fatal") == 0) {
        XDebug_Print(2, "dbg-fatal");
        std::printf("RESULT=FAIL the fatal branch returned\n");
        return 1;
    }
    p_output_a = &::XDebug_OutputDebugStringA;
    p_output_w = &::XDebug_OutputDebugStringW;
    p_print = &::XDebug_Print;
    p_set_utf8 = &::XDebug_Set_OutputDebugString_UTF8;
#endif

    DebugCapture capture;
    if (!capture.start()) {
        std::printf("FAIL the DBWIN capture buffer could not be created\n");
        return 5;
    }

    p_set_utf8(0);
    observe(capture, "a-off", [] { p_output_a("dbg-a-off"); });
    observe(capture, "w-off", [] { p_output_w(L"dbg-w-off"); });

    p_set_utf8(1);
    // Measured: the A form emits nothing while UTF-8 mode is on (the conversion result
    // in the original binary is dead code), so the capture must stay empty.
    check(observe(capture, "a-on", [] { p_output_a("dbg-a-on"); }).empty(),
          "the A form emits nothing while UTF-8 mode is on");
    observe(capture, "w-on", [] { p_output_w(L"dbg-w-on"); });
    observe(capture, "w-on-cjk", [] { p_output_w(L"dbg-\u4E2D-\u00E9"); });
    p_set_utf8(0);
    observe(capture, "w-off-cjk", [] { p_output_w(L"dbg-\u4E2D"); });
    observe(capture, "print-0", [] { p_print(0, "dbg-print-0"); });
    observe(capture, "print-1", [] { p_print(1, "dbg-print-1"); });

#ifndef XCGUI_ORIGINAL_ORACLE
    // NULL inputs are safe extensions: the original dereferences them.
    p_output_a(nullptr);
    p_output_w(nullptr);
    check(p_print(0, nullptr) == 0, "XDebug_Print tolerates a NULL message");
    p_set_utf8(-1);
    p_output_a("dbg-neg-a");
    check(capture.take(200).empty(), "a negative UTF-8 flag still suppresses the A form");
    p_set_utf8(0);
    wchar_t self[32768]{};
    if (::GetModuleFileNameW(nullptr, self, 32768) != 0) {
        run_fatal_child(self);
    } else {
        check(false, "the test executable path was resolved");
    }
#endif

    std::printf("RESULT=%s checks=%d failures=%d\n", failures == 0 ? "PASS" : "FAIL", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
