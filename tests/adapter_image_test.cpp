// One fixture for the pinned original, scoped DLL, and fresh header/LIB consumer.
#include "oracle_support.h"
#include "image_native_test.h"
#include "adapter_image_api_list.h"
#include "adapter_api_list.h"
#include <cstdio>
#include <string>

using test_support::require;
#define DECLARE(n, o) decltype(&::n) p_##n = nullptr;
ADAPTER_IMAGE_APIS(DECLARE)
ADAPTER_APIS(DECLARE)
#undef DECLARE
#define COUNT(n, o) unsigned calls_##n = 0;
ADAPTER_IMAGE_APIS(COUNT)
#undef COUNT
#define CALL(n, ...) (++calls_##n, p_##n(__VA_ARGS__))
#define SUPPORT(X) X(XInitXCGUI) X(XExitXCGUI) X(XC_GetHandleCount) X(XObj_GetType) \
 X(XImage_LoadFromData) X(XImage_LoadSrc) X(XImage_GetImageSrc) X(XImage_ModifyData) \
 X(XImage_GetRefCount) X(XImage_AddRef) X(XImage_Release) X(XImage_EnableAutoDestroy) X(XImage_Destroy) \
 X(XImage_GetGdiplusBitmap) X(XImage_GetWicBitMap) X(XImgSrc_GetRefCount)
#define DECLARE_SUPPORT(n) decltype(&::n) p_##n = nullptr;
SUPPORT(DECLARE_SUPPORT)
#undef DECLARE_SUPPORT
static bool d2d = false;
static const unsigned data[] = {0xff123456, 0x8000ff00};
static void obs(const char* label, long long value) { std::printf("OBS|%s|%lld\n", label, value); }
static void state(const char* label, int result, HIMAGE a, HIMAGE b) {
    std::printf("OBS|%s|result=%d|refs=%d,%d\n", label, result, p_XImage_GetRefCount(a), p_XImage_GetRefCount(b));
}
static void pixels(HIMAGE image, const char* label) {
    const auto actual = ReadImagePixels(p_XImage_GetGdiplusBitmap(image), p_XImage_GetWicBitMap(image));
    require(actual.width == 2 && actual.height == 1 && actual.premultiplied == d2d, "real native image shape/backend");
    require(actual.pixels == std::vector<std::uint32_t>({data[0], d2d ? 0x80008000u : data[1]}), label);
    std::printf("OBS|%s|2,1,%08x,%08x\n", label, actual.pixels[0], actual.pixels[1]);
}
static HIMAGE frame() {
    auto image = p_XImage_LoadFromData(data, 2, 1);
    require(image != nullptr, "real frame");
    return image;
}
static void map_contract() {
    auto a = frame(), b = frame();
    p_XImage_EnableAutoDestroy(a, FALSE); p_XImage_EnableAutoDestroy(b, FALSE);
    auto map = p_XAdMap_Create();
    state("map-add", CALL(XAdMap_AddItemImage, map, L"image", a), a, b);
    obs("map-identity", CALL(XAdMap_GetItemImage, map, L"image") == a);
    state("map-add-same", CALL(XAdMap_AddItemImage, map, L"image", a), a, b);
    state("map-set-same", CALL(XAdMap_SetItemImage, map, L"image", a), a, b);
    state("map-replace", CALL(XAdMap_SetItemImage, map, L"image", b), a, b);
    state("map-add-text-to-image", p_XAdMap_AddItemText(map, L"image", L"ignored"), a, b);
    state("map-set-text-to-image", p_XAdMap_SetItemText(map, L"image", L"ignored"), a, b);
    obs("map-image-kept", CALL(XAdMap_GetItemImage, map, L"image") == b);
    obs("map-image-as-text-empty", !*p_XAdMap_GetItemText(map, L"image"));
    require(p_XAdMap_AddItemText(map, L"text", L"短字"), "create short text");
    const wchar_t* held = p_XAdMap_GetItemText(map, L"text");
    state("map-add-image-to-text", CALL(XAdMap_AddItemImage, map, L"text", a), a, b);
    state("map-set-image-to-text", CALL(XAdMap_SetItemImage, map, L"text", a), a, b);
    obs("map-text-kept", held == p_XAdMap_GetItemText(map, L"text") && std::wstring(held) == L"短字");
    obs("map-text-as-image", CALL(XAdMap_GetItemImage, map, L"text") == nullptr);
    state("map-missing-set", CALL(XAdMap_SetItemImage, map, L"missing", a), a, b);
    obs("map-missing-get", CALL(XAdMap_GetItemImage, map, L"missing") == nullptr);
    state("map-clear", CALL(XAdMap_SetItemImage, map, L"image", nullptr), a, b);
    obs("map-cleared", CALL(XAdMap_GetItemImage, map, L"image") == nullptr);
    state("map-empty-key", CALL(XAdMap_AddItemImage, map, L"", nullptr), a, b);
    state("map-readd", CALL(XAdMap_AddItemImage, map, L"image", b), a, b);
    state("map-delete", p_XAdMap_DeleteItem(map, L"image"), a, b);
    obs("map-erased-count", p_XAdMap_GetCount(map));
    p_XAd_Destroy(map);
    state("map-destroy-erased", 0, a, b);
    require(p_XImage_GetRefCount(b) == 1, "Map deletion intentionally retains image hold");
    p_XImage_Release(b); // Explicitly balance only the measured deleted-entry hold.
    map = p_XAdMap_Create();
    require(CALL(XAdMap_AddItemImage, map, L"live", a), "live image cell");
    p_XAd_Destroy(map);
    state("map-destroy-live", 0, a, b);
    pixels(a, "map-pixels");
    p_XImage_Destroy(a); p_XImage_Destroy(b);
    a = frame(); map = p_XAdMap_Create();
    const auto source = p_XImage_GetImageSrc(a);
    require(CALL(XAdMap_AddItemImage, map, L"default", a), "default Map sole owner");
    require(CALL(XAdMap_SetItemImage, map, L"default", a), "default Map same-image Set");
    require(CALL(XAdMap_AddItemImage, map, L"default", a), "default Map same-image Add");
    obs("ready-map-default-self-ref", p_XImage_GetRefCount(a));
    pixels(a, "ready-map-default-self-pixels");
    require(p_XAdMap_DeleteItem(map, L"default"), "default Map deletion");
    p_XAd_Destroy(map);
    obs("ready-map-deleted-default-hold", p_XImage_GetRefCount(a));
    p_XImage_Release(a);
    obs("ready-map-final-release", p_XObj_GetType(a) == XC_ERROR && p_XObj_GetType(source) == XC_ERROR);
}
#ifndef ADAPTER_IMAGE_READY
static void table_contract() {
    auto a = frame(), b = frame();
    p_XImage_EnableAutoDestroy(a, FALSE); p_XImage_EnableAutoDestroy(b, FALSE);
    auto table = p_XAdTable_Create();
    state("table-no-column", CALL(XAdTable_AddRowImage, table, a), a, b);
    require(p_XAdTable_SetColumn(table, L"first,second,text") == 3, "three columns");
    state("table-add", CALL(XAdTable_AddRowImage, table, a), a, b);
    state("table-add-ex", CALL(XAdTable_AddRowImageEx, table, L"second", b), a, b);
    state("table-insert", CALL(XAdTable_InsertRowImage, table, 1, a), a, b);
    state("table-insert-ex", CALL(XAdTable_InsertRowImageEx, table, 0, L"second", b), a, b);
    obs("table-get", CALL(XAdTable_GetItemImage, table, 0, 1) == b);
    obs("table-get-ex", CALL(XAdTable_GetItemImageEx, table, 0, L"second") == b);
    obs("table-image-type", p_XAdTable_GetItemDataType(table, 0, 1));
    obs("table-image-type-ex", p_XAdTable_GetItemDataTypeEx(table, 0, L"second"));
    obs("table-unset-type", p_XAdTable_GetItemDataType(table, 0, 0));
    int guard = 123; float fguard = 2.5f;
    obs("table-image-int-guard", !p_XAdTable_GetItemInt(table, 0, 1, &guard) && guard == 123);
    obs("table-image-float-guard", !p_XAdTable_GetItemFloatEx(table, 0, L"second", &fguard) && fguard == 2.5f);
    obs("table-image-text-empty", !*p_XAdTable_GetItemTextEx(table, 0, L"second"));
    state("table-same", CALL(XAdTable_SetItemImage, table, 0, 1, b), a, b);
    state("table-replace-ex", CALL(XAdTable_SetItemImageEx, table, 0, L"second", a), a, b);
    state("table-image-to-text", p_XAdTable_SetItemText(table, 0, 1, L"text"), a, b);
    obs("table-text-image-null", CALL(XAdTable_GetItemImage, table, 0, 1) == nullptr);
    state("table-text-to-image", CALL(XAdTable_SetItemImage, table, 0, 1, b), a, b);
    state("table-null-set-ex", CALL(XAdTable_SetItemImageEx, table, 0, L"second", nullptr), a, b);
    state("table-null-set", CALL(XAdTable_SetItemImage, table, 0, 1, nullptr), a, b);
    obs("table-null-image-type", p_XAdTable_GetItemDataType(table, 0, 1));
    state("table-null-add-ex", CALL(XAdTable_AddRowImageEx, table, L"second", nullptr), a, b);
    state("table-null-add", CALL(XAdTable_AddRowImage, table, nullptr), a, b);
    state("table-null-insert", CALL(XAdTable_InsertRowImage, table, 1, nullptr), a, b);
    state("table-null-insert-ex", CALL(XAdTable_InsertRowImageEx, table, 0, L"second", nullptr), a, b);
    state("table-bad-insert", CALL(XAdTable_InsertRowImage, table, -1, a), a, b);
    state("table-bad-insert-ex", CALL(XAdTable_InsertRowImageEx, table, 999, L"second", a), a, b);
    state("table-bad-add-name", CALL(XAdTable_AddRowImageEx, table, L"missing", a), a, b);
    state("table-bad-set-row", CALL(XAdTable_SetItemImage, table, -1, 0, a), a, b);
    state("table-bad-set-col", CALL(XAdTable_SetItemImage, table, 0, 99, a), a, b);
    state("table-bad-set-name", CALL(XAdTable_SetItemImageEx, table, 0, L"missing", a), a, b);
    obs("table-bad-get", CALL(XAdTable_GetItemImage, table, 999, 0) == nullptr);
    obs("table-bad-get-ex", CALL(XAdTable_GetItemImageEx, table, 0, L"missing") == nullptr);
    p_XAdTable_DeleteRowAll(table);
    state("table-clear-rows", p_XAdTable_GetCountColumn(table), a, b);
    // Every existing scalar setter must release an image and keep its own type index.
    for (int setter = 0; setter < 6; ++setter) {
        require(CALL(XAdTable_AddRowImage, table, a) == 0, "conversion row");
        BOOL ok = FALSE;
        switch (setter) {
        case 0: ok = p_XAdTable_SetItemText(table, 0, 0, L"短"); break;
        case 1: ok = p_XAdTable_SetItemTextEx(table, 0, L"first", L"短"); break;
        case 2: ok = p_XAdTable_SetItemInt(table, 0, 0, 42); break;
        case 3: ok = p_XAdTable_SetItemIntEx(table, 0, L"first", 42); break;
        case 4: ok = p_XAdTable_SetItemFloat(table, 0, 0, 1.25f); break;
        case 5: ok = p_XAdTable_SetItemFloatEx(table, 0, L"first", 1.25f); break;
        }
        std::printf("OBS|scalar-%d|ok=%d|refs=%d|type=%d\n", setter, ok, p_XImage_GetRefCount(a), p_XAdTable_GetItemDataType(table, 0, 0));
        require(ok && p_XImage_GetRefCount(a) == 0, "old scalar setters release images");
        p_XAdTable_DeleteRowAll(table);
    }
    require(p_XAdTable_AddRowText(table, L"短") == 0, "short text cell");
    const auto* held = p_XAdTable_GetItemText(table, 0, 0);
    require(CALL(XAdTable_SetItemImage, table, 0, 1, a), "neighbor image");
    require(CALL(XAdTable_InsertRowImage, table, 0, b) == 0, "move row");
    require(p_XAdTable_AddColumn(table, L"fourth") == 3, "grow columns");
    obs("table-short-pointer-stable", held == p_XAdTable_GetItemText(table, 1, 0) && std::wstring(held) == L"短");
    state("table-delete-row", p_XAdTable_DeleteRow(table, 0), a, b);
    state("table-delete-range", p_XAdTable_DeleteRowEx(table, 0, 100), a, b);
    require(CALL(XAdTable_AddRowImage, table, a) == 0, "column-clear row");
    p_XAdTable_DeleteColumnAll(table);
    state("table-clear-columns", p_XAdTable_GetCountColumn(table), a, b);
    require(p_XAdTable_SetColumn(table, L"first") == 1, "restore column");
    require(CALL(XAdTable_AddRowImage, table, a) == 0, "set-column row");
    state("table-reset-columns", p_XAdTable_SetColumn(table, L"new,other"), a, b);
    require(CALL(XAdTable_AddRowImage, table, b) == 0, "destroy row");
    p_XAd_Destroy(table);
    state("table-destroy", 0, a, b);
    pixels(a, "table-pixels");
    p_XImage_Destroy(a); p_XImage_Destroy(b);
}
static void automatic_contract() {
    auto a = frame();
    auto source = p_XImage_GetImageSrc(a);
    auto b = p_XImage_LoadSrc(source);
    require(b != nullptr, "second frame of shared source");
    auto map = p_XAdMap_Create(), t1 = p_XAdTable_Create(), t2 = p_XAdTable_Create();
    require(p_XAdTable_SetColumn(t1, L"img,text") == 2 && p_XAdTable_SetColumn(t2, L"img") == 1, "shared owners columns");
    require(CALL(XAdMap_AddItemImage, map, L"image", a), "default image map");
    require(CALL(XAdMap_SetItemImage, map, L"image", a), "default map self assignment");
    require(CALL(XAdMap_AddItemImage, map, L"image", a), "default map duplicate");
    obs("default-map-self", p_XImage_GetRefCount(a));
    for (int i = 0; i < 12; ++i) {
        require(CALL(XAdTable_AddRowImage, t1, a) == i, "twelve shared rows");
        require(CALL(XAdTable_AddRowImageEx, t2, L"img", b) == i, "twelve shared rows named");
    }
    require(CALL(XAdTable_SetItemImage, t1, 0, 0, a), "default table self assignment");
    require(CALL(XAdTable_SetItemImageEx, t2, 0, L"img", b), "default table named self assignment");
    state("shared-default-refs", p_XImgSrc_GetRefCount(source), a, b);
    require(p_XAdTable_DeleteRowEx(t1, 2, 7), "delete shared range");
    p_XAdTable_DeleteColumnAll(t2);
    obs("second-frame-destroyed", p_XObj_GetType(b) == XC_ERROR);
    obs("source-held-by-first-frame", p_XImgSrc_GetRefCount(source));
    pixels(CALL(XAdTable_GetItemImage, t1, 0, 0), "shared-after-column-clear-pixels");
    require(p_XAdMap_DeleteItem(map, L"image"), "default map erase");
    p_XAd_Destroy(map);
    p_XAdTable_SetColumn(t1, L"replacement");
    obs("default-erased-hold-remains", p_XImage_GetRefCount(a));
    pixels(a, "erased-hold-pixels");
    p_XImage_Release(a);
    obs("default-frame-gone", p_XObj_GetType(a) == XC_ERROR);
    obs("default-source-gone", p_XObj_GetType(source) == XC_ERROR);
    p_XAd_Destroy(t1); p_XAd_Destroy(t2);
    // Same-image replacement at the only reference, then normal adapter release.
    a = frame(); t1 = p_XAdTable_Create(); p_XAdTable_AddColumn(t1, L"img");
    require(CALL(XAdTable_AddRowImage, t1, a) == 0, "sole image owner");
    require(CALL(XAdTable_SetItemImage, t1, 0, 0, a), "sole-owner self assignment");
    pixels(a, "sole-owner-self-pixels");
    require(p_XAd_AddRef(t1) == 1 && p_XAd_Release(t1) == 0, "adapter release lifecycle");
    obs("adapter-release-frame-gone", p_XObj_GetType(a) == XC_ERROR);
    // Explicit frame destruction is permitted: later cell cleanup checks type.
    a = frame(); map = p_XAdMap_Create();
    require(CALL(XAdMap_AddItemImage, map, L"image", a), "force destroy owner");
    p_XImage_Destroy(a); p_XAd_Destroy(map);
    obs("forced-image-cleanup", p_XObj_GetType(a) == XC_ERROR);
}
#endif
static void complete_table_contract() {
    auto a = frame();
    const auto source = p_XImage_GetImageSrc(a);
    auto b = p_XImage_LoadSrc(source);
    require(b != nullptr, "ready second frame");
    auto table = p_XAdTable_Create(), other = p_XAdTable_Create();
    require(p_XAdTable_SetColumn(table, L"text,image") == 2 && p_XAdTable_AddColumn(other, L"image") == 0, "ready columns");
    for (int i = 0; i < 12; ++i) {
        require(p_XAdTable_AddRowText(table, L"短") == i, "ready existing text row");
        require(p_XAdTable_AddRowTextEx(other, L"image", L"placeholder") == i, "ready existing named text row");
        require(CALL(XAdTable_SetItemImage, table, i, 1, a), "ready image setter");
        require(CALL(XAdTable_SetItemImageEx, other, i, L"image", b), "ready named image setter");
    }
    obs("ready-get", CALL(XAdTable_GetItemImage, table, 0, 1) == a);
    obs("ready-get-ex", CALL(XAdTable_GetItemImageEx, other, 0, L"image") == b);
    obs("ready-get-missing", CALL(XAdTable_GetItemImage, table, 999, 1) == nullptr);
    obs("ready-get-missing-ex", CALL(XAdTable_GetItemImageEx, table, 0, L"missing") == nullptr);
    state("ready-shared-refs", p_XImgSrc_GetRefCount(source), a, b);
    const auto* held = p_XAdTable_GetItemText(table, 0, 0);
    require(CALL(XAdTable_SetItemImage, table, 0, 1, a), "ready self assignment");
    require(CALL(XAdTable_SetItemImageEx, other, 0, L"image", b), "ready named self assignment");
    state("ready-self-refs", p_XImgSrc_GetRefCount(source), a, b);
    state("ready-null-ex", CALL(XAdTable_SetItemImageEx, table, 0, L"image", nullptr), a, b);
    state("ready-null-index", CALL(XAdTable_SetItemImage, table, 0, 1, nullptr), a, b);
    obs("ready-null-type", p_XAdTable_GetItemDataTypeEx(table, 0, L"image"));
    state("ready-bad-row", CALL(XAdTable_SetItemImage, table, 99, 1, b), a, b);
    state("ready-bad-col", CALL(XAdTable_SetItemImage, table, 0, -1, b), a, b);
    state("ready-bad-name", CALL(XAdTable_SetItemImageEx, table, 0, L"missing", b), a, b);
    for (int i = 0; i < 6; ++i) {
        require(CALL(XAdTable_SetItemImage, table, i, 1, a), "ready conversion setup");
        BOOL ok = FALSE;
        switch (i) {
        case 0: ok = p_XAdTable_SetItemText(table, i, 1, L"short"); break;
        case 1: ok = p_XAdTable_SetItemTextEx(table, i, L"image", L"short"); break;
        case 2: ok = p_XAdTable_SetItemInt(table, i, 1, 17); break;
        case 3: ok = p_XAdTable_SetItemIntEx(table, i, L"image", 17); break;
        case 4: ok = p_XAdTable_SetItemFloat(table, i, 1, 1.5f); break;
        case 5: ok = p_XAdTable_SetItemFloatEx(table, i, L"image", 1.5f); break;
        }
        std::printf("OBS|ready-scalar-%d|ok=%d|refs=%d|type=%d\n", i, ok, p_XImage_GetRefCount(a), p_XAdTable_GetItemDataType(table, i, 1));
        require(ok != FALSE, "ready scalar replacement");
    }
    int guard = 21; float fguard = 2.5f;
    obs("ready-int-guard", !p_XAdTable_GetItemIntEx(table, 6, L"image", &guard) && guard == 21);
    obs("ready-float-guard", !p_XAdTable_GetItemFloat(table, 6, 1, &fguard) && fguard == 2.5f);
    obs("ready-image-text", !*p_XAdTable_GetItemText(table, 6, 1));
    obs("ready-text-as-image", CALL(XAdTable_GetItemImage, table, 0, 1) == nullptr);
    require(p_XAdTable_InsertRowText(table, 0, L"new") == 0, "ready old insert shifts rows");
    require(p_XAdTable_InsertRowTextEx(table, 0, L"text", L"new") == 0, "ready old named insert shifts rows");
    require(p_XAdTable_AddColumn(table, L"growth") == 2, "ready add column");
    obs("ready-short-pointer", held == p_XAdTable_GetItemText(table, 2, 0) && std::wstring(held) == L"短");
    require(p_XAdTable_DeleteRow(table, 8), "ready delete one image row");
    require(p_XAdTable_DeleteRowEx(table, 8, 2), "ready delete image range");
    state("ready-delete-refs", 0, a, b);
    pixels(a, "ready-after-delete-pixels");
    p_XAdTable_DeleteRowAll(table);
    obs("ready-first-frame-gone", p_XObj_GetType(a) == XC_ERROR);
    obs("ready-source-shared", p_XImgSrc_GetRefCount(source));
    pixels(b, "ready-other-owner-pixels");
    p_XAdTable_SetColumn(other, L"reset");
    obs("ready-reset-frame-gone", p_XObj_GetType(b) == XC_ERROR);
    obs("ready-reset-source-gone", p_XObj_GetType(source) == XC_ERROR);
    p_XAd_Destroy(table); p_XAd_Destroy(other);
    // Exercise sole ownership under every existing cleanup operation.
    for (int cleanup = 0; cleanup < 4; ++cleanup) {
        a = frame(); table = p_XAdTable_Create(); p_XAdTable_AddColumn(table, L"image");
        require(p_XAdTable_AddRowText(table, L"") == 0, "ready sole row");
        require(CALL(XAdTable_SetItemImage, table, 0, 0, a), "ready sole setter");
        require(CALL(XAdTable_SetItemImage, table, 0, 0, a), "ready sole self");
        pixels(a, "ready-sole-self-pixels");
        switch (cleanup) {
        case 0: p_XAdTable_DeleteColumnAll(table); p_XAd_Destroy(table); break;
        case 1: p_XAd_AddRef(table); p_XAd_Release(table); break;
        case 2: p_XAd_Destroy(table); break;
        case 3: p_XImage_Destroy(a); p_XAd_Destroy(table); break;
        }
        std::printf("OBS|ready-cleanup-%d|gone=%d\n", cleanup, p_XObj_GetType(a) == XC_ERROR);
    }
}
static int run_fixture(int argc, wchar_t** argv) {
    try {
        test_support::checks = 0;
#define RESET_COUNT(n, o) calls_##n = 0;
        ADAPTER_IMAGE_APIS(RESET_COUNT)
#undef RESET_COUNT
        HMODULE module = nullptr;
#ifndef ADAPTER_IMAGE_LINKED
        bool original = false;
        std::wstring module_name;
#endif
#ifdef ADAPTER_IMAGE_LINKED
        require(argc == 2, "backend required");
        d2d = wcscmp(argv[1], L"d2d") == 0;
#define LINK(n, o) p_##n = &::n;
        ADAPTER_IMAGE_APIS(LINK) ADAPTER_APIS(LINK)
#undef LINK
#define LINK_SUPPORT(n) p_##n = &::n;
        SUPPORT(LINK_SUPPORT)
#undef LINK_SUPPORT
        require(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(p_XInitXCGUI), &module) != FALSE, "actual imported DLL module");
#else
        require(argc == 4, "mode, absolute DLL, backend required");
        original = wcscmp(argv[1], L"--original") == 0;
        d2d = wcscmp(argv[3], L"d2d") == 0;
        const std::filesystem::path path(argv[2]);
        module_name = path.filename().wstring();
        require(path.is_absolute(), "absolute DLL path");
        if (original) {
            require(test_support::digest_file(path) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "fixed original integrity gate");
            require(test_support::absent(L"XCGUI_rebuilt.dll"), "isolated original process");
            std::puts("ORIGINAL_LOAD|sha256=fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d");
        } else require(test_support::absent(L"XCGUI.dll"), "original absent");
        module = LoadLibraryW(path.c_str());
        require(module != nullptr, "load explicit DLL");
        if (wcscmp(argv[1], L"--missing") == 0) {
            unsigned missing = 0;
#define MISSING(n, o) if (!GetProcAddress(module, #n)) { ++missing; std::printf("MISSING|%s|%d\n", #n, o); }
            ADAPTER_IMAGE_APIS(MISSING)
#undef MISSING
            require(FreeLibrary(module) != FALSE, "RED unload");
            std::printf("RED|missing=%u|expected=11\n", missing);
            return missing == 11 ? 1 : 2;
        }
#define LOAD(n, o) p_##n = reinterpret_cast<decltype(p_##n)>(GetProcAddress(module, #n)); require(p_##n != nullptr, #n);
        ADAPTER_IMAGE_APIS(LOAD) ADAPTER_APIS(LOAD)
#undef LOAD
#define LOAD_SUPPORT(n) p_##n = reinterpret_cast<decltype(p_##n)>(GetProcAddress(module, #n)); require(p_##n != nullptr, #n);
        SUPPORT(LOAD_SUPPORT)
#undef LOAD_SUPPORT
#endif
        require(module != nullptr, "loaded module");
#define ORD(n, o) require(GetProcAddress(module, #n) == GetProcAddress(module, MAKEINTRESOURCEA(o)), "original ordinal " #n); std::printf("ORDINAL|%s|%d\n", #n, o);
        ADAPTER_IMAGE_APIS(ORD)
#undef ORD
        require(p_XInitXCGUI(d2d ? TRUE : FALSE) != FALSE, "initialize real backend");
        const int baseline = p_XC_GetHandleCount();
        map_contract(); complete_table_contract();
#ifndef ADAPTER_IMAGE_READY
        table_contract(); automatic_contract();
#endif
        obs("final-handle-delta", p_XC_GetHandleCount() - baseline);
        require(p_XC_GetHandleCount() == baseline, "all images/sources/adapters recovered");
        p_XExitXCGUI();
#define PRINT_COUNT(n, o) require(calls_##n > 0, "real call " #n); std::printf("CALL|%s|%u\n", #n, calls_##n);
        ADAPTER_IMAGE_APIS(PRINT_COUNT)
#undef PRINT_COUNT
#ifdef ADAPTER_IMAGE_LINKED
        require(test_support::absent(L"XCGUI.dll"), "linked package never loads original");
        std::printf("RESULT=PASS|checks=%d|linked=1\n", test_support::checks);
#else
        require(FreeLibrary(module) != FALSE, "actual unload");
        require(test_support::absent(module_name.c_str()), "DLL absent after unload");
        std::printf("RESULT=PASS|checks=%d|unloaded=1\n", test_support::checks);
#endif
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL|%s\n", error.what()); return 1;
    }
}
int wmain(int argc, wchar_t** argv) {
#ifdef ADAPTER_IMAGE_UNLOAD
    for (int cycle = 0; cycle < 9; ++cycle) {
        std::printf("CYCLE|%d\n", cycle);
        const int result = run_fixture(argc, argv);
        if (result != 0) return result;
    }
    std::puts("UNLOAD_RESULT|cycles=9|passed=9");
    return 0;
#else
    return run_fixture(argc, argv);
#endif
}
