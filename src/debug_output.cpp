// Debug output defaults to ANSI or UTF-16. In UTF-8 mode, the wide entry
// encodes the message and the ANSI entry emits nothing. XDebug_Print ends
// the process at level 2 or higher when a message is supplied.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include "xcgui_undocumented.h"

#include <windows.h>

#include <cstdint>

namespace {

// Read and written atomically by callers on different threads.
volatile LONG g_utf8_output = 0;

bool utf8_output_enabled() {
    return ::InterlockedCompareExchange(&g_utf8_output, 0, 0) != 0;
}

// The budget is checked before each code unit. Reserve room to finish that
// unit and append the terminator when it crosses the budget.
constexpr int kUtf8Budget = 2048;
constexpr int kUtf8BufferSize = kUtf8Budget + 4;

} // namespace

extern "C" void WINAPI XDebug_Set_OutputDebugString_UTF8(int enable) {
    ::InterlockedExchange(&g_utf8_output, enable != 0 ? 1 : 0);
}

extern "C" void WINAPI XDebug_OutputDebugStringA(const char* text) {
    if (text == nullptr) {
        return;
    }
    if (utf8_output_enabled()) {
        // The ANSI entry preserves the conversion without emitting a message.
        wchar_t wide[1024] = {};
        ::MultiByteToWideChar(CP_ACP, 0, text, -1, wide, 1024);
        return;
    }
    ::OutputDebugStringA(text);
}

extern "C" void WINAPI XDebug_OutputDebugStringW(const wchar_t* text) {
    if (text == nullptr) {
        return;
    }
    if (!utf8_output_enabled()) {
        ::OutputDebugStringW(text);
        return;
    }
    char buffer[kUtf8BufferSize] = {};
    char* output = buffer;
    int written = 0;
    for (const wchar_t* cursor = text; *cursor != L'\0' && written < kUtf8Budget; ++cursor) {
        const wchar_t code = *cursor;
        if ((code & 0xFF80) == 0) {
            *output++ = static_cast<char>(code);
            written += 1;
        } else if ((code & 0xF800) != 0) {
            *output++ = static_cast<char>((code >> 12) | 0xE0);
            *output++ = static_cast<char>(((code >> 6) & 0x3F) | 0x80);
            *output++ = static_cast<char>((code & 0x3F) | 0x80);
            written += 3;
        } else {
            *output++ = static_cast<char>(((code >> 6) & 0x1F) | 0xC0);
            *output++ = static_cast<char>((code & 0x3F) | 0x80);
            written += 2;
        }
    }
    *output = '\0';
    ::OutputDebugStringA(buffer);
}

extern "C" DWORD WINAPI XDebug_Print(int level, const char* text) {
    if (text == nullptr) {
        return 0;
    }
    XDebug_OutputDebugStringA(text);
    if (level >= 2) {
        // End the process with code 0 without opening a message box.
        ::ExitProcess(0);
    }
    return 0;
}
