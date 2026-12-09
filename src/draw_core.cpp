// HDRAW canvas core: object creation on a caller-supplied DC, destruction, HDC access and the
// brush offset state, native GDI, and canvas-owned GDI+ Graphics/SolidBrush.
// The original paints directly into this HDC; the historical zero-pixel probe
// used alpha0, not an empty paint-cycle clip. Argument/state/ownership evidence:
// docs/EVIDENCE-XDRAW-GDIPLUS.md. The existing 20 native GDI operations retain
// their separate ownership rules: docs/EVIDENCE-XDRAW-GDI.md.
// No Direct2D render target is implemented here.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <new>
#include <vector>

#include "object_model.h"
#include "draw_paint.h"

namespace {

struct DrawObject {
    xcgui::ObjectHeader header;
    HWND hwnd;
    HDC hdc;
    int offset_x;
    int offset_y;
    Gdiplus::GpGraphics* graphics = nullptr;
    Gdiplus::GpSolidFill* brush = nullptr;
    float line_width = 1.0f;
    bool wnd_transparent = false;
    // Only successful objects returned by our five GDI creators are owned. Those
    // creators do NOT select into the DC or save its current objects (0x778B0 etc.).
    std::vector<HGDIOBJ> owned_gdi_objects;

    ~DrawObject() {
        // Callers destroy canvases before XExitXCGUI/GdiplusShutdown. The
        // borrowed HDC, DIB and external selected GDI objects are never freed.
        if (graphics) Gdiplus::DllExports::GdipDeleteGraphics(graphics);
        if (brush) Gdiplus::DllExports::GdipDeleteBrush(brush);
    }
};

std::mutex g_draw_mutex;

// All canvas operations, including lookup and destruction, hold g_draw_mutex.
// BitBlt2 resolves both canvases under this one lock, including a self-copy.
DrawObject* ResolveDraw(HDRAW hDraw) {
    const std::uint32_t handle = xcgui::FromHandle(reinterpret_cast<HXCGUI>(hDraw));
    xcgui::ObjectHeader* object = xcgui::LookupObject(handle);
    if (object == nullptr || object->kind != xcgui::Kind::draw) {
        return nullptr;
    }
    return reinterpret_cast<DrawObject*>(object);
}

int SubtractOffset(int coordinate, int offset) {
    // MSVC x64 converts back with the same low 32 bits as the original integer SUB.
    return static_cast<int>(static_cast<unsigned int>(coordinate) -
                            static_cast<unsigned int>(offset));
}

int AddOffset(int coordinate, int offset) {
    return static_cast<int>(static_cast<unsigned int>(coordinate) +
                            static_cast<unsigned int>(offset));
}

enum class Primitive { fill_rect, fill_rect_color, draw_rect, fill_ellipse, draw_ellipse };

struct Bounds { double left, top, right, bottom; };

template<typename T>
Bounds ReadBounds(const T& rect) {
    return {static_cast<double>(rect.left), static_cast<double>(rect.top),
            static_cast<double>(rect.right), static_cast<double>(rect.bottom)};
}

struct TemporaryPen {
    Gdiplus::GpPen* value = nullptr;
    explicit TemporaryPen(const DrawObject& draw) {
        Gdiplus::ARGB color = 0;
        Gdiplus::DllExports::GdipGetSolidFillColor(draw.brush, &color);
        Gdiplus::DllExports::GdipCreatePen1(color, draw.line_width, Gdiplus::UnitWorld, &value);
    }
    ~TemporaryPen() { if (value) Gdiplus::DllExports::GdipDeletePen(value); }
    TemporaryPen(const TemporaryPen&) = delete;
    TemporaryPen& operator=(const TemporaryPen&) = delete;
};

void SetBrushColor(DrawObject& draw, COLORREF color) {
    if (!draw.brush) return;
    unsigned alpha = color >> 24;
    if (draw.wnd_transparent && alpha == 255) alpha = 254;
    const Gdiplus::ARGB argb = (alpha << 24) | ((color & 255u) << 16) |
                              (color & 0xff00u) | ((color >> 16) & 255u);
    Gdiplus::DllExports::GdipSetSolidFillColor(draw.brush, argb);
}

void DrawPrimitive(DrawObject& draw, Primitive primitive, Bounds rect) {
    using namespace Gdiplus::DllExports;
    if (rect.left > rect.right || rect.top > rect.bottom || !draw.graphics || !draw.brush) return;
    // 0x6FF60 subtracts in double before coordinates and differences are
    // converted independently to float. Canvas DPI initializes to 96; window
    // manual DPI is not a canvas paint transform.
    rect.left -= draw.offset_x; rect.right -= draw.offset_x;
    rect.top -= draw.offset_y; rect.bottom -= draw.offset_y;
    const float x = static_cast<float>(rect.left), y = static_cast<float>(rect.top);
    float width = static_cast<float>(rect.right - rect.left);
    float height = static_cast<float>(rect.bottom - rect.top);
    if (primitive == Primitive::fill_rect) {
        // Original 0x70F48/0x70F50 subtract 0.5f; pseudocode omits the arguments.
        GdipFillRectangle(draw.graphics, draw.brush, x - 0.5f, y - 0.5f, width, height);
        return;
    }
    if (primitive == Primitive::fill_rect_color) {
        // 0x71115 sets the persistent brush before 0x7113C fills without the
        // ordinary FillRect -0.5f shift. Fractional RECTF edges distinguish them.
        GdipFillRectangle(draw.graphics, draw.brush, x, y, width, height);
        return;
    }
    if (primitive == Primitive::fill_ellipse) {
        GdipFillEllipse(draw.graphics, draw.brush, x, y, width - 1.0f, height - 1.0f);
        return;
    }
    const TemporaryPen pen(draw);
    if (primitive == Primitive::draw_rect) {
        GdipSetPenMode(pen.value, Gdiplus::PenAlignmentInset);
        if (draw.line_width == 1.0f) {
            if (width > 1.0f) width -= 1.0f;
            if (height > 1.0f) height -= 1.0f;
        }
        GdipDrawRectangle(draw.graphics, pen.value, x, y, width, height);
    } else {
        const float half = draw.line_width * 0.5f;
        GdipDrawEllipse(draw.graphics, pen.value, x + half, y + half,
                       (width - 1.0f) - draw.line_width, (height - 1.0f) - draw.line_width);
    }
}

void DrawLine(DrawObject& draw, double ax, double ay, double bx, double by) {
    using namespace Gdiplus::DllExports;
    if (!draw.graphics || !draw.brush) return;
    const float x1 = static_cast<float>(ax - draw.offset_x);
    const float y1 = static_cast<float>(ay - draw.offset_y);
    float x2 = static_cast<float>(bx - draw.offset_x);
    float y2 = static_cast<float>(by - draw.offset_y);
    const TemporaryPen pen(draw);
    if (x1 != x2 && y1 != y2) GdipSetSmoothingMode(draw.graphics, Gdiplus::SmoothingModeHighQuality);
    if (y1 == y2) { if (x2 > x1) x2 -= 1.0f; }
    else if (x1 == x2 && y2 > y1) y2 -= 1.0f;
    GdipDrawLine(draw.graphics, pen.value, x1, y1, x2, y2);
    // 0x72D4A tests adjusted floats, then resets 0 instead of restoring the
    // previous enabled mode. Axis lines retain their existing smoothing.
    if (x1 != x2 && y1 != y2) GdipSetSmoothingMode(draw.graphics, Gdiplus::SmoothingModeDefault);
}

template<typename T>
T OwnGdiObject(DrawObject& draw, T object) {
    if (object == nullptr) {
        return nullptr;
    }
    try {
        draw.owned_gdi_objects.push_back(object);
    } catch (const std::bad_alloc&) {
        ::DeleteObject(object);
        return nullptr;
    }
    return object;
}

void RestoreGdiObjects(DrawObject& draw) {
    // sub_18006FD40 first restores four saved SelectObject slots, then deletes
    // this list. Those slots start NULL and none of this API subset writes them:
    // do not invent a SaveDC/RestoreDC or snapshot of caller-owned selections.
    // Native SelectObject callers must deselect a borrowed object before cleanup.
    for (HGDIOBJ object : draw.owned_gdi_objects) {
        ::DeleteObject(object);
    }
    draw.owned_gdi_objects.clear();
}

std::unique_ptr<POINT[]> OffsetPoints(const DrawObject& draw, const POINT* points, int count) {
    // Allocate one slot for count==0 so CreatePolygonRgn gets a non-null buffer,
    // like the original's zero-sized new allocation. The caller validates count.
    auto result = std::unique_ptr<POINT[]>(new (std::nothrow) POINT[count > 0 ? count : 1]);
    if (result) {
        for (int index = 0; index < count; ++index) {
            result[index].x = SubtractOffset(points[index].x, draw.offset_x);
            result[index].y = SubtractOffset(points[index].y, draw.offset_y);
        }
    }
    return result;
}

} // namespace

extern "C" HDRAW WINAPI XDraw_CreateGDI(HWINDOW hWindow, HDC hdc) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    auto* draw = new (std::nothrow) DrawObject{};
    if (draw == nullptr) {
        return nullptr;
    }
    draw->hwnd = nullptr;
    draw->hdc = hdc;
    draw->offset_x = 0;
    draw->offset_y = 0;
    // Native creation failure does not invent another startup token or change
    // the chosen backend. The valid XInitXCGUI(FALSE) path owns real resources.
    const auto graphics_status = Gdiplus::DllExports::GdipCreateFromHDC(hdc, &draw->graphics);
    const auto brush_status = Gdiplus::DllExports::GdipCreateSolidFill(0, &draw->brush);
    // A successful D2D init leaves GDI+ stopped. The original rejects this
    // caller-HDC canvas unless the caller owns an independent startup token.
    if (graphics_status == Gdiplus::GdiplusNotInitialized ||
        brush_status == Gdiplus::GdiplusNotInitialized) {
        delete draw;
        return nullptr;
    }
    if (draw->graphics) {
        Gdiplus::DllExports::GdipSetPageUnit(draw->graphics, Gdiplus::UnitPixel);
        Gdiplus::DllExports::GdipSetSmoothingMode(draw->graphics, Gdiplus::SmoothingModeDefault);
    }
    draw->header.kind = xcgui::Kind::draw;
    draw->header.type = xcgui::kTypeDraw;
    draw->header.base_type = xcgui::kNoBaseType;
    draw->header.ext_type = 0;
    draw->header.type_chain = nullptr;
    draw->header.type_chain_size = 0;
    const std::uint32_t handle = xcgui::RegisterObject(&draw->header);
    if (handle == 0) {
        delete draw;
        return nullptr;
    }
    (void)hWindow;  // Ordinary windows start opaque; explicit transparency setter below.
    return reinterpret_cast<HDRAW>(xcgui::ToHandle(handle));
}

extern "C" void WINAPI XDraw_Destroy(HDRAW hDraw) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    if (draw == nullptr) {
        return;
    }
    RestoreGdiObjects(*draw);
    xcgui::UnregisterObject(xcgui::FromHandle(reinterpret_cast<HXCGUI>(hDraw)));
    delete draw;
}

HDRAW xcgui::CreatePaintDraw(HWINDOW window, HDC dc, POINT origin, int scroll_y) {
    auto handle = XDraw_CreateGDI(window, dc);
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    if (auto* draw = ResolveDraw(handle)) {
        draw->hwnd = XWnd_GetHWND(window);
        draw->offset_x = -origin.x;
        draw->offset_y = scroll_y - origin.y;
        const float scale = XWnd_GetDPI(window) / 96.0f;
        if (draw->graphics) Gdiplus::DllExports::GdipScaleWorldTransform(draw->graphics, scale, scale, Gdiplus::MatrixOrderAppend);
    }
    return handle;
}

extern "C" HDC WINAPI XDraw_GetHDC(HDRAW hDraw) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw != nullptr ? draw->hdc : nullptr;
}

extern "C" void WINAPI XDraw_SetOffset(HDRAW hDraw, int x, int y) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    if (draw == nullptr) {
        return;
    }
    draw->offset_x = x;
    draw->offset_y = y;
}

extern "C" void WINAPI XDraw_GetOffset(HDRAW hDraw, int* pX, int* pY) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    if (draw == nullptr) {
        if (pX != nullptr) {
            *pX = 0;
        }
        if (pY != nullptr) {
            *pY = 0;
        }
        return;
    }
    if (pX != nullptr) {
        *pX = draw->offset_x;
    }
    if (pY != nullptr) {
        *pY = draw->offset_y;
    }
}

// Original 0x78D40 -> sub_18006FE20 writes the caller's writable backing
// despite the SDK const RECT*. Caller-HDC canvases use its DPI96 DWORD SUB path.
extern "C" void WINAPI XDraw_ConvRect(HDRAW hDraw, const RECT* pRect) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    if (!draw || !pRect) return;  // Rebuilt-only safety; original invalid inputs can be fatal.
    RECT* rect = const_cast<RECT*>(pRect);
    rect->left = SubtractOffset(rect->left, draw->offset_x);
    rect->right = SubtractOffset(rect->right, draw->offset_x);
    rect->top = SubtractOffset(rect->top, draw->offset_y);
    rect->bottom = SubtractOffset(rect->bottom, draw->offset_y);
}

extern "C" void WINAPI XDraw_ConvXY(HDRAW hDraw, int x, int y) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    if (!draw) return;
    // Original 0x78E10 passes addresses of its by-value stack locals to
    // sub_180070630. No converted result is returned to the caller.
    POINT local{x, y};
    local.x = SubtractOffset(local.x, draw->offset_x);
    local.y = SubtractOffset(local.y, draw->offset_y);
    (void)local;
}

extern "C" void WINAPI XDraw_SetBrushColor(HDRAW hDraw, COLORREF color) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    if (DrawObject* draw = ResolveDraw(hDraw)) SetBrushColor(*draw, color);
}

extern "C" void WINAPI XDraw_SetLineWidth(HDRAW hDraw, int width) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    if (DrawObject* draw = ResolveDraw(hDraw)) draw->line_width = static_cast<float>(width);
}

extern "C" void WINAPI XDraw_SetLineWidthF(HDRAW hDraw, float width) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    if (DrawObject* draw = ResolveDraw(hDraw)) draw->line_width = width;
}

extern "C" void WINAPI XDraw_SetClipRect(HDRAW hDraw, const RECT* pRect) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    if (!draw || !draw->graphics || !pRect || pRect->left > pRect->right || pRect->top > pRect->bottom) return;
    Gdiplus::DllExports::GdipSetClipRectI(draw->graphics,
        SubtractOffset(pRect->left, draw->offset_x), SubtractOffset(pRect->top, draw->offset_y),
        SubtractOffset(pRect->right, pRect->left), SubtractOffset(pRect->bottom, pRect->top),
        Gdiplus::CombineModeReplace);
}

extern "C" void WINAPI XDraw_ClearClip(HDRAW hDraw) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    if (DrawObject* draw = ResolveDraw(hDraw); draw && draw->graphics)
        Gdiplus::DllExports::GdipResetClip(draw->graphics);
}

extern "C" void WINAPI XDraw_EnableSmoothingMode(HDRAW hDraw, BOOL bEnable) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    if (DrawObject* draw = ResolveDraw(hDraw); draw && draw->graphics)
        Gdiplus::DllExports::GdipSetSmoothingMode(draw->graphics,
            bEnable ? Gdiplus::SmoothingModeHighQuality : Gdiplus::SmoothingModeDefault);
}

extern "C" void WINAPI XDraw_EnableWndTransparent(HDRAW hDraw, BOOL bTransparent) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    if (DrawObject* draw = ResolveDraw(hDraw)) draw->wnd_transparent = bTransparent != FALSE;
}

// Borrowed SDK RECT/RECTF inputs. NULL checks are rebuilt-only safety extensions;
// the original invalid handle/pointer branches can terminate the process.
#define XCGUI_RECT_PRIMITIVE(name, rect_type, primitive) \
extern "C" void WINAPI name(HDRAW hDraw, const rect_type* pRect) { \
    const std::lock_guard<std::mutex> guard(g_draw_mutex); \
    if (DrawObject* draw = ResolveDraw(hDraw); draw && pRect) \
        DrawPrimitive(*draw, Primitive::primitive, ReadBounds(*pRect)); \
}
XCGUI_RECT_PRIMITIVE(XDraw_FillRect, RECT, fill_rect)
XCGUI_RECT_PRIMITIVE(XDraw_FillRectF, RECTF, fill_rect)
XCGUI_RECT_PRIMITIVE(XDraw_DrawRect, RECT, draw_rect)
XCGUI_RECT_PRIMITIVE(XDraw_DrawRectF, RECTF, draw_rect)
XCGUI_RECT_PRIMITIVE(XDraw_FillEllipse, RECT, fill_ellipse)
XCGUI_RECT_PRIMITIVE(XDraw_FillEllipseF, RECTF, fill_ellipse)
XCGUI_RECT_PRIMITIVE(XDraw_DrawEllipse, RECT, draw_ellipse)
XCGUI_RECT_PRIMITIVE(XDraw_DrawEllipseF, RECTF, draw_ellipse)
#undef XCGUI_RECT_PRIMITIVE

// 0x70FC7/0x70FD7 reject reversed bounds before changing the persistent brush.
// Equal edges still set the color. Both public entries retain the SDK R8D color.
#define XCGUI_COLOR_RECT(name, rect_type) \
extern "C" void WINAPI name(HDRAW hDraw, const rect_type* pRect, COLORREF color) { \
    const std::lock_guard<std::mutex> guard(g_draw_mutex); \
    if (DrawObject* draw = ResolveDraw(hDraw); draw && pRect) { \
        const Bounds rect = ReadBounds(*pRect); \
        if (rect.left > rect.right || rect.top > rect.bottom) return; \
        SetBrushColor(*draw, color); \
        DrawPrimitive(*draw, Primitive::fill_rect_color, rect); \
    } \
}
XCGUI_COLOR_RECT(XDraw_FillRectColor, RECT)
XCGUI_COLOR_RECT(XDraw_FillRectColorF, RECTF)
#undef XCGUI_COLOR_RECT

extern "C" void WINAPI XDraw_DrawLine(HDRAW hDraw, int x1, int y1, int x2, int y2) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    if (DrawObject* draw = ResolveDraw(hDraw)) DrawLine(*draw, x1, y1, x2, y2);
}

extern "C" void WINAPI XDraw_DrawLineF(HDRAW hDraw, float x1, float y1, float x2, float y2) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    if (DrawObject* draw = ResolveDraw(hDraw)) DrawLine(*draw, x1, y1, x2, y2);
}

// The three canvas factory getters return the process-wide factories. The official declarations
// take an HDRAW, and the original ignores it (identical RVA to the XC_Get*Factory exports).
extern "C" vint WINAPI XDraw_GetD2dFactory(HDRAW hDraw) {
    (void)hDraw;
    return ::XC_GetD2dFactory();
}

extern "C" vint WINAPI XDraw_GetD2dWICFactory(HDRAW hDraw) {
    (void)hDraw;
    return ::XC_GetWicFactory();
}

extern "C" vint WINAPI XDraw_GetD2dWriteFactory(HDRAW hDraw) {
    (void)hDraw;
    return ::XC_GetDWriteFactory();
}

extern "C" void WINAPI XDraw_GDI_RestoreGDIOBJ(HDRAW hDraw) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    if (DrawObject* draw = ResolveDraw(hDraw)) {
        RestoreGdiObjects(*draw);
    }
}

extern "C" int WINAPI XDraw_GDI_SetBkMode(HDRAW hDraw, BOOL bTransparent) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? ::SetBkMode(draw->hdc, bTransparent ? TRANSPARENT : OPAQUE) : 0;
}

extern "C" int WINAPI XDraw_GDI_SelectClipRgn(HDRAW hDraw, HRGN hRgn) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? ::SelectClipRgn(draw->hdc, hRgn) : ERROR;
}

extern "C" HBRUSH WINAPI XDraw_GDI_CreateSolidBrush(HDRAW hDraw, COLORREF crColor) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? OwnGdiObject(*draw, ::CreateSolidBrush(crColor)) : nullptr;
}

extern "C" HPEN WINAPI XDraw_GDI_CreatePen(HDRAW hDraw, int fnPenStyle, int width, COLORREF crColor) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? OwnGdiObject(*draw, ::CreatePen(fnPenStyle, width, crColor)) : nullptr;
}

extern "C" HRGN WINAPI XDraw_GDI_CreateRectRgn(HDRAW hDraw, int nLeftRect, int nTopRect, int nRightRect, int nBottomRect) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? OwnGdiObject(*draw, ::CreateRectRgn(
        SubtractOffset(nLeftRect, draw->offset_x), SubtractOffset(nTopRect, draw->offset_y),
        SubtractOffset(nRightRect, draw->offset_x), SubtractOffset(nBottomRect, draw->offset_y))) : nullptr;
}

extern "C" HRGN WINAPI XDraw_GDI_CreateRoundRectRgn(HDRAW hDraw, int nLeftRect, int nTopRect, int nRightRect, int nBottomRect, int nWidthEllipse, int nHeightEllipse) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? OwnGdiObject(*draw, ::CreateRoundRectRgn(
        SubtractOffset(nLeftRect, draw->offset_x), SubtractOffset(nTopRect, draw->offset_y),
        SubtractOffset(nRightRect, draw->offset_x), SubtractOffset(nBottomRect, draw->offset_y),
        nWidthEllipse, nHeightEllipse)) : nullptr;
}

extern "C" HRGN WINAPI XDraw_GDI_CreatePolygonRgn(HDRAW hDraw, const POINT* pPt, int cPoints, int fnPolyFillMode) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    if (draw == nullptr || cPoints < 0 || (cPoints > 0 && pPt == nullptr)) {
        return nullptr;
    }
    auto points = OffsetPoints(*draw, pPt, cPoints);
    return points ? OwnGdiObject(*draw, ::CreatePolygonRgn(points.get(), cPoints, fnPolyFillMode)) : nullptr;
}

extern "C" BOOL WINAPI XDraw_GDI_Rectangle(HDRAW hDraw, int nLeftRect, int nTopRect, int nRightRect, int nBottomRect) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? ::Rectangle(draw->hdc,
        SubtractOffset(nLeftRect, draw->offset_x), SubtractOffset(nTopRect, draw->offset_y),
        SubtractOffset(nRightRect, draw->offset_x), SubtractOffset(nBottomRect, draw->offset_y)) : FALSE;
}

extern "C" BOOL WINAPI XDraw_GDI_FillRgn(HDRAW hDraw, HRGN hrgn, HBRUSH hbr) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? ::FillRgn(draw->hdc, hrgn, hbr) : FALSE;
}

extern "C" BOOL WINAPI XDraw_GDI_Ellipse(HDRAW hDraw, const RECT* pRect) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    if (draw == nullptr || pRect == nullptr || pRect->left > pRect->right || pRect->top > pRect->bottom) {
        return FALSE;
    }
    // The original call at RVA 0x781E8 returns Ellipse's EAX unchanged.
    // Preserve the native BOOL value; the decompiled && is misleading here.
    return ::Ellipse(draw->hdc,
        SubtractOffset(pRect->left, draw->offset_x), SubtractOffset(pRect->top, draw->offset_y),
        SubtractOffset(pRect->right, draw->offset_x), SubtractOffset(pRect->bottom, draw->offset_y));
}

extern "C" BOOL WINAPI XDraw_GDI_FrameRgn(HDRAW hDraw, HRGN hrgn, HBRUSH hbr, int width, int nHeight) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? ::FrameRgn(draw->hdc, hrgn, hbr, width, nHeight) : FALSE;
}

extern "C" BOOL WINAPI XDraw_GDI_MoveToEx(HDRAW hDraw, int X, int Y, const POINT* pPoint) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    // Preserve the SDK's const POINT* ABI, but the original passes it to Win32 as
    // an OUTPUT pointer. The previous native position is not offset-adjusted.
    return draw ? ::MoveToEx(draw->hdc, SubtractOffset(X, draw->offset_x),
        SubtractOffset(Y, draw->offset_y), const_cast<POINT*>(pPoint)) : FALSE;
}

extern "C" BOOL WINAPI XDraw_GDI_LineTo(HDRAW hDraw, int nXEnd, int nYEnd) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? ::LineTo(draw->hdc, SubtractOffset(nXEnd, draw->offset_x),
        SubtractOffset(nYEnd, draw->offset_y)) : FALSE;
}

extern "C" BOOL WINAPI XDraw_GDI_Polyline(HDRAW hDraw, const POINT* pArrayPt, int arrayPtSize) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    if (draw == nullptr || pArrayPt == nullptr || arrayPtSize < 1) {
        return FALSE;
    }
    auto points = OffsetPoints(*draw, pArrayPt, arrayPtSize);
    return points ? ::Polyline(draw->hdc, points.get(), arrayPtSize) : FALSE;
}

extern "C" BOOL WINAPI XDraw_GDI_DrawIconEx(HDRAW hDraw, int xLeft, int yTop, HICON hIcon, int cxWidth, int cyWidth, UINT istepIfAniCur, HBRUSH hbrFlickerFreeDraw, UINT diFlags) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? ::DrawIconEx(draw->hdc, SubtractOffset(xLeft, draw->offset_x),
        SubtractOffset(yTop, draw->offset_y), hIcon, cxWidth, cyWidth, istepIfAniCur,
        hbrFlickerFreeDraw, diFlags) : FALSE;
}

extern "C" BOOL WINAPI XDraw_GDI_BitBlt(HDRAW hDrawDest, int nXDest, int nYDest, int width, int nHeight, HDC hdcSrc, int nXSrc, int nYSrc, DWORD dwRop) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDrawDest);
    return draw ? ::BitBlt(draw->hdc, SubtractOffset(nXDest, draw->offset_x),
        SubtractOffset(nYDest, draw->offset_y), width, nHeight, hdcSrc, nXSrc, nYSrc, dwRop) : FALSE;
}

extern "C" BOOL WINAPI XDraw_GDI_BitBlt2(HDRAW hDrawDest, int nXDest, int nYDest, int width, int nHeight, HDRAW hDrawSrc, int nXSrc, int nYSrc, DWORD dwRop) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* dest = ResolveDraw(hDrawDest);
    DrawObject* source = ResolveDraw(hDrawSrc);
    if (dest == nullptr || source == nullptr) {
        return FALSE;
    }
    // Source Y is intentionally ADDED (0x78860); the other three coordinates subtract.
    return ::BitBlt(dest->hdc, SubtractOffset(nXDest, dest->offset_x),
        SubtractOffset(nYDest, dest->offset_y), width, nHeight, source->hdc,
        SubtractOffset(nXSrc, source->offset_x), AddOffset(nYSrc, source->offset_y), dwRop);
}

extern "C" BOOL WINAPI XDraw_GDI_AlphaBlend(HDRAW hDraw, int nXOriginDest, int nYOriginDest, int nWidthDest, int nHeightDest, HDC hdcSrc, int nXOriginSrc, int nYOriginSrc, int nWidthSrc, int nHeightSrc, int alpha) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    // 0x78A40 stores BYTE(alpha) into the WORD at SourceConstantAlpha, clearing
    // AlphaFormat. Source per-pixel alpha is ignored; AC_SRC_ALPHA would differ.
    const BLENDFUNCTION blend{AC_SRC_OVER, 0, static_cast<BYTE>(alpha), 0};
    return draw ? ::AlphaBlend(draw->hdc, SubtractOffset(nXOriginDest, draw->offset_x),
        SubtractOffset(nYOriginDest, draw->offset_y), nWidthDest, nHeightDest,
        hdcSrc, nXOriginSrc, nYOriginSrc, nWidthSrc, nHeightSrc, blend) : FALSE;
}

extern "C" COLORREF WINAPI XDraw_GDI_SetPixel(HDRAW hDraw, int X, int Y, COLORREF crColor) {
    const std::lock_guard<std::mutex> guard(g_draw_mutex);
    DrawObject* draw = ResolveDraw(hDraw);
    return draw ? ::SetPixel(draw->hdc, SubtractOffset(X, draw->offset_x),
        SubtractOffset(Y, draw->offset_y), crColor) : CLR_INVALID;
}

