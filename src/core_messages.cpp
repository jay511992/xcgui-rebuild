// Real HWND message semantics measured in docs/EVIDENCE-XC-MESSAGES.md.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"

extern "C" LRESULT WINAPI XC_SendMessage(HWINDOW hWindow, UINT msg, WPARAM wParam, LPARAM lParam) {
    const HWND hwnd = XWnd_GetHWND(hWindow);
    // Match the existing window API's safe-invalid contract. No object access
    // after SendMessageW: the handler may destroy the window or send recursively.
    return hwnd ? ::SendMessageW(hwnd, msg, wParam, lParam) : 0;
}

extern "C" BOOL WINAPI XC_PostMessage(HWINDOW hWindow, UINT msg, WPARAM wParam, LPARAM lParam) {
    const HWND hwnd = XWnd_GetHWND(hWindow);
    // PostMessageW(NULL, ...) would enqueue a thread message, not a safe no-op.
    return hwnd ? ::PostMessageW(hwnd, msg, wParam, lParam) : FALSE;
}

extern "C" void WINAPI XC_PostQuitMessage(int nExitCode) {
    ::PostQuitMessage(nExitCode);
}
