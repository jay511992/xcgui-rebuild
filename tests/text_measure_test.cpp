#include "oracle_support.h"
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
using namespace test_support;
namespace fs=std::filesystem;

struct Api {
#define DECL(field,name) decltype(&name) field=nullptr
    DECL(create,XFont_CreateEx); DECL(native,XFont_GetFont); DECL(add,XFont_AddRef);
    DECL(release,XFont_Release); DECL(refs,XFont_GetRefCount); DECL(count,XC_GetHandleCount);
    DECL(get_default,XC_GetDefaultFont); DECL(set_default,XC_SetDefaultFont);
    DECL(plain,XC_GetTextSize); DECL(show,XC_GetTextShowSize); DECL(aligned,XC_GetTextShowSizeEx);
    DECL(rect,XC_GetTextShowRect);
#undef DECL
} api;
struct Output { DWORD before=0xCAFE0123; SIZE size{123,456}; DWORD after=0xCAFE3210; };
static void check_output(const Output& out,const SIZE& expected) {
    require(out.before==0xCAFE0123 && out.after==0xCAFE3210,"SIZE output has no buffer overwrite");
    if(out.size.cx!=expected.cx || out.size.cy!=expected.cy) {
        printf("DIFFERENT|actual=%ld,%ld|expected=%ld,%ld\n",out.size.cx,out.size.cy,expected.cx,expected.cy);
    }
    require(out.size.cx==expected.cx && out.size.cy==expected.cy,"actual text dimensions equal native reference");
}
static std::vector<std::int32_t> records;
static void store(SIZE out) { records.push_back(out.cx); records.push_back(out.cy); }
#ifndef XCGUI_ORIGINAL_ORACLE
// Force only the candidate's native measurement import to fail. Font size
// queries remain genuine, distinguishing layout failure from an invalid Font.
struct FailedMeasure {
    ULONG_PTR* slot=nullptr;
    ULONG_PTR original=0;
    static Gdiplus::Status WINAPI Fail(Gdiplus::GpGraphics*,const WCHAR*,INT,const Gdiplus::GpFont*,
        const Gdiplus::RectF*,const Gdiplus::GpStringFormat*,Gdiplus::RectF*,INT*,INT*) {
        return Gdiplus::GenericError;
    }
    explicit FailedMeasure(HMODULE module) {
        auto* base=reinterpret_cast<BYTE*>(module);
        auto* dos=reinterpret_cast<IMAGE_DOS_HEADER*>(base);
        auto* nt=reinterpret_cast<IMAGE_NT_HEADERS*>(base+dos->e_lfanew);
        auto* imports=reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base+
            nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
        for(; imports->Name && !slot; ++imports) {
            if(_stricmp(reinterpret_cast<char*>(base+imports->Name),"gdiplus.dll")) continue;
            auto* names=reinterpret_cast<IMAGE_THUNK_DATA*>(base+imports->OriginalFirstThunk);
            auto* values=reinterpret_cast<IMAGE_THUNK_DATA*>(base+imports->FirstThunk);
            for(; names->u1.AddressOfData; ++names,++values) {
                if(IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
                auto* name=reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base+names->u1.AddressOfData);
                if(!strcmp(reinterpret_cast<char*>(name->Name),"GdipMeasureString")) {
                    slot=&values->u1.Function; break;
                }
            }
        }
        require(slot!=nullptr,"candidate GdipMeasureString import found");
        DWORD old=0; require(VirtualProtect(slot,sizeof(*slot),PAGE_READWRITE,&old)!=FALSE,"measurement import writable");
        original=*slot; *slot=reinterpret_cast<ULONG_PTR>(&Fail);
        DWORD unused=0; require(VirtualProtect(slot,sizeof(*slot),old,&unused)!=FALSE,"measurement import protection restored");
    }
    ~FailedMeasure() {
        if(slot) {
            DWORD old=0;
            if(VirtualProtect(slot,sizeof(*slot),PAGE_READWRITE,&old)) {
                *slot=original; DWORD unused=0; VirtualProtect(slot,sizeof(*slot),old,&unused);
            }
        }
    }
};
#endif
struct DC {
    HDC handle=GetDC(nullptr);
    ~DC() { if(handle) { ReleaseDC(nullptr,handle); } }
};
// Direct OS reference, not a private rebuilt measurer. The paired original probe
// additionally protects against reference/implementation sharing a mistaken rule.
static SIZE native_bounds(Gdiplus::Font* font,const wchar_t* text,int n,int width,
                          const Gdiplus::StringFormat* format,bool typographic) {
    if(n<1) { return {}; }
    DC dc; require(dc.handle!=nullptr,"reference DC");
    Gdiplus::Graphics graphics(dc.handle);
    Gdiplus::RectF out{};
    const Gdiplus::Status status=graphics.MeasureString(text,n,font,
        Gdiplus::RectF(0,0,static_cast<float>(width),10000.0f),format,&out);
    if(status!=Gdiplus::Ok) { out={}; }
    return typographic ? SIZE{static_cast<LONG>(out.Width+(font->GetSize()>=9.0f ? 0.5f : 1.0f)),static_cast<LONG>(out.Height)}
                       : SIZE{static_cast<LONG>(out.Width+1.0f),static_cast<LONG>(out.Height+1.0f)};
}
static Gdiplus::StringFormat* show_format() {
    auto format=std::make_unique<Gdiplus::StringFormat>(); const float interval=20.0f;
    require(format->SetTabStops(0.0f,1,&interval)==Gdiplus::Ok,"reference tabs");
    return format.release();
}
static void basic(Gdiplus::Font* font,HFONTX handle,const wchar_t* text,int n,int fontcase,int textcase) {
    std::unique_ptr<Gdiplus::StringFormat> show(show_format()); Gdiplus::StringFormat normal;
    const int chars=static_cast<int>(wcslen(text));
    const int auto_len=n>=1 ? n : chars, rect_len=n==-1 ? chars : n;
    const SIZE expected[]={native_bounds(font,text,n,10000,Gdiplus::StringFormat::GenericTypographic(),true),
        native_bounds(font,text,auto_len,10000,show.get(),false),
        native_bounds(font,text,auto_len,10000,&normal,false),
        native_bounds(font,text,rect_len,32,show.get(),false)};
    Output out[4]; api.plain(text,n,handle,&out[0].size); api.show(text,n,handle,&out[1].size);
    api.aligned(text,n,handle,0,&out[2].size); api.rect(text,n,handle,0,32,&out[3].size);
    Output implicit[4]; api.plain(text,n,nullptr,&implicit[0].size); api.show(text,n,nullptr,&implicit[1].size);
    api.aligned(text,n,nullptr,0,&implicit[2].size); api.rect(text,n,nullptr,0,32,&implicit[3].size);
    for(int i=0;i<4;++i) { check_output(out[i],expected[i]); check_output(implicit[i],expected[i]); store(out[i].size); }
    printf("MEASURE|font=%d|text=%d|length=%d|plain=%ld,%ld|show=%ld,%ld|ex=%ld,%ld|rect=%ld,%ld\n",
           fontcase,textcase,n,out[0].size.cx,out[0].size.cy,out[1].size.cx,out[1].size.cy,
           out[2].size.cx,out[2].size.cy,out[3].size.cx,out[3].size.cy);
}
struct FormatCase { unsigned flags; int horizontal,vertical,native,trimming; bool tab; };
static const FormatCase formats[]={
    {0,0,0,0,0,false},{1,1,0,0,0,false},{2,2,0,0,0,false},{3,1,0,0,0,false},
    {4,0,1,0,0,false},{8,0,2,0,0,false},{12,0,1,0,0,false},{15,1,1,0,0,false},
    {0x10,0,0,1,0,false},{0x40,0,0,2,0,false},{0x80,0,0,4,0,false},
    {0x100,0,0,32,0,true},{0x200,0,0,1024,0,false},{0x400,0,0,2048,0,false},
    {0x20,0,0,4096,0,false},{0x800,0,0,8192,0,false},{0x1000,0,0,16384,0,false},
    {0x50,0,0,2,0,false},{0x180,0,0,32,0,true},{0x60,0,0,4096,0,false},
    {0x1020,0,0,16384,0,false},{0x4000,0,0,0,0,false},
    {0x40000,0,0,0,1,false},{0x80000,0,0,0,2,false},{0x8000,0,0,0,3,false},
    {0x10000,0,0,0,4,false},{0x20000,0,0,0,5,false},{0xF8000,0,0,0,5,false},
    {0x1F0,0,0,4096,0,true},{0xE00,0,0,8192,0,false},
    {0x180F,1,1,16384,0,false},{0x80100,0,0,32,2,true}
};
static void format_cases(Gdiplus::Font* font,HFONTX handle,int fontcase) {
    const wchar_t* texts[]={L"A\tB  ",L"Some long text with spaces that wraps to several lines."};
    for(int t=0;t<2;++t) { for(const auto& item:formats) {
        Gdiplus::StringFormat expected;
        expected.SetAlignment(static_cast<Gdiplus::StringAlignment>(item.horizontal));
        expected.SetLineAlignment(static_cast<Gdiplus::StringAlignment>(item.vertical));
        expected.SetFormatFlags(item.native);
        expected.SetTrimming(static_cast<Gdiplus::StringTrimming>(item.trimming));
        if(item.tab) { const float interval=20.0f; expected.SetTabStops(0.0f,1,&interval); }
        const int n=static_cast<int>(wcslen(texts[t]));
        Output out; api.aligned(texts[t],n,handle,static_cast<int>(item.flags),&out.size);
        check_output(out,native_bounds(font,texts[t],n,10000,&expected,false)); store(out.size);
        std::unique_ptr<Gdiplus::StringFormat> wrapped(show_format());
        Output rect; api.rect(texts[t],n,handle,static_cast<int>(item.flags),32,&rect.size);
        check_output(rect,native_bounds(font,texts[t],n,32,wrapped.get(),false)); store(rect.size);
        printf("FLAGS|font=%d|text=%d|flags=%X|ex=%ld,%ld|rect=%ld,%ld\n",fontcase,t,item.flags,out.size.cx,out.size.cy,rect.size.cx,rect.size.cy);
    } }
    for(int width:{-1,0,1,8,32,80,10000}) {
        std::unique_ptr<Gdiplus::StringFormat> format(show_format()); Output out;
        api.rect(texts[1],-1,handle,0,width,&out.size);
        check_output(out,native_bounds(font,texts[1],static_cast<int>(wcslen(texts[1])),width,format.get(),false)); store(out.size);
        printf("WIDTH|font=%d|width=%d|size=%ld,%ld\n",fontcase,width,out.size.cx,out.size.cy);
    }
}
int wmain() {
    std::setvbuf(stdout,nullptr,_IONBF,0); HMODULE module=nullptr; ULONG_PTR token=0;
    try {
        wchar_t scratch[32768]{}; const auto n=GetEnvironmentVariableW(L"PI_SCRATCH_DIR",scratch,32768);
        require(n>0 && n<32768 && fs::path(scratch).is_absolute(),"absolute session scratch");
#ifdef XCGUI_ORIGINAL_ORACLE
        require(absent(L"XCGUI_rebuilt.dll"),"original process isolation");
        const fs::path original=L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll";
        require(digest_file(original)=="fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d","pinned original SHA256");
        module=LoadLibraryW(original.c_str()); require(module!=nullptr,"load verified original");
        wchar_t loaded[32768]{}; require(GetModuleFileNameW(module,loaded,32768) && fs::equivalent(loaded,original),"actual absolute original");
#define BIND(field,name) api.field=reinterpret_cast<decltype(api.field)>(GetProcAddress(module,#name)); require(api.field!=nullptr,#name)
#else
        require(absent(L"XCGUI.dll"),"rebuilt process isolation");
        module=GetModuleHandleW(L"XCGUI_rebuilt.dll"); require(module!=nullptr,"imported new DLL");
        wchar_t loaded[32768]{},exe[32768]{};
        require(GetModuleFileNameW(module,loaded,32768) && GetModuleFileNameW(nullptr,exe,32768) &&
                fs::equivalent(loaded,fs::path(exe).parent_path()/L"XCGUI_rebuilt.dll"),"actual current-build DLL");
#define BIND(field,name) api.field=&name
#endif
        BIND(create,XFont_CreateEx); BIND(native,XFont_GetFont); BIND(add,XFont_AddRef); BIND(release,XFont_Release);
        BIND(refs,XFont_GetRefCount); BIND(count,XC_GetHandleCount); BIND(get_default,XC_GetDefaultFont);
        BIND(set_default,XC_SetDefaultFont); BIND(plain,XC_GetTextSize); BIND(show,XC_GetTextShowSize);
        BIND(aligned,XC_GetTextShowSizeEx); BIND(rect,XC_GetTextShowRect);
#undef BIND
        require(api.get_default()==nullptr,"default not fabricated before initialization/set");
        printf("DEFAULT|preinit=0\n");
#ifdef XCGUI_ORIGINAL_ORACLE
        const auto init=reinterpret_cast<decltype(&XInitXCGUI)>(GetProcAddress(module,"XInitXCGUI"));
        require(init && init(FALSE),"original single GDI+ initialization");
#endif
        Gdiplus::GdiplusStartupInput input;
        require(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok,"caller GDI+ startup");
        HFONTX saved=api.get_default(); if(saved) { api.add(saved); }
        const int initial=api.count();
        HFONTX guard=api.create(L"Arial",9,0); require(guard!=nullptr,"guard font created");
        api.add(guard); api.set_default(guard); require(api.get_default()==guard && api.refs(guard)==2,"default owns one reference");
        const int baseline=api.count();
        const wchar_t* texts[]={L"ABCD",L"A\tB",L"a b  ",L"A\nB",L"中文 AB",L"\U0001F600e\u0301",L"",
                                L"Some longer words to exercise wrapping and trailing spaces.   "};
        int fontcase=0;
        for(int size:{4,7,12,18}) { for(int style:{0,3}) {
            HFONTX handle=api.create(L"Arial",size,style); require(handle!=nullptr,"test font created"); api.add(handle);
            api.set_default(handle); require(api.get_default()==handle && api.refs(handle)==2,"new default binding");
            api.set_default(handle); require(api.refs(handle)==2,"same default does not duplicate references");
            auto font=static_cast<Gdiplus::Font*>(api.native(handle)); require(font && font->GetLastStatus()==Gdiplus::Ok,"native test font");
            printf("DEFAULT|font=%d|owned=2|same-set=2\n",fontcase);
            for(int t=0;t<8;++t) {
                wchar_t buffer[128]{}; wcsncpy_s(buffer,texts[t],_TRUNCATE);
                std::array<wchar_t,128> original{}; memcpy(original.data(),buffer,sizeof(buffer));
                for(int length:{static_cast<int>(wcslen(buffer)),4,-1,0,-5}) { basic(font,handle,buffer,length,fontcase,t); }
                require(memcmp(original.data(),buffer,sizeof(buffer))==0,"input string buffer not mutated");
            }
            wchar_t embedded[]={L'A',0,L'B',0}; basic(font,handle,embedded,3,fontcase,8);
            format_cases(font,handle,fontcase);
            if(size==12 && style==0) {
                SIZE plain{},show{},wrapped{}; api.plain(L"ABCD",4,handle,&plain);
                api.show(L"ABCD",4,handle,&show); api.rect(L"ABCD",4,handle,0,32,&wrapped);
                require(plain.cx==44 && plain.cy==17 && show.cx==52 && show.cy==20 && wrapped.cx==30 && wrapped.cy==39,
                        "independently captured Arial12 ABCD original baseline");
            }
            api.set_default(guard); require(api.refs(handle)==1,"switch releases old default reference");
            api.release(handle); require(api.count()==baseline,"test font released without leaks"); ++fontcase;
        } }
        // Explicit, non-NUL-terminated span at a PAGE_NOACCESS boundary.
        SYSTEM_INFO system{}; GetSystemInfo(&system); const SIZE_T page=system.dwPageSize;
        BYTE* pages=static_cast<BYTE*>(VirtualAlloc(nullptr,page*2,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
        require(pages!=nullptr,"guarded text pages"); DWORD old=0;
        require(VirtualProtect(pages+page,page,PAGE_NOACCESS,&old)!=FALSE,"text guard page");
        wchar_t* span=reinterpret_cast<wchar_t*>(pages+page-4*sizeof(wchar_t)); memcpy(span,L"ABCD",4*sizeof(wchar_t));
        Output bounded[4]; api.plain(span,4,guard,&bounded[0].size); api.show(span,4,guard,&bounded[1].size);
        api.aligned(span,4,guard,0,&bounded[2].size); api.rect(span,4,guard,0,32,&bounded[3].size);
        require(VirtualFree(pages,0,MEM_RELEASE)!=FALSE,"release guard pages");
        for(const auto& out:bounded) { require(out.before==0xCAFE0123 && out.after==0xCAFE3210 && out.size.cy>0,"bounded text actual measurement"); store(out.size); }
        printf("BOUNDED|plain=%ld,%ld|show=%ld,%ld|ex=%ld,%ld|rect=%ld,%ld\n",bounded[0].size.cx,bounded[0].size.cy,
               bounded[1].size.cx,bounded[1].size.cy,bounded[2].size.cx,bounded[2].size.cy,bounded[3].size.cx,bounded[3].size.cy);
#ifndef XCGUI_ORIGINAL_ORACLE
        for(int size:{4,12}) {
            HFONTX handle=api.create(L"Arial",size,0);
            require(handle!=nullptr,"measurement failure font created"); api.add(handle);
            auto native=static_cast<Gdiplus::Font*>(api.native(handle));
            const float native_size=native->GetSize();
            require(native->GetLastStatus()==Gdiplus::Ok,"measurement failure retains valid native size");
            Output failed;
            { FailedMeasure inject(module); api.plain(L"ABCD",4,handle,&failed.size); }
            check_output(failed,SIZE{native_size>=9.0f ? 0L : 1L,0});
            Output recovered; api.plain(L"ABCD",4,handle,&recovered.size);
            require(recovered.size.cx>1 && recovered.size.cy>0,"measurement recovers after native failure");
            api.release(handle);
        }
        Output failure[4]; api.plain(nullptr,4,guard,&failure[0].size); api.show(nullptr,-1,guard,&failure[1].size);
        api.aligned(nullptr,-1,guard,0,&failure[2].size); api.rect(nullptr,-1,guard,0,32,&failure[3].size);
        for(const auto& out:failure) { check_output(out,{}); }
        api.plain(L"A",1,guard,nullptr); api.show(L"A",1,guard,nullptr);
        api.aligned(L"A",1,guard,0,nullptr); api.rect(L"A",1,guard,0,32,nullptr);
#endif
        api.set_default(saved); api.release(guard); if(saved) { api.release(saved); }
        require(api.count()==initial,"restore independent process baseline");
#ifndef XCGUI_ORIGINAL_ORACLE
        require(api.get_default()==nullptr,"clear default and release owned reference");
        SIZE unset{55,66}; api.show(L"ABCD",4,nullptr,&unset); require(unset.cx==0 && unset.cy==0,"missing default precondition safely fails");
#endif
        const fs::path file=fs::path(scratch)/
#ifdef XCGUI_ORIGINAL_ORACLE
            L"text-measure-oracle.bin";
#else
            L"text-measure-rebuilt.bin";
#endif
        std::ofstream output(file,std::ios::binary);
        output.write(reinterpret_cast<const char*>(records.data()),static_cast<std::streamsize>(records.size()*sizeof(records[0])));
        output.close(); require(bool(output),"save and close actual binary size records");
        require(absent(
#ifdef XCGUI_ORIGINAL_ORACLE
            L"XCGUI_rebuilt.dll"
#else
            L"XCGUI.dll"
#endif
        ),"end paired-process isolation");
#ifdef XCGUI_ORIGINAL_ORACLE
        FreeLibrary(module);
#endif
        Gdiplus::GdiplusShutdown(token); token=0;
        printf("RESULT=PASS checks=%d failures=0\n",checks); return 0;
    } catch(const std::exception& error) { fprintf(stderr,"FAIL text measurement: %s\n",error.what()); return 1; }
}
