#include "oracle_support.h"
#include <cstdio>
using namespace test_support;
namespace fs=std::filesystem;

int wmain() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        require(absent(L"XCGUI.dll"),"no original before dynamic test");
        require(GetModuleHandleW(L"XCGUI_rebuilt.dll")==nullptr,"no implicit rebuilt import");
        wchar_t exe[32768]{}; require(GetModuleFileNameW(nullptr,exe,32768)!=0,"test image path");
        const fs::path dll=fs::path(exe).parent_path()/L"XCGUI_rebuilt.dll";
        require(dll.is_absolute() && fs::is_regular_file(dll),"current sibling DLL");
        DWORD warmed_gdi=0;
        for(int cycle=0;cycle<9;++cycle) {
            HMODULE module=LoadLibraryW(dll.c_str()); require(module!=nullptr,"load rebuilt only");
            wchar_t loaded[32768]{}; require(GetModuleFileNameW(module,loaded,32768) && fs::equivalent(loaded,dll),"actual loaded DLL");
#define PROC(var,name) auto var=reinterpret_cast<decltype(&name)>(GetProcAddress(module,#name)); require(var!=nullptr,#name)
            PROC(get,XC_GetDefaultFont); PROC(set,XC_SetDefaultFont); PROC(create,XFont_CreateEx);
            PROC(add,XFont_AddRef); PROC(release,XFont_Release); PROC(refs,XFont_GetRefCount);
            PROC(count,XC_GetHandleCount); PROC(native,XFont_GetFont);
#undef PROC
            // The getter precedes the first native Font creation. This exercises
            // the ordering between the lazy default slot and GDI+ Runtime.
            printf("TRACE|cycle=%d|before-default-get\n",cycle);
            require(get()==nullptr && count()==0,"fresh independent DLL state");
            HFONTX font=create(L"Arial",12,0); require(font!=nullptr,"create actual font");
            add(font); set(font); require(get()==font && refs(font)==2,"default owns ref");
            release(font); require(refs(font)==1 && count()==1 && native(font)!=nullptr,"only default owns live native font");
            printf("TRACE|cycle=%d|before-FreeLibrary\n",cycle);
            require(FreeLibrary(module)!=FALSE,"unload with a default-owned font");
            require(GetModuleHandleW(L"XCGUI_rebuilt.dll")==nullptr,"DLL really unloaded");
            require(absent(L"XCGUI.dll"),"no original after unload");
            const DWORD gdi=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
            if(cycle==0) { warmed_gdi=gdi; }
            else { require(gdi==warmed_gdi,"no accumulated GDI objects across unload cycles"); }
            printf("UNLOAD|cycle=%d|only-default-ref=1|module-unloaded=1|gdi-stable=1\n",cycle);
        }
        printf("RESULT=PASS checks=%d failures=0\n",checks); return 0;
    } catch(const std::exception& error) { fprintf(stderr,"FAIL default font unload: %s\n",error.what()); return 1; }
}
