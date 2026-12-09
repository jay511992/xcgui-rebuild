// Fresh public header/import-LIB consumer; copied beside the scoped package DLL.
#include "xcgui_rebuild.h"
#include <cstdio>

int main() {
    if(GetModuleHandleW(L"XCGUI.dll") || !XInitXCGUI(FALSE)) return 1;
    const int baseline=XC_GetHandleCount();
    const HWINDOW w=XWnd_Create(71,83,301,203,L"W03 package consumer",nullptr,0);
    if(!w) return 2;
    const HWND hwnd=XWnd_GetHWND(w);
    XWnd_SetDPI(w,120); XWnd_Show(w,TRUE);
    XWnd_Center(w); XWnd_CenterEx(w,303,205); XWnd_AdjustInScreen(w,0,FALSE);
    RECT r{}; GetWindowRect(hwnd,&r);
    if(!IsWindowVisible(hwnd) || r.right-r.left!=303 || r.bottom-r.top!=205) return 3;
    XWnd_SetMinimumSize(w,123,77); XWnd_EnableLimitWindowSize(w,TRUE);
    MINMAXINFO m{}; SendMessageW(hwnd,WM_GETMINMAXINFO,0,reinterpret_cast<LPARAM>(&m));
    if(m.ptMinTrackSize.x!=153 || m.ptMinTrackSize.y!=96) return 4;
    const auto arrow=LoadCursorW(nullptr,IDC_ARROW), cross=LoadCursorW(nullptr,IDC_CROSS);
    XWnd_SetCursor(w,cross);
    if(XWnd_GetCursor(w)!=cross) return 5;
    auto previous=XWnd_SetCursorSys(w,arrow);
    XWnd_SetCursorSys(w,previous);
    POINT point{}; if(!XWnd_GetCursorPos(w,&point)) return 6;
    XWnd_EnableDragFiles(w,TRUE);
    if(!(GetWindowLongW(hwnd,GWL_EXSTYLE)&WS_EX_ACCEPTFILES)) return 7;
    XWnd_CloseWindow(w);
    if(IsWindow(hwnd) || XC_IsHWINDOW(w) || XC_GetHandleCount()!=baseline) return 8;
    XExitXCGUI(); if(GetModuleHandleW(L"XCGUI.dll")) return 9;
    std::puts("RESULT=PASS package-link APIs=11 live=1 closed=1 no-original=1");
    return 0;
}
