// Native Font/query/clone ownership tests. Private file/memory/RC experiments are
// retained in PI scratch with their failures and are NOT counted as implemented.
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <bcrypt.h>
#include <string>
#include <filesystem>
#include <fstream>
#include <array>
#include <memory>
#include <stdexcept>
#include <vector>
#define wmain unused_legacy_font_entry
#include "font_test.cpp"
#undef wmain

namespace fs = std::filesystem;
static void require(bool value, const char* text) { ++checks; if (!value) { throw std::runtime_error(text); } }
static std::string digest_file(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    require(bool(file), "open pinned original");
    std::vector<BYTE> bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    BCRYPT_ALG_HANDLE alg = nullptr; BCRYPT_HASH_HANDLE hash = nullptr;
    require(BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0, "SHA256 provider");
    DWORD size = 0, got = 0;
    require(BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&size), sizeof(size), &got, 0) == 0, "SHA256 storage");
    std::vector<BYTE> object(size); std::array<BYTE,32> digest{};
    require(BCryptCreateHash(alg, &hash, object.data(), size, nullptr, 0, 0) == 0, "SHA256 create");
    const auto update = BCryptHashData(hash, bytes.data(), static_cast<ULONG>(bytes.size()), 0);
    const auto finish = BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0);
    BCryptDestroyHash(hash); BCryptCloseAlgorithmProvider(alg, 0);
    require(update == 0 && finish == 0, "SHA256 finish");
    char result[65]{};
    for (std::size_t i = 0; i < digest.size(); ++i) { sprintf_s(result + i * 2, 3, "%02x", digest[i]); }
    return result;
}
static std::uint32_t pixel_hash(const std::vector<BYTE>& bytes) {
    std::uint32_t h = 2166136261u; for (BYTE b : bytes) { h = (h ^ b) * 16777619u; } return h;
}
static std::vector<BYTE> render(const fs::path& folder, const std::string& label, Gdiplus::Font* font) {
    require(font && font->GetLastStatus() == Gdiplus::Ok, "usable native GDI+ Font");
    Gdiplus::Bitmap image(128,64,PixelFormat32bppARGB);
    Gdiplus::Graphics graphics(&image);
    require(graphics.Clear(Gdiplus::Color(255,255,255,255)) == Gdiplus::Ok, "clear controlled canvas");
    graphics.SetTextRenderingHint(Gdiplus::TextRenderingHintSingleBitPerPixelGridFit);
    Gdiplus::SolidBrush brush(Gdiplus::Color(255,0,0,0));
    require(graphics.DrawString(L"ABCD", 4, font, Gdiplus::PointF(2,2), &brush) == Gdiplus::Ok, "draw real glyphs");
    graphics.Flush(Gdiplus::FlushIntentionSync);
    Gdiplus::BitmapData data{}; Gdiplus::Rect rect(0,0,128,64);
    require(image.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) == Gdiplus::Ok, "read pixels");
    std::vector<BYTE> pixels(128*64*4);
    for (int y=0; y<64; ++y) { memcpy(pixels.data()+y*128*4, static_cast<BYTE*>(data.Scan0)+y*data.Stride,128*4); }
    image.UnlockBits(&data);
    bool ink=false; for (BYTE b : pixels) { if (b != 255) { ink=true; break; } }
    require(ink,"nonblank glyph canvas");
    std::ofstream file(folder/(label+".bgra"),std::ios::binary);
    file.write(reinterpret_cast<const char*>(pixels.data()),static_cast<std::streamsize>(pixels.size()));
    require(bool(file),"save controlled pixel evidence");
    return pixels;
}
int wmain() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    ULONG_PTR token=0; HMODULE module=nullptr;
    decltype(&XFont_GetFont) get=nullptr;
    decltype(&XFont_CreateFromFont) clone=nullptr;
    decltype(&XC_IsHXCGUI) chain=nullptr;
    try {
        Gdiplus::GdiplusStartupInput input;
        require(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok,"test GDI+ startup");
        wchar_t scratch[32768]{};
        const auto n=GetEnvironmentVariableW(L"PI_SCRATCH_DIR",scratch,32768);
        require(n>0 && n<32768 && fs::path(scratch).is_absolute(),"absolute session scratch required");
#ifdef XCGUI_ORIGINAL_ORACLE
        require(absent(L"XCGUI_rebuilt.dll"),"no rebuilt DLL in original probe");
        const fs::path original=L"I:\\xcide\\data\\XC-Module\\核心[官方]\\炫彩界面库\\x64\\XCGUI.dll";
        require(digest_file(original)=="fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d","pinned original hash");
        module=LoadLibraryW(original.c_str()); require(module!=nullptr,"load exact original");
        wchar_t loaded[32768]{}; require(GetModuleFileNameW(module,loaded,32768) && fs::equivalent(loaded,original),"loaded original path");
#define BIND(pointer,name) pointer=reinterpret_cast<decltype(pointer)>(GetProcAddress(module,#name)); require(pointer!=nullptr,#name)
        BIND(p_createex,XFont_CreateEx); BIND(p_fromhf,XFont_CreateFromHFONT);
        BIND(p_destroy,XFont_Destroy); BIND(p_addref,XFont_AddRef); BIND(p_release,XFont_Release);
        BIND(p_ref,XFont_GetRefCount); BIND(p_auto,XFont_EnableAutoDestroy); BIND(p_info,XFont_GetFontInfo);
        BIND(p_logf,XFont_GetLOGFONTW); BIND(p_type,XC_GetObjectType); BIND(p_count,XC_GetHandleCount);
        BIND(get,XFont_GetFont); BIND(clone,XFont_CreateFromFont); BIND(chain,XC_IsHXCGUI);
#undef BIND
        const auto init=reinterpret_cast<decltype(&XInitXCGUI)>(GetProcAddress(module,"XInitXCGUI"));
        require(init && init(FALSE),"initialise original once");
        const fs::path folder=fs::path(scratch)/L"font-native-oracle";
#else
        require(absent(L"XCGUI.dll"),"no original DLL in rebuilt process");
        module=GetModuleHandleW(L"XCGUI_rebuilt.dll"); require(module!=nullptr,"rebuilt DLL imported");
        wchar_t loaded[32768]{},exe[32768]{};
        require(GetModuleFileNameW(module,loaded,32768) && GetModuleFileNameW(nullptr,exe,32768) &&
                fs::equivalent(loaded,fs::path(exe).parent_path()/L"XCGUI_rebuilt.dll"),"actual current-build DLL");
        p_createex=&XFont_CreateEx; p_fromhf=&XFont_CreateFromHFONT; p_destroy=&XFont_Destroy;
        p_addref=&XFont_AddRef; p_release=&XFont_Release; p_ref=&XFont_GetRefCount;
        p_auto=&XFont_EnableAutoDestroy; p_info=&XFont_GetFontInfo; p_logf=&XFont_GetLOGFONTW;
        p_type=&XC_GetObjectType; p_count=&XC_GetHandleCount; get=&XFont_GetFont;
        clone=&XFont_CreateFromFont; chain=&XC_IsHXCGUI;
        const fs::path folder=fs::path(scratch)/L"font-native-rebuilt";
#endif
        fs::create_directories(folder); const int baseline=p_count();
        const int styles[]={0,1,2,3,4,8};
        const Gdiplus::Unit units[]={Gdiplus::UnitPixel,Gdiplus::UnitPoint};
        for (auto unit:units) { for (int style:styles) {
            auto source=std::make_unique<Gdiplus::Font>(L"Arial",20.5f,style,unit);
            const std::string label="style-"+std::to_string(style)+"-unit-"+std::to_string(int(unit));
            const auto reference=render(folder,label+"-source",source.get());
            HFONTX copied=clone(source.get()); require(copied!=nullptr,"clone succeeds");
            auto native=static_cast<Gdiplus::Font*>(get(copied));
            require(native!=nullptr && native!=source.get(),"GetFont exposes distinct native Font");
            require(p_type(copied)==84 && chain(copied,static_cast<XC_OBJECT_TYPE>(84)),"positive font hierarchy lookup");
            require(native->GetSize()==20.5f && native->GetStyle()==style && native->GetUnit()==unit,"native metrics/style/unit");
            font_info_ info{}; p_info(copied,&info);
            require(info.nSize==20 && info.nStyle==style && wcscmp(info.name,L"Arial")==0,"ABI font info, integer size truncation");
            require(render(folder,label+"-clone",native)==reference,"full clone pixel array equals source");
#ifndef XCGUI_ORIGINAL_ORACLE
            source.reset(); require(render(folder,label+"-independent",native)==reference,"clone survives caller deletion");
#endif
            std::printf("CLONE|style=%d|unit=%d|size=20.5|family=Arial|pixels=%08X\n",style,int(unit),pixel_hash(reference));
            p_destroy(copied); require(p_count()==baseline,"clone releases handle");
        } }
        HFONT caller=CreateFontW(-24,0,0,0,FW_BOLD,TRUE,FALSE,FALSE,DEFAULT_CHARSET,
                                 OUT_TT_ONLY_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH,L"Arial");
        require(caller!=nullptr,"caller GDI font"); HFONTX copied_hf=p_fromhf(caller);
        require(copied_hf!=nullptr,"HFONT contents copied");
        require(DeleteObject(caller)!=FALSE,"caller retains ownership of original HFONT");
        auto native_hf=static_cast<Gdiplus::Font*>(get(copied_hf));
        const auto hf_pixels=render(folder,"hfont-after-delete",native_hf);
        LOGFONTW lf{}; HDC dc=CreateCompatibleDC(nullptr); require(dc!=nullptr,"query DC");
        require(p_logf(copied_hf,dc,&lf) && lf.lfHeight==-24 && lf.lfWeight==FW_BOLD && lf.lfItalic,"HDC query after caller deletion");
        DeleteDC(dc); p_destroy(copied_hf); require(p_count()==baseline,"HFONT copy released");
        std::printf("HFONT|height=-24|weight=700|italic=1|pixels=%08X\n",pixel_hash(hf_pixels));
        HFONTX refs=p_createex(L"Arial",12,0); require(refs!=nullptr && p_ref(refs)==0,"initial refs");
        p_auto(refs,FALSE); p_release(refs); require(p_ref(refs)==-1,"negative ref when auto destroy disabled");
        p_addref(refs); p_addref(refs); require(p_ref(refs)==1,"increment from negative ref");
        p_auto(refs,TRUE); p_release(refs); require(p_count()==baseline,"auto destroy at zero");
        HFONTX default_auto=p_createex(L"Arial",12,0);
        require(default_auto!=nullptr,"default auto-destroy font created"); p_release(default_auto);
        require(p_count()==baseline,"auto destroy is enabled by default");
        require(clone(nullptr)==nullptr,"null native clone fails");
        std::printf("REFS|disabled=-1|after-add=1|enabled-zero-frees=1|default-auto=1|null-clone=0\n");
#ifndef XCGUI_ORIGINAL_ORACLE
        HFONTX safe=p_createex(L"Arial",12,0);
        require(safe!=nullptr,"stale-handle regression font created"); p_destroy(safe); p_destroy(safe);
        require(get(safe)==nullptr && p_count()==baseline,"destroyed handle query and repeated destroy are safe");
        require(p_logf(nullptr,nullptr,nullptr)==FALSE,"safe null LOGFONT query");
#endif
        require(absent(
#ifdef XCGUI_ORIGINAL_ORACLE
            L"XCGUI_rebuilt.dll"
#else
            L"XCGUI.dll"
#endif
        ),"end isolation");
#ifdef XCGUI_ORIGINAL_ORACLE
        FreeLibrary(module);
#endif
        Gdiplus::GdiplusShutdown(token); token=0;
        std::printf("RESULT=PASS checks=%d failures=0\n",checks); return 0;
    } catch(const std::exception& error) {
        std::fprintf(stderr,"FAIL native-font: %s\n",error.what());
        if (token) { Gdiplus::GdiplusShutdown(token); }
        return 1;
    }
}
