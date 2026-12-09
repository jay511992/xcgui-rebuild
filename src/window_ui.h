#pragma once
#include "xcgui_rebuild.h"
#include <vector>
namespace xcgui {
HWINDOW WindowFromNative(HWND hwnd);
bool AttachWindowChild(HWINDOW window, HXCGUI child);
void DetachWindowChild(HWINDOW window, HXCGUI child);
std::vector<HXCGUI> WindowChildren(HWINDOW window);
}
