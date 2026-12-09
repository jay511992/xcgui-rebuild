// Isolated, identity-gated original probe and dynamic packaged-DLL consumer.
#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include "adapter_api_list.h"
#include <cstdio>
#include <cstring>
#include <string>

#define DECLARE(n, o) decltype(&::n) p_##n = nullptr; unsigned calls_##n = 0;
ADAPTER_APIS(DECLARE)
#undef DECLARE
#define CALL(n, ...) (++calls_##n, p_##n(__VA_ARGS__))
#define SUPPORT(X) X(XInitXCGUI) X(XExitXCGUI) X(XC_GetHandleCount) X(XObj_GetType) X(XObj_GetTypeBase) X(XObj_GetTypeEx) X(XC_IsHXCGUI)
#define DECLARE_SUPPORT(n) decltype(&::n) p_##n = nullptr;
SUPPORT(DECLARE_SUPPORT)
#undef DECLARE_SUPPORT
using test_support::require;
static void number(const char* label, int value) { std::printf("OBS|%s|%d\n", label, value); }
static void text_value(const char* label, const wchar_t* value) {
    std::printf("OBS|%s|",label);
    if (!value) std::printf("null");
    else for (const wchar_t* s=value; *s; ++s) std::printf("%04x",static_cast<unsigned>(*s));
    std::printf("\n");
}
static void shape(HXCGUI h, const char* label) {
    std::printf("OBS|%s|type=%d|base=%d|ex=%d|ad=%d|table=%d|map=%d|ref=%d\n",label,
        p_XObj_GetType(h),p_XObj_GetTypeBase(h),p_XObj_GetTypeEx(h),p_XC_IsHXCGUI(h,XC_ADAPTER),
        p_XC_IsHXCGUI(h,XC_ADAPTER_TABLE),p_XC_IsHXCGUI(h,XC_ADAPTER_MAP),CALL(XAd_GetRefCount,h));
}
static void lifecycle() {
    const int before = p_XC_GetHandleCount();
    for (int family=0; family<2; ++family) {
        auto h=family ? CALL(XAdTable_Create) : CALL(XAdMap_Create);
        require(h!=nullptr,"adapter create");
        shape(h,family ? "table-shape" : "map-shape");
        number("live-create",p_XC_GetHandleCount()-before);
        number("ref-add1",CALL(XAd_AddRef,h));
        number("ref-add2",CALL(XAd_AddRef,h));
        number("ref-release1",CALL(XAd_Release,h));
        number("live-ref1",p_XC_GetHandleCount()-before);
        number("ref-release0",CALL(XAd_Release,h));
        number("live-ref0",p_XC_GetHandleCount()-before);
        number("dead-type",p_XObj_GetType(h));
        h=family ? CALL(XAdTable_Create) : CALL(XAdMap_Create);
        CALL(XAd_EnableAutoDestroy,h,FALSE);
        number("noauto-release",CALL(XAd_Release,h));
        number("noauto-ref",CALL(XAd_GetRefCount,h));
        number("noauto-live",p_XC_GetHandleCount()-before);
        CALL(XAd_EnableAutoDestroy,h,TRUE);
        number("enable-doesnt-destroy",p_XC_GetHandleCount()-before);
        number("noauto-add",CALL(XAd_AddRef,h));
        number("auto-release-negative",CALL(XAd_Release,h));
        number("auto-dead",p_XObj_GetType(h));
        h=family ? CALL(XAdTable_Create) : CALL(XAdMap_Create);
        CALL(XAd_AddRef,h);
        CALL(XAd_AddRef,h);
        CALL(XAd_Destroy,h);
        number("destroy-referenced",p_XC_GetHandleCount()-before);
    }
}
static void map_data() {
    auto h=CALL(XAdMap_Create);
    number("map-empty",CALL(XAdMap_GetCount,h));
    text_value("map-missing",CALL(XAdMap_GetItemText,h,L"missing"));
    number("map-set-missing",CALL(XAdMap_SetItemText,h,L"missing",L"x"));
    number("map-delete-missing",CALL(XAdMap_DeleteItem,h,L"missing"));
    wchar_t name[]=L"Name", value[]=L"中文🌟";
    number("map-add",CALL(XAdMap_AddItemText,h,name,value));
    name[0]=L'x'; value[0]=L'x';
    text_value("map-copied",CALL(XAdMap_GetItemText,h,L"Name"));
    const auto* held=CALL(XAdMap_GetItemText,h,L"Name");
    number("map-duplicate",CALL(XAdMap_AddItemText,h,L"Name",L"replaced"));
    text_value("map-after-duplicate",CALL(XAdMap_GetItemText,h,L"Name"));
    number("map-case-add",CALL(XAdMap_AddItemText,h,L"name",L"lower"));
    text_value("map-upper",CALL(XAdMap_GetItemText,h,L"NAME"));
    number("map-count",CALL(XAdMap_GetCount,h));
    // Pointer lifetime is checked using a separately inserted, unmodified value.
    CALL(XAdMap_AddItemText,h,L"stable",L"long stable value for pointer ownership 中文");
    held=CALL(XAdMap_GetItemText,h,L"stable");
    for(int i=0;i<24;++i) { auto key=L"key"+std::to_wstring(i); CALL(XAdMap_AddItemText,h,key.c_str(),L"other"); }
    number("map-pointer-stable",held==CALL(XAdMap_GetItemText,h,L"stable"));
    text_value("map-pointer-value",held);
    number("map-set",CALL(XAdMap_SetItemText,h,L"Name",L"新值"));
    text_value("map-set-result",CALL(XAdMap_GetItemText,h,L"Name"));
    number("map-empty-key",CALL(XAdMap_AddItemText,h,L"",L"empty"));
    text_value("map-empty-key-value",CALL(XAdMap_GetItemText,h,L""));
    number("map-null-value",CALL(XAdMap_AddItemText,h,L"nil",nullptr));
    text_value("map-null-value-read",CALL(XAdMap_GetItemText,h,L"nil"));
    number("map-duplicate-null",CALL(XAdMap_AddItemText,h,L"name",nullptr));
    text_value("map-duplicate-null-read",CALL(XAdMap_GetItemText,h,L"name"));
    number("map-set-null",CALL(XAdMap_SetItemText,h,L"Name",nullptr));
    text_value("map-set-null-read",CALL(XAdMap_GetItemText,h,L"Name"));
    number("map-null-reset",CALL(XAdMap_SetItemText,h,L"name",L"lower"));
    number("map-delete",CALL(XAdMap_DeleteItem,h,L"Name"));
    number("map-delete-twice",CALL(XAdMap_DeleteItem,h,L"Name"));
    text_value("map-case-kept",CALL(XAdMap_GetItemText,h,L"name"));
    CALL(XAd_Destroy,h);
}
static void table_data() {
    auto h=CALL(XAdTable_Create);
    number("empty-rows",CALL(XAdTable_GetCountRow,h));
    number("empty-cols",CALL(XAdTable_GetCountColumn,h));
    number("empty-add",CALL(XAdTable_AddRowText,h,L"ignored"));
    number("empty-insert",CALL(XAdTable_InsertRowText,h,0,L"ignored"));
    number("empty-delete",CALL(XAdTable_DeleteRow,h,0));
    number("column-name",CALL(XAdTable_AddColumn,h,L"Name"));
    number("column-duplicate",CALL(XAdTable_AddColumn,h,L"Name"));
    number("column-case",CALL(XAdTable_AddColumn,h,L"name"));
    number("column-empty",CALL(XAdTable_AddColumn,h,L""));
    number("column-null",CALL(XAdTable_AddColumn,h,nullptr));
    number("column-current-count",CALL(XAdTable_GetCountColumn,h));
    number("set-columns",CALL(XAdTable_SetColumn,h,L"姓名,number,fraction"));
    number("set-columns-count",CALL(XAdTable_GetCountColumn,h));
    // 12x3 with UTF-16, integer and float values and both index/name entry points.
    for(int row=0; row<12; ++row) {
        std::wstring value=L"中文🌟-"+std::to_wstring(row);
        number("add-row",row%2 ? CALL(XAdTable_AddRowTextEx,h,L"姓名",value.c_str()) : CALL(XAdTable_AddRowText,h,value.c_str()));
        number("set-int",row%2 ? CALL(XAdTable_SetItemIntEx,h,row,L"number",row*13-7) : CALL(XAdTable_SetItemInt,h,row,1,row*13-7));
        number("set-float",row%2 ? CALL(XAdTable_SetItemFloatEx,h,row,L"fraction",row*0.25f-1.5f) : CALL(XAdTable_SetItemFloat,h,row,2,row*0.25f-1.5f));
        text_value("text-index",CALL(XAdTable_GetItemText,h,row,0));
        text_value("text-name",CALL(XAdTable_GetItemTextEx,h,row,L"姓名"));
        for(int col=0;col<3;++col) number("cell-type",CALL(XAdTable_GetItemDataType,h,row,col));
        number("named-type",CALL(XAdTable_GetItemDataTypeEx,h,row,L"fraction"));
        int a=0,b=0; float x=0,y=0;
        const auto ai=CALL(XAdTable_GetItemInt,h,row,1,&a), bi=CALL(XAdTable_GetItemIntEx,h,row,L"number",&b);
        const auto xf=CALL(XAdTable_GetItemFloat,h,row,2,&x), yf=CALL(XAdTable_GetItemFloatEx,h,row,L"fraction",&y);
        std::printf("OBS|numeric|%d,%d,%d,%d|%d,%.6f,%d,%.6f\n",ai,a,bi,b,xf,x,yf,y);
    }
    const auto* held=CALL(XAdTable_GetItemText,h,5,0);
    number("append-column",CALL(XAdTable_AddColumn,h,L"extra"));
    number("added-column-type",CALL(XAdTable_GetItemDataType,h,5,3));
    text_value("added-column-text",CALL(XAdTable_GetItemText,h,5,3));
    number("pointer-after-column",held==CALL(XAdTable_GetItemText,h,5,0));
    number("insert-negative",CALL(XAdTable_InsertRowText,h,-1,L"negative"));
    number("insert-beyond",CALL(XAdTable_InsertRowText,h,999,L"beyond"));
    number("insert-head",CALL(XAdTable_InsertRowText,h,0,L"head"));
    number("insert-named",CALL(XAdTable_InsertRowTextEx,h,2,L"number",L"named"));
    number("insert-unknown",CALL(XAdTable_InsertRowTextEx,h,1,L"UNKNOWN",L"missing"));
    number("add-unknown",CALL(XAdTable_AddRowTextEx,h,L"UNKNOWN",L"missing"));
    number("rows-after-insert",CALL(XAdTable_GetCountRow,h));
    for(int row=0;row<CALL(XAdTable_GetCountRow,h);++row) text_value("insert-order",CALL(XAdTable_GetItemText,h,row,0));
    number("set-text",CALL(XAdTable_SetItemText,h,0,1,L"replacement"));
    number("set-text-ex",CALL(XAdTable_SetItemTextEx,h,0,L"姓名",L"renamed"));
    number("set-null-text",CALL(XAdTable_SetItemText,h,0,1,nullptr));
    text_value("null-text",CALL(XAdTable_GetItemText,h,0,1));
    for(const auto rc : {std::pair<int,int>{-1,0},{999,0},{0,-1},{0,999},{0,0},{0,2},{0,3}}) {
        struct { unsigned pre=0x12345678; int value=0x76543210; unsigned post=0x89abcdef; } integer;
        struct { unsigned pre=0x12345678; float value=1234.5f; unsigned post=0x89abcdef; } real;
        auto ir=CALL(XAdTable_GetItemInt,h,rc.first,rc.second,&integer.value);
        auto fr=CALL(XAdTable_GetItemFloat,h,rc.first,rc.second,&real.value);
        require(integer.pre==0x12345678 && integer.post==0x89abcdef && real.pre==0x12345678 && real.post==0x89abcdef,"output guards");
        std::printf("OBS|invalid-get|%d,%d|%d,%d|%d,%.6f\n",rc.first,rc.second,ir,integer.value,fr,real.value);
        number("invalid-type",CALL(XAdTable_GetItemDataType,h,rc.first,rc.second));
        text_value("invalid-text",CALL(XAdTable_GetItemText,h,rc.first,rc.second));
    }
    int i=4567; float f=12.5f;
    number("bad-name-int",CALL(XAdTable_GetItemIntEx,h,0,L"missing",&i)); number("bad-name-int-output",i);
    number("bad-name-float",CALL(XAdTable_GetItemFloatEx,h,0,L"missing",&f)); number("bad-name-float-output",int(f*2));
    number("bad-name-type",CALL(XAdTable_GetItemDataTypeEx,h,0,L"NAME"));
    text_value("bad-name-text",CALL(XAdTable_GetItemTextEx,h,0,L"missing"));
    number("replace-int",CALL(XAdTable_SetItemInt,h,0,0,-2147483647));
    number("replace-int-type",CALL(XAdTable_GetItemDataType,h,0,0));
    text_value("int-as-text",CALL(XAdTable_GetItemText,h,0,0));
    number("replace-float",CALL(XAdTable_SetItemFloatEx,h,0,L"姓名",2.75f));
    number("replace-float-type",CALL(XAdTable_GetItemDataType,h,0,0));
    int converted=8765; float converted_float=4321.25f;
    number("float-as-int-result",CALL(XAdTable_GetItemInt,h,0,0,&converted));
    number("float-as-int-value",converted);
    CALL(XAdTable_SetItemIntEx,h,0,L"姓名",-123);
    number("int-as-float-result",CALL(XAdTable_GetItemFloatEx,h,0,L"姓名",&converted_float));
    number("int-as-float-value",int(converted_float*4));
    number("bad-row-set",CALL(XAdTable_SetItemText,h,-1,0,L"bad"));
    number("bad-col-set",CALL(XAdTable_SetItemInt,h,0,99,42));
    number("bad-name-set",CALL(XAdTable_SetItemFloatEx,h,0,L"missing",42));
    number("delete-invalid",CALL(XAdTable_DeleteRow,h,-1));
    number("delete-zero",CALL(XAdTable_DeleteRowEx,h,1,0));
    number("delete-negative",CALL(XAdTable_DeleteRowEx,h,1,-2));
    number("delete-middle",CALL(XAdTable_DeleteRowEx,h,1,3));
    number("delete-row",CALL(XAdTable_DeleteRow,h,0));
    number("delete-tail-clamp",CALL(XAdTable_DeleteRowEx,h,2,999));
    number("rows-after-delete",CALL(XAdTable_GetCountRow,h));
    for(int row=0;row<CALL(XAdTable_GetCountRow,h);++row) text_value("delete-order",CALL(XAdTable_GetItemText,h,row,0));
    number("set-duplicates",CALL(XAdTable_SetColumn,h,L"a,,b,a,A, b ,"));
    number("set-duplicates-count",CALL(XAdTable_GetCountColumn,h));
    number("set-clears-rows",CALL(XAdTable_GetCountRow,h));
    CALL(XAdTable_AddRowText,h,L"a");
    for(const auto* key:{L"a",L"b",L"A",L" b ",L""}) number("parsed-key",CALL(XAdTable_SetItemIntEx,h,0,key,123));
    number("set-null-columns",CALL(XAdTable_SetColumn,h,nullptr));
    number("set-null-keeps-rows",CALL(XAdTable_GetCountRow,h));
    CALL(XAdTable_DeleteColumnAll,h);
    number("delete-columns-rows",CALL(XAdTable_GetCountRow,h));
    number("delete-columns-count",CALL(XAdTable_GetCountColumn,h));
    CALL(XAdTable_SetColumn,h,L"x;y|z");
    number("other-separators",CALL(XAdTable_GetCountColumn,h));
    CALL(XAdTable_AddRowText,h,L"row");
    CALL(XAdTable_DeleteRowAll,h);
    number("delete-all-rows",CALL(XAdTable_GetCountRow,h));
    number("delete-all-columns",CALL(XAdTable_GetCountColumn,h));
    number("null-add-value",CALL(XAdTable_AddRowText,h,nullptr));
    number("null-add-named-value",CALL(XAdTable_AddRowTextEx,h,L"x;y|z",nullptr));
    number("null-insert-value",CALL(XAdTable_InsertRowText,h,0,nullptr));
    number("null-insert-named-value",CALL(XAdTable_InsertRowTextEx,h,0,L"x;y|z",nullptr));
    number("set-trim-columns",CALL(XAdTable_SetColumn,h,L"  ab  , a ,   ,\ttab\t"));
    CALL(XAdTable_AddRowText,h,L"row");
    for(const auto* key:{L"ab",L"  ab  ",L"a",L" a ",L"   ",L"\ttab\t"}) number("trim-key",CALL(XAdTable_SetItemIntEx,h,0,key,123));
    number("set-empty-columns",CALL(XAdTable_SetColumn,h,L""));
    number("set-empty-column-count",CALL(XAdTable_GetCountColumn,h));
    CALL(XAd_Destroy,h);
}
int wmain(int argc,wchar_t** argv) {
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    std::setvbuf(stdout,nullptr,_IONBF,0);
    HMODULE module=nullptr; HANDLE pinned=INVALID_HANDLE_VALUE;
    try {
        require(argc==3,"usage: --original/--dll absolute-path");
        const std::wstring mode=argv[1];
        require(mode==L"--original" || mode==L"--dll","known load mode");
        const bool original=mode==L"--original";
        const std::filesystem::path path=argv[2];
        require(path.is_absolute(),"absolute DLL path");
        require(original || _wcsicmp(path.filename().c_str(),L"XCGUI.dll")!=0,"original requires gated mode");
        require(test_support::absent(L"XCGUI.dll"),"original absent initially");
        if(original) {
            pinned=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            require(pinned!=INVALID_HANDLE_VALUE,"pin original");
            const auto digest=test_support::digest_file(path);
            require(digest=="fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d","original SHA256 gate");
            std::printf("ORIGINAL_LOAD|sha256=%s\n",digest.c_str());
        }
        module=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        require(module!=nullptr,"load DLL");
        wchar_t loaded[32768]{};
        require(GetModuleFileNameW(module,loaded,32768) && std::filesystem::equivalent(path,loaded),"exact DLL loaded");
        int missing=0;
#define LOAD(n,o) p_##n=reinterpret_cast<decltype(p_##n)>(GetProcAddress(module,#n)); if(!p_##n) { ++missing; std::printf("MISSING|%s\n",#n); } else { require(GetProcAddress(module,MAKEINTRESOURCEA(o))==reinterpret_cast<FARPROC>(p_##n),"original ordinal"); std::printf("ORDINAL|%s|%d\n",#n,o); }
        ADAPTER_APIS(LOAD)
#undef LOAD
        if(missing) { std::printf("RESULT=RED|missing=%d\n",missing); FreeLibrary(module); return 2; }
#define LOAD_SUPPORT(n) p_##n=reinterpret_cast<decltype(p_##n)>(GetProcAddress(module,#n)); require(p_##n!=nullptr,#n);
        SUPPORT(LOAD_SUPPORT)
#undef LOAD_SUPPORT
        require(p_XInitXCGUI(FALSE)!=FALSE,"initialize");
        const int before=p_XC_GetHandleCount();
        lifecycle(); map_data(); table_data();
        require(p_XC_GetHandleCount()==before,"all adapter objects truly destroyed");
        p_XExitXCGUI();
#define REPORT(n,o) std::printf("CALL|%s|%u\n",#n,calls_##n);
        ADAPTER_APIS(REPORT)
#undef REPORT
        if(!original) require(test_support::absent(L"XCGUI.dll"),"rebuilt never loads original");
        require(FreeLibrary(module)!=FALSE,"unload DLL"); module=nullptr;
        require(GetModuleHandleW(path.filename().c_str())==nullptr,"DLL fully unloaded");
        if(pinned!=INVALID_HANDLE_VALUE) CloseHandle(pinned);
        std::printf("RESULT=PASS|checks=%d|unloaded=1\n",test_support::checks);
        return 0;
    } catch(const std::exception& e) {
        std::fprintf(stderr,"FAIL|%s\n",e.what());
        if(module) FreeLibrary(module);
        if(pinned!=INVALID_HANDLE_VALUE) CloseHandle(pinned);
        return 1;
    }
}
