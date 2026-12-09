// Native window state; see docs/EVIDENCE-XWND-STATE.md.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"

extern "C" void WINAPI XWnd_MaxWindow(HWINDOW hWindow, BOOL bMaximize) {
    const HWND hwnd = XWnd_GetHWND(hWindow);
    if (hwnd) ::ShowWindow(hwnd, bMaximize ? SW_MAXIMIZE : SW_RESTORE);
}

extern "C" BOOL WINAPI XWnd_IsMaxWindow(HWINDOW hWindow) {
    return ::IsZoomed(XWnd_GetHWND(hWindow));
}

extern "C" void WINAPI XWnd_SetTop(HWINDOW hWindow, BOOL bTop) {
    const HWND hwnd = XWnd_GetHWND(hWindow);
    if (hwnd) ::SetWindowPos(hwnd, bTop ? HWND_TOPMOST : HWND_NOTOPMOST,
                             0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
}
