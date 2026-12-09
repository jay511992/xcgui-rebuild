#include "xcgui_rebuild.h"
#include <type_traits>

static_assert(std::is_same_v<decltype(&XC_SendMessage), LRESULT (WINAPI*)(HWINDOW, UINT, WPARAM, LPARAM)>);
static_assert(std::is_same_v<decltype(&XC_PostMessage), BOOL (WINAPI*)(HWINDOW, UINT, WPARAM, LPARAM)>);
static_assert(std::is_same_v<decltype(&XC_PostQuitMessage), void (WINAPI*)(int)>);

int main() {
    static_assert(sizeof(vint) == 8, "x64 vint ABI");
    static_assert(XC_WINDOW == 1 && XC_EXTENSION == 125, "SDK enums");
    HXCGUI object = nullptr;
    (void)object;
    return 0;
}
