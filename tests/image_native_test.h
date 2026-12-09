#pragma once
#include <cstdint>
#include <vector>

// Native SDK headers are confined to image_native_test.cpp. The public XCGUI
// POINTF declaration and COM's POINTF never share a translation unit.
struct ImagePixels {
    unsigned width = 0, height = 0;
    bool premultiplied = false;
    std::vector<std::uint32_t> pixels;
};
ImagePixels ReadImagePixels(std::intptr_t gdiplus, std::intptr_t wic);
void SetImagePixel(std::intptr_t gdiplus, unsigned x, unsigned y, std::uint32_t pixel);
void RetainImageWic(std::intptr_t wic);
unsigned ReleaseImageWic(std::intptr_t wic);
bool InitializeImageConsumerCom();
void UninitializeImageConsumerCom();
