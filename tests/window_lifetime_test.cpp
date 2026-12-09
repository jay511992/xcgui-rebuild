// Regression for an external CreateEx class whose native window was already destroyed.
// Dynamic package consumer; never loads the original DLL.
#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include <imm.h>
#include <cstdio>
#include <thread>

#define APIS(X) X(XInitXCGUI) X(XExitXCGUI) X(XWnd_CreateEx) X(XWnd_GetHWND) \
    X(XWnd_DestroyWindow) X(XC_GetHandleCount) X(XC_IsHWINDOW)
#define DECLARE(n) decltype(&::n) p_##n=nullptr;
APIS(DECLARE)
#undef DECLARE

namespace {
using test_support::require;
unsigned checks=0,failures=0;
void check(bool value,const char* message) {
    ++checks;
    if(!value) { ++failures; std::fprintf(stderr,"FAIL %s\n",message); }
}
HWINDOW create(const wchar_t* class_name) {
    const HWINDOW window=p_XWnd_CreateEx(0,WS_POPUP,class_name,81,97,301,203,
        L"window lifetime regression",nullptr,0);
    require(window && IsWindow(p_XWnd_GetHWND(window)),"real CreateEx window");
    return window;
}

void already_destroyed() {
    const int baseline=p_XC_GetHandleCount();
    for(int repeat=0;repeat<3;++repeat) {
        const HWINDOW window=create(L"STATIC");
        const HWND hwnd=p_XWnd_GetHWND(window);
        check(p_XC_GetHandleCount()==baseline+1,"external-class object registered");
        require(DestroyWindow(hwnd)!=FALSE,"native STATIC destruction");
        check(!IsWindow(hwnd) && p_XC_IsHWINDOW(window),"no library WM_NCDESTROY hook for STATIC");
        p_XWnd_DestroyWindow(window);
        const int after_api=p_XC_GetHandleCount()-baseline;
        check(after_api==0 && !p_XC_IsHWINDOW(window) && !p_XWnd_GetHWND(window),
              "explicit destroy reclaims object for dead HWND");
        p_XWnd_DestroyWindow(window);
        const int after_repeat=p_XC_GetHandleCount()-baseline;
        check(after_repeat==0,"repeated explicit destroy is harmless");
        std::printf("OBS|stale-%d|native=0|after-api=%d|after-repeat=%d|registered=%d\n",
            repeat,after_api,after_repeat,!!p_XC_IsHWINDOW(window));
    }
}

void live_failure() {
    for(const wchar_t* class_name:{L"STATIC",L"XCGUI"}) {
        const int baseline=p_XC_GetHandleCount();
        const HWINDOW window=create(class_name);
        const HWND hwnd=p_XWnd_GetHWND(window);
        BOOL native_result=TRUE;
        DWORD native_error=0;
        std::thread other([&] {
            SetLastError(0);
            native_result=DestroyWindow(hwnd);
            native_error=GetLastError();
            p_XWnd_DestroyWindow(window);
        });
        other.join();
        check(!native_result && native_error==ERROR_ACCESS_DENIED,"foreign-thread native destroy really fails");
        check(IsWindow(hwnd) && p_XC_IsHWINDOW(window) && p_XWnd_GetHWND(window)==hwnd &&
              p_XC_GetHandleCount()==baseline+1,"failed live destroy preserves registry and HWND");
        const bool retained=!!IsWindow(hwnd) && !!p_XC_IsHWINDOW(window);
        p_XWnd_DestroyWindow(window);
        check(!IsWindow(hwnd) && !p_XC_IsHWINDOW(window) && p_XC_GetHandleCount()==baseline,
              "owning-thread retry succeeds after live failure");
        std::printf("OBS|live-failure-%s|native-ret=%d|error=%lu|retained=%d|retry-count=%d\n",
            class_name[0]==L'S'?"STATIC":"XCGUI",native_result,native_error,retained,
            p_XC_GetHandleCount()-baseline);
    }
}

constexpr wchar_t property[]=L"xcgui.lifetime.reentry";
struct Reentry {
    HWINDOW window;
    WNDPROC previous;
    unsigned destroy=0,ncdestroy=0;
};
LRESULT CALLBACK subclass(HWND hwnd,UINT message,WPARAM w,LPARAM l) {
    auto* state=static_cast<Reentry*>(GetPropW(hwnd,property));
    const WNDPROC previous=state->previous;
    if(message==WM_DESTROY) {
        ++state->destroy;
        p_XWnd_DestroyWindow(state->window);
    }
    if(message==WM_NCDESTROY) {
        ++state->ncdestroy;
        p_XWnd_DestroyWindow(state->window);
        const LRESULT result=CallWindowProcW(previous,hwnd,message,w,l);
        // The library hook has unregistered the object; a second call must not
        // reclaim the outer caller's allocation or touch the retired slot.
        p_XWnd_DestroyWindow(state->window);
        return result;
    }
    return CallWindowProcW(previous,hwnd,message,w,l);
}
void reentry() {
    for(const wchar_t* class_name:{L"STATIC",L"XCGUI"}) {
        const int baseline=p_XC_GetHandleCount();
        const HWINDOW window=create(class_name);
        const HWND hwnd=p_XWnd_GetHWND(window);
        Reentry state{window,nullptr};
        require(SetPropW(hwnd,property,&state)!=FALSE,"reentry fixture property");
        state.previous=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hwnd,GWLP_WNDPROC,
            reinterpret_cast<LONG_PTR>(subclass)));
        require(state.previous!=nullptr,"subclass owned window");
        p_XWnd_DestroyWindow(window);
        check(state.destroy==1 && state.ncdestroy==1,"native destruction messages delivered once");
        check(!IsWindow(hwnd) && !p_XC_IsHWINDOW(window) && p_XC_GetHandleCount()==baseline,
              "recursive destroy and NCDESTROY retain single ownership");
        p_XWnd_DestroyWindow(window);
        check(p_XC_GetHandleCount()==baseline,"retired window remains a no-op");
        std::printf("OBS|reentry-%s|destroy=%u|ncdestroy=%u|after=%d\n",
            class_name[0]==L'S'?"STATIC":"XCGUI",state.destroy,state.ncdestroy,
            p_XC_GetHandleCount()-baseline);
    }
}
}

int wmain(int argc,wchar_t** argv) {
    try {
        require(argc==3 && wcscmp(argv[1],L"--dll")==0,"usage: --dll absolute-rebuilt-path");
        require(ImmDisableIME(0)!=FALSE,"disable test-thread IME");
        require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"),"clean isolated process");
        const std::filesystem::path path(argv[2]);
        require(path.is_absolute() && _wcsicmp(path.filename().c_str(),L"XCGUI_rebuilt.dll")==0,"absolute rebuilt DLL path");
        const HMODULE module=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        require(module!=nullptr,"load rebuilt package");
        wchar_t actual[32768]{};
        require(GetModuleFileNameW(module,actual,32768) && std::filesystem::equivalent(path,actual),"exact DLL loaded");
#define BIND(n) p_##n=reinterpret_cast<decltype(&::n)>(GetProcAddress(module,#n)); require(p_##n!=nullptr,#n);
        APIS(BIND)
#undef BIND
        require(p_XInitXCGUI(FALSE)!=FALSE,"init");
        const int baseline=p_XC_GetHandleCount();
        already_destroyed(); live_failure(); reentry();
        check(p_XC_GetHandleCount()==baseline,"all regression objects released");
        std::printf("OBS|cleanup|delta=%d\n",p_XC_GetHandleCount()-baseline);
        p_XExitXCGUI();
        require(test_support::absent(L"XCGUI.dll"),"original stays absent");
        require(FreeLibrary(module)!=FALSE,"actual package unload");
        check(test_support::absent(L"XCGUI_rebuilt.dll"),"rebuilt fully unloaded");
        std::printf("RESULT=%s checks=%u failures=%u no-original=1 unloaded=1\n",failures?"FAIL":"PASS",checks,failures);
        return failures?1:0;
    } catch(const std::exception& error) {
        std::fprintf(stderr,"RESULT=FAIL %s (win32=%lu)\n",error.what(),GetLastError()); return 2;
    }
}
