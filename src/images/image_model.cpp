// Independent image source/frame model for raw, encoded, resource and native inputs.
// Evidence: docs/EVIDENCE-XIMAGE-DATA.md; original CImageSrc refs +72 and
// CImageFrame refs +88 start at zero, default autoDestroy TRUE. Frame holds
// exactly one source reference regardless of its own external reference count.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include "xcgui_undocumented.h"
#include "../object_model.h"
#include "../resource_file.h"
#include "image_model.h"
#include "native_pixels.h"
#include "natural_renderer.h"
#include <shellapi.h>
#include <memory>
#include <string>

namespace {
constexpr int source_chain[] = {82};
constexpr int frame_chain[] = {88};
struct Source {
    xcgui::ObjectHeader header{xcgui::Kind::image_source, 82, 82, 0, source_chain, 1};
    std::unique_ptr<xcgui::images::NativePixels> pixels;
    // Source-owned provenance, independent of pixels and stable across ModifyData.
    // Raw/native inputs have no name. File sources also use this stored label
    // for delayed GDI loading; native getters do not consume that state.
    std::wstring file;
    int refs = 0;
    BOOL auto_destroy = TRUE;
};
struct Frame {
    xcgui::ObjectHeader header{xcgui::Kind::image_frame, 88, 88, 0, frame_chain, 1};
    HIMAGE source = nullptr;
    int refs = 0;
    BOOL auto_destroy = TRUE;
    xcgui::images::ImageDrawState draw;
    ~Frame() { if (source) { XImgSrc_Release(source); } }
};

Source* FindSource(HIMAGE handle) {
    auto* object = xcgui::LookupObject(xcgui::FromHandle(handle));
    return object && object->kind == xcgui::Kind::image_source ? reinterpret_cast<Source*>(object) : nullptr;
}
Source* RequireSource(HIMAGE handle) {
    auto* source = FindSource(handle);
    if (!source) { XDebug_Print(2, "XImgSrc: invalid image source handle"); }
    return source;
}
Frame* FindFrame(HIMAGE handle) {
    auto* object = xcgui::LookupObject(xcgui::FromHandle(handle));
    return object && object->kind == xcgui::Kind::image_frame ? reinterpret_cast<Frame*>(object) : nullptr;
}
Frame* RequireFrame(HIMAGE handle) {
    auto* frame = FindFrame(handle);
    if (!frame) {
        XDebug_Print(2, "XImage: invalid image frame handle");
        return nullptr;
    }
    return frame;
}
std::unique_ptr<xcgui::images::NativePixels> CopyPixels(const void* data, int width, int height) {
    return xcgui::images::NativePixels::Create(data, width, height, XC_IsEnableD2D() != FALSE, XC_GetWicFactory());
}
template<typename T> HIMAGE Publish(std::unique_ptr<T> object) {
    const auto handle = xcgui::RegisterObject(&object->header);
    if (!handle) { return nullptr; }
    object.release();
    return reinterpret_cast<HIMAGE>(xcgui::ToHandle(handle));
}
HIMAGE PublishFrame(std::unique_ptr<Frame> frame, HIMAGE source_handle) {
    auto* source = FindSource(source_handle);
    auto* published = frame.get();
    const HIMAGE handle = Publish(std::move(frame));
    // Commit the source hold only after publication can no longer fail. A
    // failed LoadSrc must not run normal Release against the caller's refs0
    // (or negative-ref) source and accidentally auto-destroy that source.
    if (handle && source) {
        published->source = source_handle;
        source->refs = static_cast<int>(static_cast<unsigned>(source->refs) + 1u);
    }
    return handle;
}
HIMAGE PublishSource(std::unique_ptr<xcgui::images::NativePixels> pixels, std::wstring file = {}) {
    if (!pixels) { return nullptr; }
    auto source = std::make_unique<Source>();
    source->pixels = std::move(pixels);
    source->file = std::move(file);
    return Publish(std::move(source));
}
template<typename Loader> HIMAGE LoadFrame(Loader load_source) {
    HIMAGE source = nullptr;
    try {
        auto frame = std::make_unique<Frame>();
        source = load_source();
        if (!source) { return nullptr; }
        const HIMAGE handle = PublishFrame(std::move(frame), source);
        if (!handle) { XImgSrc_Destroy(source); }
        return handle;
    } catch (...) {
        if (source) { XImgSrc_Destroy(source); }
        return nullptr;
    }
}
void EraseSource(HIMAGE handle, Source* source) {
    xcgui::UnregisterObject(xcgui::FromHandle(handle));
    delete source;
}
void EraseFrame(HIMAGE handle, Frame* frame) {
    // The original destructor releases its source before unregistering the
    // frame; a caller that explicitly destroyed that source takes its error path.
    if (frame->source) {
        XImgSrc_Release(frame->source);
        frame->source = nullptr;
    }
    xcgui::UnregisterObject(xcgui::FromHandle(handle));
    delete frame;
}
bool ReplacePixels(Source* source, const void* data, int width, int height) {
    auto replacement = CopyPixels(data, width, height);
    if (!replacement) { return false; }
    source->pixels = std::move(replacement);
    return true;
}
xcgui::images::NativePixels* ConsumePixels(Source* source) {
    if (!source->pixels && !XC_IsEnableD2D() && !source->file.empty()) {
        try {
            if (xcgui::resource_file::RequestLoad(source->file.c_str())) {
                const auto resolved = xcgui::resource_file::Resolve(source->file.c_str());
                source->pixels = xcgui::images::NativePixels::FromFile(resolved.c_str(), false, 0);
            }
        } catch (...) { }
    }
    return source->pixels.get();
}
} // namespace

extern "C" HIMAGE WINAPI XImgSrc_LoadFile(const wchar_t* file) {
    if (!xcgui::resource_file::IsImageFileName(file)) return nullptr;
    try {
        auto source = std::make_unique<Source>();
        const auto resolved = xcgui::resource_file::Resolve(file);
        const bool d2d = XC_IsEnableD2D() != FALSE;
        if (d2d || !xcgui::resource_file::DelayLoad()) {
            source->pixels = xcgui::images::NativePixels::FromFile(resolved.c_str(), d2d, XC_GetWicFactory());
            if (!source->pixels) return nullptr;
        }
        source->file = resolved.substr(0, 256);
        return Publish(std::move(source));
    } catch (...) { return nullptr; }
}
extern "C" HIMAGE WINAPI XImgSrc_LoadFileRect(const wchar_t* file, int x, int y, int width, int height) {
    if (!file) return nullptr;
    try {
        const bool d2d = XC_IsEnableD2D() != FALSE;
        const auto resolved = d2d ? std::wstring(file) : xcgui::resource_file::Resolve(file);
        return PublishSource(xcgui::images::NativePixels::FromFileRect(resolved.c_str(), x, y, width, height,
            d2d, XC_GetWicFactory()), std::wstring(file).substr(0, 256));
    } catch (...) { return nullptr; }
}
extern "C" HIMAGE WINAPI XImgSrc_LoadFromData(const void* data, int width, int height) {
    try {
        auto pixels = CopyPixels(data, width, height);
        if (!pixels) { return nullptr; }
        auto source = std::make_unique<Source>();
        source->pixels = std::move(pixels);
        return Publish(std::move(source));
    } catch (...) { return nullptr; }
}
extern "C" HIMAGE WINAPI XImgSrc_LoadMemory(const void* data, int size) {
    try {
        const bool d2d = XC_IsEnableD2D() != FALSE;
        return PublishSource(xcgui::images::NativePixels::Decode(data, size, d2d, XC_GetWicFactory()),
                             d2d ? L"从内存加载:" : L"从内存加载");
    } catch (...) { return nullptr; }
}
extern "C" HIMAGE WINAPI XImgSrc_LoadMemoryRect(const void* data, int size, int x, int y, int width, int height) {
    try {
        const bool d2d = XC_IsEnableD2D() != FALSE;
        return PublishSource(xcgui::images::NativePixels::DecodeRect(data, size, x, y, width, height,
            d2d, XC_GetWicFactory()), d2d ? L"从内存加载:" : L"从内存加载");
    } catch (...) { return nullptr; }
}
extern "C" HIMAGE WINAPI XImgSrc_LoadFromImage(const void* image) {
    try { return PublishSource(xcgui::images::NativePixels::FromImage(image, XC_IsEnableD2D() != FALSE)); }
    catch (...) { return nullptr; }
}
extern "C" HIMAGE WINAPI XImgSrc_LoadRes(int id, const wchar_t* type, HMODULE module) {
    try {
        auto pixels = xcgui::images::NativePixels::FromResource(id, type, reinterpret_cast<std::intptr_t>(module),
                                                              XC_IsEnableD2D() != FALSE, XC_GetWicFactory());
        if (!pixels) { return nullptr; }
        return PublishSource(std::move(pixels), L"资源ID(" + std::to_wstring(id) + L"),类型(从资源中加载的图片)");
    } catch (...) { return nullptr; }
}
extern "C" HIMAGE WINAPI XImgSrc_LoadFromHBITMAP(HBITMAP bitmap) {
    try {
        return PublishSource(xcgui::images::NativePixels::FromBitmap(reinterpret_cast<std::intptr_t>(bitmap),
            XC_IsEnableD2D() != FALSE, XC_GetWicFactory()));
    } catch (...) { return nullptr; }
}
extern "C" HIMAGE WINAPI XImgSrc_LoadFromHICON(HICON icon) {
    try {
        return PublishSource(xcgui::images::NativePixels::FromIcon(reinterpret_cast<std::intptr_t>(icon),
            XC_IsEnableD2D() != FALSE, XC_GetWicFactory()));
    } catch (...) { return nullptr; }
}
extern "C" HIMAGE WINAPI XImgSrc_LoadFromExtractIcon(const wchar_t* file) {
    try {
        const auto icon = ExtractIconW(nullptr, file, 0);
        // ExtractIcon's nonzero failure sentinel is not an owned HICON.
        if (reinterpret_cast<std::uintptr_t>(icon) <= 1u) { return nullptr; }
        struct IconOwner {
            HICON value;
            ~IconOwner() { DestroyIcon(value); }
        } owned{icon};
        return PublishSource(xcgui::images::NativePixels::FromIcon(reinterpret_cast<std::intptr_t>(owned.value),
            XC_IsEnableD2D() != FALSE, XC_GetWicFactory()));
    } catch (...) { return nullptr; }
}
extern "C" const wchar_t* WINAPI XImgSrc_GetFile(HIMAGE hImage) {
    const auto* source = RequireSource(hImage);
    return source->file.empty() ? nullptr : source->file.c_str();
}
extern "C" BOOL WINAPI XImgSrc_ModifyData(HIMAGE hImage, const void* data, int width, int height) {
    auto* source = RequireSource(hImage);
    try { return ReplacePixels(source, data, width, height) ? TRUE : FALSE; }
    catch (...) { return FALSE; }
}
extern "C" int WINAPI XImgSrc_GetWidth(HIMAGE hImage) {
    auto* pixels = ConsumePixels(RequireSource(hImage));
    return pixels ? pixels->Width() : 0;
}
extern "C" int WINAPI XImgSrc_GetHeight(HIMAGE hImage) {
    auto* pixels = ConsumePixels(RequireSource(hImage));
    return pixels ? pixels->Height() : 0;
}
extern "C" vint WINAPI XImgSrc_GetGdiplusBitmap(HIMAGE hImage) {
    const auto& pixels = RequireSource(hImage)->pixels;
    return pixels ? pixels->GdiplusBitmap() : 0;
}
extern "C" vint WINAPI XImgSrc_GetWicBitMap(HIMAGE hImage) {
    const auto& pixels = RequireSource(hImage)->pixels;
    return pixels ? pixels->WicBitmap() : 0;
}
extern "C" void WINAPI XImgSrc_EnableAutoDestroy(HIMAGE hImage, BOOL bEnable) { RequireSource(hImage)->auto_destroy = bEnable; }
extern "C" void WINAPI XImgSrc_AddRef(HIMAGE hImage) {
    auto* source = RequireSource(hImage);
    source->refs = static_cast<int>(static_cast<unsigned>(source->refs) + 1u);
}
extern "C" int WINAPI XImgSrc_GetRefCount(HIMAGE hImage) { return RequireSource(hImage)->refs; }
extern "C" void WINAPI XImgSrc_Release(HIMAGE hImage) {
    auto* source = RequireSource(hImage);
    source->refs = static_cast<int>(static_cast<unsigned>(source->refs) - 1u);
    if (source->auto_destroy && source->refs < 1) { EraseSource(hImage, source); }
}
extern "C" void WINAPI XImgSrc_Destroy(HIMAGE hImage) { EraseSource(hImage, RequireSource(hImage)); }

extern "C" HIMAGE WINAPI XImage_LoadSrc(HIMAGE hImageSrc) {
    if (!hImageSrc) { return nullptr; }
    try {
        // Measured original: a non-null non-source handle creates an empty frame.
        return PublishFrame(std::make_unique<Frame>(), hImageSrc);
    } catch (...) { return nullptr; }
}
extern "C" HIMAGE WINAPI XImage_LoadFromData(const void* data, int width, int height) {
    // Allocate the frame before creating its source so any allocation failure
    // cannot strand a zero-ref source in the object table.
    HIMAGE source = nullptr;
    try {
        auto frame = std::make_unique<Frame>();
        source = XImgSrc_LoadFromData(data, width, height);
        if (!source) { return nullptr; }
        const HIMAGE handle = PublishFrame(std::move(frame), source);
        if (!handle) { XImgSrc_Destroy(source); }
        return handle;
    } catch (...) {
        // This source was created privately for the failed call, unlike the
        // caller-owned source passed to LoadSrc.
        if (source) { XImgSrc_Destroy(source); }
        return nullptr;
    }
}
extern "C" HIMAGE WINAPI XImage_LoadMemory(const void* data, int size) {
    return LoadFrame([&] { return XImgSrc_LoadMemory(data, size); });
}
extern "C" HIMAGE WINAPI XImage_LoadFileAdaptive(const wchar_t* file,
        int leftSize, int topSize, int rightSize, int bottomSize) {
    const auto frame = LoadFrame([&] { return XImgSrc_LoadFile(file); });
    if (frame) XImage_SetDrawTypeAdaptive(frame, leftSize, topSize, rightSize, bottomSize);
    return frame;
}
extern "C" HIMAGE WINAPI XImage_LoadFileRect(const wchar_t* file, int x, int y, int width, int height) {
    return LoadFrame([&] { return XImgSrc_LoadFileRect(file, x, y, width, height); });
}
extern "C" HIMAGE WINAPI XImage_LoadMemoryAdaptive(const void* data, int size,
    int leftSize, int topSize, int rightSize, int bottomSize) {
    const auto frame = LoadFrame([&] { return XImgSrc_LoadMemory(data, size); });
    if (frame) XImage_SetDrawTypeAdaptive(frame, leftSize, topSize, rightSize, bottomSize);
    return frame;
}
extern "C" HIMAGE WINAPI XImage_LoadMemoryRect(const void* data, int size, int x, int y, int width, int height) {
    return LoadFrame([&] { return XImgSrc_LoadMemoryRect(data, size, x, y, width, height); });
}
extern "C" HIMAGE WINAPI XImage_LoadFromImage(const void* image) {
    return LoadFrame([&] { return XImgSrc_LoadFromImage(image); });
}
extern "C" HIMAGE WINAPI XImage_LoadRes(int id, const wchar_t* type, HMODULE module) {
    return LoadFrame([&] { return XImgSrc_LoadRes(id, type, module); });
}
extern "C" HIMAGE WINAPI XImage_LoadResAdaptive(int id, const wchar_t* type,
    int leftSize, int topSize, int rightSize, int bottomSize, HMODULE module) {
    const auto frame = LoadFrame([&] { return XImgSrc_LoadRes(id, type, module); });
    if (frame) XImage_SetDrawTypeAdaptive(frame, leftSize, topSize, rightSize, bottomSize);
    return frame;
}
extern "C" HIMAGE WINAPI XImage_LoadFromHBITMAP(HBITMAP bitmap) {
    return LoadFrame([&] { return XImgSrc_LoadFromHBITMAP(bitmap); });
}
extern "C" HIMAGE WINAPI XImage_LoadFromHICON(HICON icon) {
    return LoadFrame([&] { return XImgSrc_LoadFromHICON(icon); });
}
extern "C" HIMAGE WINAPI XImage_LoadFromExtractIcon(const wchar_t* file) {
    return LoadFrame([&] { return XImgSrc_LoadFromExtractIcon(file); });
}
extern "C" BOOL WINAPI XImage_ModifyData(HIMAGE hImage, const void* data, int width, int height) {
    auto* frame = RequireFrame(hImage);
    if (!frame->source) { return FALSE; }
    return XImgSrc_ModifyData(frame->source, data, width, height);
}
extern "C" int WINAPI XImage_GetWidth(HIMAGE hImage) {
    auto* frame = RequireFrame(hImage);
    return frame->source ? frame->draw.Width(XImgSrc_GetWidth(frame->source)) : 0;
}
extern "C" int WINAPI XImage_GetHeight(HIMAGE hImage) {
    auto* frame = RequireFrame(hImage);
    return frame->source ? frame->draw.Height(XImgSrc_GetHeight(frame->source)) : 0;
}
extern "C" HIMAGE WINAPI XImage_GetImageSrc(HIMAGE hImage) { return RequireFrame(hImage)->source; }
extern "C" vint WINAPI XImage_GetGdiplusBitmap(HIMAGE hImage) {
    auto* frame = RequireFrame(hImage);
    return frame->source ? XImgSrc_GetGdiplusBitmap(frame->source) : 0;
}
extern "C" vint WINAPI XImage_GetWicBitMap(HIMAGE hImage) {
    auto* frame = RequireFrame(hImage);
    return frame->source ? XImgSrc_GetWicBitMap(frame->source) : 0;
}
extern "C" void WINAPI XImage_EnableAutoDestroy(HIMAGE hImage, BOOL bEnable) { RequireFrame(hImage)->auto_destroy = bEnable; }
extern "C" void WINAPI XImage_EnableCenter(HIMAGE hImage, BOOL bCenter) { RequireFrame(hImage)->draw.center = bCenter; }
extern "C" BOOL WINAPI XImage_IsCenter(HIMAGE hImage) { return RequireFrame(hImage)->draw.center; }
extern "C" BOOL WINAPI XImage_SetDrawType(HIMAGE hImage, image_draw_type_ type) {
    auto* frame = RequireFrame(hImage);
    if (type == image_draw_type_adaptive || static_cast<unsigned>(type) > 5u) return FALSE;
    frame->draw.type = static_cast<int>(type);
    return TRUE;
}
extern "C" image_draw_type_ WINAPI XImage_GetDrawType(HIMAGE hImage) {
    return static_cast<image_draw_type_>(RequireFrame(hImage)->draw.type);
}
extern "C" BOOL WINAPI XImage_IsStretch(HIMAGE hImage) { return RequireFrame(hImage)->draw.type == image_draw_type_stretch; }
extern "C" BOOL WINAPI XImage_IsAdaptive(HIMAGE hImage) { return RequireFrame(hImage)->draw.type == image_draw_type_adaptive; }
extern "C" BOOL WINAPI XImage_IsTile(HIMAGE hImage) { return RequireFrame(hImage)->draw.type == image_draw_type_tile; }
extern "C" void WINAPI XImage_EnableTranColor(HIMAGE hImage, BOOL bEnable) {
    RequireFrame(hImage)->draw.transparent_color_enabled = bEnable;
}
extern "C" void WINAPI XImage_SetTranColor(HIMAGE hImage, COLORREF color) {
    XImage_SetTranColorEx(hImage, color, 255);
}
extern "C" void WINAPI XImage_SetTranColorEx(HIMAGE hImage, COLORREF color, BYTE tranColor) {
    // COLORREF's low byte is red; the high byte is not part of the color.
    // tranColor is the source alpha to match, not the replacement alpha.
    RequireFrame(hImage)->draw.transparent_color =
        (static_cast<std::uint32_t>(tranColor) << 24) |
        (static_cast<std::uint32_t>(GetRValue(color)) << 16) |
        (static_cast<std::uint32_t>(GetGValue(color)) << 8) | GetBValue(color);
}
extern "C" float WINAPI XImage_SetRotateAngle(HIMAGE hImage, float fAngle) {
    auto& draw = RequireFrame(hImage)->draw;
    const float previous = draw.angle;
    draw.angle = fAngle;
    return previous;
}
extern "C" void WINAPI XImage_SetScaleSize(HIMAGE hImage, int width, int height) {
    auto& draw = RequireFrame(hImage)->draw;
    draw.scale_width = width;
    draw.scale_height = height;
}
extern "C" void WINAPI XImage_SetSplitEqual(HIMAGE hImage, int nCount, int iIndex) {
    auto& draw = RequireFrame(hImage)->draw;
    if (iIndex >= 0 && iIndex < nCount) {
        draw.split_count = nCount;
        draw.split_index = iIndex;
    }
}
extern "C" BOOL WINAPI XImage_SetDrawTypeAdaptive(HIMAGE hImage, int leftSize, int topSize, int rightSize, int bottomSize) {
    auto& draw = RequireFrame(hImage)->draw;
    draw.left = leftSize; draw.top = topSize; draw.right = rightSize; draw.bottom = bottomSize;
    draw.type = image_draw_type_adaptive;
    return TRUE;
}
namespace xcgui::images {
ImageDrawState GetImageDrawState(std::intptr_t frame) { return RequireFrame(reinterpret_cast<HIMAGE>(frame))->draw; }
ImagePixelsView GetImagePixelsForDraw(std::intptr_t handle) {
    auto* pixels = ConsumePixels(RequireSource(reinterpret_cast<HIMAGE>(handle)));
    if (!pixels) return {};
    const auto wic = pixels->WicBitmap();
    return {wic ? wic : pixels->GdiplusBitmap(), pixels->Width(), pixels->Height(), wic != 0};
}
}
extern "C" void WINAPI XImage_AddRef(HIMAGE hImage) {
    auto* frame = RequireFrame(hImage);
    frame->refs = static_cast<int>(static_cast<unsigned>(frame->refs) + 1u);
}
extern "C" int WINAPI XImage_GetRefCount(HIMAGE hImage) { return RequireFrame(hImage)->refs; }
extern "C" void WINAPI XImage_Release(HIMAGE hImage) {
    auto* frame = RequireFrame(hImage);
    frame->refs = static_cast<int>(static_cast<unsigned>(frame->refs) - 1u);
    if (frame->auto_destroy && frame->refs < 1) { EraseFrame(hImage, frame); }
}
extern "C" void WINAPI XImage_Destroy(HIMAGE hImage) { EraseFrame(hImage, RequireFrame(hImage)); }

extern "C" void WINAPI ImgFrame_Attach(HIMAGE* slot, HIMAGE image) {
    if (*slot == image) return;
    // Original 0xf6340: preserve raw equality/storage, but use the registry's
    // low32 lookup. Releasing an alias may invalidate image before lookup.
    if (*slot && FindFrame(*slot)) XImage_Release(*slot);
    *slot = nullptr;
    if (image && FindFrame(image)) {
        *slot = image;
        XImage_AddRef(image);
    }
}
