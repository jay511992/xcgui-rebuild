// Link-only RED/GREEN evidence; runtime behavior belongs to the public probe.
#include "xcgui_rebuild.h"
#include <type_traits>

static_assert(std::is_same_v<funLoadFile, BOOL (CALLBACK*)(const wchar_t*)>);
static_assert(std::is_same_v<decltype(&XC_AddFileSearchPath), void (WINAPI*)(const wchar_t*)>);
static_assert(std::is_same_v<decltype(&XRes_EnableDelayLoad), void (WINAPI*)(BOOL)>);
static_assert(std::is_same_v<decltype(&XRes_SetLoadFileCallback), void (WINAPI*)(funLoadFile)>);
static_assert(std::is_same_v<decltype(&XImgSrc_LoadFile), HIMAGE (WINAPI*)(const wchar_t*)>);
static_assert(std::is_same_v<decltype(&XImgSrc_LoadFileRect), HIMAGE (WINAPI*)(const wchar_t*, int, int, int, int)>);
static_assert(std::is_same_v<decltype(&XImage_LoadFileAdaptive), HIMAGE (WINAPI*)(const wchar_t*, int, int, int, int)>);
static_assert(std::is_same_v<decltype(&XImage_LoadFileRect), HIMAGE (WINAPI*)(const wchar_t*, int, int, int, int)>);

int main() {
    // Volatile references keep all seven imports present without invoking them.
    volatile auto add_path = &XC_AddFileSearchPath;
    volatile auto delay = &XRes_EnableDelayLoad;
    volatile auto callback = &XRes_SetLoadFileCallback;
    volatile auto source = &XImgSrc_LoadFile;
    volatile auto source_rect = &XImgSrc_LoadFileRect;
    volatile auto adaptive = &XImage_LoadFileAdaptive;
    volatile auto frame_rect = &XImage_LoadFileRect;
    return !(add_path && delay && callback && source && source_rect && adaptive && frame_rect);
}
