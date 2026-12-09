#pragma once
#include <cstdint>

namespace xcgui::images {
// One source consumption for a paint. Public native getters remain observers.
struct ImagePixelsView {
    std::intptr_t native = 0;
    int width = 0, height = 0;
    bool d2d = false;
};
ImagePixelsView GetImagePixelsForDraw(std::intptr_t source);
} // namespace xcgui::images
