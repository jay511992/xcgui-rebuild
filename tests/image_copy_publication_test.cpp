#define XCGUI_REBUILD_IMPLEMENTATION
#include "oracle_support.h"
#include "image_copy_native.h"
#include "../src/object_model.h"
#include <objidl.h>
#include <gdiplus.h>
#include <cstdio>
#include <new>
using test_support::require;
namespace {
xcgui::Kind failing_kind = xcgui::Kind::none;
bool throws = false;
bool injected = false;

struct ResourceCounts {
    DWORD handles = 0, gdi = 0, user = 0;
    SIZE_T private_bytes = 0;
};
ResourceCounts sample_resources() {
    ResourceCounts counts;
    require(GdiFlush() != FALSE, "flush pending GDI operations");
    require(GetProcessHandleCount(GetCurrentProcess(), &counts.handles) != FALSE, "native process handles");
    counts.gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    counts.user = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    PROCESS_MEMORY_COUNTERS_EX memory{}; memory.cb = sizeof(memory);
    require(GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory),
        sizeof(memory)) != FALSE, "native private bytes diagnostic");
    counts.private_bytes = memory.PrivateUsage;
    return counts;
}
bool resources_restored(const ResourceCounts& before, const ResourceCounts& after) {
    return before.handles == after.handles && before.gdi == after.gdi && before.user == after.user;
}
void check_resources(bool d2d, bool frame, bool clone, const char* phase,
                     xcgui::Kind kind, bool fail_throws, const ResourceCounts& before, int baseline) {
    const auto after = sample_resources();
    const int objects = XC_GetHandleCount();
    std::printf("RESOURCES|backend=%s|object=%s|input=%s|phase=%s|kind=%s|throws=%d|"
        "handles=%lu->%lu|gdi=%lu->%lu|user=%lu->%lu|private=%zu->%zu|registry=%d->%d\n",
        d2d ? "d2d" : "gdi", frame ? "frame" : "source", clone ? "clone" : "crop", phase,
        kind == xcgui::Kind::image_source ? "source" : kind == xcgui::Kind::image_frame ? "frame" : "none",
        fail_throws, before.handles, after.handles, before.gdi, after.gdi, before.user, after.user,
        before.private_bytes, after.private_bytes, baseline, objects);
    require(resources_restored(before, after), "native resources restored exactly");
    require(objects == baseline, "cycle registry restored");
}
}
namespace xcgui {
std::uint32_t RegisterObjectActual(ObjectHeader* object);
std::uint32_t RegisterObject(ObjectHeader* object) {
    if (object && object->kind == failing_kind) {
        failing_kind = Kind::none;
        injected = true;
        if (throws) throw std::bad_alloc();
        return 0;
    }
    return RegisterObjectActual(object);
}
}
int wmain(int argc, wchar_t** argv) {
    try {
        std::setvbuf(stdout, nullptr, _IONBF, 0);
        require(argc==2,"PNG fixture path");
        std::ifstream file(std::filesystem::path(argv[1]), std::ios::binary|std::ios::ate);
        require(bool(file),"open encoded fixture"); const auto size=file.tellg(); file.seekg(0);
        std::vector<char> bytes(static_cast<std::size_t>(size)); file.read(bytes.data(),size);
        require(bool(file),"read complete encoded fixture");
        // Complete the fixture's notification initialization before measuring.
        // Default GDI+ Startup can return while its worker still holds a
        // temporary palette/DC; their later release is not a copy rollback.
        const Gdiplus::GdiplusStartupInput notification_input(nullptr, TRUE, FALSE);
        Gdiplus::GdiplusStartupOutput notification_output{};
        ULONG_PTR notification_startup = 0, notification_hook = 0;
        require(Gdiplus::GdiplusStartup(&notification_startup, &notification_input,
            &notification_output) == Gdiplus::Ok, "fixture GDI+ synchronous startup");
        require(notification_output.NotificationHook(&notification_hook) == Gdiplus::Ok,
            "fixture notification initialization complete");
        start_native();
        void* native=create_native(0);
        unsigned faults=0;
        for (bool d2d:{false,true}) {
            require(XInitXCGUI(d2d)!=FALSE && (XC_IsEnableD2D()!=FALSE)==d2d,"initialize actual backend");
            const int baseline=XC_GetHandleCount();
            for (bool frame:{false,true}) for (bool clone:{false,true}) {
                auto load=[&]() {
                    if (clone) return frame?XImage_LoadFromImage(native):XImgSrc_LoadFromImage(native);
                    return frame?XImage_LoadMemoryRect(bytes.data(),static_cast<int>(bytes.size()),1,0,2,2):
                        XImgSrc_LoadMemoryRect(bytes.data(),static_cast<int>(bytes.size()),1,0,2,2);
                };
                auto drop=[&](HIMAGE image) { if(frame) XImage_Destroy(image); else XImgSrc_Destroy(image); };
                if (d2d && clone) {
                    require(load()==nullptr && XC_GetHandleCount()==baseline,"D2D clone fails without registration");
                    continue;
                }
                HIMAGE warm=load(); require(warm!=nullptr,"warm real native path"); drop(warm);
                const auto before = sample_resources();
                for (auto kind:{xcgui::Kind::image_source,xcgui::Kind::image_frame}) {
                    if (!frame && kind==xcgui::Kind::image_frame) continue;
                    for (bool fail_throws:{false,true}) {
                        // Equal workload without injection, measured against
                        // the same baseline as the following failure batch.
                        for (int repeat=0;repeat<24;++repeat) {
                            HIMAGE image = load(); require(image != nullptr, "no-injection control load");
                            drop(image);
                            require(XC_GetHandleCount()==baseline, "no-injection registry restored");
                        }
                        check_resources(d2d, frame, clone, "control-24", kind, fail_throws, before, baseline);
                        for (int repeat=0;repeat<24;++repeat) {
                            failing_kind=kind; throws=fail_throws; injected=false;
                            require(load()==nullptr && injected,"real publication failure returned NULL");
                            ++faults;
                            require(XC_GetHandleCount()==baseline,"publication rollback restores registry");
                        }
                        check_resources(d2d, frame, clone, "faults-24", kind, fail_throws, before, baseline);
                    }
                }
                for (int repeat=0;repeat<48;++repeat) {
                    HIMAGE image=load(); require(image!=nullptr,"recover after publication failures");
                    const HIMAGE source=frame?XImage_GetImageSrc(image):image;
                    require(XImgSrc_GetWidth(source)==(clone?3:2) && XImgSrc_GetHeight(source)==2,"real image after faults");
                    drop(image);
                }
                check_resources(d2d, frame, clone, "recovery-48", xcgui::Kind::none, false, before, baseline);
            }
            const char invalid[]="not an image";
            require(XImgSrc_LoadMemoryRect(invalid,sizeof(invalid),0,0,2,2)==nullptr,"bad encoded source");
            require(XImage_LoadMemoryRect(invalid,sizeof(invalid),0,0,2,2)==nullptr,"bad encoded frame");
            require(XImgSrc_LoadMemoryRect(bytes.data(),0,0,0,2,2)==nullptr,"zero encoded size");
            require(XImage_LoadMemoryRect(bytes.data(),-1,0,0,2,2)==nullptr,"negative encoded size");
            require(XC_GetHandleCount()==baseline,"failed input registry restored");
            XExitXCGUI();
        }
        const auto stable = sample_resources();
        HDC extra = CreateCompatibleDC(nullptr); require(extra != nullptr, "real count-positive DC");
        const auto positive = sample_resources();
        require(!resources_restored(stable, positive), "reject positive native resource delta");
        require(DeleteDC(extra) != FALSE, "release count control DC");
        const auto restored = sample_resources();
        require(resources_restored(stable, restored), "count control cleanup");
        require(!resources_restored(positive, restored), "reject negative native resource delta");
        std::printf("RESOURCE_CONTROL|gdi=%lu->%lu->%lu|positive_rejected=1|negative_rejected=1\n",
            stable.gdi, positive.gdi, restored.gdi);
        change_native(native); destroy_native(native); stop_native();
        notification_output.NotificationUnhook(notification_hook);
        Gdiplus::GdiplusShutdown(notification_startup);
        require(test_support::absent(L"XCGUI.dll"),"independent test process");
        std::printf("RESULT=PASS checks=%d failures=0 injections=%u\n",test_support::checks,faults);
        return 0;
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
}
