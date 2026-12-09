// Native HWND timers; measured contract in docs/EVIDENCE-XWND-TIMERS.md.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"

extern "C" UINT WINAPI XWnd_SetTimer(HWINDOW hWindow, UINT nIDEvent, UINT uElapse) {
    const HWND hwnd = XWnd_GetHWND(hWindow);
    // NULL would create a thread timer. Preserve the existing safe-invalid contract.
    return hwnd ? static_cast<UINT>(::SetTimer(hwnd, nIDEvent, uElapse, nullptr)) : 0;
}

extern "C" BOOL WINAPI XWnd_KillTimer(HWINDOW hWindow, UINT nIDEvent) {
    const HWND hwnd = XWnd_GetHWND(hWindow);
    return hwnd ? ::KillTimer(hwnd, nIDEvent) : FALSE;
}
