#pragma once
#include <windows.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <memory>

namespace xcgui::fonts {
class PrivateWriteFont {
public:
    PrivateWriteFont() = default;
    ~PrivateWriteFont();
    PrivateWriteFont(const PrivateWriteFont&) = delete;
    PrivateWriteFont& operator=(const PrivateWriteFont&) = delete;
    bool LoadFile(IDWriteFactory* factory, const wchar_t* path, int size, int style);
    bool LoadMemory(IDWriteFactory* factory, const void* data, UINT length, int size, int style);
    IDWriteFactory* Factory() const { return factory_.Get(); }
    IDWriteTextFormat* Format() const { return format_.Get(); }
    IDWriteFontFace* Face() const { return face_.Get(); }
    const wchar_t* Name() const { return name_; }
private:
    bool Finish(IDWriteFontFile* file, int size, int style);
    Microsoft::WRL::ComPtr<IDWriteFactory> factory_;
    Microsoft::WRL::ComPtr<IDWriteFontFileLoader> file_loader_;
    Microsoft::WRL::ComPtr<IDWriteFontCollectionLoader> collection_loader_;
    Microsoft::WRL::ComPtr<IDWriteFontCollection> collection_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> format_;
    Microsoft::WRL::ComPtr<IDWriteFontFace> face_;
    bool file_registered_ = false, collection_registered_ = false;
    HMODULE module_ = nullptr;
    wchar_t name_[LF_FACESIZE]{};
};
} // namespace xcgui::fonts
