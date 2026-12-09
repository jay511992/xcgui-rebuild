#include "oracle_support.h"
#include <objidl.h>
#include <gdiplus.h>
#include <cstdio>
#include <cstring>
using test_support::require;
namespace fs=std::filesystem;
int wmain(int argc,wchar_t** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        require(argc==5,"args: candidate-dll fixtures backend valid|cache");
        const bool dwrite=std::wcscmp(argv[3],L"dwrite")==0;
        require(dwrite || std::wcscmp(argv[3],L"gdi")==0,"known backend");
#ifdef XCGUI_ORIGINAL_ORACLE
        require(test_support::absent(L"XCGUI_rebuilt.dll"),"original isolation");
        const fs::path dll=L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll";
        require(test_support::digest_file(dll)=="fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d","fixed original gate");
#else
        require(test_support::absent(L"XCGUI.dll"),"candidate isolation");
        const fs::path dll=fs::absolute(argv[1]);
        require(dll.filename()==L"XCGUI_rebuilt.dll","candidate only");
#endif
        HMODULE module=LoadLibraryW(dll.c_str());require(module!=nullptr,"load exact module");
        wchar_t actual[32768]{};
        require(GetModuleFileNameW(module,actual,32768) && fs::equivalent(actual,dll),"actual DLL path");
#define PROC(name) auto p_##name=reinterpret_cast<decltype(&::name)>(GetProcAddress(module,#name)); require(p_##name!=nullptr,#name)
        PROC(XInitXCGUI);PROC(XExitXCGUI);PROC(XFont_CreateFromFile);PROC(XFont_CreateFromMem);PROC(XFont_CreateFromRes);
        PROC(XFont_GetFontInfo);PROC(XFont_GetFont);PROC(XFont_Destroy);PROC(XC_GetHandleCount);
        PROC(XC_GetTextSize);PROC(XC_GetTextShowSize);PROC(XC_GetTextShowSizeEx);PROC(XC_GetTextShowRect);
#undef PROC
        require(p_XInitXCGUI(dwrite)!=FALSE,"initialize backend");
        const int baseline=p_XC_GetHandleCount();
        const fs::path fixtures=fs::absolute(argv[2]);
        if(std::wcscmp(argv[4],L"cache")==0) {
            auto good=p_XFont_CreateFromRes(301,RT_RCDATA,12,0,nullptr);require(good!=nullptr,"warm valid resource");
            SIZE warm_size{};p_XC_GetTextSize(L"ABCD",4,good,&warm_size);
            require(warm_size.cx>0 && warm_size.cy>0,"warm resource glyph metrics");
            if(!dwrite) {
                Gdiplus::Bitmap bitmap(128,64,PixelFormat32bppARGB);
                Gdiplus::Graphics graphics(&bitmap);Gdiplus::SolidBrush brush(Gdiplus::Color(255,0,0,0));
                require(graphics.DrawString(L"ABCD",4,static_cast<Gdiplus::Font*>(p_XFont_GetFont(good)),
                    Gdiplus::PointF(0,0),&brush)==Gdiplus::Ok,"warm resource real glyph rendering");
            }
            p_XFont_Destroy(good);
            std::printf("STAGE|cached-bad-resource\n");
            auto bad=p_XFont_CreateFromRes(399,RT_RCDATA,12,0,nullptr);
            std::printf("OBS|cached.present|%d\n",bad!=nullptr);
            if(bad) {font_info_ info{};p_XFont_GetFontInfo(bad,&info);std::printf("OBS|cached.family|%ls\n",info.name);p_XFont_Destroy(bad);}
#ifndef XCGUI_ORIGINAL_ORACLE
            require(!bad,"cached malformed resource rejected");
#endif
            auto recovered=p_XFont_CreateFromRes(301,RT_RCDATA,12,0,nullptr);require(recovered!=nullptr,"valid resource recovers");
            SIZE size{};p_XC_GetTextSize(L"ABCD",4,recovered,&size);require(size.cx>0 && size.cy>0,"recovery measures");
            p_XFont_Destroy(recovered);
        } else {
            require(std::wcscmp(argv[4],L"valid")==0,"known mode");
            const wchar_t* names[]={L"sfnt.ttf",L"ttc1.ttc",L"ttc2.ttc",L"cff.otf"};
            for(int index=0;index<4;++index) {
                const auto path=fixtures/names[index];if(!fs::exists(path)) continue;
                std::ifstream stream(path,std::ios::binary);std::vector<BYTE> data((std::istreambuf_iterator<char>(stream)),{});stream.close();
                for(int source=0;source<3;++source) {
                    auto font=source==0 ? p_XFont_CreateFromFile(path.c_str(),12,0) : source==1 ?
                        p_XFont_CreateFromMem(data.data(),static_cast<UINT>(data.size()),12,0) :
                        p_XFont_CreateFromRes(301+index,RT_RCDATA,12,0,nullptr);
                    std::printf("OBS|%d.%d.present|%d\n",index,source,font!=nullptr);
                    require(font!=nullptr,"legal format preserved");
                    font_info_ info{};p_XFont_GetFontInfo(font,&info);
                    std::printf("OBS|%d.%d.info|%d,%d,%ls\n",index,source,info.nSize,info.nStyle,info.name);
                    std::printf("OBS|%d.%d.native|%d\n",index,source,p_XFont_GetFont(font)!=nullptr);
                    SIZE sizes[4]{};p_XC_GetTextSize(L"ABCD",4,font,&sizes[0]);p_XC_GetTextShowSize(L"ABCD",4,font,&sizes[1]);
                    p_XC_GetTextShowSizeEx(L"ABCD",4,font,0,&sizes[2]);p_XC_GetTextShowRect(L"ABCD",4,font,0,37,&sizes[3]);
                    for(int k=0;k<4;++k) {require(sizes[k].cx>0 && sizes[k].cy>0,"legal format measured");
                        std::printf("OBS|%d.%d.measure%d|%ld,%ld\n",index,source,k,sizes[k].cx,sizes[k].cy);}
                    p_XFont_Destroy(font);require(p_XC_GetHandleCount()==baseline,"legal format handles restored");
                }
#ifndef XCGUI_ORIGINAL_ORACLE
                if(index==0 || index==1) {
                    for(int fault=0;fault<3;++fault) {
                        auto malformed=data;
                        const std::size_t at=index==1 ? (fault==0 ? 8u : 12u) : (fault==0 ? 4u : fault==1 ? 20u : 24u);
                        std::memset(malformed.data()+at,0xff,index==0 && fault==0 ? 2u : 4u);
                        require(!p_XFont_CreateFromMem(malformed.data(),static_cast<UINT>(malformed.size()),12,0),"out of bounds font directory rejected");
                    }
                }
#endif
            }
        }
        require(p_XC_GetHandleCount()==baseline,"final handles restored");
        p_XExitXCGUI();require(FreeLibrary(module) && test_support::absent(dll.filename().c_str()),"true unload");
        std::printf("RESULT=PASS checks=%d\n",test_support::checks);return 0;
    } catch(const std::exception& e) {std::fprintf(stderr,"FAIL format: %s\n",e.what());return 1;}
}
