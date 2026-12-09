// A local executable of the real publication subject. Only global new fails;
// all adapters, controllers, image frames and native sources are real.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include "object_model.h"
#include "widgets/listview_model.h"
#include <cstdio>
#include <cstdlib>
#include <new>
#include <stdexcept>

namespace {
int allocation_countdown = -1;
bool injected = false;
int checks = 0;
void check(bool value, const char* reason) {
    ++checks;
    if (!value) throw std::runtime_error(reason);
}
}

void* operator new(std::size_t size) {
    if (allocation_countdown == 0) {
        allocation_countdown = -1;
        injected = true;
        throw std::bad_alloc();
    }
    if (allocation_countdown > 0) --allocation_countdown;
    if (auto* value = std::malloc(size ? size : 1)) return value;
    throw std::bad_alloc();
}
void operator delete(void* value) noexcept { std::free(value); }
void operator delete(void* value, std::size_t) noexcept { std::free(value); }
void* operator new[](std::size_t size) { return ::operator new(size); }
void operator delete[](void* value) noexcept { ::operator delete(value); }
void operator delete[](void* value, std::size_t) noexcept { ::operator delete(value); }

namespace xcgui {
std::uint32_t RegisterObjectActual(ObjectHeader*);
std::uint32_t RegisterObject(ObjectHeader* object) { return RegisterObjectActual(object); }
}

int main() {
    try {
        check(XInitXCGUI(FALSE) != FALSE, "real GDI session");
        const auto window = XWnd_Create(0, 0, 320, 240, L"ListView allocation acceptance", nullptr, 0);
        check(window && IsWindow(XWnd_GetHWND(window)), "real parent window");
        const char* names[] = {"group-add", "group-add-ex", "item-add", "item-add-ex",
                               "group-set", "group-set-ex", "item-set", "item-set-ex"};
        int failures = 0;
        for (bool bound : {false, true}) {
            for (int operation = 0; operation < 8; ++operation) {
                int tested = 0;
                for (int fail_after = 0; fail_after < 32; ++fail_after) {
                    const int baseline = XC_GetHandleCount();
                    const unsigned pixels[] = {0xff123456, 0xffabcdef};
                    const auto incoming = XImage_LoadFromData(pixels, 2, 1);
                    const auto original = XImage_LoadFromData(pixels, 2, 1);
                    const auto source = XImage_GetImageSrc(incoming);
                    check(incoming && original && source, "real incoming and existing image");
                    XImage_EnableAutoDestroy(original, FALSE);
                    const auto adapter = XAdListView_Create();
                    check(adapter != nullptr, "real adapter");
                    XAd_EnableAutoDestroy(adapter, FALSE);
                    check(XAdListView_Group_AddColumn(adapter, L"hero") == 0, "group column");
                    check(XAdListView_Item_AddColumn(adapter, L"hero") == 0, "item column");
                    check(XAdListView_Group_AddItemImage(adapter, original, -1) == 0, "existing group");
                    check(XAdListView_Item_AddItemImage(adapter, 0, original, -1) == 0, "existing item");
                    HELE control = nullptr;
                    if (bound) {
                        control = XListView_Create(0, 0, 250, 180, window);
                        check(control != nullptr, "real bound ListView");
                        XListView_BindAdapter(control, adapter);
                        check(XListView_GetAdapter(control) == adapter, "bound adapter");
                    }
                    check(XImage_GetRefCount(incoming) == 0 && XImage_GetRefCount(original) == 2,
                          "initial cell references");
                    allocation_countdown = fail_after;
                    injected = false;
                    int result = -99;
                    try {
                        switch (operation) {
                        case 0: result = XAdListView_Group_AddItemImage(adapter, incoming, -1); break;
                        case 1: result = XAdListView_Group_AddItemImageEx(adapter, L"hero", incoming, -1); break;
                        case 2: result = XAdListView_Item_AddItemImage(adapter, 0, incoming, -1); break;
                        case 3: result = XAdListView_Item_AddItemImageEx(adapter, 0, L"hero", incoming, -1); break;
                        case 4: result = XAdListView_Group_SetImage(adapter, 0, 0, incoming); break;
                        case 5: result = XAdListView_Group_SetImageEx(adapter, 0, L"hero", incoming); break;
                        case 6: result = XAdListView_Item_SetImage(adapter, 0, 0, 0, incoming); break;
                        case 7: result = XAdListView_Item_SetImageEx(adapter, 0, 0, L"hero", incoming); break;
                        }
                    } catch (...) {
                        allocation_countdown = -1;
                        throw std::runtime_error("allocation exception escaped an exported API");
                    }
                    allocation_countdown = -1;
                    const bool failed = injected;
                    if (failed) {
                        ++failures;
                        ++tested;
                        check(result == (operation < 4 ? -1 : FALSE), "allocation failure return");
                        check(XAdListView_Group_GetCount(adapter) == 1, "atomic group count");
                        check(XAdListView_Item_GetCount(adapter, 0) == 1, "atomic item count");
                        check(XAdListView_Group_GetImage(adapter, 0, 0) == original, "atomic group cell");
                        check(XAdListView_Item_GetImage(adapter, 0, 0, 0) == original, "atomic item cell");
                        check(XImage_GetRefCount(original) == 2, "existing frame references preserved");
                        check(XObj_GetType(incoming) == XC_IMAGE_FRAME && XImage_GetRefCount(incoming) == 0,
                              "incoming zero-reference frame survives failure");
                        check(XImage_GetImageSrc(incoming) == source && XImgSrc_GetRefCount(source) == 1,
                              "incoming native source survives failure");
                        if (bound) {
                            const auto* widget = xcgui::ui::LookupListControl(control);
                            check(widget && widget->list->groups.size() == 1, "atomic bound group count");
                            check(widget->list->groups[0].items.size() == 1, "atomic bound item count");
                        }
                    } else {
                        check(result == 1, "success after allocation sweep");
                        check(tested > 0, "every API reached an allocation failure");
                    }
                    if (control) XEle_Destroy(control);
                    XAd_Destroy(adapter);
                    if (failed) XImage_Destroy(incoming);
                    else check(XObj_GetType(incoming) == XC_ERROR, "successful cell cleanup");
                    XImage_Destroy(original);
                    check(XObj_GetType(source) == XC_ERROR, "incoming source final cleanup");
                    check(XC_GetHandleCount() == baseline, "exact handle recovery");
                    if (!failed) {
                        std::printf("CASE|%s|bound=%d|failed_allocations=%d\n", names[operation], bound, tested);
                        break;
                    }
                    check(fail_after < 31, "bounded allocation sweep reached success");
                }
            }
        }
        XWnd_DestroyWindow(window);
        XExitXCGUI();
        std::printf("RESULT=PASS|checks=%d|allocation_failures=%d|cases=16\n", checks, failures);
        return 0;
    } catch (const std::exception& error) {
        allocation_countdown = -1;
        std::fprintf(stderr, "FAIL allocation acceptance: %s\n", error.what());
        return 1;
    }
}
