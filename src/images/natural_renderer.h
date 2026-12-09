#pragma once
#include <cstdint>

namespace xcgui::images {
struct ImageDrawState {
    int type = 0;
    int center = 1;
    int left = 0, top = 0, right = 0, bottom = 0;
    int scale_width = 0, scale_height = 0;
    int split_count = 0, split_index = -1;
    float angle = 0.0f;
    int transparent_color_enabled = 0;
    std::uint32_t transparent_color = 0;
    bool HasScaleSize() const { return type != 0 && scale_width > 0 && scale_height > 0; }
    int Width(int source_width) const {
        return HasScaleSize() ? scale_width : split_count > 0 ? source_width / split_count : source_width;
    }
    int Height(int source_height) const { return HasScaleSize() ? scale_height : source_height; }
};
// A value snapshot, owned by the frame; no extra source/native reference.
ImageDrawState GetImageDrawState(std::intptr_t frame);
long DrawImageModes(std::intptr_t dc, std::intptr_t image, bool d2d,
                    const ImageDrawState& state, int source_width, int source_height,
                    int x, int y, int width, int height, int draw_origin_x, int draw_origin_y,
                    int canvas_width, int canvas_height, std::intptr_t factory,
                    int picture_offset_x = 0, int picture_offset_y = 0);
// Private bridge: native headers stay separate from the public SDK's POINTF.
// Coordinates are logical HDC units; canvas dimensions are device pixels.
long DrawNaturalImage(std::intptr_t dc, std::intptr_t image, bool d2d,
                      int x, int y, int width, int height,
                      int canvas_width, int canvas_height, std::intptr_t factory,
                      float source_x = 0.0f, float angle = 0.0f,
                      bool transparent_color_enabled = false, std::uint32_t transparent_color = 0);
void ReleaseNaturalRenderer();
// Default ListView chrome can overlap the complete type63 picture rectangle.
long DrawVerticalScrollBar(std::intptr_t dc, bool d2d, int x, int y, int width, int height,
                           int thumb_top, int thumb_height, int canvas_width, int canvas_height,
                           std::intptr_t factory);
} // namespace xcgui::images
