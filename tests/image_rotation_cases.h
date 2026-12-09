#pragma once
#include <string>
#include <vector>

struct Fixture { const char* name; int width, height; };
inline constexpr Fixture fixtures[] = {
    {"33x21-opaque",33,21}, {"34x23-opaque",34,23},
    {"33x21-alpha",33,21}, {"34x23-alpha",34,23}
};
struct RenderCase {
    std::string name;
    int fixture = 0, mode = 0, count = 0, index = -1, scale_width = 0, scale_height = 0;
    int dpi = 96, origin = 16, width = 65, height = 49;
    float angle = 22.5f;
    bool center = true, clip = false, modify = false, restore = false, blank = false;
};
inline std::vector<RenderCase> render_cases() {
    std::vector<RenderCase> result;
    for (int mode = 0; mode <= 5; ++mode) {
        for (int dpi : {96,144}) for (int origin : {16,17}) for (int variant = 0; variant < 2; ++variant) {
            RenderCase value;
            value.name = "rotate-m"+std::to_string(mode)+"-d"+std::to_string(dpi)+"-o"+std::to_string(origin)+"-v"+std::to_string(variant);
            value.mode = mode; value.dpi = dpi; value.origin = origin;
            value.fixture = variant ? 3 : 0; value.angle = variant ? 22.5f : 90.0f;
            result.push_back(value);
        }
        for (float angle : {-45.0f,360.0f}) {
            RenderCase value;
            value.name = "angle-m"+std::to_string(mode)+(angle < 0 ? "-negative" : "-360");
            value.mode = mode; value.angle = angle; value.fixture = 2; value.restore = true;
            result.push_back(value);
        }
        for (int dpi : {96,144}) for (bool clip : {false,true}) {
            RenderCase value;
            value.name = "clip-m"+std::to_string(mode)+"-d"+std::to_string(dpi)+(clip ? "-cut" : "-full");
            value.mode = mode; value.dpi = dpi; value.origin = 17; value.fixture = 0;
            value.angle = -45.0f; value.clip = clip;
            result.push_back(value);
        }
        for (int dpi : {96,144}) for (bool center : {false,true}) {
            RenderCase value;
            value.name = "sized-m"+std::to_string(mode)+"-d"+std::to_string(dpi)+(center ? "-center" : "-left");
            value.mode = mode; value.dpi = dpi; value.origin = 17; value.fixture = 3;
            value.count = 2; value.index = 1; value.scale_width = 11; value.scale_height = 13;
            value.angle = 22.5f; value.center = center;
            result.push_back(value);
        }
        RenderCase modify;
        modify.name = "modify-m"+std::to_string(mode); modify.mode = mode; modify.fixture = 2;
        modify.count = 2; modify.index = 1; modify.modify = true; modify.angle = -45.0f;
        result.push_back(modify);
    }
    for (int dpi : {96,144}) {
        RenderCase blank;
        blank.name = "blank-m5-d"+std::to_string(dpi); blank.mode = 5; blank.dpi = dpi; blank.blank = true;
        result.push_back(blank);
    }
    return result;
}
