#pragma once
// A real IDWriteFactory delegate. Only the selected HRESULT boundary fails;
// successful calls, registration and all fonts/layouts use system DirectWrite.
#include <dwrite.h>
#include <wrl/client.h>
#include <atomic>

enum class FontFactoryFailure { none, file_reference, file_registration, custom_file, collection_registration, collection, format };
class FontFactoryProbe final : public IDWriteFactory {
public:
    explicit FontFactoryProbe(IDWriteFactory* real) : real_(real) {}
    FontFactoryFailure failure = FontFactoryFailure::none;
    bool injected = false;
    int files = 0, collections = 0;
    ULONG References() const { return refs_; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** result) override {
        if (!result) return E_POINTER;
        *result = nullptr;
        if (iid != __uuidof(IUnknown) && iid != __uuidof(IDWriteFactory)) return E_NOINTERFACE;
        *result = static_cast<IDWriteFactory*>(this); AddRef(); return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs_; }
    ULONG STDMETHODCALLTYPE Release() override { const ULONG refs = --refs_; if (!refs) delete this; return refs; }
    HRESULT STDMETHODCALLTYPE GetSystemFontCollection(IDWriteFontCollection** out, BOOL update) override { return real_->GetSystemFontCollection(out, update); }
    HRESULT STDMETHODCALLTYPE RegisterFontFileLoader(IDWriteFontFileLoader* loader) override {
        if (Fail(FontFactoryFailure::file_registration)) return E_OUTOFMEMORY;
        const auto hr = real_->RegisterFontFileLoader(loader); if (SUCCEEDED(hr)) ++files; return hr;
    }
    HRESULT STDMETHODCALLTYPE UnregisterFontFileLoader(IDWriteFontFileLoader* loader) override {
        const auto hr = real_->UnregisterFontFileLoader(loader); if (SUCCEEDED(hr)) --files; return hr;
    }
    HRESULT STDMETHODCALLTYPE RegisterFontCollectionLoader(IDWriteFontCollectionLoader* loader) override {
        if (Fail(FontFactoryFailure::collection_registration)) return E_OUTOFMEMORY;
        const auto hr = real_->RegisterFontCollectionLoader(loader); if (SUCCEEDED(hr)) ++collections; return hr;
    }
    HRESULT STDMETHODCALLTYPE UnregisterFontCollectionLoader(IDWriteFontCollectionLoader* loader) override {
        const auto hr = real_->UnregisterFontCollectionLoader(loader); if (SUCCEEDED(hr)) --collections; return hr;
    }
    HRESULT STDMETHODCALLTYPE CreateCustomFontCollection(IDWriteFontCollectionLoader* loader, const void* key, UINT32 size, IDWriteFontCollection** out) override {
        if (Fail(FontFactoryFailure::collection)) { *out = nullptr; return E_OUTOFMEMORY; }
        return real_->CreateCustomFontCollection(loader, key, size, out);
    }
    HRESULT STDMETHODCALLTYPE CreateFontFileReference(const WCHAR* path, const FILETIME* time, IDWriteFontFile** out) override {
        if (Fail(FontFactoryFailure::file_reference)) { *out = nullptr; return E_OUTOFMEMORY; }
        return real_->CreateFontFileReference(path, time, out);
    }
    HRESULT STDMETHODCALLTYPE CreateCustomFontFileReference(const void* key, UINT32 size, IDWriteFontFileLoader* loader, IDWriteFontFile** out) override {
        if (Fail(FontFactoryFailure::custom_file)) { *out = nullptr; return E_OUTOFMEMORY; }
        return real_->CreateCustomFontFileReference(key, size, loader, out);
    }
    HRESULT STDMETHODCALLTYPE CreateFontFace(DWRITE_FONT_FACE_TYPE type, UINT32 count, IDWriteFontFile* const* files_in, UINT32 index,
        DWRITE_FONT_SIMULATIONS simulations, IDWriteFontFace** out) override { return real_->CreateFontFace(type, count, files_in, index, simulations, out); }
    HRESULT STDMETHODCALLTYPE CreateRenderingParams(IDWriteRenderingParams** out) override { return real_->CreateRenderingParams(out); }
    HRESULT STDMETHODCALLTYPE CreateMonitorRenderingParams(HMONITOR monitor, IDWriteRenderingParams** out) override { return real_->CreateMonitorRenderingParams(monitor, out); }
    HRESULT STDMETHODCALLTYPE CreateCustomRenderingParams(FLOAT gamma, FLOAT contrast, FLOAT cleartype, DWRITE_PIXEL_GEOMETRY geometry,
        DWRITE_RENDERING_MODE mode, IDWriteRenderingParams** out) override { return real_->CreateCustomRenderingParams(gamma, contrast, cleartype, geometry, mode, out); }
    HRESULT STDMETHODCALLTYPE CreateTextFormat(const WCHAR* name, IDWriteFontCollection* collection, DWRITE_FONT_WEIGHT weight,
        DWRITE_FONT_STYLE style, DWRITE_FONT_STRETCH stretch, FLOAT size, const WCHAR* locale, IDWriteTextFormat** out) override {
        if (Fail(FontFactoryFailure::format)) { *out = nullptr; return E_OUTOFMEMORY; }
        return real_->CreateTextFormat(name, collection, weight, style, stretch, size, locale, out);
    }
    HRESULT STDMETHODCALLTYPE CreateTypography(IDWriteTypography** out) override { return real_->CreateTypography(out); }
    HRESULT STDMETHODCALLTYPE GetGdiInterop(IDWriteGdiInterop** out) override { return real_->GetGdiInterop(out); }
    HRESULT STDMETHODCALLTYPE CreateTextLayout(const WCHAR* text, UINT32 length, IDWriteTextFormat* format, FLOAT width, FLOAT height,
        IDWriteTextLayout** out) override { return real_->CreateTextLayout(text, length, format, width, height, out); }
    HRESULT STDMETHODCALLTYPE CreateGdiCompatibleTextLayout(const WCHAR* text, UINT32 length, IDWriteTextFormat* format, FLOAT width, FLOAT height,
        FLOAT pixels, const DWRITE_MATRIX* matrix, BOOL natural, IDWriteTextLayout** out) override {
        return real_->CreateGdiCompatibleTextLayout(text, length, format, width, height, pixels, matrix, natural, out);
    }
    HRESULT STDMETHODCALLTYPE CreateEllipsisTrimmingSign(IDWriteTextFormat* format, IDWriteInlineObject** out) override { return real_->CreateEllipsisTrimmingSign(format, out); }
    HRESULT STDMETHODCALLTYPE CreateTextAnalyzer(IDWriteTextAnalyzer** out) override { return real_->CreateTextAnalyzer(out); }
    HRESULT STDMETHODCALLTYPE CreateNumberSubstitution(DWRITE_NUMBER_SUBSTITUTION_METHOD method, const WCHAR* locale, BOOL ignore,
        IDWriteNumberSubstitution** out) override { return real_->CreateNumberSubstitution(method, locale, ignore, out); }
    HRESULT STDMETHODCALLTYPE CreateGlyphRunAnalysis(const DWRITE_GLYPH_RUN* run, FLOAT pixels, const DWRITE_MATRIX* matrix, DWRITE_RENDERING_MODE render,
        DWRITE_MEASURING_MODE measure, FLOAT x, FLOAT y, IDWriteGlyphRunAnalysis** out) override { return real_->CreateGlyphRunAnalysis(run, pixels, matrix, render, measure, x, y, out); }
private:
    bool Fail(FontFactoryFailure point) { if (point != failure) return false; injected = true; failure = FontFactoryFailure::none; return true; }
    Microsoft::WRL::ComPtr<IDWriteFactory> real_;
    std::atomic<ULONG> refs_{1};
};
