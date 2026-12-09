// The public header and actual rebuilt import library must agree on all inputs.
#include <windows.h>
#include "xcgui_rebuild.h"
#include <type_traits>

static_assert(sizeof(HFONTX) == 8);
static_assert(std::is_same_v<decltype(&XFont_CreateFromFile), HFONTX (WINAPI*)(const wchar_t*, int, int)>);
static_assert(std::is_same_v<decltype(&XFont_CreateFromMem), HFONTX (WINAPI*)(const void*, UINT, int, int)>);
static_assert(std::is_same_v<decltype(&XFont_CreateFromRes), HFONTX (WINAPI*)(int, const wchar_t*, int, int, HMODULE)>);

int main() {
    volatile auto file = &XFont_CreateFromFile;
    volatile auto memory = &XFont_CreateFromMem;
    volatile auto resource = &XFont_CreateFromRes;
    return file && memory && resource ? 0 : 1;
}
