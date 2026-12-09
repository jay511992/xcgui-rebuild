// Allocation failures in the actual product translation units, with test-owned
// operator new. No product switches, mock frames, or original-DLL forwarding.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "oracle_support.h"
#include "image_native_test.h"
#include "../src/object_model.h"
#include <cstdlib>
#include <new>
#include <cstdio>

namespace {
int allocations_until_failure = -1;
bool injected = false;
}
void* operator new(std::size_t size) {
    if (allocations_until_failure == 0) {
        allocations_until_failure = -1; injected = true; throw std::bad_alloc();
    }
    if (allocations_until_failure > 0) --allocations_until_failure;
    if (void* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t size) { return ::operator new(size); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }
namespace xcgui {
std::uint32_t RegisterObjectActual(ObjectHeader*);
std::uint32_t RegisterObject(ObjectHeader* object) { return RegisterObjectActual(object); }
}
int main() {
    using test_support::require;
    try {
        require(test_support::absent(L"XCGUI.dll"), "failure test never loads original");
        unsigned faults = 0, successes = 0;
        for (bool d2d : {false, true}) {
            require(XInitXCGUI(d2d), "failure backend init");
            const int baseline = XC_GetHandleCount();
            const std::uint32_t pixels[] = {0xff123456u, 0x8000ff00u};
            const std::wstring key(32, L'k');
            for (int scenario = 0; scenario < 8; ++scenario) {
                for (int refs : {0, 2, -2}) {
                    bool reached_success = false;
                    for (int fail_at = 0; fail_at < 20; ++fail_at) {
                        auto incoming = XImage_LoadFromData(pixels, 2, 1);
                        auto old = XImage_LoadFromData(pixels, 2, 1);
                        require(incoming && old, "real caller images");
                        if (refs > 0) { XImage_AddRef(incoming); XImage_AddRef(incoming); }
                        if (refs < 0) {
                            XImage_EnableAutoDestroy(incoming, FALSE);
                            XImage_Release(incoming); XImage_Release(incoming);
                            XImage_EnableAutoDestroy(incoming, TRUE);
                        }
                        auto map = XAdMap_Create(), table = XAdTable_Create();
                        require(XAdMap_AddItemImage(map, key.c_str(), old), "old map image");
                        require(XAdTable_AddColumn(table, key.c_str()) == 0 && XAdTable_AddRowText(table, L"old") == 0, "old table row");
                        require(XAdTable_SetItemImage(table, 0, 0, old), "old table image");
                        auto gp = XImage_GetGdiplusBitmap(incoming), wic = XImage_GetWicBitMap(incoming);
                        const auto expected = ReadImagePixels(gp, wic).pixels;
                        const int before = XC_GetHandleCount();
                        allocations_until_failure = fail_at; injected = false;
                        int result = 0;
                        switch (scenario) {
                        case 0: result = XAdMap_AddItemImage(map, L"brand-new-long-image-key-for-allocation", incoming); break;
                        case 1: result = XAdMap_SetItemImage(map, key.c_str(), incoming); break;
                        case 2: result = XAdTable_SetItemImage(table, 0, 0, incoming); break;
                        case 3: result = XAdTable_SetItemImageEx(table, 0, key.c_str(), incoming); break;
                        case 4: result = XAdTable_AddRowImage(table, incoming); break;
                        case 5: result = XAdTable_AddRowImageEx(table, key.c_str(), incoming); break;
                        case 6: result = XAdTable_InsertRowImage(table, 0, incoming); break;
                        case 7: result = XAdTable_InsertRowImageEx(table, 0, key.c_str(), incoming); break;
                        }
                        allocations_until_failure = -1;
                        if (injected) {
                            ++faults;
                            require(result == (scenario < 4 ? FALSE : -1), "allocation failure return");
                            require(XObj_GetType(incoming) == XC_IMAGE_FRAME && XImage_GetRefCount(incoming) == refs, "failure preserves caller's exact refs including zero/negative");
                            require(XC_GetHandleCount() == before && XAdMap_GetCount(map) == 1 && XAdTable_GetCountRow(table) == 1, "failure preserves containers and registry");
                            require(XAdMap_GetItemImage(map, key.c_str()) == old && XAdTable_GetItemImage(table, 0, 0) == old && XImage_GetRefCount(old) == 2, "old image unchanged on failure");
                            require(XImage_GetGdiplusBitmap(incoming) == gp && XImage_GetWicBitMap(incoming) == wic && ReadImagePixels(gp, wic).pixels == expected, "failure preserves native identity and pixels");
                        } else {
                            ++successes; reached_success = true;
                            require(result == (scenario < 6 ? 1 : 0), "recovery succeeds at first unfailed allocation sequence");
                        }
                        XAd_Destroy(map); XAd_Destroy(table);
                        if (XObj_GetType(incoming) == XC_IMAGE_FRAME) XImage_Destroy(incoming);
                        if (XObj_GetType(old) == XC_IMAGE_FRAME) XImage_Destroy(old);
                        require(XC_GetHandleCount() == baseline, "failure cleanup restored handle count");
                        if (reached_success) break;
                    }
                    require(reached_success, "allocation sweep reached successful real behavior");
                }
            }
            XExitXCGUI();
        }
        std::printf("RESULT=PASS|checks=%d|faults=%u|successes=%u|real-product-sources=1\n", test_support::checks, faults, successes);
        return 0;
    } catch (const std::exception& error) {
        allocations_until_failure = -1;
        std::fprintf(stderr, "FAIL|%s\n", error.what()); return 1;
    }
}
