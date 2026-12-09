#pragma once
#include <string>
#include <vector>

namespace file_inputs {
struct Loader { const char* name; int ordinal; bool frame; bool rect; };
inline constexpr Loader loaders[] = {
    {"XImgSrc_LoadFile", 997, false, false},
    {"XImgSrc_LoadFileRect", 998, false, true},
    {"XImage_LoadFileAdaptive", 956, true, false},
    {"XImage_LoadFileRect", 957, true, true},
};
struct Scene {
    std::string name;
    int loader, dpi, origin;
    bool clip, delayed;
    int width = 65, height = 35;
    bool retry = false;
};
inline std::vector<Scene> scenes(bool clip) {
    std::vector<Scene> result;
    for (int loader = 0; loader != 4; ++loader) for (int dpi : {96, 144})
        for (int origin : {16, 17}) for (bool delayed : {false, true}) {
            result.push_back({"load" + std::to_string(loader) + "-dpi" + std::to_string(dpi)
                + "-origin" + std::to_string(origin) + (delayed ? "-delayed" : "-immediate")
                + (clip ? "-cut" : "-full"), loader, dpi, origin, clip, delayed});
        }
    if (!clip) for (int loader : {0, 2}) {
        Scene retry{"paint-retry-load" + std::to_string(loader), loader, 96, 17, false, true};
        retry.retry = true;
        result.push_back(retry);
    }
    return result;
}
} // namespace file_inputs
