// Public SDK consumer; original DLL only in a separate absolute-path/SHA-gated process.
#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include <imm.h>
#include <shellapi.h>
#include <emmintrin.h>
#include <climits>
#include <cstdio>
#include <cstring>
#include <map>

#define OPS(X) X(XWnd_Center,1860) X(XWnd_CenterEx,1861) X(XWnd_AdjustInScreen,1856) \
    X(XWnd_GetCursorPos,1896) X(XWnd_CloseWindow,1864) \
    X(XWnd_SetMinimumSize,1950) X(XWnd_EnableLimitWindowSize,1879) \
    X(XWnd_GetCursor,1895) X(XWnd_SetCursor,1942) X(XWnd_SetCursorSys,1943) X(XWnd_EnableDragFiles,1874)
#define SUPPORT(X) X(XInitXCGUI) X(XExitXCGUI) X(XWnd_Create) X(XWnd_CreateEx) X(XWnd_DestroyWindow) \
    X(XWnd_GetHWND) X(XWnd_SetDPI) X(XC_GetHandleCount) X(XC_IsHWINDOW)
#define DECLARE(n) decltype(&::n) p_##n = nullptr;
#define DECLARE_OP(n,o) DECLARE(n)
OPS(DECLARE_OP) SUPPORT(DECLARE)
#undef DECLARE
#undef DECLARE_OP
std::map<std::string,unsigned> calls;
#define CALL(n,...) (++calls[#n],p_##n(__VA_ARGS__))
namespace {
using test_support::require;
namespace fs=std::filesystem;
unsigned checks=0,failures=0;
void check(bool ok,const char* why) { ++checks; if(!ok) { ++failures; std::fprintf(stderr,"FAIL %s\n",why); } }
RECT rect(HWND hwnd) { RECT r{}; require(GetWindowRect(hwnd,&r)!=FALSE,"real window rectangle"); return r; }
void obs_rect(const char* label,int id,HWND hwnd,int result=1) {
    const RECT r=rect(hwnd);
    std::printf("OBS|%s-%d|rect=%ld,%ld,%ld,%ld|ret=%d\n",label,id,r.left,r.top,r.right,r.bottom,result);
}
void drain() {
    MSG msg{}; const auto until=GetTickCount64()+1000;
    while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
        require(GetTickCount64()<until,"bounded queue");
        if(msg.message!=WM_QUIT) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
}
constexpr wchar_t prop[]=L"window-ops-fixture";
struct Window;
LRESULT CALLBACK subclass(HWND,UINT,WPARAM,LPARAM);
struct Window {
    HWINDOW window=nullptr; HWND hwnd=nullptr; WNDPROC previous=nullptr;
    unsigned close=0,destroy=0,ncdestroy=0,reentry=0,drops=0;
    bool veto=false,destroy_on_pos=false,destroy_on_close=false,inside=false,synchronous=false;
    explicit Window(HWND parent=nullptr,bool child=false) {
        window=child ? p_XWnd_CreateEx(0,WS_CHILD,L"XCGUI",11,13,301,203,L"ops-child",parent,0) :
            p_XWnd_Create(81,97,301,203,L"W03 live window operations",parent,0);
        require(window!=nullptr,"create window"); hwnd=p_XWnd_GetHWND(window);
        require(IsWindow(hwnd)!=FALSE,"native window");
        require(SetPropW(hwnd,prop,this)!=FALSE,"fixture property");
        previous=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hwnd,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(subclass)));
        require(previous!=nullptr,"fixture subclass");
    }
    ~Window() {
        if(IsWindow(hwnd)) { SetWindowLongPtrW(hwnd,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(previous)); RemovePropW(hwnd,prop); }
        if(p_XC_IsHWINDOW(window)) p_XWnd_DestroyWindow(window);
    }
};
LRESULT CALLBACK subclass(HWND hwnd,UINT message,WPARAM w,LPARAM l) {
    auto* s=static_cast<Window*>(GetPropW(hwnd,prop));
    const auto previous=s->previous;
    if(message==WM_CLOSE) {
        ++s->close; s->synchronous=s->inside;
        if(s->veto) return 0;
        if(s->destroy_on_close) { s->destroy_on_close=false; ++s->reentry; p_XWnd_DestroyWindow(s->window); return 0; }
    }
    if(message==WM_DESTROY) ++s->destroy;
    if(message==WM_NCDESTROY) ++s->ncdestroy;
    if(message==WM_WINDOWPOSCHANGED && s->destroy_on_pos) {
        s->destroy_on_pos=false; ++s->reentry; p_XWnd_DestroyWindow(s->window); return 0;
    }
    if(message==WM_DROPFILES) {
        auto drop=reinterpret_cast<HDROP>(w); wchar_t path[128]{};
        if(DragQueryFileW(drop,0,path,128) && wcscmp(path,L"C:\\W03-acceptance.txt")==0) ++s->drops;
        DragFinish(drop); return 0;
    }
    return CallWindowProcW(previous,hwnd,message,w,l);
}
void geometry() {
    RECT work{}; require(SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0)!=FALSE,"workarea");
    std::printf("ENV|work=%ld,%ld,%ld,%ld\n",work.left,work.top,work.right,work.bottom);
    for(int dpi : {96,120,144,0,-96,INT_MAX}) {
        Window w; p_XWnd_SetDPI(w.window,dpi); ShowWindow(w.hwnd,SW_SHOWNOACTIVATE);
        CALL(XWnd_Center,w.window); obs_rect("center",dpi,w.hwnd);
        RECT r=rect(w.hwnd); check(r.left==(work.right-work.left)/2-301/2 && r.top==(work.bottom-work.top)/2-203/2 && r.right-r.left==301,"center physical client size");
        CALL(XWnd_CenterEx,w.window,303,205); obs_rect("center-ex",dpi,w.hwnd);
        r=rect(w.hwnd); check(r.right-r.left==303 && r.bottom-r.top==205,"centerEx ignores manual DPI");
        SetWindowPos(w.hwnd,nullptr,51,63,157,109,SWP_NOZORDER|SWP_NOACTIVATE);
        CALL(XWnd_Center,w.window); obs_rect("native-then-center",dpi,w.hwnd);
    }
    Window parent; SetWindowPos(parent.hwnd,nullptr,163,179,601,401,SWP_NOZORDER|SWP_NOACTIVATE);
    for(bool child:{false,true}) {
        Window w(parent.hwnd,child); ShowWindow(w.hwnd,SW_SHOWNOACTIVATE);
        CALL(XWnd_Center,w.window); obs_rect("parent-center",child,w.hwnd);
        CALL(XWnd_CenterEx,w.window,201,101); obs_rect("parent-center-ex",child,w.hwnd);
    }
    for(int size:{0,-7,INT_MAX,INT_MIN}) {
        Window w; CALL(XWnd_CenterEx,w.window,size,size); obs_rect("center-extreme",size,w.hwnd);
    }
}
void adjust() {
    Window w; MONITORINFO mi{sizeof(mi)};
    ShowWindow(w.hwnd,SW_SHOWNOACTIVATE);
    require(GetMonitorInfoW(MonitorFromWindow(w.hwnd,MONITOR_DEFAULTTONULL),&mi)!=FALSE,"monitor");
    std::printf("ENV|monitor=%ld,%ld,%ld,%ld|work=%ld,%ld,%ld,%ld\n",mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right,mi.rcMonitor.bottom,mi.rcWork.left,mi.rcWork.top,mi.rcWork.right,mi.rcWork.bottom);
    for(int dpi:{96,120,144}) {
        p_XWnd_SetDPI(w.window,dpi);
        int id=0;
        for(int border:{0,17,-9,INT_MAX,INT_MIN}) for(BOOL cover:{FALSE,TRUE}) {
            SetWindowPos(w.hwnd,nullptr,mi.rcWork.right-100,mi.rcWork.bottom-80,301,203,SWP_NOZORDER|SWP_NOACTIVATE);
            const BOOL result=CALL(XWnd_AdjustInScreen,w.window,border,cover);
            obs_rect("adjust",dpi*100+id++,w.hwnd,result);
        }
        SetWindowPos(w.hwnd,nullptr,mi.rcWork.left+30,mi.rcWork.top+40,301,203,SWP_NOZORDER|SWP_NOACTIVATE);
        check(CALL(XWnd_AdjustInScreen,w.window,17,FALSE)==FALSE,"adjust interior no movement");
        SetWindowPos(w.hwnd,nullptr,-30000,-30000,301,203,SWP_NOZORDER|SWP_NOACTIVATE);
        const BOOL result=CALL(XWnd_AdjustInScreen,w.window,17,FALSE);
        obs_rect("adjust-cached-monitor",dpi,w.hwnd,result);
    }
}
void minmax() {
    Window w;
    for(int dpi:{96,120,144,0,-96,INT_MAX,INT_MIN}) {
        p_XWnd_SetDPI(w.window,dpi); int id=0;
        for(const POINT minimum:{POINT{123,77},POINT{0,-1},POINT{INT_MAX,INT_MIN}}) {
            CALL(XWnd_SetMinimumSize,w.window,minimum.x,minimum.y);
            MINMAXINFO m{}; m.ptMinTrackSize={17,19}; m.ptReserved={31,37};
            SendMessageW(w.hwnd,WM_GETMINMAXINFO,0,reinterpret_cast<LPARAM>(&m));
            check(m.ptReserved.x==31 && m.ptReserved.y==37,"minmax reserved untouched");
            check(minimum.x>0 || m.ptMinTrackSize.x==17,"nonpositive minimum does not write width");
            check(minimum.y>0 || m.ptMinTrackSize.y==19,"nonpositive minimum does not write height");
            std::printf("OBS|minmax-%d-%d|min=%ld,%ld|max=%ld,%ld|pos=%ld,%ld|track=%ld,%ld\n",dpi,id++,m.ptMinTrackSize.x,m.ptMinTrackSize.y,m.ptMaxSize.x,m.ptMaxSize.y,m.ptMaxPosition.x,m.ptMaxPosition.y,m.ptMaxTrackSize.x,m.ptMaxTrackSize.y);
        }
    }
    p_XWnd_SetDPI(w.window,120); CALL(XWnd_SetMinimumSize,w.window,123,77);
    for(BOOL enabled:{FALSE,2,-1,TRUE}) {
        CALL(XWnd_EnableLimitWindowSize,w.window,enabled);
        MINMAXINFO m{}; m.ptMinTrackSize={17,19};
        SendMessageW(w.hwnd,WM_GETMINMAXINFO,0,reinterpret_cast<LPARAM>(&m));
        std::printf("OBS|limit-%d|min=%ld,%ld|max=%ld,%ld\n",enabled,m.ptMinTrackSize.x,m.ptMinTrackSize.y,m.ptMaxSize.x,m.ptMaxSize.y);
    }
    ShowWindow(w.hwnd,SW_SHOW); ShowWindow(w.hwnd,SW_MAXIMIZE);
    obs_rect("limited-max",0,w.hwnd);
    ShowWindow(w.hwnd,SW_RESTORE);
}
void cursor() {
    Window w,other; const auto arrow=LoadCursorW(nullptr,IDC_ARROW), cross=LoadCursorW(nullptr,IDC_CROSS);
    check(CALL(XWnd_GetCursor,w.window)==arrow,"default stored arrow cursor");
    const auto old=SetCursor(arrow);
    auto owned=CopyCursor(cross); require(owned!=nullptr,"caller-owned cursor");
    CALL(XWnd_SetCursor,w.window,owned);
    check(CALL(XWnd_GetCursor,w.window)==owned && GetCursor()==arrow,"set cursor is delayed until WM_SETCURSOR");
    check(CALL(XWnd_GetCursor,other.window)==arrow,"window-specific cursor");
    auto ret=SendMessageW(w.hwnd,WM_SETCURSOR,reinterpret_cast<WPARAM>(w.hwnd),MAKELPARAM(HTCLIENT,WM_MOUSEMOVE));
    std::printf("OBS|setcursor-message|ret=%lld|applied=%d\n",static_cast<long long>(ret),GetCursor()==owned);
    check(GetCursor()==owned,"WM_SETCURSOR consumes stored cursor");
    check(CALL(XWnd_SetCursorSys,w.window,cross)==owned && GetCursor()==cross,"SetCursorSys immediate with previous handle");
    check(CALL(XWnd_GetCursor,w.window)==owned,"SetCursorSys leaves stored cursor");
    CALL(XWnd_SetCursor,w.window,nullptr);
    SendMessageW(w.hwnd,WM_SETCURSOR,reinterpret_cast<WPARAM>(w.hwnd),MAKELPARAM(HTCLIENT,WM_MOUSEMOVE));
    check(GetCursor()==nullptr && CALL(XWnd_GetCursor,w.window)==nullptr,"null hides cursor");
    CALL(XWnd_SetCursor,w.window,owned); p_XWnd_DestroyWindow(w.window);
    ICONINFO ii{}; const BOOL valid=GetIconInfo(owned,&ii);
    check(valid!=FALSE,"library borrows caller cursor through destruction");
    if(ii.hbmMask) DeleteObject(ii.hbmMask); if(ii.hbmColor) DeleteObject(ii.hbmColor);
    SetCursor(old); DestroyCursor(owned);
    std::printf("OBS|cursor-ownership|valid=%d\n",!!valid);
    POINT saved{}; require(GetCursorPos(&saved)!=FALSE,"desktop cursor");
    struct Restore { POINT p; ~Restore(){SetCursorPos(p.x,p.y);} } restore{saved};
    require(SetCursorPos(427,311)!=FALSE,"position cursor on actual desktop");
    for(int dpi:{96,120,144,0,-96,INT_MAX,INT_MIN}) {
        p_XWnd_SetDPI(other.window,dpi);
        struct Guard { int left; POINT point; int right; } g{0x1234,{0,0},0x5678};
        const BOOL ok=CALL(XWnd_GetCursorPos,other.window,&g.point);
        check(g.left==0x1234 && g.right==0x5678,"cursor output bounds");
        std::printf("OBS|cursor-pos-%d|ret=%d|point=%ld,%ld\n",dpi,ok,g.point.x,g.point.y);
    }
}
void drop() {
    struct DropFiles { DWORD pFiles; POINT pt; BOOL fNC; BOOL fWide; };
    static_assert(sizeof(DropFiles)==20,"native DROPFILES layout");
    Window w;
    for(BOOL enable:{TRUE,FALSE,2,-1,FALSE}) {
        CALL(XWnd_EnableDragFiles,w.window,enable);
        check(!!(GetWindowLongW(w.hwnd,GWL_EXSTYLE)&WS_EX_ACCEPTFILES)==!!enable,"DragAcceptFiles changes HWND style");
    }
    CHANGEFILTERSTRUCT filter{sizeof(filter)};
    const BOOL allowed=ChangeWindowMessageFilterEx(w.hwnd,WM_DROPFILES,MSGFLT_ALLOW,&filter);
    check(allowed!=FALSE,"WM_DROPFILES filter callable after disable");
    std::printf("OBS|drop-filter|ret=%d|status=%lu\n",allowed,filter.ExtStatus);
    CALL(XWnd_EnableDragFiles,w.window,TRUE);
    constexpr wchar_t files[]=L"C:\\W03-acceptance.txt\0";
    const auto mem=GlobalAlloc(GHND,sizeof(DropFiles)+sizeof(files)); require(mem!=nullptr,"real HDROP storage");
    auto* data=static_cast<DropFiles*>(GlobalLock(mem)); require(data!=nullptr,"HDROP lock");
    data->pFiles=sizeof(DropFiles); data->fWide=TRUE;
    std::memcpy(reinterpret_cast<BYTE*>(data)+sizeof(DropFiles),files,sizeof(files)); GlobalUnlock(mem);
    SendMessageW(w.hwnd,WM_DROPFILES,reinterpret_cast<WPARAM>(mem),0);
    check(w.drops==1,"real WM_DROPFILES receiver reads path");
    std::printf("OBS|drop|received=%u\n",w.drops);
}
void closing() {
    for(int mode=0;mode<4;++mode) {
        Window w; ShowWindow(w.hwnd,SW_SHOWNOACTIVATE);
        w.veto=(mode==0); w.destroy_on_close=(mode==1); w.inside=true;
        if(mode==2) DestroyWindow(w.hwnd); else CALL(XWnd_CloseWindow,w.window);
        w.inside=false;
        check(mode==2 || w.synchronous,"close message is synchronous");
        check(!!IsWindow(w.hwnd)==w.veto,"close veto/native destruction");
        check(!!p_XC_IsHWINDOW(w.window)==w.veto,"object lifetime follows native destruction");
        std::printf("OBS|close-%d|close=%u|destroy=%u|nc=%u|live=%d|handle=%d|sync=%d\n",mode,w.close,w.destroy,w.ncdestroy,!!IsWindow(w.hwnd),!!p_XC_IsHWINDOW(w.window),w.synchronous);
    }
    Window w; w.destroy_on_pos=true;
    CALL(XWnd_CenterEx,w.window,333,222);
    check(w.reentry==1 && !IsWindow(w.hwnd) && !p_XC_IsHWINDOW(w.window),"reentrant CenterEx destruction completes");
    std::printf("OBS|destroy-position|callbacks=%u|live=%d|handle=%d\n",w.reentry,!!IsWindow(w.hwnd),!!p_XC_IsHWINDOW(w.window));
    Window parent;
    Window child(parent.hwnd,true),owned(parent.hwnd,false);
    CALL(XWnd_CloseWindow,parent.window);
    const bool gone=!IsWindow(parent.hwnd) && !IsWindow(child.hwnd) && !IsWindow(owned.hwnd);
    const bool released=!p_XC_IsHWINDOW(parent.window) && !p_XC_IsHWINDOW(child.window) && !p_XC_IsHWINDOW(owned.window);
    check(gone && released,"closing parent releases child and owned-window objects");
    std::printf("OBS|close-parent|gone=%d|released=%d\n",gone,released);
}
void invalid_handles() {
    const HWINDOW stale=p_XWnd_Create(0,0,100,100,L"stale",nullptr,0);
    require(stale!=nullptr,"safety fixture"); p_XWnd_DestroyWindow(stale);
    const auto cursor=GetCursor();
    for(HWINDOW invalid:{static_cast<HWINDOW>(nullptr),reinterpret_cast<HWINDOW>(std::uintptr_t{0x7ffffffe}),stale}) {
        p_XWnd_Center(invalid); p_XWnd_CenterEx(invalid,INT_MAX,INT_MIN);
        check(!p_XWnd_AdjustInScreen(invalid,0,FALSE),"invalid adjust returns FALSE");
        POINT point{123,456};
        check(!p_XWnd_GetCursorPos(invalid,&point) && point.x==123 && point.y==456,"invalid cursor position preserves buffer");
        p_XWnd_CloseWindow(invalid); p_XWnd_SetMinimumSize(invalid,INT_MAX,INT_MIN);
        p_XWnd_EnableLimitWindowSize(invalid,TRUE); p_XWnd_SetCursor(invalid,nullptr);
        check(!p_XWnd_GetCursor(invalid) && !p_XWnd_SetCursorSys(invalid,nullptr) && GetCursor()==cursor,"invalid cursor handles preserve system state");
        p_XWnd_EnableDragFiles(invalid,TRUE);
    }
    std::puts("SAFETY|invalid=null,forged,stale|noop=1|buffers=1|cursor=1");
}
}
int wmain(int argc,wchar_t** argv) {
    try {
        require(argc==3,"usage: --red/--original/--rebuilt absolute-dll-path");
        const bool original=wcscmp(argv[1],L"--original")==0, red=wcscmp(argv[1],L"--red")==0;
        require(original || red || wcscmp(argv[1],L"--rebuilt")==0,"known mode");
        require(ImmDisableIME(0)!=FALSE,"isolate test-thread IME");
        require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"),"clean dynamic process");
        const fs::path path(argv[2]); require(path.is_absolute(),"absolute DLL path");
        HANDLE pin=INVALID_HANDLE_VALUE;
        if(original) {
            pin=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            require(pin!=INVALID_HANDLE_VALUE,"pin original");
            const auto hash=test_support::digest_file(path);
            require(hash=="fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d","original SHA gate");
            std::printf("ORIGINAL_LOAD|sha256=%s|path=%s\n",hash.c_str(),path.u8string().c_str());
        } else require(_wcsicmp(path.filename().c_str(),L"XCGUI_rebuilt.dll")==0,"rebuilt filename");
        const auto module=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        require(module!=nullptr,"load DLL"); wchar_t loaded[32768]{};
        require(GetModuleFileNameW(module,loaded,32768) && fs::equivalent(path,loaded),"exact loaded file");
        if(red) {
            unsigned missing=0;
#define MISSING(n,o) if(!GetProcAddress(module,#n)){++missing;std::printf("MISSING|%s\n",#n);}
            OPS(MISSING) MISSING(XWnd_EnableMaxWindow,1880) MISSING(XWnd_SetWindowPos,1965)
#undef MISSING
            FreeLibrary(module); std::printf("RED|missing=%u|expected=13\n",missing); return missing==13?1:2;
        }
#define BIND(n) p_##n=reinterpret_cast<decltype(&::n)>(GetProcAddress(module,#n)); require(p_##n!=nullptr,#n);
#define BIND_OP(n,o) BIND(n) check(GetProcAddress(module,MAKEINTRESOURCEA(o))==GetProcAddress(module,#n),"name/original ordinal identity"); p_##n=reinterpret_cast<decltype(&::n)>(GetProcAddress(module,MAKEINTRESOURCEA(o))); require(p_##n!=nullptr,"ordinal target"); std::printf("ORDINAL|%s|%d\n",#n,o);
        OPS(BIND_OP) SUPPORT(BIND)
#undef BIND
#undef BIND_OP
        require(p_XInitXCGUI(FALSE)!=FALSE,"initialize");
        const auto baseline=p_XC_GetHandleCount();
        geometry(); adjust(); minmax(); cursor(); drop(); closing(); drain();
        if(!original) invalid_handles();
        check(p_XC_GetHandleCount()==baseline,"all library handles reclaimed");
        std::printf("OBS|cleanup|balanced=%d\n",p_XC_GetHandleCount()==baseline);
        p_XExitXCGUI();
#define COUNT(n,o) std::printf("CALL|%s|%u\n",#n,calls[#n]);check(calls[#n]>0,"API exercised");
        OPS(COUNT)
#undef COUNT
        require(test_support::absent(original?L"XCGUI_rebuilt.dll":L"XCGUI.dll"),"no cross-DLL dependency");
        require(FreeLibrary(module)!=FALSE,"actual unload"); if(pin!=INVALID_HANDLE_VALUE) CloseHandle(pin);
        check(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"),"both DLLs absent after unload");
        std::printf("RESULT=%s checks=%u failures=%u\n",failures?"FAIL":"PASS",checks,failures); return failures?1:0;
    } catch(const std::exception& e) { std::fprintf(stderr,"RESULT=FAIL %s (win32=%lu)\n",e.what(),GetLastError()); return 2; }
}
