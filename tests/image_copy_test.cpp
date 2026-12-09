#include "oracle_support.h"
#include "image_copy_native.h"
#include <cstdio>
#include <cstring>
using test_support::require;
namespace fs = std::filesystem;
#define APIS(X) X(XInitXCGUI) X(XExitXCGUI) X(XC_GetHandleCount) X(XC_IsEnableD2D) \
 X(XImgSrc_LoadMemoryRect) X(XImage_LoadMemoryRect) X(XImgSrc_LoadFromImage) X(XImage_LoadFromImage) \
 X(XImgSrc_GetFile) X(XImgSrc_GetWidth) X(XImgSrc_GetHeight) X(XImgSrc_GetRefCount) \
 X(XImgSrc_GetGdiplusBitmap) X(XImgSrc_GetWicBitMap) X(XImgSrc_Destroy) X(XImage_Destroy) \
 X(XImage_GetImageSrc) X(XImage_GetWidth) X(XImage_GetHeight)
struct Api {
#define FIELD(name) decltype(&::name) name{};
 APIS(FIELD)
#undef FIELD
} api;
unsigned calls[4]{};
const char* names[] = {"XImgSrc_LoadMemoryRect", "XImage_LoadMemoryRect", "XImgSrc_LoadFromImage", "XImage_LoadFromImage"};
const int ordinals[] = {1005, 965, 1003, 962};
void dump(const std::string& label, HIMAGE image, bool frame) {
    std::printf("OBS|%s|created=%d", label.c_str(), image!=nullptr);
    if (image) {
        const HIMAGE source = frame ? api.XImage_GetImageSrc(image) : image;
        auto pixels = read_pixels(api.XImgSrc_GetGdiplusBitmap(source), api.XImgSrc_GetWicBitMap(source));
        require(api.XImgSrc_GetWidth(source)==static_cast<int>(pixels.width), "public width");
        require(api.XImgSrc_GetHeight(source)==static_cast<int>(pixels.height), "public height");
        if (frame) {
            require(api.XImage_GetWidth(image)==static_cast<int>(pixels.width), "frame width");
            require(api.XImage_GetHeight(image)==static_cast<int>(pixels.height), "frame height");
        }
        std::printf("|size=%u,%u|format=%d|bitmap=%d|converter=%d|refs=%d|pixels=", pixels.width, pixels.height,
            pixels.format,pixels.bitmap,pixels.converter,api.XImgSrc_GetRefCount(source));
        for (auto value:pixels.values) std::printf("%08x,",value);
        std::printf("|file=");
        const wchar_t* file = api.XImgSrc_GetFile(source);
        if (!file) std::printf("NULL");
        else for (;*file;++file) std::printf("%04x,",static_cast<unsigned>(*file));
    }
    std::printf("\n");
}
void release(HIMAGE image, bool frame) {
    if (!image) return;
    if (frame) api.XImage_Destroy(image); else api.XImgSrc_Destroy(image);
}
int run_once(int argc,wchar_t** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        require(argc==6,"dll backend fixture mode original-or-rebuilt");
        fs::path dll(argv[1]), fixture(argv[3]);
        const std::wstring role(argv[5]);
        require(dll.is_absolute() && fixture.is_absolute(),"absolute paths");
#ifdef IMAGE_COPY_LINKED
        require(test_support::absent(L"XCGUI.dll"), "normal package never loads original");
#else
        require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"),"isolated process");
#endif
        if (role==L"original") require(test_support::digest_file(dll)=="fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d","pinned original");
        else require(role==L"rebuilt" && dll.filename()==L"XCGUI_rebuilt.dll","candidate identity");
#ifdef IMAGE_COPY_LINKED
        HMODULE module = GetModuleHandleW(L"XCGUI_rebuilt.dll");
        require(module != nullptr && role==L"rebuilt", "linked rebuilt module");
#else
        HMODULE module = LoadLibraryW(dll.c_str()); require(module!=nullptr,"load target");
#endif
        unsigned present = 0;
        for (const auto* name:names) if (GetProcAddress(module,name)) ++present;
        std::printf("EXPORTS|present=%u|missing=%u\n",present,4-present);
        require(present==4,"all four image copy exports");
#define LOAD(name) api.name=reinterpret_cast<decltype(api.name)>(GetProcAddress(module,#name)); require(api.name!=nullptr,#name);
#ifdef IMAGE_COPY_LINKED
#undef LOAD
#define LOAD(name) api.name=&::name;
#endif
        APIS(LOAD)
#undef LOAD
        start_native();
        require(api.XInitXCGUI(std::wstring(argv[2])==L"d2d")!=FALSE,"initialize");
        require((api.XC_IsEnableD2D()!=FALSE)==(std::wstring(argv[2])==L"d2d"),"actual requested backend");
        const auto baseline=api.XC_GetHandleCount();
        const std::wstring mode(argv[4]);
        std::vector<std::intptr_t> surviving_wic;
        std::fill(std::begin(calls),std::end(calls),0u);
        if (mode==L"rect" || mode==L"contract" || mode==L"unload" || mode==L"retained" || mode==L"retained-unload") {
            std::ifstream input(fixture,std::ios::binary|std::ios::ate);
            require(bool(input),"open PNG fixture"); const auto length=input.tellg(); input.seekg(0);
            std::vector<char> bytes(static_cast<std::size_t>(length)); input.read(bytes.data(),length);
            require(bool(input),"read fixture");
            const int rects[][4]={{0,0,3,2},{1,0,2,2},{0,1,1,1},{-1,0,3,2},{2,1,3,2},{4,3,2,2},{0,0,0,2},{0,0,2,0},{0,0,-1,2}};
            for (bool frame:{false,true}) {
                for (std::size_t i=0;i<std::size(rects);++i) {
                    const auto& r=rects[i];
                    void* copy=VirtualAlloc(nullptr,bytes.size(),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
                    require(copy!=nullptr,"allocate input"); std::memcpy(copy,bytes.data(),bytes.size());
                    ++calls[frame?1:0];
                    HIMAGE image=frame ? api.XImage_LoadMemoryRect(copy,static_cast<int>(bytes.size()),r[0],r[1],r[2],r[3])
                                      : api.XImgSrc_LoadMemoryRect(copy,static_cast<int>(bytes.size()),r[0],r[1],r[2],r[3]);
                    require(VirtualFree(copy,0,MEM_RELEASE)!=FALSE,"release input before pixels");
                    dump(std::string(frame?"frame-rect-":"source-rect-")+std::to_string(i),image,frame);
                    std::intptr_t retained = 0;
                    if (image && (mode==L"retained" || mode==L"retained-unload") && std::wstring(argv[2])==L"d2d") {
                        const HIMAGE source=frame?api.XImage_GetImageSrc(image):image;
                        retained=api.XImgSrc_GetWicBitMap(source); retain_wic(retained);
                    }
                    release(image,frame);
                    if (retained) {
                        const auto after=read_pixels(0,retained);
                        require(!after.values.empty() && after.bitmap,"native WIC survives source release");
                        if (mode==L"retained-unload") surviving_wic.push_back(retained);
                        else require(release_wic(retained)==0,"last native WIC reference released");
                    }
                }
                ++calls[frame?1:0];
                HIMAGE image=frame ? api.XImage_LoadMemoryRect(nullptr,0,0,0,2,2) : api.XImgSrc_LoadMemoryRect(nullptr,0,0,0,2,2);
                require(image==nullptr,"empty crop rejected");
                dump(frame?"frame-empty":"source-empty",image,frame);
            }
        }
        if (mode==L"clone" || mode==L"contract" || mode==L"unload" || mode==L"retained" || mode==L"retained-unload") {
            for (bool frame:{false,true}) for (int format=0;format<3;++format) {
                void* native=create_native(format);
                HIMAGE image=frame ? api.XImage_LoadFromImage(native) : api.XImgSrc_LoadFromImage(native);
                ++calls[frame?3:2];
                change_native(native);
                destroy_native(native);
                dump(std::string(frame?"frame-clone-":"source-clone-")+std::to_string(format),image,frame);
                release(image,frame);
            }
        }
        if (mode==L"failed-native") {
            void* native=create_invalid_native();
            for (bool frame:{false,true}) {
                HIMAGE image=frame ? api.XImage_LoadFromImage(native) : api.XImgSrc_LoadFromImage(native);
                ++calls[frame?3:2];
                std::printf("OBS|failed-native|frame=%d|created=%d", frame, image!=nullptr);
                if (image) {
                    const HIMAGE source=frame?api.XImage_GetImageSrc(image):image;
                    std::printf("|size=%d,%d|bitmap=%d|wic=%d|refs=%d|file=%d",
                        api.XImgSrc_GetWidth(source),api.XImgSrc_GetHeight(source),
                        api.XImgSrc_GetGdiplusBitmap(source)!=0,api.XImgSrc_GetWicBitMap(source)!=0,
                        api.XImgSrc_GetRefCount(source),api.XImgSrc_GetFile(source)!=nullptr);
                }
                std::printf("\n");
                release(image,frame);
                require(api.XC_GetHandleCount()==baseline,"invalid-native clone cleanup");
            }
            destroy_native(native);
        }
        require(api.XC_GetHandleCount()==baseline,"registry returned to baseline");
        api.XExitXCGUI();
#ifndef IMAGE_COPY_LINKED
        require(FreeLibrary(module)!=FALSE,"free target");
        require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"),"actual unload");
#endif
        for (const auto retained:surviving_wic) {
            const auto after=read_pixels(0,retained);
            require(!after.values.empty() && after.bitmap,"native WIC remains readable after DLL unload");
            require(release_wic(retained)==0,"last WIC reference released after DLL unload");
        }
        stop_native();
        std::printf("OBS|cleanup|delta=0\n");
        for (int i=0;i<4;++i) if (calls[i]) std::printf("CALL|%s|ordinal=%d|count=%u\n",names[i],ordinals[i],calls[i]);
        std::printf("RESULT=PASS checks=%d failures=0\n",test_support::checks);
        return 0;
    } catch(const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
}

int wmain(int argc,wchar_t** argv) {
    const int cycles=argc==6 && (std::wstring(argv[4])==L"unload" || std::wstring(argv[4])==L"retained-unload") ? 9 : 1;
    for (int i=0;i<cycles;++i) { const int result=run_once(argc,argv); if(result) return result; }
    return 0;
}
