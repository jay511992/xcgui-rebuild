#pragma once
#include <objidl.h>
#include <gdiplus.h>
#include <dwrite.h>
#include <wrl/client.h>

namespace xcgui::fonts {
inline void SetGdiTextAlignment(Gdiplus::StringFormat& format, unsigned flags) {
    format.SetAlignment((flags & 1u) ? Gdiplus::StringAlignmentCenter :
                        (flags & 2u) ? Gdiplus::StringAlignmentFar : Gdiplus::StringAlignmentNear);
    format.SetLineAlignment((flags & 4u) ? Gdiplus::StringAlignmentCenter :
                            (flags & 8u) ? Gdiplus::StringAlignmentFar : Gdiplus::StringAlignmentNear);
    // Existing GDI+ helper successively replaces flags, rather than ORing them.
    int native = (flags >> 4) & 1u;
    if (flags & 0x40u) native = 2;
    if (flags & 0x80u) native = 4;
    if (flags & 0x100u) native = 32;
    if (flags & 0x200u) native = 1024;
    if (flags & 0x400u) native = 2048;
    if (flags & 0x20u) native = 4096;
    if (flags & 0x800u) native = 8192;
    if (flags & 0x1000u) native = 16384;
    format.SetFormatFlags(native);
    int trim = (flags >> 18) & 1u;
    if (flags & 0x80000u) trim = 2;
    if (flags & 0x8000u) trim = 3;
    if (flags & 0x10000u) trim = 4;
    if (flags & 0x20000u) trim = 5;
    format.SetTrimming(static_cast<Gdiplus::StringTrimming>(trim));
    if (flags & 0x100u) { const float tab = 20.0f; format.SetTabStops(0.0f, 1, &tab); }
}
inline bool SetWriteTextAlignment(IDWriteFactory* factory, IDWriteTextFormat* format, unsigned flags) {
    // Recovered helper 6f440: format owns state used by subsequent layouts.
    if (FAILED(format->SetWordWrapping(static_cast<DWRITE_WORD_WRAPPING>((flags & 0x20u) ? 1 : 4)))) return false;
    DWRITE_TRIMMING trim{};
    Microsoft::WRL::ComPtr<IDWriteInlineObject> ellipsis;
    if (flags & 0x38000u) {
        trim.granularity = static_cast<DWRITE_TRIMMING_GRANULARITY>((flags & 0x8000u) ? 1 : (flags >> 15) & 2u);
        if (FAILED(factory->CreateEllipsisTrimmingSign(format, &ellipsis))) return false;
    } else {
        trim.granularity = static_cast<DWRITE_TRIMMING_GRANULARITY>((flags & 0x40000u) ? 1 : (flags >> 18) & 2u);
    }
    return SUCCEEDED(format->SetTrimming(&trim, ellipsis.Get())) &&
           SUCCEEDED(format->SetTextAlignment((flags & 2u) ? DWRITE_TEXT_ALIGNMENT_TRAILING :
                    (flags & 1u) ? DWRITE_TEXT_ALIGNMENT_CENTER : DWRITE_TEXT_ALIGNMENT_LEADING)) &&
           SUCCEEDED(format->SetParagraphAlignment((flags & 8u) ? DWRITE_PARAGRAPH_ALIGNMENT_FAR :
                    (flags & 4u) ? DWRITE_PARAGRAPH_ALIGNMENT_CENTER : DWRITE_PARAGRAPH_ALIGNMENT_NEAR));
}
} // namespace xcgui::fonts
