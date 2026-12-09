// Native Windows backend only. No XCGUI public header is included here.
// Original contract: efca0/ee7e0 copy raw BGRA into a GDI+ ARGB Bitmap;
// f0f50 creates an IWICBitmap from BGRA and an IWICFormatConverter to PBGRA.
#include "native_pixels.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <wincodec.h>
#include <cstring>
#include <limits>
#include <wrl/client.h>

namespace xcgui::images {
struct NativePixels::Storage {
    // Bitmap destruction precedes stream release. WIC's frame/converter also
    // retains the owning stream, including when a consumer AddRefs the native
    // converter beyond Source destruction. No caller bytes are borrowed.
    Microsoft::WRL::ComPtr<IStream> stream;
    std::unique_ptr<Gdiplus::Bitmap> gdiplus;
    Microsoft::WRL::ComPtr<IWICBitmapSource> wic;
    int width = 0, height = 0;

    bool Convert(IWICImagingFactory* factory, IWICBitmapSource* bitmap) {
        Microsoft::WRL::ComPtr<IWICFormatConverter> converter;
        if (FAILED(factory->CreateFormatConverter(converter.GetAddressOf())) ||
            FAILED(converter->Initialize(bitmap, GUID_WICPixelFormat32bppPBGRA,
                WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeMedianCut))) { return false; }
        wic = converter;
        UINT w = 0, h = 0;
        if (FAILED(wic->GetSize(&w, &h)) || !w || !h ||
            w > static_cast<UINT>((std::numeric_limits<int>::max)()) ||
            h > static_cast<UINT>((std::numeric_limits<int>::max)())) { return false; }
        width = static_cast<int>(w); height = static_cast<int>(h);
        return true;
    }
};

NativePixels::NativePixels() : storage_(std::make_unique<Storage>()) {}
NativePixels::~NativePixels() = default;

std::unique_ptr<NativePixels> NativePixels::Create(const void* data, int width, int height,
                                                 bool d2d, std::intptr_t wic_factory) {
    if (!data || width <= 0 || height <= 0) { return nullptr; }
    // WIC buffer/stride are UINT; GDI+ stride is signed INT. Validate before
    // multiplying or reading the caller's packed width*height*4 input buffer.
    if (width > (std::numeric_limits<int>::max)() / 4) { return nullptr; }
    const auto stride = static_cast<UINT>(width) * 4u;
    if (static_cast<UINT>(height) > (std::numeric_limits<UINT>::max)() / stride) { return nullptr; }
    auto result = std::unique_ptr<NativePixels>(new NativePixels);
    if (d2d) {
        auto* factory = reinterpret_cast<IWICImagingFactory*>(wic_factory);
        if (!factory) { return nullptr; }
        Microsoft::WRL::ComPtr<IWICBitmap> bitmap;
        if (FAILED(factory->CreateBitmapFromMemory(static_cast<UINT>(width), static_cast<UINT>(height),
                GUID_WICPixelFormat32bppBGRA, stride, stride * static_cast<UINT>(height),
                const_cast<BYTE*>(static_cast<const BYTE*>(data)), bitmap.GetAddressOf()))) { return nullptr; }
        if (!result->storage_->Convert(factory, bitmap.Get())) { return nullptr; }
    } else {
        auto bitmap = std::unique_ptr<Gdiplus::Bitmap>(new Gdiplus::Bitmap(width, height, PixelFormat32bppARGB));
        if (bitmap->GetLastStatus() != Gdiplus::Ok) { return nullptr; }
        Gdiplus::Rect rect(0, 0, width, height);
        Gdiplus::BitmapData locked{};
        if (bitmap->LockBits(&rect, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &locked) != Gdiplus::Ok) {
            return nullptr;
        }
        for (int y = 0; y < height; ++y) {
            auto* target = static_cast<BYTE*>(locked.Scan0) + static_cast<std::ptrdiff_t>(y) * locked.Stride;
            const auto* source = static_cast<const BYTE*>(data) + static_cast<std::size_t>(y) * stride;
            std::memcpy(target, source, stride);
        }
        if (bitmap->UnlockBits(&locked) != Gdiplus::Ok) { return nullptr; }
        result->storage_->gdiplus = std::move(bitmap);
    }
    return result;
}
std::unique_ptr<NativePixels> NativePixels::Decode(const void* data, int size,
                                                 bool d2d, std::intptr_t wic_factory) {
    if (!data || size <= 0) { return nullptr; }
    auto result = std::unique_ptr<NativePixels>(new NativePixels);
    auto& state = *result->storage_;
    if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, state.stream.GetAddressOf()))) { return nullptr; }
    ULONG written = 0;
    if (FAILED(state.stream->Write(data, static_cast<ULONG>(size), &written)) ||
        written != static_cast<ULONG>(size) ||
        FAILED(state.stream->Seek(LARGE_INTEGER{}, STREAM_SEEK_SET, nullptr))) { return nullptr; }
    if (d2d) {
        auto* factory = reinterpret_cast<IWICImagingFactory*>(wic_factory);
        if (!factory) { return nullptr; }
        Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
        Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> frame;
        if (FAILED(factory->CreateDecoderFromStream(state.stream.Get(), nullptr,
                WICDecodeMetadataCacheOnLoad, decoder.GetAddressOf())) ||
            FAILED(decoder->GetFrame(0, frame.GetAddressOf())) ||
            !state.Convert(factory, frame.Get())) { return nullptr; }
    } else {
        state.gdiplus.reset(Gdiplus::Bitmap::FromStream(state.stream.Get()));
        if (!state.gdiplus || state.gdiplus->GetLastStatus() != Gdiplus::Ok) { return nullptr; }
    }
    return result;
}
std::unique_ptr<NativePixels> NativePixels::DecodeRect(const void* data, int size,
        int x, int y, int width, int height, bool d2d, std::intptr_t wic_factory) {
    if (width <= 0 || height <= 0) { return nullptr; }
    auto decoded = Decode(data, size, d2d, wic_factory);
    if (!decoded) { return nullptr; }
    auto result = std::unique_ptr<NativePixels>(new NativePixels);
    auto& state = *result->storage_;
    if (d2d) {
        auto* factory = reinterpret_cast<IWICImagingFactory*>(wic_factory);
        Microsoft::WRL::ComPtr<IWICBitmap> bitmap;
        // Original f0da0 returns the materialized IWICBitmap, with WIC's
        // clipped rectangle dimensions, rather than a format converter.
        if (FAILED(factory->CreateBitmapFromSourceRect(decoded->storage_->wic.Get(),
                static_cast<UINT>(x), static_cast<UINT>(y), static_cast<UINT>(width),
                static_cast<UINT>(height), bitmap.GetAddressOf()))) { return nullptr; }
        UINT w = 0, h = 0;
        if (FAILED(bitmap->GetSize(&w, &h))) { return nullptr; }
        state.width = static_cast<int>(w); state.height = static_cast<int>(h);
        state.wic = bitmap;
    } else {
        state.gdiplus = std::make_unique<Gdiplus::Bitmap>(width, height, PixelFormat32bppARGB);
        if (state.gdiplus->GetLastStatus() != Gdiplus::Ok) { return nullptr; }
        Gdiplus::Graphics graphics(state.gdiplus.get());
        if (graphics.GetLastStatus() != Gdiplus::Ok) { return nullptr; }
        Gdiplus::ImageAttributes attributes;
        if (attributes.GetLastStatus() != Gdiplus::Ok ||
            graphics.DrawImage(decoded->storage_->gdiplus.get(), Gdiplus::Rect(0, 0, width, height),
                x, y, width, height, Gdiplus::UnitPixel, &attributes) != Gdiplus::Ok) { return nullptr; }
    }
    return result;
}
std::unique_ptr<NativePixels> NativePixels::FromImage(const void* image, bool d2d) {
    // The SDK input is a GDI+ Bitmap. Both original entry points reject this
    // input route under D2D, before inspecting the caller's native object.
    if (d2d || !image) { return nullptr; }
    auto* bitmap = const_cast<Gdiplus::Bitmap*>(static_cast<const Gdiplus::Bitmap*>(image));
    auto result = std::unique_ptr<NativePixels>(new NativePixels);
    const auto width = bitmap->GetWidth();
    const auto height = bitmap->GetHeight();
    // A zero-size invalid Bitmap yields an empty published source/frame in the
    // original. GetLastStatus consumes the input object's one-shot error and
    // changes the next LoadFromImage result; dimensions classify the boundary
    // without changing the caller's native object state.
    if (!width || !height) { return result; }
    result->storage_->gdiplus.reset(bitmap->Clone(0, 0, static_cast<INT>(width),
        static_cast<INT>(height), bitmap->GetPixelFormat()));
    if (!result->storage_->gdiplus || result->storage_->gdiplus->GetLastStatus() != Gdiplus::Ok) { return nullptr; }
    return result;
}
std::unique_ptr<NativePixels> NativePixels::FromFile(const wchar_t* file,
        bool d2d, std::intptr_t wic_factory) {
    if (!file || !*file) return nullptr;
    auto result = std::unique_ptr<NativePixels>(new NativePixels);
    auto& state = *result->storage_;
    if (d2d) {
        auto* factory = reinterpret_cast<IWICImagingFactory*>(wic_factory);
        if (!factory) return nullptr;
        Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
        Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> frame;
        if (FAILED(factory->CreateDecoderFromFilename(file, nullptr, GENERIC_READ,
                WICDecodeMetadataCacheOnLoad, decoder.GetAddressOf())) ||
            FAILED(decoder->GetFrame(0, frame.GetAddressOf())) ||
            !state.Convert(factory, frame.Get())) return nullptr;
    } else {
        state.gdiplus.reset(Gdiplus::Bitmap::FromFile(file));
        if (!state.gdiplus || state.gdiplus->GetLastStatus() != Gdiplus::Ok) return nullptr;
    }
    return result;
}
std::unique_ptr<NativePixels> NativePixels::FromFileRect(const wchar_t* file,
        int x, int y, int width, int height, bool d2d, std::intptr_t wic_factory) {
    if (!file || !*file || width <= 0 || height <= 0) return nullptr;
    auto result = std::unique_ptr<NativePixels>(new NativePixels);
    auto& state = *result->storage_;
    if (d2d) {
        auto decoded = FromFile(file, true, wic_factory);
        if (!decoded) return nullptr;
        auto* factory = reinterpret_cast<IWICImagingFactory*>(wic_factory);
        Microsoft::WRL::ComPtr<IWICBitmapClipper> clipper;
        const WICRect rect{x, y, width, height};
        if (FAILED(factory->CreateBitmapClipper(clipper.GetAddressOf())) ||
            FAILED(clipper->Initialize(decoded->storage_->wic.Get(), &rect))) return nullptr;
        UINT w = 0, h = 0;
        if (FAILED(clipper->GetSize(&w, &h))) return nullptr;
        state.wic = clipper;
        state.width = static_cast<int>(w); state.height = static_cast<int>(h);
    } else {
        // FileRect uses GdipLoadImageFromFile, then materializes its crop.
        // The temporary source is destroyed before returning the crop.
        std::unique_ptr<Gdiplus::Image> image(Gdiplus::Image::FromFile(file));
        if (!image || image->GetLastStatus() != Gdiplus::Ok) return nullptr;
        state.gdiplus = std::make_unique<Gdiplus::Bitmap>(width, height, PixelFormat32bppARGB);
        if (state.gdiplus->GetLastStatus() != Gdiplus::Ok) return nullptr;
        Gdiplus::Graphics graphics(state.gdiplus.get());
        Gdiplus::ImageAttributes attributes;
        if (graphics.GetLastStatus() != Gdiplus::Ok || attributes.GetLastStatus() != Gdiplus::Ok ||
            graphics.DrawImage(image.get(), Gdiplus::Rect(0, 0, width, height),
                x, y, width, height, Gdiplus::UnitPixel, &attributes) != Gdiplus::Ok) return nullptr;
    }
    return result;
}
std::unique_ptr<NativePixels> NativePixels::FromResource(int id, const wchar_t* type,
        std::intptr_t module, bool d2d, std::intptr_t wic_factory) {
    if (!type) { return nullptr; }
    const auto instance = module ? reinterpret_cast<HMODULE>(module) : GetModuleHandleW(nullptr);
    const auto name = MAKEINTRESOURCEW(static_cast<WORD>(id));
    const HRSRC resource = FindResourceW(instance, name, type);
    if (!resource) { return nullptr; }
    // Original F0980 treats RT_BITMAP as a DIB resource only on GDI+. WIC's
    // F0B70 decodes the resource bytes as an encoded image even for this type.
    if (!d2d && type == RT_BITMAP) {
        std::unique_ptr<Gdiplus::Bitmap> bitmap(Gdiplus::Bitmap::FromResource(instance, name));
        if (!bitmap || bitmap->GetLastStatus() != Gdiplus::Ok) { return nullptr; }
        auto result = std::unique_ptr<NativePixels>(new NativePixels);
        result->storage_->gdiplus.reset(bitmap->Clone(0, 0, static_cast<INT>(bitmap->GetWidth()),
            static_cast<INT>(bitmap->GetHeight()), bitmap->GetPixelFormat()));
        if (!result->storage_->gdiplus || result->storage_->gdiplus->GetLastStatus() != Gdiplus::Ok) { return nullptr; }
        return result;
    }
    const DWORD size = SizeofResource(instance, resource);
    if (!size || size > static_cast<DWORD>((std::numeric_limits<int>::max)())) { return nullptr; }
    const HGLOBAL loaded = LoadResource(instance, resource);
    if (!loaded) { return nullptr; }
    return Decode(LockResource(loaded), static_cast<int>(size), d2d, wic_factory);
}
std::unique_ptr<NativePixels> NativePixels::FromBitmap(std::intptr_t bitmap,
                                                      bool d2d, std::intptr_t wic_factory) {
    if (!bitmap) { return nullptr; }
    auto result = std::unique_ptr<NativePixels>(new NativePixels);
    auto& state = *result->storage_;
    const auto handle = reinterpret_cast<HBITMAP>(bitmap);
    if (d2d) {
        auto* factory = reinterpret_cast<IWICImagingFactory*>(wic_factory);
        if (!factory) { return nullptr; }
        Microsoft::WRL::ComPtr<IWICBitmap> native;
        if (FAILED(factory->CreateBitmapFromHBITMAP(handle, nullptr, WICBitmapIgnoreAlpha, native.GetAddressOf())) ||
            !state.Convert(factory, native.Get())) { return nullptr; }
    } else {
        state.gdiplus.reset(Gdiplus::Bitmap::FromHBITMAP(handle, nullptr));
        if (!state.gdiplus || state.gdiplus->GetLastStatus() != Gdiplus::Ok) { return nullptr; }
    }
    return result;
}
std::unique_ptr<NativePixels> NativePixels::FromIcon(std::intptr_t icon,
                                                    bool d2d, std::intptr_t wic_factory) {
    if (!icon) { return nullptr; }
    auto result = std::unique_ptr<NativePixels>(new NativePixels);
    auto& state = *result->storage_;
    const auto handle = reinterpret_cast<HICON>(icon);
    if (d2d) {
        auto* factory = reinterpret_cast<IWICImagingFactory*>(wic_factory);
        if (!factory) { return nullptr; }
        Microsoft::WRL::ComPtr<IWICBitmap> native;
        if (FAILED(factory->CreateBitmapFromHICON(handle, native.GetAddressOf())) ||
            !state.Convert(factory, native.Get())) { return nullptr; }
    } else {
        state.gdiplus.reset(Gdiplus::Bitmap::FromHICON(handle));
        if (!state.gdiplus || state.gdiplus->GetLastStatus() != Gdiplus::Ok) { return nullptr; }
    }
    return result;
}
int NativePixels::Width() const {
    return storage_->gdiplus ? static_cast<int>(storage_->gdiplus->GetWidth()) : storage_->width;
}
int NativePixels::Height() const {
    return storage_->gdiplus ? static_cast<int>(storage_->gdiplus->GetHeight()) : storage_->height;
}
std::intptr_t NativePixels::GdiplusBitmap() const {
    return reinterpret_cast<std::intptr_t>(storage_->gdiplus.get());
}
std::intptr_t NativePixels::WicBitmap() const {
    return reinterpret_cast<std::intptr_t>(storage_->wic.Get());
}
} // namespace xcgui::images
