// Link the actual product sources, renaming only object_model.cpp's definition
// of RegisterObject to RegisterObjectActual. This test-owned link seam injects
// failure at publication; production DLL sources/exports have no test switch.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "oracle_support.h"
#include "image_native_test.h"
#include "../src/object_model.h"
#include <cstdio>
#include <new>

using test_support::require;
namespace {
xcgui::Kind failing_kind = xcgui::Kind::none;
bool throw_failure = false;
bool injected = false;
}
namespace xcgui {
std::uint32_t RegisterObjectActual(ObjectHeader* object);
std::uint32_t RegisterObject(ObjectHeader* object) {
    if (object && object->kind == failing_kind) {
        failing_kind = Kind::none; injected = true;
        if (throw_failure) { throw std::bad_alloc(); }
        return 0;
    }
    return RegisterObjectActual(object);
}
}
static void fault(xcgui::Kind kind, bool throws) { failing_kind = kind; throw_failure = throws; injected = false; }
int main() {
    try {
        require(test_support::absent(L"XCGUI.dll"), "failure test never loads original");
        for (bool d2d : {false, true}) {
            require(XInitXCGUI(d2d ? TRUE : FALSE) && (XC_IsEnableD2D() != FALSE) == d2d, "real Windows backend");
            const int baseline = XC_GetHandleCount();
            const std::uint32_t pixels[] = {0xff123456u, 0x8000ff00u};
            for (bool throws : {false, true}) {
                for (int refs : {0, 2, -2}) {
                    HIMAGE source = XImgSrc_LoadFromData(pixels, 2, 1);
                    require(source != nullptr, "real source before failure");
                    if (refs > 0) { XImgSrc_AddRef(source); XImgSrc_AddRef(source); }
                    if (refs < 0) {
                        XImgSrc_EnableAutoDestroy(source, FALSE);
                        XImgSrc_Release(source); XImgSrc_Release(source);
                        XImgSrc_EnableAutoDestroy(source, TRUE);
                    }
                    const auto gp = XImgSrc_GetGdiplusBitmap(source), wic = XImgSrc_GetWicBitMap(source);
                    const auto expected = ReadImagePixels(gp, wic).pixels;
                    fault(xcgui::Kind::image_frame, throws);
                    HIMAGE frame = XImage_LoadSrc(source);
                    require(!frame && injected, "injected frame publication failure returns NULL");
                    require(XObj_GetType(source) == static_cast<XC_OBJECT_TYPE>(82), "failed publication preserves caller source identity");
                    require(XImgSrc_GetRefCount(source) == refs && XC_GetHandleCount() == baseline + 1, "failed publication preserves refs and live count");
                    require(XImgSrc_GetGdiplusBitmap(source) == gp && XImgSrc_GetWicBitMap(source) == wic &&
                            ReadImagePixels(gp, wic).pixels == expected, "failed publication preserves genuine native pointer/pixels");
                    XImgSrc_Destroy(source);
                }
                for (auto kind : {xcgui::Kind::image_source, xcgui::Kind::image_frame}) {
                    fault(kind, throws);
                    require(!XImage_LoadFromData(pixels, 2, 1) && injected, "own-source creation failure returns NULL");
                    require(XC_GetHandleCount() == baseline, "failed direct frame creation cleans privately created source");
                }
                fault(xcgui::Kind::image_frame, throws);
                require(!XImage_LoadSrc(reinterpret_cast<HIMAGE>(static_cast<std::uintptr_t>(999999))) && injected,
                        "empty-frame publication failure cleans frame");
                require(XC_GetHandleCount() == baseline, "empty-frame failure restores count");
            }
            HIMAGE recovered = XImage_LoadFromData(pixels, 2, 1);
            require(recovered && XImage_GetWidth(recovered) == 2, "successful publication still works after faults");
            XImage_Destroy(recovered);
            require(XC_GetHandleCount() == baseline, "all publication fault cases cleaned");
            XExitXCGUI();
        }
        std::printf("RESULT=PASS checks=%d failures=0 injection=register-return0-and-bad_alloc\n", test_support::checks);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL publication rollback: %s\n", error.what()); return 1;
    }
}
