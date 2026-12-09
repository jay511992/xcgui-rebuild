#pragma once
#include <climits>
#include <string>
#include <vector>

struct Fixture { const char* name; int width, height; };
inline constexpr Fixture fixtures[] = {
    {"9x5-opaque", 9, 5}, {"10x7-opaque", 10, 7}, {"9x5-alpha", 9, 5}, {"10x7-alpha", 10, 7}
};
struct PairCase { const char* name; int first, second; };
inline constexpr PairCase scale_cases[] = {
    {"positive", 13, 11}, {"zero-width", 0, 11}, {"zero-height", 13, 0},
    {"negative-width", -3, 11}, {"negative-height", 13, -7}, {"zero", 0, 0},
    {"min-width", INT_MIN, 11}, {"max-width", INT_MAX, 11},
    {"min-height", 13, INT_MIN}, {"max-height", 13, INT_MAX}, {"restore", 13, 11}
};
inline constexpr PairCase rejected_splits[] = {
    {"zero", 0, 0}, {"negative-count", -1, 0}, {"negative-index", 3, -1},
    {"equal-count", 3, 3}, {"greater-count", 3, 4}, {"min-count", INT_MIN, 0},
    {"min-index", 3, INT_MIN}, {"max-index", 3, INT_MAX},
    {"max-equal", INT_MAX, INT_MAX}, {"negative-both", -3, -1}
};

// Each scene runs alone. Zero effective width and signed extremes are state-only
// until the fixed original has established a drawable combination.
struct RenderCase {
    std::string name;
    int fixture = 0, mode = 0, count = 0, index = -1, scale_width = 0, scale_height = 0;
    int dpi = 96, origin = 16;
    bool center = true, clip = false, scale_first = false, modify = false, refresh = false, reject_split = false;
    bool configured_border = false;
    bool recompute = false;
};
inline std::vector<RenderCase> render_cases() {
    std::vector<RenderCase> result;
    for (int mode = 0; mode <= 5; ++mode) {
        for (int control = 0; control < 5; ++control) {
            RenderCase value;
            value.name = "control-m"+std::to_string(mode)+"-v"+std::to_string(control);
            value.fixture = 1; value.mode = mode;
            value.count = control == 0 ? 0 : control == 1 ? 1 : 3;
            value.index = value.count == 3 ? 1 : 0;
            value.reject_split = control == 2;
            if (control == 3) value.scale_height = 11;
            if (control == 4) value.scale_width = 13;
            result.push_back(value);
        }
        for (int index = 0; index < 3; ++index) {
            for (int fixture : {0, 1}) {
                RenderCase value;
                value.name = "slice-"+std::to_string(fixture)+"-m"+std::to_string(mode)+"-i"+std::to_string(index);
                value.fixture = fixture; value.mode = mode; value.count = 3; value.index = index;
                result.push_back(value);
            }
        }
        for (int dpi : {96, 144}) for (int origin : {16, 17}) {
            for (int variant = 0; variant < 4; ++variant) {
                RenderCase value;
                value.name = "mixed-m"+std::to_string(mode)+"-d"+std::to_string(dpi)+"-o"+
                    std::to_string(origin)+"-v"+std::to_string(variant);
                value.fixture = 3; value.mode = mode; value.count = 3; value.index = 1;
                value.scale_width = 13; value.scale_height = 11;
                value.dpi = dpi; value.origin = origin; value.center = variant != 1;
                value.clip = variant == 2; value.scale_first = variant == 3;
                value.modify = variant == 3; value.refresh = variant == 3;
                result.push_back(value);
            }
        }
        for (int dpi : {96, 144}) for (int origin : {16, 17}) {
            RenderCase value;
            value.name = "recompute-m"+std::to_string(mode)+"-d"+std::to_string(dpi)+"-o"+std::to_string(origin);
            value.fixture = 2; value.mode = mode; value.count = 2; value.index = 1;
            value.scale_height = 11; value.dpi = dpi; value.origin = origin;
            value.configured_border = mode == 5; value.recompute = true;
            result.push_back(value);
        }
    }
    for (int dpi : {96, 144}) for (int origin : {16, 17}) for (bool clip : {false,true}) {
        RenderCase value;
        value.name = "visible-tile-d"+std::to_string(dpi)+"-o"+std::to_string(origin)+(clip ? "-clip" : "-full");
        value.fixture = 3; value.mode = 3; value.count = 3; value.index = 1;
        value.scale_width = 2; value.scale_height = 4;
        value.dpi = dpi; value.origin = origin; value.clip = clip;
        result.push_back(value);
    }
    const auto ordinary = result;
    for (auto value : ordinary) if (value.mode == 5) {
        value.name += "-border"; value.configured_border = true;
        result.push_back(value);
    }
    for (int mode = 0; mode <= 5; ++mode) {
        RenderCase zero;
        zero.name = "zero-m"+std::to_string(mode); zero.fixture = 1;
        zero.mode = mode; zero.count = 11; zero.index = 10;
        zero.configured_border = mode == 5; result.push_back(zero);
        for (int index = -1; index < 3; ++index) {
            RenderCase value;
            value.name = "scale-small-m"+std::to_string(mode)+"-i"+std::to_string(index);
            value.fixture = 3; value.mode = mode; value.count = index < 0 ? 0 : 3; value.index = index;
            value.scale_width = 2; value.scale_height = 3; value.configured_border = mode == 5;
            result.push_back(value);
        }
    }
    return result;
}
