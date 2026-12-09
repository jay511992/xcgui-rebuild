// Independent implementation of the XCGUI debug-output exports.
//
// Evidence (local decompiled artifacts, decompiled/0005):
//   XDebug_OutputDebugStringA 0x18005FA00  one pointer argument, void return; when the
//                                          UTF-8 flag is set the CP_ACP string is
//                                          converted into a 1024-wide-char buffer,
//                                          otherwise OutputDebugStringA is called
//   XDebug_OutputDebugStringW 0x18005FA80  one pointer argument, void return; when the
//                                          UTF-8 flag is set a manual UTF-16 -> UTF-8
//                                          encoder (1..3 bytes per code unit, 2048-byte
//                                          budget) feeds OutputDebugStringA, otherwise
//                                          OutputDebugStringW is called
//   XDebug_Print              0x18005F400  int level in ECX, pointer in RDX, DWORD
//                                          return; emits the message, optionally appends
//                                          to xcgui_debug.txt, and for level >= 2 runs
//                                          the fatal branch
//   XDebug_Set_OutputDebugString_UTF8 0x18005FBE0
//                                          one 32-bit argument, void return; stores the
//                                          global UTF-8 output flag
//
// Fatal branch of XDebug_Print: the decompiled body calls an optional hook, then
// `if (!flag) exit(0);`, and only reaches MessageBoxA when that flag is set. Both flags
// are written by initialisation code that this build does not implement, so their
// measured default is 0 and the observable fatal action is exit(0). The xcgui_debug.txt
// append path is guarded by another such initialisation flag and is therefore not
// reachable from the exported API; it is documented in docs/VERIFICATION-138.md instead
// of being simulated with a fixed value.
//
// All three globals are only read by these exports, so plain interlocked access is
// enough: the scheduler thread never touches them.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include "xcgui_undocumented.h"

#include <windows.h>

#include <cstdint>

namespace {

// Mirrors the original's dword_18033A6F4. Default 0 = raw ANSI/UTF-16 output.
volatile LONG g_utf8_output = 0;

bool utf8_output_enabled() {
    return ::InterlockedCompareExchange(&g_utf8_output, 0, 0) != 0;
}

// The decompiled encoder checks the 2048-byte budget before each code unit but writes
// up to three bytes, so the original can touch offsets 2048..2050. Two spare bytes keep
// the same output for every input while removing the overflow.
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
        // Measured against the original: in UTF-8 mode the A form converts the CP_ACP
        // string into its 1024-wide-char buffer and then emits nothing at all. The
        // conversion result is dead in the shipped binary, so this build reproduces the
        // missing output instead of inventing a wide OutputDebugStringW call.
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
        // Fatal branch with the measured default flags: no hook, no "continue" flag and
        // no message box, so the process terminates with code 0.
        ::ExitProcess(0);
    }
    return 0;
}
