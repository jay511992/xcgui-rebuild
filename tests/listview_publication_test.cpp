// Real widget/adapter publication and cleanup; only registration is faulted.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "oracle_support.h"
#include "../src/object_model.h"
#include <cstdio>
#include <new>

using test_support::require;
namespace {
int failing_type = -1;
bool throws = false;
bool injected = false;
}
namespace xcgui {
std::uint32_t RegisterObjectActual(ObjectHeader*);
std::uint32_t RegisterObject(ObjectHeader* object) {
    if (object && object->type == failing_type) {
        failing_type = -1;
        injected = true;
        if (throws) throw std::bad_alloc();
        return 0;
    }
    return RegisterObjectActual(object);
}
}

int main() {
    try {
        require(XInitXCGUI(FALSE), "real GDI session");
        const auto window = XWnd_Create(10, 10, 300, 240, L"publication regression", nullptr, 0);
        require(window && IsWindow(XWnd_GetHWND(window)), "real native parent");
        const int baseline = XC_GetHandleCount();
        for (bool throw_failure : {false, true}) {
            for (int type : {29, 105}) {
                failing_type = type;
                throws = throw_failure;
                injected = false;
                HELE failed = nullptr;
                try { failed = XListView_CreateEx(1, 1, 150, 100, window); }
                catch (...) { require(false, "widget create failure returns NULL instead of unwinding caller"); }
                require(!failed && injected, "view or adapter publication failure returns NULL");
                require(XC_GetHandleCount() == baseline, "failed CreateEx cleans view and adapter");
                auto recovered = XListView_CreateEx(1, 1, 150, 100, window);
                require(recovered && XListView_GetAdapter(recovered), "successful CreateEx after failure");
                XEle_Destroy(recovered);
                require(XC_GetHandleCount() == baseline, "recovered CreateEx exact cleanup");
            }
        }
        XWnd_DestroyWindow(window);
        XExitXCGUI();
        require(test_support::absent(L"XCGUI.dll"), "real product sources, no original image");
        std::printf("RESULT=PASS checks=%d faults=4\n", test_support::checks);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL listview publication: %s\n", error.what());
        return 1;
    }
}
