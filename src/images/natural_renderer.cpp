#include "natural_renderer.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <d2d1.h>
#include <d3d11.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <memory>
#include <mutex>
#include <optional>

namespace xcgui::images {
namespace {
using Microsoft::WRL::ComPtr;

struct GdiAttributes {
    std::optional<Gdiplus::ImageAttributes> value;
    Gdiplus::Status Initialize(bool wrap, bool enabled, std::uint32_t color) {
        if (!wrap && !enabled) return Gdiplus::Ok;
        value.emplace();
        auto status = value->GetLastStatus();
        if (status == Gdiplus::Ok && wrap)
            status = value->SetWrapMode(Gdiplus::WrapModeTileFlipXY, Gdiplus::Color(0xff000000), FALSE);
        if (status == Gdiplus::Ok && enabled) {
            Gdiplus::ColorMap map{Gdiplus::Color(color), Gdiplus::Color(0x00ffffff)};
            status = value->SetRemapTable(1, &map);
        }
        return status;
    }
    Gdiplus::ImageAttributes* Get() { return value ? &*value : nullptr; }
};

Gdiplus::Status RotateGdi(Gdiplus::Graphics& graphics, float angle, float x, float y) {
    if (angle == 0.0f) return Gdiplus::Ok;
    auto status = graphics.TranslateTransform(x, y);
    if (status == Gdiplus::Ok) status = graphics.RotateTransform(angle);
    if (status == Gdiplus::Ok) status = graphics.TranslateTransform(-x, -y);
    return status;
}

struct D2DRotation {
    ID2D1RenderTarget* target;
    D2D1_MATRIX_3X2_F previous{};
    bool active;
    D2DRotation(ID2D1RenderTarget* value, float angle, float x, float y) : target(value), active(angle != 0.0f) {
        if (active) {
            target->GetTransform(&previous);
            target->SetTransform(D2D1::Matrix3x2F::Rotation(angle, D2D1::Point2F(x, y)));
        }
    }
    ~D2DRotation() { if (active) target->SetTransform(previous); }
};

struct DeviceDC {
    HDC dc;
    int saved;
    explicit DeviceDC(HDC value) : dc(value), saved(SaveDC(value)) {
        if (!saved) return;
        SetMapMode(dc, MM_TEXT);
        SetWindowOrgEx(dc, 0, 0, nullptr);
        SetViewportOrgEx(dc, 0, 0, nullptr);
    }
    ~DeviceDC() { if (saved) RestoreDC(dc, saved); }
};

struct GdiCanvas {
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ previous = nullptr;
    RECT clip{};
    int x = 0, y = 0;
    ~GdiCanvas() {
        if (previous) SelectObject(dc, previous);
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
    }
    HRESULT Initialize(HDC destination, int origin_x, int origin_y, int width, int height) {
        x = origin_x; y = origin_y;
        const int region = GetClipBox(destination, &clip);
        if (region == ERROR) return E_FAIL;
        if (region == NULLREGION) return S_FALSE;
        dc = CreateCompatibleDC(destination);
        bitmap = CreateCompatibleBitmap(destination, std::max<LONG>(width, clip.right - x),
                                        std::max<LONG>(height, clip.bottom - y));
        if (!dc || !bitmap) return E_OUTOFMEMORY;
        previous = SelectObject(dc, bitmap);
        if (!previous || previous == HGDI_ERROR) { previous = nullptr; return E_FAIL; }
        return BitBlt(dc, clip.left - x, clip.top - y, clip.right - clip.left, clip.bottom - clip.top,
                      destination, clip.left, clip.top, SRCCOPY) ? S_OK : E_FAIL;
    }
    HRESULT Present(HDC destination) const {
        return BitBlt(destination, clip.left, clip.top, clip.right - clip.left, clip.bottom - clip.top,
                      dc, clip.left - x, clip.top - y, SRCCOPY) ? S_OK : E_FAIL;
    }
};

struct Surface {
    int width = 0, height = 0;
    HDC dc = nullptr;
    HBITMAP dib = nullptr;
    HGDIOBJ previous = nullptr;
    unsigned char* pixels = nullptr;
    ComPtr<ID3D11Texture2D> texture, staging;
    ComPtr<ID2D1RenderTarget> target;
    ~Surface() {
        if (previous) SelectObject(dc, previous);
        if (dib) DeleteObject(dib);
        if (dc) DeleteDC(dc);
    }
    HRESULT Initialize(ID3D11Device* device, ID2D1Factory* factory, int w, int h) {
        width = w; height = h;
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = w; info.bmiHeader.biHeight = -h;
        info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
        dc = CreateCompatibleDC(nullptr);
        void* bits = nullptr;
        dib = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!dc || !dib || !bits) return E_OUTOFMEMORY;
        pixels = static_cast<unsigned char*>(bits);
        previous = SelectObject(dc, dib);

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = w; desc.Height = h;
        desc.MipLevels = 1; desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        HRESULT hr = device->CreateTexture2D(&desc, nullptr, texture.GetAddressOf());
        if (FAILED(hr)) return hr;
        ComPtr<IDXGISurface> dxgi;
        hr = texture.As(&dxgi);
        if (FAILED(hr)) return hr;
        const auto properties = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
        hr = factory->CreateDxgiSurfaceRenderTarget(dxgi.Get(), &properties, target.GetAddressOf());
        if (FAILED(hr)) return hr;
        desc.Usage = D3D11_USAGE_STAGING;
        desc.BindFlags = 0;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        return device->CreateTexture2D(&desc, nullptr, staging.GetAddressOf());
    }
};

struct HardwareRenderer {
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    std::unique_ptr<Surface> surface;

    template<class Painter>
    HRESULT Draw(HDC dc, IWICBitmapSource* image, ID2D1Factory* factory,
                 int width, int height, Painter paint) {
        HRESULT hr = S_OK;
        if (!device) {
            // DC/software D2D differs by one RGB channel at 144 DPI. The
            // existing native evidence reproduces the original only here.
            hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
                D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION,
                device.GetAddressOf(), nullptr, context.GetAddressOf());
            if (FAILED(hr)) return hr;
        }
        if (!surface || surface->width != width || surface->height != height) {
            auto replacement = std::make_unique<Surface>();
            hr = replacement->Initialize(device.Get(), factory, width, height);
            if (FAILED(hr)) return hr;
            surface = std::move(replacement);
        }
        auto& buffer = *surface;
        RECT clip{};
        const int region = GetClipBox(dc, &clip);
        if (region == ERROR) return E_FAIL;
        if (region == NULLREGION) return S_OK;
        // Seed the render target with the real GDI backdrop, with opaque
        // alpha. GDI does not maintain DIB alpha. Composite just once in D2D.
        if (!BitBlt(buffer.dc, 0, 0, width, height, dc, 0, 0, SRCCOPY)) return E_FAIL;
        GdiFlush();
        for (std::size_t i = 3; i < static_cast<std::size_t>(width) * height * 4; i += 4)
            buffer.pixels[i] = 255;
        context->UpdateSubresource(buffer.texture.Get(), 0, nullptr, buffer.pixels, width * 4, 0);
        ComPtr<ID2D1Bitmap> bitmap;
        const auto properties = D2D1::BitmapProperties(
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
        // Primitive-only painters use the same hardware canvas without a bitmap.
        if (image) {
            hr = buffer.target->CreateBitmapFromWicBitmap(image, &properties, bitmap.GetAddressOf());
            if (FAILED(hr)) return hr;
        }
        buffer.target->BeginDraw();
        buffer.target->PushAxisAlignedClip(D2D1::RectF(static_cast<float>(clip.left), static_cast<float>(clip.top),
            static_cast<float>(clip.right), static_cast<float>(clip.bottom)), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        paint(buffer.target.Get(), bitmap.Get());
        buffer.target->PopAxisAlignedClip();
        hr = buffer.target->EndDraw();
        if (FAILED(hr)) { surface.reset(); return hr; }
        context->CopyResource(buffer.staging.Get(), buffer.texture.Get());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        hr = context->Map(buffer.staging.Get(), 0, D3D11_MAP_READ, 0, &mapped);
        if (FAILED(hr)) return hr;
        for (int row = 0; row < height; ++row)
            std::memcpy(buffer.pixels + static_cast<std::size_t>(row) * width * 4,
                        static_cast<const unsigned char*>(mapped.pData) + static_cast<std::size_t>(row) * mapped.RowPitch,
                        static_cast<std::size_t>(width) * 4);
        context->Unmap(buffer.staging.Get(), 0);
        // The original HDC region remains authoritative, including a complex
        // outer clip. BitBlt is a 1:1 transfer, with no second interpolation.
        return BitBlt(dc, clip.left, clip.top, clip.right - clip.left, clip.bottom - clip.top,
                      buffer.dc, clip.left, clip.top, SRCCOPY) ? S_OK : E_FAIL;
    }
};

std::mutex renderer_mutex;
std::unique_ptr<HardwareRenderer> renderer;
} // namespace

long DrawNaturalImage(std::intptr_t dc_value, std::intptr_t image, bool d2d,
                      int x, int y, int width, int height,
                      int canvas_width, int canvas_height, std::intptr_t factory,
                      float source_x, float angle, bool transparent_color_enabled, std::uint32_t transparent_color) try {
    const auto dc = reinterpret_cast<HDC>(dc_value);
    SIZE window{}, viewport{}; POINT window_origin{}, viewport_origin{};
    GetWindowExtEx(dc, &window); GetViewportExtEx(dc, &viewport);
    GetWindowOrgEx(dc, &window_origin); GetViewportOrgEx(dc, &viewport_origin);
    const float sx = static_cast<float>(viewport.cx) / window.cx;
    const float sy = static_cast<float>(viewport.cy) / window.cy;
    const float left = (x - window_origin.x) * sx + viewport_origin.x;
    const float top = (y - window_origin.y) * sy + viewport_origin.y;
    const float w = width * sx, h = height * sy;
    DeviceDC device_dc(dc);
    if (!device_dc.saved) return E_FAIL;
    if (!d2d) {
        Gdiplus::Graphics graphics(dc);
        auto clip = CreateRectRgn(0, 0, 0, 0);
        if (!clip) return E_OUTOFMEMORY;
        const int has_clip = GetClipRgn(dc, clip);
        const auto clip_status = has_clip == 1 ? graphics.SetClip(clip, Gdiplus::CombineModeIntersect)
                                              : Gdiplus::Ok;
        DeleteObject(clip);
        if (has_clip < 0 || clip_status != Gdiplus::Ok) return E_FAIL;
        GdiAttributes attributes;
        if (attributes.Initialize(false, transparent_color_enabled, transparent_color) != Gdiplus::Ok) return E_FAIL;
        if (RotateGdi(graphics, angle, left + w * 0.5f, top + h * 0.5f) != Gdiplus::Ok) return E_FAIL;
        const auto status = graphics.DrawImage(reinterpret_cast<Gdiplus::Bitmap*>(image),
            Gdiplus::RectF(left, top, w, h), source_x, 0.0f,
            static_cast<float>(width), static_cast<float>(height), Gdiplus::UnitPixel, attributes.Get());
        graphics.Flush(Gdiplus::FlushIntentionSync);
        return status == Gdiplus::Ok ? S_OK : E_FAIL;
    }
    const std::lock_guard<std::mutex> lock(renderer_mutex);
    if (!renderer) renderer = std::make_unique<HardwareRenderer>();
    return renderer->Draw(dc, reinterpret_cast<IWICBitmapSource*>(image), reinterpret_cast<ID2D1Factory*>(factory),
                          canvas_width, canvas_height, [&](ID2D1RenderTarget* target, ID2D1Bitmap* bitmap) {
                              const D2DRotation rotation(target, angle, left + w * 0.5f, top + h * 0.5f);
                              target->DrawBitmap(bitmap, D2D1::RectF(left, top, left + w, top + h),
                                  1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                                  D2D1::RectF(source_x, 0.0f, source_x + width, static_cast<float>(height)));
                          });
} catch (const std::bad_alloc&) {
    // Return through PaintPicture so its enclosing DC/clip scope is restored.
    return E_OUTOFMEMORY;
}

long DrawImageModes(std::intptr_t dc_value, std::intptr_t image, bool d2d,
                    const ImageDrawState& state, int source_width, int source_height,
                    int x, int y, int width, int height, int draw_origin_x, int draw_origin_y,
                    int canvas_width, int canvas_height, std::intptr_t factory,
                    int picture_offset_x, int picture_offset_y) try {
    if (width < 0 || height < 0) return S_OK;
    const int image_width = state.Width(source_width), image_height = state.Height(source_height);
    const float slice_x = state.split_count > 0 ? static_cast<float>(state.split_index) * image_width : 0.0f;
    if (state.type == 0 && d2d) {
        return DrawNaturalImage(dc_value, image, d2d,
            x + (state.center ? (width - image_width) / 2 : 0),
            y + (state.center ? (height - image_height) / 2 : 0), image_width, image_height,
            canvas_width, canvas_height, factory, slice_x, state.angle,
            state.transparent_color_enabled != 0, state.transparent_color);
    }
    const auto dc = reinterpret_cast<HDC>(dc_value);
    SIZE window{}, viewport{}; POINT window_origin{}, viewport_origin{};
    GetWindowExtEx(dc, &window); GetViewportExtEx(dc, &viewport);
    GetWindowOrgEx(dc, &window_origin); GetViewportOrgEx(dc, &viewport_origin);
    const float sx = static_cast<float>(viewport.cx) / window.cx;
    const float sy = static_cast<float>(viewport.cy) / window.cy;
    const auto scaled = [](int value, float scale) { return scale == 1.0f ? value : static_cast<int>(value * scale + 0.5f); };
    const int ox = scaled(draw_origin_x - window_origin.x, sx) + viewport_origin.x;
    const int oy = scaled(draw_origin_y - window_origin.y, sy) + viewport_origin.y;
    const int local_x = x - draw_origin_x, local_y = y - draw_origin_y;
    // HDRAW converts the absolute endpoint before subtracting the rounded
    // canvas origin (sub_18006FF60 / sub_180070430). Separate rounding of
    // the logical origin and local endpoint loses the odd-origin DPI phase.
    const auto convert_x = [&](int value) { return scaled(value - window_origin.x, sx) + viewport_origin.x - ox; };
    const auto convert_y = [&](int value) { return scaled(value - window_origin.y, sy) + viewport_origin.y - oy; };
    int left = convert_x(x), top = convert_y(y);
    const int right = convert_x(x + width), bottom = convert_y(y + height);
    int dw = right - left, dh = bottom - top;
    if (state.type == 1 || state.type == 4) {
        // HDRAW's position/size route (70430) rounds the size at the layout
        // origin, independently of the picture's local position. Its rect
        // route (6FF60), used for adaptive/tile, rounds both endpoints.
        dw = convert_x(x - picture_offset_x + width) - convert_x(x - picture_offset_x);
        dh = convert_y(y - picture_offset_y + height) - convert_y(y - picture_offset_y);
    }
    if (state.type == 4) {
        int w = image_width, h = image_height;
        if (w > width || h > height) {
            const float wr = w > width ? static_cast<float>(w) / width : 0.0f;
            const float hr = h > height ? static_cast<float>(h) / height : 0.0f;
            const float factor = wr <= hr ? static_cast<float>(height) / h : static_cast<float>(width) / w;
            w = static_cast<int>(w * factor + 0.5f); h = static_cast<int>(h * factor + 0.5f);
        }
        left = convert_x(x + (state.center ? (width - w) / 2 : 0));
        top = convert_y(y + (state.center ? (height - h) / 2 : 0));
        dw = convert_x(x - picture_offset_x + w) - convert_x(x - picture_offset_x);
        dh = convert_y(y - picture_offset_y + h) - convert_y(y - picture_offset_y);
    }
    // Both native stretch paths snap a near-size destination to the complete
    // bitmap dimensions (sub_180089430 / sub_18006AD00), after HDRAW conversion.
    const bool near_size = (state.type == 1 || state.type == 4) &&
        !((std::abs(dw - source_width) > 3 || std::abs(dh - source_height) > 3) &&
          (static_cast<float>(dw) / source_width < 0.9f || static_cast<float>(dw) / source_width > 1.1f ||
           static_cast<float>(dh) / source_height < 0.9f || static_cast<float>(dh) / source_height > 1.1f));
    if (near_size) { dw = source_width; dh = source_height; }
    DeviceDC device_dc(dc);
    if (!device_dc.saved) return E_FAIL;
    if (!d2d) {
        // Original HDRAW paints at local canvas coordinates, then transfers
        // that canvas (sub_1800CCE00 / sub_1800CE6D0). A Graphics world
        // translation changes GDI+'s sampling arithmetic for negative source
        // extents, even when it lands on exactly the same device rectangle.
        GdiCanvas canvas;
        const auto initialized = canvas.Initialize(dc,
            static_cast<int>((draw_origin_x - window_origin.x) * sx) + viewport_origin.x,
            static_cast<int>((draw_origin_y - window_origin.y) * sy) + viewport_origin.y,
            canvas_width, canvas_height);
        if (initialized != S_OK) return initialized == S_FALSE ? S_OK : initialized;
        Gdiplus::Graphics graphics(canvas.dc);
        // Parent clipping is applied when the local canvas is presented.
        // Applying it here too changes GDI+'s rotated interpolation rounding.
        auto* bitmap = reinterpret_cast<Gdiplus::Bitmap*>(image);
        GdiAttributes attributes;
        if (attributes.Initialize(state.type != 0 && state.type != 3,
                state.transparent_color_enabled != 0, state.transparent_color) != Gdiplus::Ok) return E_FAIL;
        Gdiplus::Status status = Gdiplus::Ok;
        const auto accept = [&](Gdiplus::Status value) { if (value != Gdiplus::Ok) status = value; };
        if (state.type != 3) {
            // The GDI+ picture clip uses local logical endpoints under this
            // integer canvas transfer; converting it to an HDC picture
            // clip first loses the backend's distinct rounding phase.
            accept(graphics.SetClip(Gdiplus::Rect(scaled(local_x, sx), scaled(local_y, sy),
                scaled(local_x + width, sx) - scaled(local_x, sx),
                scaled(local_y + height, sy) - scaled(local_y, sy)), Gdiplus::CombineModeIntersect));
        }
        if (state.type == 0) {
            // Natural images retain fractional local positions. The picture
            // clip above is local too (sub_180070D20 / sub_180082880); clipping
            // at rounded absolute HDC coordinates discards the odd-origin edge.
            const float natural_x = (local_x + (state.center ? (width - image_width) / 2 : 0)) * sx;
            const float natural_y = (local_y + (state.center ? (height - image_height) / 2 : 0)) * sy;
            accept(RotateGdi(graphics, state.angle, natural_x + image_width * sx * 0.5f,
                            natural_y + image_height * sy * 0.5f));
            accept(graphics.DrawImage(bitmap, Gdiplus::RectF(natural_x, natural_y,
                image_width * sx, image_height * sy), slice_x, 0.0f,
                static_cast<float>(image_width), static_cast<float>(image_height), Gdiplus::UnitPixel, attributes.Get()));
        } else if (state.type == 3) {
            // Native tile clips its already-converted local rectangle a second
            // time in GDI+, but advances by the complete native source size,
            // not the frame's effective size or selected slice width.
            accept(graphics.SetClip(Gdiplus::Rect(scaled(left, sx), scaled(top, sy),
                scaled(right, sx) - scaled(left, sx), scaled(bottom, sy) - scaled(top, sy)), Gdiplus::CombineModeIntersect));
            for (int ty = top; ty < bottom; ty += source_height) for (int tx = left; tx < right; tx += source_width) {
                accept(RotateGdi(graphics, state.angle, tx + image_width * sx * 0.5f, ty + image_height * sy * 0.5f));
                accept(graphics.DrawImage(bitmap, Gdiplus::RectF(static_cast<float>(tx), static_cast<float>(ty),
                    image_width * sx, image_height * sy), slice_x, 0.0f, static_cast<float>(image_width),
                    static_cast<float>(image_height), Gdiplus::UnitPixel, attributes.Get()));
                if (state.angle != 0.0f) accept(graphics.ResetTransform());
            }
        } else {
            if (state.type == 1 || state.type == 4) {
                // Stretch/fixed-ratio sample the complete native bitmap. Frame
                // sizing affects fixed-ratio geometry, not this source rectangle.
                const float w = static_cast<float>(source_width), h = static_cast<float>(source_height);
                accept(RotateGdi(graphics, state.angle, left + dw * 0.5f, top + dh * 0.5f));
                if (near_size) accept(graphics.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor));
                accept(graphics.DrawImage(bitmap, Gdiplus::RectF(static_cast<float>(left), static_cast<float>(top),
                    static_cast<float>(dw), static_cast<float>(dh)), 0.0f, 0.0f, w, h, Gdiplus::UnitPixel, attributes.Get()));
            } else {
                // GDI adaptive halves the converted integer span before
                // adding the origin; D2D below retains the half pixel.
                accept(RotateGdi(graphics, state.angle, static_cast<float>(left + dw / 2),
                                static_cast<float>(top + dh / 2)));
                const int l = scaled(state.left, sx), t = scaled(state.top, sy);
                const int r = scaled(state.right, sx), b = scaled(state.bottom, sy);
                const int cw = std::max(0, right - left - r - l), ch = std::max(0, bottom - top - b - t);
                const int dx[] = {left, left + l, left + l + cw};
                const int dy[] = {top, top + t, top + t + ch};
                const int widths[] = {l, cw, r}, heights[] = {t, ch, b};
                const int xs[] = {0, state.left, image_width - state.right};
                const int ys[] = {0, state.top, image_height - state.bottom};
                const int ws[] = {state.left, image_width - state.right - state.left, r};
                const int hs[] = {state.top, image_height - state.bottom - state.top, b};
                for (int row = 0; row < 3; ++row) for (int col = 0; col < 3; ++col) {
                    if (widths[col] <= 0 || heights[row] <= 0 || (state.type == 5 && row == 1 && col == 1)) continue;
                    accept(graphics.DrawImage(bitmap, Gdiplus::Rect(dx[col], dy[row], widths[col], heights[row]),
                        xs[col], ys[row], ws[col], hs[row], Gdiplus::UnitPixel, attributes.Get()));
                }
            }
        }
        graphics.Flush(Gdiplus::FlushIntentionSync);
        return status == Gdiplus::Ok ? canvas.Present(dc) : E_FAIL;
    }
    const std::lock_guard<std::mutex> lock(renderer_mutex);
    if (!renderer) renderer = std::make_unique<HardwareRenderer>();
    return renderer->Draw(dc, reinterpret_cast<IWICBitmapSource*>(image), reinterpret_cast<ID2D1Factory*>(factory),
        canvas_width, canvas_height, [&](ID2D1RenderTarget* target, ID2D1Bitmap* bitmap) {
        const auto rect = [](int l, int t, int r, int b) {
            return D2D1::RectF(static_cast<float>(l), static_cast<float>(t), static_cast<float>(r), static_cast<float>(b));
        };
        if (state.type == 1 || state.type == 4) {
            // Installed type63 stretch/fixed-ratio uses sub_18006AD00,
            // which does not consume the angle (unlike sub_18006A7D0).
            target->DrawBitmap(bitmap, rect(ox + left, oy + top, ox + left + dw, oy + top + dh));
        } else if (state.type == 3) {
            target->PushAxisAlignedClip(rect(ox + left, oy + top, ox + right, oy + bottom), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            for (int ty = top; ty < bottom; ty += source_height) for (int tx = left; tx < right; tx += source_width) {
                const D2DRotation rotation(target, state.angle, ox + tx + image_width * sx * 0.5f,
                                           oy + ty + image_height * sy * 0.5f);
                target->DrawBitmap(bitmap, D2D1::RectF(static_cast<float>(ox + tx), static_cast<float>(oy + ty),
                    ox + tx + image_width * sx, oy + ty + image_height * sy),
                    1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                    D2D1::RectF(slice_x, 0.0f, slice_x + image_width, static_cast<float>(image_height)));
            }
            target->PopAxisAlignedClip();
        } else {
            const D2DRotation rotation(target, state.angle, ox + left + dw * 0.5f, oy + top + dh * 0.5f);
            const int l = scaled(state.left, sx), t = scaled(state.top, sy);
            const int r = scaled(state.right, sx), b = scaled(state.bottom, sy);
            const int dx[] = {ox + left, ox + left + l, ox + right - r, ox + right};
            const int dy[] = {oy + top, oy + top + t, oy + bottom - b, oy + bottom};
            const int xs[] = {0, state.left, image_width - state.right, image_width};
            const int ys[] = {0, state.top, image_height - state.bottom, image_height};
            for (int row = 0; row < 3; ++row) for (int col = 0; col < 3; ++col) {
                if (state.type == 5 && row == 1 && col == 1) continue;
                auto dest = rect(dx[col], dy[row], dx[col + 1], dy[row + 1]);
                if (row == 1 && col == 1) { dest.right = std::max(dest.left, dest.right); dest.bottom = std::max(dest.top, dest.bottom); }
                if (row == 1 && col == 2) { dest.left = static_cast<float>(std::max(dx[1], dx[2])); dest.right = dest.left + r; }
                if (dest.right <= dest.left || dest.bottom <= dest.top) continue;
                const auto source = rect(xs[col], ys[row], xs[col + 1], ys[row + 1]);
                target->DrawBitmap(bitmap, dest, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, source);
            }
        }
    });
} catch (const std::bad_alloc&) {
    return E_OUTOFMEMORY;
}

long DrawVerticalScrollBar(std::intptr_t dc_value, bool d2d, int x, int y, int width, int height,
                           int thumb_top, int thumb_height, int canvas_width, int canvas_height,
                           std::intptr_t factory_value) try {
    const auto dc = reinterpret_cast<HDC>(dc_value);
    RECT track{x, y, x + width, y + height};
    RECT thumb{x, y + thumb_top, x + width, y + thumb_top + thumb_height};
    POINT centers[] = {{x + width / 2, y + width / 2},
                       {x + width / 2, y + height - width + width / 2}};
    if (!LPtoDP(dc, reinterpret_cast<POINT*>(&track), 2) ||
        !LPtoDP(dc, reinterpret_cast<POINT*>(&thumb), 2) || !LPtoDP(dc, centers, 2)) return E_FAIL;
    DeviceDC device_dc(dc);
    if (!device_dc.saved) return E_FAIL;
    // sub_1801658C0 / sub_1800325C0: normal track E6 and full-width thumb BE.
    const auto background = CreateSolidBrush(RGB(230, 230, 230));
    if (!background) return E_OUTOFMEMORY;
    const int filled_track = FillRect(dc, &track, background);
    DeleteObject(background);
    const auto foreground = CreateSolidBrush(RGB(190, 190, 190));
    if (!foreground) return E_OUTOFMEMORY;
    const int filled_thumb = FillRect(dc, &thumb, foreground);
    DeleteObject(foreground);
    if (!filled_track || !filled_thumb) return E_FAIL;
    // XDraw_TriangularArrow scales its center, but keeps the native 10x5 size.
    // GDI+ upward triangles use height 5.1 (sub_180088750); D2D uses 5.
    if (!d2d) {
        Gdiplus::Graphics graphics(dc);
        Gdiplus::SolidBrush brush(Gdiplus::Color(0xffaaaaaa));
        for (int index = 0; index < 2; ++index) {
            const float cx = static_cast<float>(centers[index].x), cy = static_cast<float>(centers[index].y);
            const float half = index ? 2.5f : 2.55f;
            const float base = cy + (index ? -half : half), tip = cy + (index ? half : -half);
            const Gdiplus::PointF points[] = {{cx - 5, base}, {cx + 5, base}, {cx, tip}};
            if (graphics.FillPolygon(&brush, points, 3) != Gdiplus::Ok) return E_FAIL;
        }
        graphics.Flush(Gdiplus::FlushIntentionSync);
        return S_OK;
    }
    auto* factory = reinterpret_cast<ID2D1Factory*>(factory_value);
    ComPtr<ID2D1PathGeometry> arrows[2];
    for (int index = 0; index < 2; ++index) {
        HRESULT hr = factory->CreatePathGeometry(arrows[index].GetAddressOf());
        if (FAILED(hr)) return hr;
        ComPtr<ID2D1GeometrySink> sink;
        hr = arrows[index]->Open(sink.GetAddressOf());
        if (FAILED(hr)) return hr;
        const float cx = static_cast<float>(centers[index].x), cy = static_cast<float>(centers[index].y);
        const float base = cy + (index ? -2.5f : 2.5f), tip = cy + (index ? 2.5f : -2.5f);
        sink->BeginFigure(D2D1::Point2F(cx - 5, base), D2D1_FIGURE_BEGIN_FILLED);
        sink->AddLine(D2D1::Point2F(cx + 5, base));
        sink->AddLine(D2D1::Point2F(cx, tip));
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        hr = sink->Close();
        if (FAILED(hr)) return hr;
    }
    HRESULT painted = S_OK;
    const std::lock_guard<std::mutex> lock(renderer_mutex);
    if (!renderer) renderer = std::make_unique<HardwareRenderer>();
    const auto result = renderer->Draw(dc, nullptr, factory, canvas_width, canvas_height,
        [&](ID2D1RenderTarget* target, ID2D1Bitmap*) {
            ComPtr<ID2D1SolidColorBrush> brush;
            painted = target->CreateSolidColorBrush(D2D1::ColorF(0xaaaaaa), brush.GetAddressOf());
            if (FAILED(painted)) return;
            for (const auto& arrow : arrows) target->FillGeometry(arrow.Get(), brush.Get());
        });
    return FAILED(result) ? result : painted;
} catch (const std::bad_alloc&) {
    return E_OUTOFMEMORY;
}

void ReleaseNaturalRenderer() {
    const std::lock_guard<std::mutex> lock(renderer_mutex);
    renderer.reset();
}
} // namespace xcgui::images
