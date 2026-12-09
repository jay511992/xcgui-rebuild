#pragma once
#include "xcgui_rebuild.h"
namespace xcgui {
// Internal WM_PAINT canvas; caller-HDC XDraw_CreateGDI retains its original contract.
HDRAW CreatePaintDraw(HWINDOW window, HDC dc, POINT origin, int scroll_y);
}
