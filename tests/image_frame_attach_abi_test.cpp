// Public declaration and import-library consumer; no runtime API calls here.
#include <windows.h>
#include "xcgui_undocumented.h"
#include "xcgui_rebuild.h"
#include <type_traits>

static_assert(sizeof(HIMAGE) == 8);
static_assert(std::is_same_v<decltype(&ImgFrame_Attach), void (WINAPI*)(HIMAGE*, HIMAGE)>);

int main() {
    volatile auto attach = &ImgFrame_Attach;
    return attach ? 0 : 1;
}
