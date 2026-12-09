// Native window operations; measured contracts in EVIDENCE-XWND-OPS.md.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include <shellapi.h>
#include <cstdint>
#include <cstring>

namespace {
int Wrap(std::uint32_t bits) {
    int value; std::memcpy(&value, &bits, sizeof(value)); return value;
}
void Center(HWND hwnd, int width, int height) {
    RECT target{};
    int x, y;
    if (const HWND parent = ::GetParent(hwnd)) {
        ::GetWindowRect(parent, &target);
        const int dx = Wrap(static_cast<std::uint32_t>(target.right) - width - target.left);
        const int dy = Wrap(static_cast<std::uint32_t>(target.bottom) - height - target.top);
        x = Wrap(static_cast<std::uint32_t>(target.left) + dx / 2);
        y = Wrap(static_cast<std::uint32_t>(target.top) + dy / 2);
    } else {
        ::SystemParametersInfoW(SPI_GETWORKAREA, 0, &target, 0);
        x = Wrap(static_cast<std::uint32_t>((target.right - target.left) / 2) - width / 2);
        y = Wrap(static_cast<std::uint32_t>((target.bottom - target.top) / 2) - height / 2);
    }
    // The original uses screen coordinates even for a native WS_CHILD window.
    ::SetWindowPos(hwnd, HWND_TOP, x, y, width, height, SWP_NOZORDER);
}
}

extern "C" void WINAPI XWnd_Center(HWINDOW hWindow) {
    const HWND hwnd = XWnd_GetHWND(hWindow);
    if (!hwnd) return;
    RECT rect{};
    ::GetClientRect(hwnd, &rect);
    Center(hwnd, rect.right - rect.left, rect.bottom - rect.top);
}

extern "C" void WINAPI XWnd_CenterEx(HWINDOW hWindow, int width, int height) {
    if (const HWND hwnd = XWnd_GetHWND(hWindow)) Center(hwnd, width, height);
}

extern "C" void WINAPI XWnd_CloseWindow(HWINDOW hWindow) {
    if (const HWND hwnd = XWnd_GetHWND(hWindow)) ::SendMessageW(hwnd, WM_CLOSE, 0, 0);
}

extern "C" HCURSOR WINAPI XWnd_SetCursorSys(HWINDOW hWindow, HCURSOR hCursor) {
    return XWnd_GetHWND(hWindow) ? ::SetCursor(hCursor) : nullptr;
}

extern "C" void WINAPI XWnd_EnableDragFiles(HWINDOW hWindow, BOOL bEnable) {
    const HWND hwnd = XWnd_GetHWND(hWindow);
    if (!hwnd) return;
    ::DragAcceptFiles(hwnd, bEnable);
    // The original permits WM_DROPFILES even when acceptance is disabled.
    ::ChangeWindowMessageFilterEx(hwnd, WM_DROPFILES, MSGFLT_ALLOW, nullptr);
}
