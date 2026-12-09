// Shared public-header/LIB consumer and isolated, identity-gated original probe.
#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <type_traits>
#include <imm.h>
#pragma comment(lib, "imm32.lib")

static_assert(std::is_same_v<decltype(&XWnd_MaxWindow), void (WINAPI*)(HWINDOW, BOOL)>);
static_assert(std::is_same_v<decltype(&XWnd_IsMaxWindow), BOOL (WINAPI*)(HWINDOW)>);
static_assert(std::is_same_v<decltype(&XWnd_SetTop), void (WINAPI*)(HWINDOW, BOOL)>);
#define STATE_APIS(X) X(XWnd_MaxWindow) X(XWnd_IsMaxWindow) X(XWnd_SetTop)
#define SUPPORT(X) X(XInitXCGUI) X(XExitXCGUI) X(XWnd_Create) X(XWnd_CreateEx) X(XWnd_DestroyWindow) X(XWnd_GetHWND) X(XWnd_SetDPI) X(XC_GetHandleCount)
#define DECLARE(n) decltype(&::n) p_##n = nullptr;
STATE_APIS(DECLARE)
SUPPORT(DECLARE)
#undef DECLARE
unsigned calls_XWnd_MaxWindow = 0, calls_XWnd_IsMaxWindow = 0, calls_XWnd_SetTop = 0;
#define CALL(n, ...) (++calls_##n, p_##n(__VA_ARGS__))

namespace {
using test_support::require;
namespace fs = std::filesystem;
unsigned checks = 0, failures = 0;
void check(bool value, const char* reason) {
    ++checks;
    if (!value) { ++failures; std::fprintf(stderr, "FAIL %s\n", reason); }
}
constexpr wchar_t property[] = L"xcgui.state.test.fixture";
LRESULT CALLBACK subclass(HWND, UINT, WPARAM, LPARAM);
struct SizeRecord { WPARAM kind; int width, height; DWORD thread; };
struct Window {
    HWINDOW window = p_XWnd_Create(80, 80, 320, 200, L"state-contract", nullptr, 0);
    HWND hwnd = window ? p_XWnd_GetHWND(window) : nullptr;
    WNDPROC previous = nullptr;
    DWORD owner = GetCurrentThreadId();
    LONG initial_style = 0, initial_exstyle = 0;
    bool live = true;
    enum Action { none, restore, destroy_size, destroy_position } action = none;
    unsigned callbacks = 0;
    std::vector<SizeRecord> sizes;
    Window() {
        require(window && IsWindow(hwnd), "real style0 window");
        initial_style = GetWindowLongW(hwnd, GWL_STYLE);
        initial_exstyle = GetWindowLongW(hwnd, GWL_EXSTYLE);
        require(SetPropW(hwnd, property, this) != FALSE, "attach test context");
        previous = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hwnd, GWLP_WNDPROC,
            reinterpret_cast<LONG_PTR>(&subclass)));
        require(previous != nullptr, "subclass test-owned window");
    }
    ~Window() {
        if (live && IsWindow(hwnd)) {
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previous));
            RemovePropW(hwnd, property);
        }
        if (live) p_XWnd_DestroyWindow(window);
    }
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
};

LRESULT CALLBACK subclass(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    auto* state = static_cast<Window*>(GetPropW(hwnd, property));
    const WNDPROC previous = state->previous;
    if (message == WM_SIZE) {
        state->sizes.push_back({w, LOWORD(l), HIWORD(l), GetCurrentThreadId()});
        if (state->action == Window::restore && w == SIZE_MAXIMIZED) {
            state->action = Window::none;
            ++state->callbacks;
            CALL(XWnd_MaxWindow, state->window, FALSE);
        } else if (state->action == Window::destroy_size && w == SIZE_MAXIMIZED) {
            state->action = Window::none;
            ++state->callbacks;
            state->live = false;
            p_XWnd_DestroyWindow(state->window);
            return 0;
        }
    }
    if (message == WM_WINDOWPOSCHANGED && state->action == Window::destroy_position) {
        state->action = Window::none;
        ++state->callbacks;
        state->live = false;
        p_XWnd_DestroyWindow(state->window);
        return 0;
    }
    return CallWindowProcW(previous, hwnd, message, w, l);
}

void drain() {
    const auto deadline = GetTickCount64() + 1000;
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        require(GetTickCount64() < deadline, "message storm exceeds 1000ms");
        if (msg.message == WM_QUIT) continue;
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
}
void settle() {
    const auto until=GetTickCount64()+750;
    while(GetTickCount64()<until) { drain(); MsgWaitForMultipleObjectsEx(0,nullptr,10,QS_ALLINPUT,MWMO_INPUTAVAILABLE); }
    drain();
}
RECT outer(HWND hwnd) { RECT r{}; require(GetWindowRect(hwnd, &r) != FALSE, "window rect"); return r; }
RECT client(HWND hwnd) { RECT r{}; require(GetClientRect(hwnd, &r) != FALSE, "client rect"); return r; }
bool same(const RECT& a, const RECT& b) { return EqualRect(&a, &b) != FALSE; }
MONITORINFO monitor(HWND hwnd) {
    MONITORINFO mi{sizeof(mi)};
    require(GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi) != FALSE, "real monitor/work area");
    return mi;
}
void snapshot(Window& w, const char* label, int dpi, bool zoom, bool visible, const RECT& wanted) {
    drain();
    const BOOL raw = CALL(XWnd_IsMaxWindow, w.window), native = IsZoomed(w.hwnd);
    const RECT r = outer(w.hwnd), c = client(w.hwnd);
    WINDOWPLACEMENT p{sizeof(p)};
    require(GetWindowPlacement(w.hwnd, &p) != FALSE, "placement");
    const LONG style = GetWindowLongW(w.hwnd, GWL_STYLE);
    const LONG expected_delta = (visible ? WS_VISIBLE : 0) | (zoom ? WS_MAXIMIZE : 0);
    check(raw == native && !!raw == zoom, "raw IsMaxWindow equals native and literal state");
    check(!!IsWindowVisible(w.hwnd) == visible, "literal visibility");
    check(same(r, wanted) && c.left == 0 && c.top == 0 && c.right == wanted.right-wanted.left && c.bottom == wanted.bottom-wanted.top,
          "strict original workarea/normal outer AND client geometry");
    check(p.showCmd == static_cast<UINT>(zoom ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL), "placement state literal");
    const RECT normal{80,80,400,280};
    check(same(p.rcNormalPosition, normal), "normal placement preserved across max/restore");
    check((style ^ w.initial_style) == expected_delta, "full native style transition from creation baseline");
    std::printf("OBS|state-%d-%s|zoom=%d|visible=%d|outer=%ld,%ld,%ld,%ld|client=%ld,%ld|placement=%u|normal=%ld,%ld,%ld,%ld|style-delta=%08lx\n",
        dpi, label, raw, !!IsWindowVisible(w.hwnd), r.left, r.top, r.right, r.bottom, c.right, c.bottom,
        p.showCmd,p.rcNormalPosition.left,p.rcNormalPosition.top,p.rcNormalPosition.right,p.rcNormalPosition.bottom,style^w.initial_style);
}
void maximum_cases() {
    const RECT normal{80,80,400,280};
    for (const int dpi : {96,120,144}) {
        Window w, other;
        p_XWnd_SetDPI(w.window, dpi);
        const auto mi = monitor(w.hwnd);
        std::printf("ENV|dpi=%d|monitor=%ld,%ld,%ld,%ld|work=%ld,%ld,%ld,%ld|initial-style=%08lx|initial-ex=%08lx\n",dpi,
            mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right,mi.rcMonitor.bottom,
            mi.rcWork.left,mi.rcWork.top,mi.rcWork.right,mi.rcWork.bottom,w.initial_style,w.initial_exstyle);
        snapshot(w,"hidden",dpi,false,false,normal);
        MINMAXINFO m{};
        SendMessageW(w.hwnd, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&m));
        const LONG minimum = dpi == 96 ? 100 : dpi == 120 ? 125 : 150;
        check(m.ptMinTrackSize.x == minimum && m.ptMinTrackSize.y == minimum, "original default100 scales by manual DPI");
        check(m.ptMaxSize.x == mi.rcWork.right-mi.rcWork.left && m.ptMaxSize.y == mi.rcWork.bottom-mi.rcWork.top &&
              m.ptMaxPosition.x == mi.rcWork.left-mi.rcMonitor.left && m.ptMaxPosition.y == mi.rcWork.top-mi.rcMonitor.top &&
              m.ptMaxTrackSize.x == m.ptMaxSize.x && m.ptMaxTrackSize.y == m.ptMaxSize.y, "original minmax workarea contract");
        std::printf("OBS|minmax-%d|min=%ld,%ld|max=%ld,%ld|pos=%ld,%ld|track=%ld,%ld\n",dpi,m.ptMinTrackSize.x,m.ptMinTrackSize.y,
            m.ptMaxSize.x,m.ptMaxSize.y,m.ptMaxPosition.x,m.ptMaxPosition.y,m.ptMaxTrackSize.x,m.ptMaxTrackSize.y);
        int index = 0;
        for (const BOOL value : {TRUE,TRUE,2,-1,FALSE,FALSE}) {
            CALL(XWnd_MaxWindow, w.window, value);
            char label[32]{}; sprintf_s(label,"api%d",index++);
            snapshot(w,label,dpi,value!=0,true,value ? mi.rcWork : normal);
            check(!IsZoomed(other.hwnd) && !IsWindowVisible(other.hwnd) && same(outer(other.hwnd),normal), "other window remains independent");
        }
        ShowWindow(w.hwnd, SW_MAXIMIZE);
        snapshot(w,"native-max",dpi,true,true,mi.rcWork);
        ShowWindow(w.hwnd, SW_MINIMIZE);
        const BOOL minimized = CALL(XWnd_IsMaxWindow,w.window);
        check(minimized == IsZoomed(w.hwnd) && IsIconic(w.hwnd), "query follows native minimize");
        std::printf("OBS|minimized-%d|zoom=%d|iconic=%d\n",dpi,minimized,!!IsIconic(w.hwnd));
        ShowWindow(w.hwnd, SW_RESTORE);
        snapshot(w,"native-restore",dpi,true,true,mi.rcWork);
        ShowWindow(w.hwnd, SW_RESTORE);
        snapshot(w,"native-normal",dpi,false,true,normal);
        check(std::any_of(w.sizes.begin(),w.sizes.end(),[](const auto& r){return r.kind==SIZE_MAXIMIZED;}) &&
              std::any_of(w.sizes.begin(),w.sizes.end(),[](const auto& r){return r.kind==SIZE_RESTORED;}), "actual max and restore WM_SIZE delivered");
        for (const auto& r : w.sizes) check(r.thread == w.owner, "WM_SIZE owner thread");
        std::printf("OBS|sizes-%d|sequence=",dpi);
        for (std::size_t i=0;i<w.sizes.size();++i) std::printf("%s%llu:%d,%d",i?";":"",w.sizes[i].kind,w.sizes[i].width,w.sizes[i].height);
        std::printf("|owner=1\n");
    }
}

void minmax_numeric_cases() {
    Window w;
    const struct { int dpi; LONG minimum; } cases[]{
        {96,100},{120,125},{144,150},{0,0},{-96,-100},{0x40000000,0},{2147483647,-1}};
    for(const auto& c:cases) {
        p_XWnd_SetDPI(w.window,c.dpi);
        MINMAXINFO info{};
        SendMessageW(w.hwnd,WM_GETMINMAXINFO,0,reinterpret_cast<LPARAM>(&info));
        check(info.ptMinTrackSize.x==c.minimum && info.ptMinTrackSize.y==c.minimum,"minTrack signed32 multiplication wraps before double divide and truncation");
        std::printf("OBS|numeric-%d|min=%ld,%ld\n",c.dpi,info.ptMinTrackSize.x,info.ptMinTrackSize.y);
    }
}

#ifndef XCGUI_ORIGINAL_ORACLE
void create_ex_boundary() {
    // Preserve caller-selected native non-client area: the new borderless
    // NCCALCSIZE path belongs to ordinary Create, not CreateEx/custom HWNDs.
    const DWORD style=WS_OVERLAPPEDWINDOW, ex=WS_EX_CLIENTEDGE;
    const HWINDOW w=p_XWnd_CreateEx(ex,style,L"XCGUI",80,80,320,200,L"create-ex-boundary",nullptr,0);
    const HWND h=p_XWnd_GetHWND(w);
    const HWND native=CreateWindowExW(ex,L"STATIC",L"native-boundary",style,80,80,320,200,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    require(h && native,"real CreateEx and native comparison windows");
    check(same(client(h),client(native)) && same(outer(h),outer(native)),"CreateEx native client and outer rect preserved");
    RECT a{80,80,400,280},b=a;
    SendMessageW(h,WM_NCCALCSIZE,FALSE,reinterpret_cast<LPARAM>(&a));
    SendMessageW(native,WM_NCCALCSIZE,FALSE,reinterpret_cast<LPARAM>(&b));
    check(same(a,b),"CreateEx keeps DefWindowProc NCCALCSIZE");
    p_XWnd_DestroyWindow(w);DestroyWindow(native);
    std::printf("BOUNDARY|CreateEx|native-client=1|nccalc=1\n");
}
#endif

bool above(HWND first, HWND second) {
    const auto deadline = GetTickCount64()+1000;
    for (HWND h=GetTopWindow(nullptr);h;h=GetWindow(h,GW_HWNDNEXT)) {
        require(GetTickCount64()<deadline,"bounded z-order walk");
        if(h==first) return true;
        if(h==second) return false;
    }
    require(false,"both owned windows present in z-order"); return false;
}
void top_cases() {
    Window w, sibling;
    ShowWindow(sibling.hwnd,SW_SHOW);
    SetActiveWindow(sibling.hwnd); SetFocus(sibling.hwnd);
    require(GetActiveWindow()==sibling.hwnd && GetFocus()==sibling.hwnd,"owned sibling starts active/focused");
    for (int visible : {0,1}) {
        if (visible) ShowWindow(w.hwnd, SW_SHOWNOACTIVATE);
        const RECT r=outer(w.hwnd), c=client(w.hwnd);
        const LONG before_style=GetWindowLongW(w.hwnd,GWL_STYLE), before_ex=GetWindowLongW(w.hwnd,GWL_EXSTYLE);
        int index=0;
        for (const BOOL value : {TRUE,TRUE,FALSE,FALSE,2,-1,FALSE}) {
            const HWND foreground=GetForegroundWindow();
            CALL(XWnd_SetTop,w.window,value); drain();
            const LONG ex=GetWindowLongW(w.hwnd,GWL_EXSTYLE);
            const bool top=(ex&WS_EX_TOPMOST)!=0;
            check(top==(value!=0),"SetTop nonzero semantics");
            check(same(r,outer(w.hwnd)) && same(c,client(w.hwnd)),"SetTop preserves outer/client position and size");
            check(!!IsWindowVisible(w.hwnd)==visible && GetWindowLongW(w.hwnd,GWL_STYLE)==before_style &&
                  (ex&~WS_EX_TOPMOST)==(before_ex&~WS_EX_TOPMOST),"SetTop preserves visibility and all unrelated style bits");
            check(GetActiveWindow()==sibling.hwnd && GetFocus()==sibling.hwnd && GetForegroundWindow()==foreground,"NOACTIVATE preserves active/focus/foreground");
            check(!(GetWindowLongW(sibling.hwnd,GWL_EXSTYLE)&WS_EX_TOPMOST),"sibling never becomes topmost");
            if(top) check(above(w.hwnd,sibling.hwnd),"topmost is above owned non-topmost sibling");
            std::printf("OBS|top-%d-%d|value=%d|top=%d|geometry=1|visible=%d|active=1|focus=1|foreground=1|sibling=0\n",visible,index++,value,top,visible);
        }
    }
    CALL(XWnd_SetTop,w.window,TRUE);
    CALL(XWnd_MaxWindow,w.window,TRUE);
    check(IsZoomed(w.hwnd) && (GetWindowLongW(w.hwnd,GWL_EXSTYLE)&WS_EX_TOPMOST),"maximize preserves topmost");
    CALL(XWnd_SetTop,w.window,FALSE);
    check(IsZoomed(w.hwnd) && !(GetWindowLongW(w.hwnd,GWL_EXSTYLE)&WS_EX_TOPMOST),"un-top preserves maximum");
    CALL(XWnd_MaxWindow,w.window,FALSE);
    check(!IsZoomed(w.hwnd) && !(GetWindowLongW(w.hwnd,GWL_EXSTYLE)&WS_EX_TOPMOST),"restore preserves non-top");
    std::printf("OBS|combination|max-top=1|un-top-max=1|restore-normal=1\n");
}
void callbacks_and_ordinals(HMODULE module) {
    { Window w; w.action=Window::restore; CALL(XWnd_MaxWindow,w.window,TRUE);
      check(w.callbacks==1 && !IsZoomed(w.hwnd),"synchronous WM_SIZE reentry restore");
      std::printf("OBS|reenter|callbacks=%u|zoom=%d\n",w.callbacks,!!IsZoomed(w.hwnd)); }
    HWINDOW stale=nullptr;
    { Window w; w.action=Window::destroy_size; CALL(XWnd_MaxWindow,w.window,TRUE);
      check(w.callbacks==1 && !w.live && !IsWindow(w.hwnd),"synchronous max callback destroys window");
      std::printf("OBS|destroy-max|callbacks=%u|live=%d\n",w.callbacks,!!IsWindow(w.hwnd)); }
    { Window w; ShowWindow(w.hwnd,SW_SHOW); w.action=Window::destroy_position; CALL(XWnd_SetTop,w.window,TRUE);
      check(w.callbacks==1 && !w.live && !IsWindow(w.hwnd),"synchronous top callback destroys window");
      stale=w.window;
      std::printf("OBS|destroy-top|callbacks=%u|live=%d\n",w.callbacks,!!IsWindow(w.hwnd)); }
#ifndef XCGUI_ORIGINAL_ORACLE
    for(HWINDOW invalid : {static_cast<HWINDOW>(nullptr),reinterpret_cast<HWINDOW>(std::uintptr_t{0x7ffffffe}),stale}) {
        p_XWnd_MaxWindow(invalid,TRUE); p_XWnd_SetTop(invalid,TRUE);
        check(p_XWnd_IsMaxWindow(invalid)==FALSE,"invalid handles safely return FALSE/no-op");
    }
    std::printf("SAFETY|invalid=null,forged,stale|max=noop|top=noop|query=0\n");
#else
    (void)stale;
#endif
    Window w;
    const struct {const char* name; WORD ordinal;} entries[]{
        {"XWnd_MaxWindow",1926},{"XWnd_IsMaxWindow",1923},{"XWnd_SetTop",1961}};
    for(const auto& e:entries) {
        const FARPROC p=GetProcAddress(module,MAKEINTRESOURCEA(e.ordinal));
        check(p && p==GetProcAddress(module,e.name),"original ordinal matches name");
        std::printf("ORDINAL|%s|%u|equal=%d\n",e.name,e.ordinal,p && p==GetProcAddress(module,e.name));
    }
    auto max=reinterpret_cast<decltype(&XWnd_MaxWindow)>(GetProcAddress(module,MAKEINTRESOURCEA(1926)));
    auto query=reinterpret_cast<decltype(&XWnd_IsMaxWindow)>(GetProcAddress(module,MAKEINTRESOURCEA(1923)));
    auto top=reinterpret_cast<decltype(&XWnd_SetTop)>(GetProcAddress(module,MAKEINTRESOURCEA(1961)));
    require(max && query && top,"all ordinal call targets");
    max(w.window,TRUE); top(w.window,TRUE);
    const BOOL raw=query(w.window);
    check(raw==IsZoomed(w.hwnd) && raw && (GetWindowLongW(w.hwnd,GWL_EXSTYLE)&WS_EX_TOPMOST),"invoke all three via original ordinal");
    max(w.window,FALSE);top(w.window,FALSE);
    std::printf("OBS|ordinal-calls|max=2|query=1|top=2|zoom=%d\n",raw);
}
} // namespace

int wmain() {
    try {
        // Native control identifies per-window WeaselNamedPipe retention on this
        // host. Keep state/geometry tests independent of the installed input method;
        // only this test thread is affected, never user windows or product code.
        require(ImmDisableIME(0)!=FALSE,"disable IME on this test thread only");
        require(test_support::absent(L"XCGUI.dll"),"original absent initially");
        HMODULE module=nullptr;
#ifdef XCGUI_ORIGINAL_ORACLE
        require(test_support::absent(L"XCGUI_rebuilt.dll"),"rebuilt absent in oracle");
        const fs::path path(XCGUI_ORIGINAL_DLL_PATH);
        require(path.is_absolute(),"absolute original path");
        const HANDLE pinned=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        require(pinned!=INVALID_HANDLE_VALUE,"pin original");
        const auto hash=test_support::digest_file(path);
        require(hash=="fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d","original SHA256");
        module=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        wchar_t loaded[32768]{};
        require(module && GetModuleFileNameW(module,loaded,32768) && fs::equivalent(path,loaded),"exact original loaded");
        std::printf("ORIGINAL_LOAD|sha256=%s|path=%s\n",hash.c_str(),path.u8string().c_str());
#define BIND(n) p_##n=reinterpret_cast<decltype(&::n)>(GetProcAddress(module,#n)); require(p_##n!=nullptr,#n);
#else
        module=GetModuleHandleW(L"XCGUI_rebuilt.dll");
#define BIND(n) p_##n=&::n;
#endif
        STATE_APIS(BIND) SUPPORT(BIND)
#undef BIND
        std::printf("ENV|minimized=%d,%d|ime=disabled-thread\n",GetSystemMetrics(SM_CXMINIMIZED),GetSystemMetrics(SM_CYMINIMIZED));
        require(p_XInitXCGUI(FALSE)!=FALSE,"real library init");
        { Window warm, sibling; ShowWindow(warm.hwnd,SW_SHOW); SetActiveWindow(warm.hwnd); SetFocus(warm.hwnd);
          ShowWindow(warm.hwnd,SW_MAXIMIZE); ShowWindow(warm.hwnd,SW_MINIMIZE); ShowWindow(warm.hwnd,SW_RESTORE);
          ShowWindow(warm.hwnd,SW_RESTORE); ShowWindow(sibling.hwnd,SW_SHOW); SetActiveWindow(sibling.hwnd); SetFocus(sibling.hwnd);
          SetWindowPos(warm.hwnd,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE); drain(); }
#ifndef XCGUI_ORIGINAL_ORACLE
        { // Initialize native framed-window theme resources used by CreateEx boundary.
          const auto w=p_XWnd_CreateEx(WS_EX_CLIENTEDGE,WS_OVERLAPPEDWINDOW,L"XCGUI",80,80,320,200,L"boundary-warm",nullptr,0);
          require(w!=nullptr,"warm framed CreateEx");p_XWnd_DestroyWindow(w);
          const HWND h=CreateWindowExW(WS_EX_CLIENTEDGE,L"STATIC",L"native-warm",WS_OVERLAPPEDWINDOW,80,80,320,200,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
          require(h!=nullptr,"warm native frame");DestroyWindow(h); }
#endif
        settle();
        const auto objects=p_XC_GetHandleCount(); const DWORD users=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS);
        DWORD handles=0; require(GetProcessHandleCount(GetCurrentProcess(),&handles)!=FALSE,"handle baseline");
        maximum_cases(); minmax_numeric_cases();
#ifndef XCGUI_ORIGINAL_ORACLE
        create_ex_boundary();
#endif
        top_cases();
        callbacks_and_ordinals(module); settle();
        DWORD final_handles=0; require(GetProcessHandleCount(GetCurrentProcess(),&final_handles)!=FALSE,"final handles");
        const bool xc=p_XC_GetHandleCount()==objects, user=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS)==users, process=handles==final_handles;
        std::printf("ENV|resources|xc=%d,%d|user=%lu,%lu|process=%lu,%lu\n",objects,p_XC_GetHandleCount(),users,GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS),handles,final_handles);
        check(xc && user && process,"XC/USER/process handles return to baseline");
        std::printf("OBS|cleanup|xc=%d|user=%d|process=%d\n",xc,user,process);
        p_XExitXCGUI();
        std::printf("CALL|XWnd_MaxWindow|count=%u\nCALL|XWnd_IsMaxWindow|count=%u\nCALL|XWnd_SetTop|count=%u\n",calls_XWnd_MaxWindow,calls_XWnd_IsMaxWindow,calls_XWnd_SetTop);
#ifdef XCGUI_ORIGINAL_ORACLE
        require(test_support::absent(L"XCGUI_rebuilt.dll"),"oracle never loads rebuilt");
        require(FreeLibrary(module)!=FALSE,"unload original"); CloseHandle(pinned);
#endif
        require(test_support::absent(L"XCGUI.dll"),"original absent on normal exit");
        std::printf("RESULT=%s checks=%u failures=%u\n",failures?"FAIL":"PASS",checks,failures);
        return failures?1:0;
    } catch(const std::exception& e) {
        std::fprintf(stderr,"RESULT=FAIL window-state %s (win32=%lu)\n",e.what(),GetLastError());
        std::fflush(stdout); std::fflush(stderr); TerminateProcess(GetCurrentProcess(),1); return 1;
    }
}
