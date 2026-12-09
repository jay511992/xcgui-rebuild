#pragma once
#include <cstdint>
#include <vector>
struct Pixels {
    unsigned width = 0, height = 0;
    int format = 0;
    bool bitmap = false, converter = false;
    std::vector<std::uint32_t> values;
};
Pixels read_pixels(std::intptr_t gdi, std::intptr_t wic);
void start_native();
void stop_native();
void* create_native(int format);
void* create_invalid_native();
void change_native(void* image);
void destroy_native(void* image);

void retain_wic(std::intptr_t image);
unsigned release_wic(std::intptr_t image);
