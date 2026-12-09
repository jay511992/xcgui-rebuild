#pragma once
#include <cstdint>
#include <memory>

namespace xcgui::images {
// Kept independent of the product SDK: COM and XCGUI both declare POINTF.
class NativePixels {
public:
    static std::unique_ptr<NativePixels> Create(const void* data, int width, int height,
                                               bool d2d, std::intptr_t wic_factory);
    static std::unique_ptr<NativePixels> Decode(const void* data, int size,
                                               bool d2d, std::intptr_t wic_factory);
    static std::unique_ptr<NativePixels> DecodeRect(const void* data, int size,
        int x, int y, int width, int height, bool d2d, std::intptr_t wic_factory);
    static std::unique_ptr<NativePixels> FromFile(const wchar_t* file,
        bool d2d, std::intptr_t wic_factory);
    static std::unique_ptr<NativePixels> FromFileRect(const wchar_t* file,
        int x, int y, int width, int height, bool d2d, std::intptr_t wic_factory);
    static std::unique_ptr<NativePixels> FromImage(const void* image, bool d2d);
    static std::unique_ptr<NativePixels> FromResource(int id, const wchar_t* type,
        std::intptr_t module, bool d2d, std::intptr_t wic_factory);
    static std::unique_ptr<NativePixels> FromBitmap(std::intptr_t bitmap,
                                                   bool d2d, std::intptr_t wic_factory);
    static std::unique_ptr<NativePixels> FromIcon(std::intptr_t icon,
                                                 bool d2d, std::intptr_t wic_factory);
    ~NativePixels();
    NativePixels(const NativePixels&) = delete;
    NativePixels& operator=(const NativePixels&) = delete;
    int Width() const;
    int Height() const;
    std::intptr_t GdiplusBitmap() const;
    std::intptr_t WicBitmap() const;
private:
    struct Storage;
    NativePixels();
    std::unique_ptr<Storage> storage_;
};
} // namespace xcgui::images
