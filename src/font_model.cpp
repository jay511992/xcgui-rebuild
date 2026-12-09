// Independent native GDI+ font model; never loads or links original XCGUI.
// Evidence: decompiled/000d/dc520,dc6e0,dc8d0,daaa0,dca90,dd230,dd550,
// da6d0 (type chain {84}, refs 0, default auto destroy TRUE), dd690,dd920.
// Private sources retain their backend objects; internal consumers do not
// depend on exposing a GDI+ object for a DirectWrite font.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include "object_model.h"
#include "font_native.h"
#include "font_private_dwrite.h"
#include "font_runtime.h"
#include <objidl.h>
#include <gdiplus.h>
#include <cmath>
#include <cwchar>
#include <limits>
#include <memory>
#include <io.h>

namespace {
constexpr int font_chain[] = {84};
struct Runtime {
    ULONG_PTR token = 0, notify_token = 0; Gdiplus::GdiplusStartupOutput notifications{};
    unsigned fonts = 0;
    bool core_active = false;
    bool Start() {
        if (token) return true;
        Gdiplus::GdiplusStartupInput input; input.SuppressBackgroundThread = TRUE;
        if (Gdiplus::GdiplusStartup(&token, &input, &notifications) != Gdiplus::Ok || !notifications.NotificationHook || !notifications.NotificationUnhook || notifications.NotificationHook(&notify_token) != Gdiplus::Ok) { if (token) { Gdiplus::GdiplusShutdown(token); } token = 0; }
        return token != 0;
    }
    void Stop() {
        if (token) { notifications.NotificationUnhook(notify_token); Gdiplus::GdiplusShutdown(token); token = 0; }
    }
    void StopIfUnused() { if (!core_active && fonts == 0) Stop(); }
    ~Runtime() { Stop(); }
};
Runtime& runtime() { static Runtime value; return value; }
bool ready() { return runtime().Start(); }
struct ScreenDC {
    HDC value = GetDC(nullptr);
    ~ScreenDC() { if (value) { ReleaseDC(nullptr, value); } }
};
struct FontObject {
    xcgui::ObjectHeader header{};
    std::unique_ptr<Gdiplus::Font> native;
    std::shared_ptr<Gdiplus::PrivateFontCollection> collection;
    std::unique_ptr<Gdiplus::FontFamily> family;
    std::unique_ptr<xcgui::fonts::PrivateWriteFont> dwrite;
    int size = 0, style = 0, refs = 0;
    wchar_t name[LF_FACESIZE]{};
    BOOL auto_destroy = TRUE;
    BOOL underline = FALSE, strikeout = FALSE;
    bool private_source = false;
    FontObject* private_previous = nullptr;
    FontObject* private_next = nullptr;
    std::uint32_t private_handle = 0;
    FontObject() { ++runtime().fonts; }
    ~FontObject();
};
// The handle table stores borrowed pointers. Private collections and loader
// callbacks also need an owner when a caller keeps a font through DLL unload.
// Intrusive ownership avoids another allocation after successful publication.
struct PrivateFonts {
    FontObject* head = nullptr;
    void Add(FontObject& font, std::uint32_t handle) {
        font.private_handle = handle;
        font.private_next = head;
        if (head) head->private_previous = &font;
        head = &font;
    }
    void Remove(FontObject& font) {
        if (font.private_previous) font.private_previous->private_next = font.private_next;
        else head = font.private_next;
        if (font.private_next) font.private_next->private_previous = font.private_previous;
        font.private_handle = 0;
    }
    ~PrivateFonts() {
        while (head) {
            auto* font = head;
            xcgui::UnregisterObject(font->private_handle);
            delete font;
        }
    }
};
PrivateFonts& private_fonts() {
    // A later private GDI+ font must never outlive the ordinary font runtime.
    ready();
    static PrivateFonts fonts;
    return fonts;
}
FontObject::~FontObject() {
    if (private_handle) private_fonts().Remove(*this);
    native.reset(); family.reset(); collection.reset(); dwrite.reset();
    --runtime().fonts;
    runtime().StopIfUnused();
}
FontObject* font_of(HFONTX h) {
    const auto header = xcgui::LookupObject(xcgui::FromHandle(h));
    return header && header->kind == xcgui::Kind::font ? reinterpret_cast<FontObject*>(header) : nullptr;
}
int style_of(const LOGFONTW& lf) {
    return (lf.lfWeight >= FW_BOLD ? fontStyle_bold : 0) | (lf.lfItalic ? fontStyle_italic : 0) |
           (lf.lfUnderline ? fontStyle_underline : 0) | (lf.lfStrikeOut ? fontStyle_strikeout : 0);
}
struct NativeFontAccess : Gdiplus::Font {
    static Gdiplus::GpFont* Get(const Gdiplus::Font& font) {
        return font.*(&NativeFontAccess::nativeFont);
    }
};
bool name_of(Gdiplus::Font* font, wchar_t (&name)[LF_FACESIZE]) {
    // GdipGetFamily borrows Font's family without adding an owning reference.
    // Deleting that result invalidates subsequent glyph access and cleanup.
    Gdiplus::GpFontFamily* family = nullptr;
    return Gdiplus::DllExports::GdipGetFamily(NativeFontAccess::Get(*font), &family) == Gdiplus::Ok &&
           Gdiplus::DllExports::GdipGetFamilyName(family, name, 0) == Gdiplus::Ok;
}
HFONTX publish_font(std::unique_ptr<FontObject> font) {
    font->header = {xcgui::Kind::font, 84, 84, 0, font_chain, 1};
    auto* owner = font->private_source ? &private_fonts() : nullptr;
    const auto handle = xcgui::RegisterObject(&font->header);
    if (!handle) { return nullptr; }
    if (owner) owner->Add(*font, handle);
    font.release();
    return reinterpret_cast<HFONTX>(xcgui::ToHandle(handle));
}
HFONTX publish(std::unique_ptr<Gdiplus::Font> native, int size, int style, const wchar_t* name) {
    if (!native || native->GetLastStatus() != Gdiplus::Ok) { return nullptr; }
    auto font = std::make_unique<FontObject>();
    font->native = std::move(native);
    font->size = size; font->style = style;
    if (name) { wcsncpy_s(font->name, name, _TRUNCATE); }
    return publish_font(std::move(font));
}
bool valid_memory_font(const void* data, UINT length) {
    // GDI+ can reuse a previous font for malformed bytes in the same resource
    // mapping. Check the SFNT directory before handing caller memory to it.
    if (!data || length < 12) return false;
    const auto* bytes = static_cast<const unsigned char*>(data);
    const auto be32 = [&](UINT offset) -> UINT {
        return (static_cast<UINT>(bytes[offset]) << 24) | (static_cast<UINT>(bytes[offset + 1]) << 16) |
               (static_cast<UINT>(bytes[offset + 2]) << 8) | bytes[offset + 3];
    };
    const auto valid_face = [&](UINT offset) {
        if (offset > length - 12) return false;
        const UINT tag = be32(offset);
        if (tag != 0x00010000 && tag != 0x4f54544f && tag != 0x74727565 && tag != 0x74797031) return false;
        const UINT tables = (static_cast<UINT>(bytes[offset + 4]) << 8) | bytes[offset + 5];
        if (!tables || tables > (length - offset - 12) / 16) return false;
        for (UINT i = 0; i < tables; ++i) {
            const UINT entry = offset + 12 + i * 16;
            const UINT start = be32(entry + 8), size = be32(entry + 12);
            if (start > length || size > length - start) return false;
        }
        return true;
    };
    if (be32(0) != 0x74746366) return valid_face(0);
    const UINT version = be32(4), faces = be32(8);
    if ((version != 0x00010000 && version != 0x00020000) || !faces || faces > (length - 12) / 4) return false;
    for (UINT i = 0; i < faces; ++i) if (!valid_face(be32(12 + i * 4))) return false;
    return true;
}
HFONTX create_private(const wchar_t* path, const void* data, UINT length, int size, int style) {
    if (size <= 0 && XC_IsEnableD2D()) return nullptr;
    auto font = std::make_unique<FontObject>();
    font->size = size; font->style = style;
    font->private_source = true;
    if (XC_IsEnableD2D()) {
        auto* factory = reinterpret_cast<IDWriteFactory*>(XC_GetDWriteFactory());
        font->dwrite = std::make_unique<xcgui::fonts::PrivateWriteFont>();
        const bool ok = path ? font->dwrite->LoadFile(factory, path, size, style)
                             : font->dwrite->LoadMemory(factory, data, length, size, style);
        if (!ok) return nullptr;
        wcsncpy_s(font->name, font->dwrite->Name(), _TRUNCATE);
    } else {
        if (!ready()) return nullptr;
        font->collection = std::make_shared<Gdiplus::PrivateFontCollection>();
        if (font->collection->GetLastStatus() != Gdiplus::Ok) return nullptr;
        const auto added = path ? font->collection->AddFontFile(path)
                                : length <= INT_MAX ? font->collection->AddMemoryFont(data, static_cast<INT>(length))
                                                    : Gdiplus::InvalidParameter;
        if (added != Gdiplus::Ok || font->collection->GetFamilyCount() < 1) return nullptr;
        font->family = std::make_unique<Gdiplus::FontFamily>();
        INT found = 0;
        if (font->collection->GetFamilies(1, font->family.get(), &found) != Gdiplus::Ok || found != 1 ||
            font->family->GetFamilyName(font->name) != Gdiplus::Ok) return nullptr;
        font->native = std::make_unique<Gdiplus::Font>(font->family.get(), static_cast<float>(size) * 96.0f / 72.0f,
                                                      style, Gdiplus::UnitPixel);
        wchar_t actual[LF_FACESIZE]{};
        // The GDI+ original publishes an unusable native Font for nonpositive
        // sizes, retaining the supplied size/name and safe destruction.
        if (size > 0 && (font->native->GetLastStatus() != Gdiplus::Ok || !name_of(font->native.get(), actual) ||
            wcscmp(actual, font->name) != 0)) return nullptr;
    }
    return publish_font(std::move(font));
}
void erase(HFONTX handle, FontObject* font) {
    if (xcgui::UnregisterObject(xcgui::FromHandle(handle))) { delete font; }
}
} // namespace

extern "C" HFONTX WINAPI XFont_Create(int size) {
    return XFont_CreateEx(L"微软雅黑", size, fontStyle_regular);
}
extern "C" HFONTX WINAPI XFont_CreateEx(const wchar_t* pName, int size, int style) {
    try {
        if (!ready() || !pName || !*pName || size <= 0) { return nullptr; }
        const float pixels = static_cast<float>(size) * 96.0f / 72.0f;
        auto native = std::make_unique<Gdiplus::Font>(pName, pixels, style, Gdiplus::UnitPixel);
        return publish(std::move(native), size, style, pName);
    } catch (...) { return nullptr; }
}
extern "C" HFONTX WINAPI XFont_CreateFromLOGFONTW(LOGFONTW* pFontInfo) {
    try {
        if (!pFontInfo || !ready()) { return nullptr; }
        ScreenDC dc; if (!dc.value) { return nullptr; }
        auto native = std::make_unique<Gdiplus::Font>(dc.value, pFontInfo);
        return publish(std::move(native), static_cast<int>(pFontInfo->lfHeight), style_of(*pFontInfo), pFontInfo->lfFaceName);
    } catch (...) { return nullptr; }
}
extern "C" HFONTX WINAPI XFont_CreateFromFile(const wchar_t* pFontFile, int size, int style) {
    try {
        // Direct filename access is independent of image/resource search paths.
        if (!pFontFile || !*pFontFile || _waccess_s(pFontFile, 0)) return nullptr;
        return create_private(pFontFile, nullptr, 0, size, style);
    } catch (...) { return nullptr; }
}
extern "C" HFONTX WINAPI XFont_CreateFromMem(const void* data, UINT length, int fontSize, int style) {
    try {
        // GDI+ borrows data until the font/collection is destroyed. DirectWrite
        // owns a copy through its custom stream and file loader.
        if (!valid_memory_font(data, length)) return nullptr;
        return create_private(nullptr, data, length, fontSize, style);
    } catch (...) { return nullptr; }
}
extern "C" HFONTX WINAPI XFont_CreateFromRes(int id, const wchar_t* pType, int fontSize, int style, HMODULE hModule) {
    if (!pType) return nullptr;
    const HRSRC resource = FindResourceW(hModule, MAKEINTRESOURCEW(static_cast<WORD>(id)), pType);
    if (!resource) return nullptr;
    const HGLOBAL loaded = LoadResource(hModule, resource);
    const DWORD length = SizeofResource(hModule, resource);
    const void* data = loaded ? LockResource(loaded) : nullptr;
    return data && length ? XFont_CreateFromMem(data, length, fontSize, style) : nullptr;
}
extern "C" HFONTX WINAPI XFont_CreateFromHFONT(HFONT hFont) {
    try {
        if (!ready()) { return nullptr; }
        ScreenDC dc; if (!dc.value) { return nullptr; }
        // Native constructor copies the GDI contents. Never retain or delete caller HFONT.
        auto native = std::make_unique<Gdiplus::Font>(dc.value, hFont);
        const int size = static_cast<int>(native->GetSize()), style = native->GetStyle();
        return publish(std::move(native), size, style, nullptr);
    } catch (...) { return nullptr; }
}
extern "C" HFONTX WINAPI XFont_CreateFromFont(void* pFont) {
    try {
        if (!pFont || XC_IsEnableD2D() || !ready()) { return nullptr; }
        auto source = static_cast<Gdiplus::Font*>(pFont);
        wchar_t family[LF_FACESIZE]{};
        if (!name_of(source, family)) { return nullptr; }
        const float size = source->GetSize();
        const int style = source->GetStyle();
        if (!std::isfinite(size) || size <= 0 || size > static_cast<float>((std::numeric_limits<int>::max)() / 2)) { return nullptr; }
        std::unique_ptr<Gdiplus::Font> native(source->Clone());
        wchar_t actual[LF_FACESIZE]{};
        if (!native || native->GetLastStatus() != Gdiplus::Ok ||
            !name_of(native.get(), actual) || wcscmp(actual, family) != 0) { return nullptr; }
        auto font = std::make_unique<FontObject>();
        font->native = std::move(native);
        font->size = static_cast<int>(size); font->style = style;
        wcsncpy_s(font->name, family, _TRUNCATE);
        for (auto* owner = private_fonts().head; owner; owner = owner->private_next) {
            if (owner->native.get() == source) {
                // A library private clone owns its source collection through
                // its final access, including after the source handle dies.
                font->collection = owner->collection;
                font->private_source = owner->private_source;
                break;
            }
        }
        if (!font->private_source) {
            Gdiplus::FontFamily installed(family);
            font->private_source = installed.GetLastStatus() != Gdiplus::Ok;
        }
        return publish_font(std::move(font));
    } catch (...) { return nullptr; }
}
extern "C" void* WINAPI XFont_GetFont(HFONTX hFontX) {
    const auto font = font_of(hFontX);
    return font ? font->native.get() : nullptr; // borrowed genuine Gdiplus::Font*, valid until destroy
}
extern "C" void WINAPI XFont_GetFontInfo(HFONTX hFontX, font_info_* pInfo) {
    if (!pInfo) { return; }
    const auto font = font_of(hFontX);
    if (!font) { *pInfo = {}; return; }
    pInfo->nSize = font->size; pInfo->nStyle = font->style;
    wcsncpy_s(pInfo->name, font->name, _TRUNCATE);
}
extern "C" BOOL WINAPI XFont_GetLOGFONTW(HFONTX hFontX, HDC hdc, LOGFONTW* pOut) {
    const auto font = font_of(hFontX);
    if (!font || !font->native || !hdc || !pOut) { return FALSE; }
    Gdiplus::Graphics graphics(hdc);
    return graphics.GetLastStatus() == Gdiplus::Ok && font->native->GetLogFontW(&graphics, pOut) == Gdiplus::Ok ? TRUE : FALSE;
}
extern "C" void WINAPI XFont_SetUnderlineEdit(HFONTX hFontX, BOOL bUnderline, BOOL bStrikeout) {
    if (auto font = font_of(hFontX)) { font->underline = bUnderline; font->strikeout = bStrikeout; }
}
extern "C" void WINAPI XFont_GetUnderlineEdit(HFONTX hFontX, BOOL* bUnderline, BOOL* bStrikeout) {
    const auto font = font_of(hFontX);
    if (bUnderline) { *bUnderline = font ? font->underline : FALSE; }
    if (bStrikeout) { *bStrikeout = font ? font->strikeout : FALSE; }
}
extern "C" void WINAPI XFont_EnableAutoDestroy(HFONTX hFontX, BOOL bEnable) {
    if (auto font = font_of(hFontX)) { font->auto_destroy = bEnable; }
}
extern "C" void WINAPI XFont_AddRef(HFONTX hFontX) {
    if (auto font = font_of(hFontX)) { font->refs = static_cast<int>(static_cast<unsigned>(font->refs) + 1u); }
}
extern "C" int WINAPI XFont_GetRefCount(HFONTX hFontX) {
    const auto font = font_of(hFontX); return font ? font->refs : 0;
}
extern "C" void WINAPI XFont_Release(HFONTX hFontX) {
    if (auto font = font_of(hFontX)) {
        font->refs = static_cast<int>(static_cast<unsigned>(font->refs) - 1u);
        if (font->auto_destroy && font->refs < 1) { erase(hFontX, font); }
    }
}
extern "C" void WINAPI XFont_Destroy(HFONTX hFontX) {
    if (auto font = font_of(hFontX)) { erase(hFontX, font); }
}
namespace {
struct DefaultSlot {
    HFONTX handle=nullptr;
    ~DefaultSlot() { if(handle) { XFont_Release(handle); } }
};
DefaultSlot& default_slot() {
    // Initialize Runtime first; release the default before GDI+ DLL shutdown.
    ready(); private_fonts(); static DefaultSlot slot; return slot;
}
} // namespace

extern "C" HFONTX WINAPI XC_GetDefaultFont() {
    return default_slot().handle;
}
extern "C" void WINAPI XC_SetDefaultFont(HFONTX hFontX) {
    if(hFontX && !font_of(hFontX)) { return; }
    auto& slot=default_slot();
    if(slot.handle==hFontX) { return; }
    HFONTX old=slot.handle;
    if(hFontX) { XFont_AddRef(hFontX); }
    slot.handle=hFontX;
    if(old) { XFont_Release(old); }
}

namespace xcgui::fonts {
bool GetNativeSize(const Gdiplus::Font& font, float& size) {
    size = 0.0f;
    return Gdiplus::DllExports::GdipGetFontSize(NativeFontAccess::Get(font), &size) == Gdiplus::Ok;
}
bool StartCoreRuntime() {
    auto& state = runtime();
    state.core_active = state.Start();
    return state.core_active;
}
void ReleaseCoreRuntime() {
    auto& state = runtime();
    state.core_active = false;
    state.StopIfUnused();
}
NativeView GetNativeView(HFONTX handle) {
    const auto* font = font_of(handle);
    if (!font) return {};
    NativeView view{};
    view.gdiplus = font->native.get(); view.style = font->style;
    view.private_source = font->private_source;
    if (font->dwrite) {
        view.factory = font->dwrite->Factory();
        view.format = font->dwrite->Format();
        view.face = font->dwrite->Face();
    }
    return view;
}
} // namespace xcgui::fonts
