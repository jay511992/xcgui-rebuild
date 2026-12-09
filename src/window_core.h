#pragma once
#include <windows.h>

namespace xcgui {
// Handles registered XCGUI windows only; creation-time and caller-owned HWNDs
// continue through DefWindowProc. No public ABI or extra window registry.
bool ApplyWindowMinMax(HWND hwnd, MINMAXINFO* info);
bool UsesBorderlessWindowClient(HWND hwnd);
bool ApplyWindowCursor(HWND hwnd);
void ReleaseNativeWindow(HWND hwnd);
bool HandleDeferredWidgetDestroyMessage(UINT message, WPARAM wparam);
bool HandleDeferredWindowDestroyMessage(HWND hwnd, UINT message);
namespace ui {
bool DispatchWindow(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam, LRESULT& result);
}
}
