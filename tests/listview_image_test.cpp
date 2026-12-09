#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include "image_native_test.h"
#include <cstdio>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <Windows.h>
#include <string>

using test_support::require;

#define IMAGE_APIS(X) \
    X(XAdListView_Group_AddItemImage, 90) \
    X(XAdListView_Group_AddItemImageEx, 91) \
    X(XAdListView_Group_GetImage, 97) \
    X(XAdListView_Group_GetImageEx, 98) \
    X(XAdListView_Group_GetTextEx, 100) \
    X(XAdListView_Group_SetImage, 101) \
    X(XAdListView_Group_SetImageEx, 102) \
    X(XAdListView_Item_AddItemImage, 106) \
    X(XAdListView_Item_AddItemImageEx, 107) \
    X(XAdListView_Item_GetImage, 112) \
    X(XAdListView_Item_GetImageEx, 113) \
    X(XAdListView_Item_SetImage, 116) \
    X(XAdListView_Item_SetImageEx, 117)

#ifdef LISTVIEW_IMAGE_LINKED
#define DECLARE(name, ordinal) decltype(&::name) p_##name = &::name; unsigned calls_##name = 0;
#else
#define DECLARE(name, ordinal) decltype(&::name) p_##name = nullptr; unsigned calls_##name = 0;
#endif
IMAGE_APIS(DECLARE)
#undef DECLARE

#define SUPPORT(X) \
    X(XInitXCGUI) X(XExitXCGUI) X(XC_GetHandleCount) X(XObj_GetType) \
    X(XImage_LoadFromData) X(XImage_LoadSrc) X(XImage_GetImageSrc) \
    X(XImage_GetRefCount) X(XImage_AddRef) X(XImage_Release) \
    X(XImage_EnableAutoDestroy) X(XImage_Destroy) X(XImgSrc_GetRefCount) \
    X(XImage_GetGdiplusBitmap) X(XImage_GetWicBitMap) \
    X(XAdListView_Create) X(XAdListView_Group_AddColumn) X(XAdListView_Item_AddColumn) \
    X(XAdListView_Group_AddItemText) X(XAdListView_Item_AddItemText) \
    X(XAdListView_Group_SetTextEx) X(XAdListView_Item_SetTextEx) \
    X(XAdListView_Group_SetText) X(XAdListView_Item_SetText) \
    X(XAdListView_Group_GetText) X(XAdListView_Item_GetTextEx) \
    X(XAdListView_Item_GetText) \
    X(XAdListView_Group_GetCount) X(XAdListView_Item_GetCount) \
    X(XAdListView_Group_DeleteItem) X(XAdListView_Item_DeleteItem) \
    X(XAdListView_DeleteColumnGroup) X(XAdListView_DeleteColumnItem) \
    X(XAdListView_Group_DeleteAllChildItem) X(XAdListView_DeleteAllItem) \
    X(XAdListView_DeleteAllGroup) X(XAdListView_DeleteAll) \
    X(XAd_AddRef) X(XAd_Release) X(XAd_Destroy)

#ifdef LISTVIEW_IMAGE_LINKED
#define DECLARE_SUPPORT(name) decltype(&::name) p_##name = &::name;
#else
#define DECLARE_SUPPORT(name) decltype(&::name) p_##name = nullptr;
#endif
SUPPORT(DECLARE_SUPPORT)
#undef DECLARE_SUPPORT

int checks = 0;
void check(bool value, const char* label) {
    ++checks;
    if (!value) throw std::runtime_error(label);
}
void observation(const char* name, long long value) {
    std::printf("OBS|%s|%lld\n", name, value);
}
void text_observation(const char* name, const wchar_t* value) {
    std::printf("OBS|%s|", name);
    if (!value) {
        std::puts("NULL");
        return;
    }
    std::printf("U16:");
    for (; *value; ++value) std::printf("%04x", static_cast<unsigned>(*value));
    std::puts("");
}
void image_state(const char* name, HIMAGE first, HIMAGE second) {
    const auto first_source = p_XImage_GetImageSrc(first);
    const auto second_source = p_XImage_GetImageSrc(second);
    std::printf("OBS|%s|frame_refs=%d,%d|source_refs=%d,%d\n",
                name,
                p_XImage_GetRefCount(first), p_XImage_GetRefCount(second),
                p_XImgSrc_GetRefCount(first_source), p_XImgSrc_GetRefCount(second_source));
}
void image_observation(const char* name, HIMAGE image, HIMAGE expected) {
    check(image == expected && image != nullptr, "image identity");
    const auto source = p_XImage_GetImageSrc(image);
    std::printf("OBS|%s|same_frame=%d|frame_type=%d|frame_refs=%d|same_source=%d|source_refs=%d\n",
                name, image == expected, p_XObj_GetType(image), p_XImage_GetRefCount(image),
                source == p_XImage_GetImageSrc(expected), p_XImgSrc_GetRefCount(source));
}
void step(const char* label) { std::printf("STEP|%s\n", label); }
#define CALL(name, ...) (++calls_##name, p_##name(__VA_ARGS__))

HIMAGE make_frame(const unsigned* pixels) {
    const auto image = p_XImage_LoadFromData(pixels, 2, 1);
    check(image != nullptr, "native image frame");
    return image;
}
void pixel_observation(const char* name, HIMAGE image) {
    const auto pixels = ReadImagePixels(p_XImage_GetGdiplusBitmap(image), p_XImage_GetWicBitMap(image));
    check(pixels.width == 2 && pixels.height == 1 && pixels.pixels.size() == 2, "native image dimensions");
    std::printf("OBS|%s|width=%u|height=%u|premultiplied=%d|pixels=%08x,%08x\n",
                name, pixels.width, pixels.height, pixels.premultiplied,
                pixels.pixels[0], pixels.pixels[1]);
}

void contract(bool original) {
    const int baseline = p_XC_GetHandleCount();
    const unsigned first_pixels[] = {0xff123456, 0x80402010};
    const unsigned second_pixels[] = {0xffabcdef, 0xff654321};
    auto first = make_frame(first_pixels);
    auto second = make_frame(second_pixels);
    p_XImage_EnableAutoDestroy(first, FALSE);
    p_XImage_EnableAutoDestroy(second, FALSE);
    const auto source = p_XImage_GetImageSrc(first);
    check(source != nullptr, "source for image frame");

    const auto adapter = p_XAdListView_Create();
    check(adapter != nullptr, "listview adapter");
    check(p_XAdListView_Group_AddColumn(adapter, L"caption") == 0, "first group column");
    check(p_XAdListView_Group_AddColumn(adapter, L"caption") == 1, "duplicate group column");
    check(p_XAdListView_Group_AddColumn(adapter, L"hero") == 2, "group image column");
    check(p_XAdListView_Item_AddColumn(adapter, L"caption") == 0, "first item column");
    check(p_XAdListView_Item_AddColumn(adapter, L"caption") == 1, "duplicate item column");
    check(p_XAdListView_Item_AddColumn(adapter, L"hero") == 2, "item image column");

    check(p_XAdListView_Group_AddItemText(adapter, L"group-zero", -1) == 0,
          "create first group with text");
    check(p_XAdListView_Group_SetTextEx(adapter, 0, L"caption", L"first-name"),
          "fill first named group cell");
    const auto* named_text = CALL(XAdListView_Group_GetTextEx, adapter, 0, L"caption");
    check(named_text && std::wstring(named_text) == L"first-name",
          "named group text returns first duplicate");
    text_observation("group-text-first-duplicate", named_text);
    text_observation("group-text-missing-column",
                     CALL(XAdListView_Group_GetTextEx, adapter, 0, L"missing"));

    check(CALL(XAdListView_Group_SetImage, adapter, 0, 2, first),
          "set group image by index");
    step("group-index-set");
    check(CALL(XAdListView_Group_GetImage, adapter, 0, 2) == first,
          "get group image by index");
    step("group-index-get");
    check(CALL(XAdListView_Group_SetImageEx, adapter, 0, L"hero", second),
          "replace group image by name");
    step("group-name-set");
    check(CALL(XAdListView_Group_GetImageEx, adapter, 0, L"hero") == second,
          "get group image by name");
    step("group-name-get");
    image_state("group-image-refs-after-replace", first, second);

    const int image_group = CALL(XAdListView_Group_AddItemImageEx, adapter, L"hero", first, -1);
    step("group-add-ex");
    check(image_group == 1, "append group image by named column");
    image_observation("group-image-insert-first", CALL(XAdListView_Group_GetImageEx, adapter, image_group, L"hero"), first);
    const int default_image_group = CALL(XAdListView_Group_AddItemImage, adapter, second, -1);
    step("group-add-default");
    check(default_image_group == 2, "append group image by default column");
    check(CALL(XAdListView_Group_GetImage, adapter, default_image_group, 0) == second,
          "group image insertion is immediately readable");
    observation("group-image-insert-second", p_XImage_GetRefCount(second));
    step("group-add-observed");
    check(CALL(XAdListView_Group_GetImageEx, adapter, image_group, L"hero") == first,
          "read inserted named group image");
    step("group-image-name-read");
    check(CALL(XAdListView_Group_GetImage, adapter, default_image_group, 0) == second,
          "read inserted default group image");
    step("group-image-default-read");
    check(CALL(XAdListView_Group_SetImage, adapter, image_group, 2, nullptr),
          "clear group image by index");
    step("group-image-index-clear");
    image_state("group-image-index-cleared", first, second);

    check(p_XAdListView_Item_AddItemText(adapter, 0, L"item-zero", -1) == 0,
          "create first item");
    step("item-add-text");
    observation("first-image-after-item-add-text", p_XImage_GetRefCount(first));
    observation("second-image-after-item-add-text", p_XImage_GetRefCount(second));
    step("item-set-text-ex");
    check(p_XAdListView_Item_SetTextEx(adapter, 0, 0, L"caption", L"item-first-name"),
          "fill first named item cell");
    const auto* item_text = p_XAdListView_Item_GetTextEx(adapter, 0, 0, L"caption");
    check(item_text && std::wstring(item_text) == L"item-first-name",
          "read first named item cell");
    const int named_item = CALL(XAdListView_Item_AddItemImageEx, adapter, 0, L"hero", second, -1);
    check(named_item == 1, "append item image by named column");
    const int default_item = CALL(XAdListView_Item_AddItemImage, adapter, 0, first, -1);
    check(default_item == 2, "append item image by default column");
    check(CALL(XAdListView_Item_GetImageEx, adapter, 0, named_item, L"hero") == second,
          "get named item image");
    check(CALL(XAdListView_Item_GetImage, adapter, 0, default_item, 0) == first,
          "get default item image");
    check(CALL(XAdListView_Item_SetImage, adapter, 0, 0, 2, second),
          "set item image by index");
    check(CALL(XAdListView_Item_GetImageEx, adapter, 0, 0, L"hero") == second,
          "read indexed item replacement by name");
    check(CALL(XAdListView_Item_SetImageEx, adapter, 0, 0, L"hero", nullptr),
          "clear item image by name");
    check(CALL(XAdListView_Item_GetImage, adapter, 0, 0, 2) == nullptr,
          "read cleared item image");

    const int refs_before_invalid = p_XImage_GetRefCount(first) + p_XImage_GetRefCount(second);
    check(!CALL(XAdListView_Group_SetImage, adapter, 99, 2, first),
          "invalid group set rejected");
    check(CALL(XAdListView_Group_GetImageEx, adapter, 0, L"missing") == nullptr,
          "missing group column returns null");
    check(!CALL(XAdListView_Item_SetImageEx, adapter, 0, 0, L"missing", first),
          "missing item column set rejected");
    check(CALL(XAdListView_Item_GetImage, adapter, 0, 99, 0) == nullptr,
          "invalid item returns null");
    check(p_XImage_GetRefCount(first) + p_XImage_GetRefCount(second) == refs_before_invalid,
          "invalid image writes preserve references");
    check(CALL(XAdListView_Item_AddItemImage, adapter, 99, first, -1) == -1,
          "invalid item group insertion rejected");
    if (!original) {
        // Original position 99 is crash-only. Never count it as a parity call.
        check(p_XAdListView_Group_AddItemImage(adapter, first, 99) == -1,
              "invalid group insertion rejected");
    }

    image_state("before-item-delete", first, second);
    check(p_XAdListView_Item_DeleteItem(adapter, 0, default_item),
          "delete image item");
    image_state("after-item-delete", first, second);
    check(p_XAdListView_Group_DeleteItem(adapter, default_image_group),
          "delete image group");
    image_state("after-group-delete", first, second);
    p_XAdListView_DeleteAll(adapter);
    image_state("after-delete-all", first, second);
    p_XAd_Destroy(adapter);
    p_XImage_Destroy(first);
    p_XImage_Destroy(second);
    check(p_XObj_GetType(source) == XC_ERROR, "image sources released with final frames");
    check(p_XC_GetHandleCount() == baseline, "all listview and image handles recovered");
}

void named_columns() {
    const int baseline = p_XC_GetHandleCount();
    const auto adapter = p_XAdListView_Create();
    check(adapter != nullptr, "named columns adapter");
    const wchar_t* names[] = {L"caption", L"caption", L"hero", L"", L"Caption"};
    const wchar_t* values[] = {L"first", L"second", L"image-column", L"empty-name", L"upper-case"};
    for (int i = 0; i < 5; ++i) {
        check(p_XAdListView_Group_AddColumn(adapter, names[i]) == i, "named group column");
        check(p_XAdListView_Item_AddColumn(adapter, names[i]) == i, "named item column");
    }
    check(p_XAdListView_Group_AddItemText(adapter, L"group", -1) == 0, "named group");
    check(p_XAdListView_Item_AddItemText(adapter, 0, L"item", -1) == 0, "named item");
    for (int i = 0; i < 5; ++i) {
        check(p_XAdListView_Group_SetText(adapter, 0, i, values[i]), "distinct indexed group text");
        check(p_XAdListView_Item_SetText(adapter, 0, 0, i, values[i]), "distinct indexed item text");
    }
    text_observation("named-text-duplicate", CALL(XAdListView_Group_GetTextEx, adapter, 0, L"caption"));
    text_observation("named-text-case", CALL(XAdListView_Group_GetTextEx, adapter, 0, L"Caption"));
    text_observation("named-text-empty", CALL(XAdListView_Group_GetTextEx, adapter, 0, L""));
    text_observation("named-text-wrong-case", CALL(XAdListView_Group_GetTextEx, adapter, 0, L"CAPTION"));
    text_observation("named-text-invalid-group", CALL(XAdListView_Group_GetTextEx, adapter, 99, L"caption"));
    check(p_XAdListView_Group_SetTextEx(adapter, 0, L"caption", L"changed-first"), "named text write");
    text_observation("named-text-index-zero", p_XAdListView_Group_GetText(adapter, 0, 0));
    text_observation("named-text-index-one", p_XAdListView_Group_GetText(adapter, 0, 1));

    const unsigned pixels[] = {0xff102030, 0xff405060};
    const auto first = make_frame(pixels);
    const auto second = p_XImage_LoadSrc(p_XImage_GetImageSrc(first));
    check(second && second != first, "distinct frames sharing one source");
    p_XImage_EnableAutoDestroy(first, FALSE);
    p_XImage_EnableAutoDestroy(second, FALSE);
    observation("named-frames-same-source", p_XImage_GetImageSrc(first) == p_XImage_GetImageSrc(second));
    check(CALL(XAdListView_Group_SetImage, adapter, 0, 1, second), "second duplicate image");
    check(CALL(XAdListView_Group_SetImageEx, adapter, 0, L"caption", first), "first duplicate image");
    observation("named-group-first", CALL(XAdListView_Group_GetImage, adapter, 0, 0) == first);
    observation("named-group-second", CALL(XAdListView_Group_GetImage, adapter, 0, 1) == second);
    observation("named-group-ex-first", CALL(XAdListView_Group_GetImageEx, adapter, 0, L"caption") == first);
    check(CALL(XAdListView_Group_SetImageEx, adapter, 0, L"", first), "empty group name image");
    observation("named-group-empty", CALL(XAdListView_Group_GetImageEx, adapter, 0, L"") == first);
    observation("named-group-wrong-case", CALL(XAdListView_Group_SetImageEx, adapter, 0, L"CAPTION", second));
    observation("named-group-wrong-case-get", CALL(XAdListView_Group_GetImageEx, adapter, 0, L"CAPTION") == nullptr);
    check(CALL(XAdListView_Item_SetImage, adapter, 0, 0, 1, second), "second item duplicate image");
    check(CALL(XAdListView_Item_SetImageEx, adapter, 0, 0, L"caption", first), "first item duplicate image");
    observation("named-item-first", CALL(XAdListView_Item_GetImage, adapter, 0, 0, 0) == first);
    observation("named-item-second", CALL(XAdListView_Item_GetImage, adapter, 0, 0, 1) == second);
    observation("named-item-ex-first", CALL(XAdListView_Item_GetImageEx, adapter, 0, 0, L"caption") == first);
    check(CALL(XAdListView_Item_SetImageEx, adapter, 0, 0, L"", first), "empty item name image");
    observation("named-item-empty", CALL(XAdListView_Item_GetImageEx, adapter, 0, 0, L"") == first);
    observation("named-item-wrong-case", CALL(XAdListView_Item_SetImageEx, adapter, 0, 0, L"CAPTION", second));
    observation("named-item-wrong-case-get", CALL(XAdListView_Item_GetImageEx, adapter, 0, 0, L"CAPTION") == nullptr);
    image_state("named-images-shared-source", first, second);
    observation("named-group-invalid-column", CALL(XAdListView_Group_SetImage, adapter, 0, 99, first));
    observation("named-item-invalid-column", CALL(XAdListView_Item_SetImage, adapter, 0, 0, 99, first));
    image_state("named-images-after-invalid", first, second);
    p_XAd_Destroy(adapter);
    image_state("named-images-after-adapter", first, second);
    p_XImage_Destroy(first);
    p_XImage_Destroy(second);
    check(p_XC_GetHandleCount() == baseline, "named fixture cleanup");
}

void insertion_order() {
    const int baseline = p_XC_GetHandleCount();
    const auto adapter = p_XAdListView_Create();
    check(adapter != nullptr, "order adapter");
    check(p_XAdListView_Group_AddColumn(adapter, L"hero") == 0, "order group column");
    check(p_XAdListView_Item_AddColumn(adapter, L"hero") == 0, "order item column");
    const unsigned pixels[] = {0xff123456, 0xffabcdef};
    const auto first = make_frame(pixels), second = make_frame(pixels);
    p_XImage_EnableAutoDestroy(first, FALSE);
    p_XImage_EnableAutoDestroy(second, FALSE);
    observation("order-distinct-sources", p_XImage_GetImageSrc(first) != p_XImage_GetImageSrc(second));
    observation("order-group-append", CALL(XAdListView_Group_AddItemImage, adapter, first, -1));
    observation("order-group-front", CALL(XAdListView_Group_AddItemImageEx, adapter, L"hero", second, 0));
    observation("order-group-middle", CALL(XAdListView_Group_AddItemImage, adapter, first, 1));
    observation("order-group-end", CALL(XAdListView_Group_AddItemImageEx, adapter, L"hero", second, 3));
    observation("order-group-count", p_XAdListView_Group_GetCount(adapter));
    for (int i = 0; i < 4; ++i) {
        const auto value = CALL(XAdListView_Group_GetImage, adapter, i, 0);
        observation(("order-group-" + std::to_string(i)).c_str(), value == first ? 1 : value == second ? 2 : 0);
    }
    observation("order-item-append", CALL(XAdListView_Item_AddItemImage, adapter, 0, first, -1));
    observation("order-item-front", CALL(XAdListView_Item_AddItemImageEx, adapter, 0, L"hero", second, 0));
    observation("order-item-middle", CALL(XAdListView_Item_AddItemImage, adapter, 0, first, 1));
    observation("order-item-end", CALL(XAdListView_Item_AddItemImageEx, adapter, 0, L"hero", second, 3));
    observation("order-item-count", p_XAdListView_Item_GetCount(adapter, 0));
    for (int i = 0; i < 4; ++i) {
        const auto value = CALL(XAdListView_Item_GetImage, adapter, 0, i, 0);
        observation(("order-item-" + std::to_string(i)).c_str(), value == first ? 1 : value == second ? 2 : 0);
    }
    image_state("order-images", first, second);
    observation("order-group-missing-name", CALL(XAdListView_Group_AddItemImageEx, adapter, L"missing", first, -1));
    observation("order-item-missing-name", CALL(XAdListView_Item_AddItemImageEx, adapter, 0, L"missing", first, -1));
    observation("order-group-null", CALL(XAdListView_Group_AddItemImage, adapter, nullptr, -1));
    observation("order-group-ex-null", CALL(XAdListView_Group_AddItemImageEx, adapter, L"hero", nullptr, -1));
    observation("order-item-null", CALL(XAdListView_Item_AddItemImage, adapter, 0, nullptr, -1));
    observation("order-item-ex-null", CALL(XAdListView_Item_AddItemImageEx, adapter, 0, L"hero", nullptr, -1));
    observation("order-final-group-count", p_XAdListView_Group_GetCount(adapter));
    observation("order-final-item-count", p_XAdListView_Item_GetCount(adapter, 0));
    observation("order-null-group-read", CALL(XAdListView_Group_GetImage, adapter, 4, 0) == nullptr);
    observation("order-null-group-ex-read", CALL(XAdListView_Group_GetImageEx, adapter, 5, L"hero") == nullptr);
    observation("order-null-item-read", CALL(XAdListView_Item_GetImage, adapter, 0, 4, 0) == nullptr);
    observation("order-null-item-ex-read", CALL(XAdListView_Item_GetImageEx, adapter, 0, 5, L"hero") == nullptr);
    text_observation("order-null-group-text", CALL(XAdListView_Group_GetTextEx, adapter, 4, L"hero"));
    observation("order-group-negative-append", CALL(XAdListView_Group_AddItemImageEx, adapter, L"hero", first, -2));
    observation("order-item-negative-append", CALL(XAdListView_Item_AddItemImageEx, adapter, 0, L"hero", second, -2));
    image_state("order-after-null", first, second);
    p_XAd_Destroy(adapter);
    image_state("order-after-adapter", first, second);
    p_XImage_Destroy(first);
    p_XImage_Destroy(second);
    check(p_XC_GetHandleCount() == baseline, "order fixture cleanup");
}

void invalid_and_type_transitions(bool original) {
    const int baseline = p_XC_GetHandleCount();
    const unsigned pixels[] = {0xff112233, 0xff445566};
    const auto image = make_frame(pixels);
    p_XImage_EnableAutoDestroy(image, FALSE);
    const auto adapter = p_XAdListView_Create();
    check(adapter != nullptr, "transition adapter");
    observation("empty-columns-group-add", CALL(XAdListView_Group_AddItemImage, adapter, image, -1));
    observation("empty-columns-group-add-ex", CALL(XAdListView_Group_AddItemImageEx, adapter, L"hero", image, -1));
    observation("empty-columns-group-count", p_XAdListView_Group_GetCount(adapter));
    observation("empty-columns-frame-refs", p_XImage_GetRefCount(image));
    check(p_XAdListView_Group_AddColumn(adapter, L"hero") == 0, "transition group column");
    check(p_XAdListView_Group_AddItemText(adapter, L"group-text", -1) == 0, "transition text group");
    observation("empty-columns-item-add", CALL(XAdListView_Item_AddItemImage, adapter, 0, image, -1));
    observation("empty-columns-item-add-ex", CALL(XAdListView_Item_AddItemImageEx, adapter, 0, L"hero", image, -1));
    observation("empty-columns-item-count", p_XAdListView_Item_GetCount(adapter, 0));
    check(p_XAdListView_Item_AddColumn(adapter, L"hero") == 0, "transition item column");
    check(p_XAdListView_Item_AddItemText(adapter, 0, L"item-text", -1) == 0, "transition text item");
    observation("text-cell-group-image", CALL(XAdListView_Group_GetImage, adapter, 0, 0) == nullptr);
    observation("text-cell-item-image", CALL(XAdListView_Item_GetImageEx, adapter, 0, 0, L"hero") == nullptr);
    check(CALL(XAdListView_Group_SetImage, adapter, 0, 0, image), "transition group to image");
    check(CALL(XAdListView_Item_SetImageEx, adapter, 0, 0, L"hero", image), "transition item to image");
    observation("transition-image-refs", p_XImage_GetRefCount(image));
    text_observation("image-cell-group-text", CALL(XAdListView_Group_GetTextEx, adapter, 0, L"hero"));
    check(p_XAdListView_Group_SetText(adapter, 0, 0, L"group-again"), "transition group to text");
    observation("transition-group-text-refs", p_XImage_GetRefCount(image));
    check(p_XAdListView_Item_SetTextEx(adapter, 0, 0, L"hero", L"item-again"), "transition item to text");
    observation("transition-item-text-refs", p_XImage_GetRefCount(image));
    const auto* stable_text = CALL(XAdListView_Group_GetTextEx, adapter, 0, L"hero");
    observation("invalid-group-negative-get", CALL(XAdListView_Group_GetImage, adapter, -1, 0) == nullptr);
    observation("invalid-group-negative-set", CALL(XAdListView_Group_SetImageEx, adapter, -1, L"hero", image));
    observation("invalid-group-column-negative-get", CALL(XAdListView_Group_GetImage, adapter, 0, -1) == nullptr);
    observation("invalid-group-column-negative-set", CALL(XAdListView_Group_SetImage, adapter, 0, -1, image));
    observation("invalid-group-column-high-get", CALL(XAdListView_Group_GetImage, adapter, 0, 99) == nullptr);
    observation("invalid-item-group-negative-get", CALL(XAdListView_Item_GetImage, adapter, -1, 0, 0) == nullptr);
    observation("invalid-item-negative-get", CALL(XAdListView_Item_GetImageEx, adapter, 0, -1, L"hero") == nullptr);
    observation("invalid-item-negative-set", CALL(XAdListView_Item_SetImage, adapter, 0, -1, 0, image));
    observation("invalid-item-column-negative-set", CALL(XAdListView_Item_SetImage, adapter, 0, 0, -1, image));
    observation("invalid-item-column-high-get", CALL(XAdListView_Item_GetImage, adapter, 0, 0, 99) == nullptr);
    observation("invalid-final-group-count", p_XAdListView_Group_GetCount(adapter));
    observation("invalid-final-item-count", p_XAdListView_Item_GetCount(adapter, 0));
    observation("invalid-final-frame-refs", p_XImage_GetRefCount(image));
    observation("invalid-text-pointer-stable", CALL(XAdListView_Group_GetTextEx, adapter, 0, L"hero") == stable_text);
    text_observation("invalid-group-preserved-text", stable_text);
    text_observation("invalid-item-preserved-text", p_XAdListView_Item_GetTextEx(adapter, 0, 0, L"hero"));
    if (!original) {
        // Group position 99 crashes the original. Out-of-range insertion
        // rejection is candidate-only and stays outside the parity data.
        check(p_XAdListView_Group_AddItemImageEx(adapter, L"hero", image, 99) == -1, "safe group Ex position");
        check(p_XAdListView_Item_AddItemImage(adapter, 0, image, 99) == -1, "safe item position");
        check(p_XAdListView_Item_AddItemImageEx(adapter, 0, L"hero", image, 99) == -1, "safe item Ex position");
    }
    p_XAd_Destroy(adapter);
    p_XImage_Destroy(image);
    check(p_XC_GetHandleCount() == baseline, "transition fixture cleanup");
}

void lifetime_paths() {
    const char* paths[] = {"group-column", "item-column", "child-items", "all-items", "group", "all-groups", "all", "destroy", "release"};
    const unsigned pixels[] = {0xff102030, 0xff405060};
    for (int path = 0; path < 9; ++path) {
        const int baseline = p_XC_GetHandleCount();
        const auto first = make_frame(pixels);
        const auto source = p_XImage_GetImageSrc(first);
        const auto second = p_XImage_LoadSrc(source);
        check(second && first != second && p_XImage_GetImageSrc(second) == source, "shared source identity");
        p_XImage_EnableAutoDestroy(first, FALSE);
        p_XImage_EnableAutoDestroy(second, FALSE);
        const auto adapter = p_XAdListView_Create();
        check(adapter != nullptr, "lifetime adapter");
        check(p_XAdListView_Group_AddColumn(adapter, L"first") == 0, "lifetime group first column");
        check(p_XAdListView_Group_AddColumn(adapter, L"second") == 1, "lifetime group second column");
        check(p_XAdListView_Item_AddColumn(adapter, L"first") == 0, "lifetime item first column");
        check(p_XAdListView_Item_AddColumn(adapter, L"second") == 1, "lifetime item second column");
        check(CALL(XAdListView_Group_AddItemImage, adapter, first, -1) == 0, "lifetime group");
        check(CALL(XAdListView_Group_SetImageEx, adapter, 0, L"second", second), "lifetime group second");
        check(CALL(XAdListView_Item_AddItemImage, adapter, 0, first, -1) == 0, "lifetime item");
        check(CALL(XAdListView_Item_SetImageEx, adapter, 0, 0, L"second", second), "lifetime item second");
        const auto prefix = std::string("lifetime-") + paths[path];
        image_state((prefix + "-before").c_str(), first, second);
        switch (path) {
        case 0: p_XAdListView_DeleteColumnGroup(adapter, 0); break;
        case 1: p_XAdListView_DeleteColumnItem(adapter, 0); break;
        case 2: p_XAdListView_Group_DeleteAllChildItem(adapter, 0); break;
        case 3: p_XAdListView_DeleteAllItem(adapter); break;
        case 4: check(p_XAdListView_Group_DeleteItem(adapter, 0), "lifetime delete group"); break;
        case 5: p_XAdListView_DeleteAllGroup(adapter); break;
        case 6: p_XAdListView_DeleteAll(adapter); break;
        case 7: p_XAd_Destroy(adapter); break;
        case 8:
            check(p_XAd_AddRef(adapter) == 1, "adapter caller reference");
            observation((prefix + "-result").c_str(), p_XAd_Release(adapter));
            break;
        }
        image_state((prefix + "-after").c_str(), first, second);
        pixel_observation((prefix + "-second-pixels").c_str(), second);
        if (path < 7) p_XAd_Destroy(adapter);
        image_state((prefix + "-disposed").c_str(), first, second);
        p_XImage_Destroy(first);
        observation((prefix + "-remaining-source").c_str(), p_XImage_GetImageSrc(second) == source);
        observation((prefix + "-remaining-source-refs").c_str(), p_XImgSrc_GetRefCount(source));
        p_XImage_Destroy(second);
        observation((prefix + "-source-dead").c_str(), p_XObj_GetType(source) == XC_ERROR);
        check(p_XC_GetHandleCount() == baseline, "lifetime fixture cleanup");
    }
}

void retained_native_source() {
    const int baseline = p_XC_GetHandleCount();
    const unsigned pixels[] = {0xff123456, 0xffabcdef};
    const auto image = make_frame(pixels);
    const auto source = p_XImage_GetImageSrc(image);
    const auto second = p_XImage_LoadSrc(source);
    check(second && image != second, "native shared source frame");
    const auto adapter = p_XAdListView_Create();
    check(adapter != nullptr, "native source adapter");
    check(p_XAdListView_Group_AddColumn(adapter, L"hero") == 0, "native group column");
    check(p_XAdListView_Item_AddColumn(adapter, L"hero") == 0, "native item column");
    check(CALL(XAdListView_Group_AddItemImage, adapter, image, -1) == 0, "native group image");
    check(CALL(XAdListView_Item_AddItemImageEx, adapter, 0, L"hero", second, -1) == 0, "native item image");
    const auto wic = p_XImage_GetWicBitMap(image);
    check(wic != 0, "real WIC source");
    RetainImageWic(wic);
    observation("native-shared-source", p_XImage_GetImageSrc(second) == source);
    check(p_XAdListView_Group_DeleteItem(adapter, 0), "delete native image owners");
    observation("native-frames-dead", p_XObj_GetType(image) == XC_ERROR && p_XObj_GetType(second) == XC_ERROR);
    observation("native-source-dead", p_XObj_GetType(source) == XC_ERROR);
    const auto actual = ReadImagePixels(0, wic);
    check(actual.width == 2 && actual.height == 1 && actual.pixels.size() == 2, "retained WIC dimensions");
    std::printf("OBS|native-retained-pixels|%08x,%08x\n", actual.pixels[0], actual.pixels[1]);
    observation("native-retained-final-release", ReleaseImageWic(wic));
    p_XAd_Destroy(adapter);
    check(p_XC_GetHandleCount() == baseline, "native source cleanup");
}

void same_frame_paths() {
    const char* names[] = {"group-index", "group-name", "item-index", "item-name"};
    const unsigned pixels[] = {0xff123456, 0xffabcdef};
    for (int path = 0; path < 4; ++path) {
        const int baseline = p_XC_GetHandleCount();
        const auto image = make_frame(pixels);
        const auto source = p_XImage_GetImageSrc(image);
        const auto adapter = p_XAdListView_Create();
        check(adapter != nullptr, "same frame adapter");
        check(p_XAdListView_Group_AddColumn(adapter, L"hero") == 0, "same frame group column");
        check(p_XAdListView_Item_AddColumn(adapter, L"hero") == 0, "same frame item column");
        const auto prefix = std::string("same-frame-") + names[path];
        if (path < 2) {
            check(CALL(XAdListView_Group_AddItemImage, adapter, image, -1) == 0, "same group image");
        } else {
            check(p_XAdListView_Group_AddItemText(adapter, L"group", -1) == 0, "same item group");
            check(CALL(XAdListView_Item_AddItemImage, adapter, 0, image, -1) == 0, "same item image");
        }
        observation((prefix + "-before-refs").c_str(), p_XImage_GetRefCount(image));
        BOOL result = FALSE;
        switch (path) {
        case 0: result = CALL(XAdListView_Group_SetImage, adapter, 0, 0, image); break;
        case 1: result = CALL(XAdListView_Group_SetImageEx, adapter, 0, L"hero", image); break;
        case 2: result = CALL(XAdListView_Item_SetImage, adapter, 0, 0, 0, image); break;
        case 3: result = CALL(XAdListView_Item_SetImageEx, adapter, 0, 0, L"hero", image); break;
        }
        observation((prefix + "-result").c_str(), result);
        observation((prefix + "-frame-live").c_str(), p_XObj_GetType(image) == XC_IMAGE_FRAME);
        const auto stored = path < 2 ? CALL(XAdListView_Group_GetImage, adapter, 0, 0) :
            CALL(XAdListView_Item_GetImage, adapter, 0, 0, 0);
        observation((prefix + "-stored-identity").c_str(), stored == image);
        p_XAd_Destroy(adapter);
        observation((prefix + "-frame-dead").c_str(), p_XObj_GetType(image) == XC_ERROR);
        observation((prefix + "-source-dead").c_str(), p_XObj_GetType(source) == XC_ERROR);
        check(p_XC_GetHandleCount() == baseline, "same frame cleanup");
    }
}

void automatic_and_forced_lifetime() {
    const int baseline = p_XC_GetHandleCount();
    const unsigned pixels[] = {0xff123456, 0xffabcdef};
    for (bool force : {false, true}) {
        const auto image = make_frame(pixels);
        const auto source = p_XImage_GetImageSrc(image);
        const auto adapter = p_XAdListView_Create();
        check(adapter != nullptr, "automatic adapter");
        check(p_XAdListView_Group_AddColumn(adapter, L"hero") == 0, "automatic group column");
        check(p_XAdListView_Item_AddColumn(adapter, L"hero") == 0, "automatic item column");
        check(CALL(XAdListView_Group_AddItemImage, adapter, image, -1) == 0, "automatic group");
        check(CALL(XAdListView_Group_SetImage, adapter, 0, 0, image), "sole owner same group frame");
        const auto prefix = std::string(force ? "forced" : "automatic");
        observation((prefix + "-same-group-live").c_str(), p_XObj_GetType(image) == XC_IMAGE_FRAME);
        observation((prefix + "-same-group-refs").c_str(), p_XImage_GetRefCount(image));
        check(CALL(XAdListView_Item_AddItemImage, adapter, 0, image, -1) == 0, "automatic item");
        check(CALL(XAdListView_Item_SetImage, adapter, 0, 0, 0, image), "same shared item frame");
        observation((prefix + "-shared-refs").c_str(), p_XImage_GetRefCount(image));
        if (force) {
            p_XImage_Destroy(image);
            observation("forced-frame-dead", p_XObj_GetType(image) == XC_ERROR);
            observation("forced-group-returns-stored-handle", CALL(XAdListView_Group_GetImage, adapter, 0, 0) == image);
            observation("forced-item-returns-stored-handle", CALL(XAdListView_Item_GetImageEx, adapter, 0, 0, L"hero") == image);
        } else {
            check(CALL(XAdListView_Group_SetImageEx, adapter, 0, L"hero", nullptr), "clear shared group frame");
            observation("automatic-item-retains-frame", CALL(XAdListView_Item_GetImageEx, adapter, 0, 0, L"hero") == image);
            observation("automatic-item-only-refs", p_XImage_GetRefCount(image));
            check(CALL(XAdListView_Item_SetImageEx, adapter, 0, 0, L"hero", image), "sole owner same item frame");
            observation("automatic-same-item-live", p_XObj_GetType(image) == XC_IMAGE_FRAME);
            // The original named setter destroys this sole-owner frame. Its
            // refcount API terminates the process for that now-invalid handle.
            // Observe the stored identity and destruction instead of making an
            // invalid follow-up call; keep the destructive result in parity.
            observation("automatic-same-item-stored", CALL(XAdListView_Item_GetImageEx, adapter, 0, 0, L"hero") == image);
        }
        p_XAd_Destroy(adapter);
        observation((prefix + "-final-frame-dead").c_str(), p_XObj_GetType(image) == XC_ERROR);
        observation((prefix + "-final-source-dead").c_str(), p_XObj_GetType(source) == XC_ERROR);
        check(p_XC_GetHandleCount() == baseline, "automatic/forced fixture cleanup");
    }
}

int wmain(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    try {
        check(argc == 3, "mode and absolute DLL path required");
        const std::wstring mode(argv[1]);
        const std::filesystem::path path(argv[2]);
        check(path.is_absolute() && std::filesystem::is_regular_file(path),
              "absolute existing DLL");
#ifndef LISTVIEW_IMAGE_LINKED
        check(test_support::absent(L"XCGUI.dll") &&
              test_support::absent(L"XCGUI_rebuilt.dll"), "isolated DLL process");
#endif
        const bool original = mode == L"--original";
#ifdef LISTVIEW_IMAGE_LINKED
        check(mode == L"--linked" || mode == L"--rebuilt", "linked probe mode");
#else
        check(original || mode == L"--rebuilt" || mode == L"--missing",
              "supported probe mode");
#endif
        if (original) {
            check(test_support::digest_file(path) ==
                  "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d",
                  "fixed original DLL integrity");
            std::puts("ORIGINAL_LOAD|sha256=fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d");
        } else {
            check(_wcsicmp(path.filename().c_str(), L"XCGUI_rebuilt.dll") == 0,
                  "rebuilt package filename");
        }
#ifdef LISTVIEW_IMAGE_LINKED
        const HMODULE module = GetModuleHandleW(L"XCGUI_rebuilt.dll");
#else
        const HMODULE module = LoadLibraryW(path.c_str());
#endif
        check(module != nullptr, "explicit DLL load");
        wchar_t loaded[MAX_PATH * 8]{};
        check(GetModuleFileNameW(module, loaded, static_cast<DWORD>(std::size(loaded))) != 0,
              "loaded path");
        check(std::filesystem::equivalent(path, loaded), "exact requested DLL loaded");

        int missing = 0;
#ifdef LISTVIEW_IMAGE_LINKED
#define LOAD(name, ordinal) \
        check(reinterpret_cast<FARPROC>(p_##name) == GetProcAddress(module, #name), \
              "linked import: " #name); \
        check(reinterpret_cast<FARPROC>(p_##name) == GetProcAddress(module, MAKEINTRESOURCEA(ordinal)), \
              "original ordinal: " #name); \
        std::printf("ORDINAL|%s|%d\n", #name, ordinal);
#else
#define LOAD(name, ordinal) \
        p_##name = reinterpret_cast<decltype(p_##name)>(GetProcAddress(module, #name)); \
        if (!p_##name) { ++missing; std::printf("MISSING|%s|%d\n", #name, ordinal); } \
        else { \
            check(reinterpret_cast<FARPROC>(p_##name) == GetProcAddress(module, MAKEINTRESOURCEA(ordinal)), \
                  "original ordinal: " #name); \
            std::printf("ORDINAL|%s|%d\n", #name, ordinal); \
        }
#endif
        IMAGE_APIS(LOAD)
#undef LOAD
        if (mode == L"--missing") {
            check(FreeLibrary(module) != FALSE, "RED unload");
            std::printf("RESULT=RED|missing=%d|checks=%d\n", missing, checks);
            return missing == 13 ? 1 : 2;
        }
        check(missing == 0, "all target APIs exported");
#ifdef LISTVIEW_IMAGE_LINKED
#define LOAD_SUPPORT(name) \
        check(reinterpret_cast<FARPROC>(p_##name) == GetProcAddress(module, #name), #name);
#else
#define LOAD_SUPPORT(name) \
        p_##name = reinterpret_cast<decltype(p_##name)>(GetProcAddress(module, #name)); \
        check(p_##name != nullptr, #name);
#endif
        SUPPORT(LOAD_SUPPORT)
#undef LOAD_SUPPORT
        check(p_XInitXCGUI(FALSE) != FALSE, "initialize backend");
        contract(original);
        named_columns();
        insertion_order();
        invalid_and_type_transitions(original);
        lifetime_paths();
        same_frame_paths();
        automatic_and_forced_lifetime();
        p_XExitXCGUI();
        check(p_XInitXCGUI(TRUE) != FALSE, "initialize WIC backend");
        retained_native_source();
        p_XExitXCGUI();
#ifndef LISTVIEW_IMAGE_LINKED
        check(FreeLibrary(module) != FALSE, "real DLL unload");
        check(test_support::absent(L"XCGUI.dll") &&
              test_support::absent(L"XCGUI_rebuilt.dll"), "actual DLL unloaded");
#endif
#define POSITIVE_CALL(name, ordinal) \
        check(calls_##name > 0, "positive API call: " #name); \
        std::printf("CALL|%s|%u\n", #name, calls_##name);
        IMAGE_APIS(POSITIVE_CALL)
#undef POSITIVE_CALL
#ifdef LISTVIEW_IMAGE_LINKED
        std::printf("RESULT=PASS|checks=%d|linked=1\n", checks);
#else
        std::printf("RESULT=PASS|checks=%d|unloaded=1\n", checks);
#endif
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL %s\n", error.what());
        return 1;
    }
}
