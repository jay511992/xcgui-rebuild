#include "font_private_dwrite.h"
#include <atomic>
#include <cstring>
#include <new>
#include <vector>

namespace xcgui::fonts {
namespace {
using Microsoft::WRL::ComPtr;
using Bytes = std::vector<BYTE>;
constexpr UINT32 font_key = 1;
template<class Interface> class ComObject : public Interface {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** output) override {
        if (!output) return E_POINTER;
        *output = nullptr;
        if (iid != __uuidof(IUnknown) && iid != __uuidof(Interface)) return E_NOINTERFACE;
        *output = static_cast<Interface*>(this); AddRef(); return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs_; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG count = --refs_;
        if (!count) delete this;
        return count;
    }
protected:
    virtual ~ComObject() = default;
private:
    std::atomic<ULONG> refs_{1};
};
class MemoryStream final : public ComObject<IDWriteFontFileStream> {
public:
    explicit MemoryStream(std::shared_ptr<const Bytes> data) : data_(std::move(data)) {}
    HRESULT STDMETHODCALLTYPE ReadFileFragment(const void** start, UINT64 offset, UINT64 size, void** context) override {
        if (!start || !context) return E_POINTER;
        *start = nullptr; *context = nullptr;
        if (offset > data_->size() || size > data_->size() - offset) return E_FAIL;
        *start = data_->data() + static_cast<std::size_t>(offset); return S_OK;
    }
    void STDMETHODCALLTYPE ReleaseFileFragment(void*) override {}
    HRESULT STDMETHODCALLTYPE GetFileSize(UINT64* size) override {
        if (!size) return E_POINTER;
        *size = data_->size(); return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetLastWriteTime(UINT64* time) override {
        if (!time) return E_POINTER;
        *time = 0; return S_OK;
    }
private:
    std::shared_ptr<const Bytes> data_;
};
class MemoryLoader final : public ComObject<IDWriteFontFileLoader> {
public:
    explicit MemoryLoader(std::shared_ptr<const Bytes> data) : data_(std::move(data)) {}
    HRESULT STDMETHODCALLTYPE CreateStreamFromKey(const void* key, UINT32 size, IDWriteFontFileStream** stream) override {
        if (!stream) return E_POINTER;
        *stream = nullptr;
        if (!key || size != sizeof(font_key) || std::memcmp(key, &font_key, sizeof(font_key))) return E_INVALIDARG;
        auto* result = new(std::nothrow) MemoryStream(data_);
        if (!result) return E_OUTOFMEMORY;
        *stream = result; return S_OK;
    }
private:
    std::shared_ptr<const Bytes> data_;
};
class FileEnumerator final : public ComObject<IDWriteFontFileEnumerator> {
public:
    explicit FileEnumerator(IDWriteFontFile* file) : file_(file) {}
    HRESULT STDMETHODCALLTYPE MoveNext(BOOL* current) override {
        if (!current) return E_POINTER;
        current_ = !visited_; visited_ = true;
        *current = current_ ? TRUE : FALSE; return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetCurrentFontFile(IDWriteFontFile** file) override {
        if (!file) return E_POINTER;
        *file = nullptr;
        return current_ ? file_.CopyTo(file) : E_FAIL;
    }
private:
    ComPtr<IDWriteFontFile> file_;
    bool visited_ = false, current_ = false;
};
class CollectionLoader final : public ComObject<IDWriteFontCollectionLoader> {
public:
    explicit CollectionLoader(IDWriteFontFile* file) : file_(file) {}
    HRESULT STDMETHODCALLTYPE CreateEnumeratorFromKey(IDWriteFactory*, const void* key, UINT32 size,
                                                      IDWriteFontFileEnumerator** enumerator) override {
        if (!enumerator) return E_POINTER;
        *enumerator = nullptr;
        if (!key || size != sizeof(font_key) || std::memcmp(key, &font_key, sizeof(font_key))) return E_INVALIDARG;
        auto* result = new(std::nothrow) FileEnumerator(file_.Get());
        if (!result) return E_OUTOFMEMORY;
        *enumerator = result; return S_OK;
    }
private:
    ComPtr<IDWriteFontFile> file_;
};
} // namespace

PrivateWriteFont::~PrivateWriteFont() {
    // No callback can outlive the owning font or retain this DLL's vtable.
    face_.Reset(); format_.Reset(); collection_.Reset();
    if (collection_registered_) factory_->UnregisterFontCollectionLoader(collection_loader_.Get());
    collection_loader_.Reset();
    if (file_registered_) factory_->UnregisterFontFileLoader(file_loader_.Get());
    file_loader_.Reset();
    factory_.Reset();
    if (module_) FreeLibrary(module_);
}
bool PrivateWriteFont::LoadFile(IDWriteFactory* factory, const wchar_t* path, int size, int style) {
    if (!factory || !path || !*path || size <= 0) return false;
    // XExit releases the core's module reference. A font owns its factory and
    // callback lifetime independently, including destruction after XExit.
    if (!GetModuleHandleExW(0, L"DWrite.dll", &module_)) return false;
    factory_ = factory;
    ComPtr<IDWriteFontFile> file;
    return SUCCEEDED(factory_->CreateFontFileReference(path, nullptr, &file)) && Finish(file.Get(), size, style);
}
bool PrivateWriteFont::LoadMemory(IDWriteFactory* factory, const void* data, UINT length, int size, int style) {
    if (!factory || !data || !length || size <= 0) return false;
    if (!GetModuleHandleExW(0, L"DWrite.dll", &module_)) return false;
    factory_ = factory;
    auto bytes = std::make_shared<Bytes>(static_cast<const BYTE*>(data), static_cast<const BYTE*>(data) + length);
    file_loader_.Attach(new MemoryLoader(std::move(bytes)));
    if (FAILED(factory_->RegisterFontFileLoader(file_loader_.Get()))) return false;
    file_registered_ = true;
    ComPtr<IDWriteFontFile> file;
    return SUCCEEDED(factory_->CreateCustomFontFileReference(&font_key, sizeof(font_key), file_loader_.Get(), &file)) &&
           Finish(file.Get(), size, style);
}
bool PrivateWriteFont::Finish(IDWriteFontFile* file, int size, int style) {
    collection_loader_.Attach(new CollectionLoader(file));
    if (FAILED(factory_->RegisterFontCollectionLoader(collection_loader_.Get()))) return false;
    collection_registered_ = true;
    if (FAILED(factory_->CreateCustomFontCollection(collection_loader_.Get(), &font_key, sizeof(font_key), &collection_)) ||
        collection_->GetFontFamilyCount() == 0) return false;
    ComPtr<IDWriteFontFamily> family;
    ComPtr<IDWriteLocalizedStrings> names;
    if (FAILED(collection_->GetFontFamily(0, &family)) || FAILED(family->GetFamilyNames(&names)) || names->GetCount() == 0 ||
        FAILED(names->GetString(0, name_, LF_FACESIZE))) return false;
    const auto weight = (style & 1) ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL;
    const auto slant = (style & 2) ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL;
    if (FAILED(factory_->CreateTextFormat(name_, collection_.Get(), weight, slant, DWRITE_FONT_STRETCH_NORMAL,
                                         static_cast<float>(size) * 96.0f / 72.0f, L"", &format_))) return false;
    ComPtr<IDWriteFont> font;
    return SUCCEEDED(family->GetFirstMatchingFont(weight, DWRITE_FONT_STRETCH_NORMAL, slant, &font)) &&
           SUCCEEDED(font->CreateFontFace(&face_));
}
} // namespace xcgui::fonts
