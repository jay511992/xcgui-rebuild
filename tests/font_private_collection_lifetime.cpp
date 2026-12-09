// System-only experiment: no XCGUI imports, no installed-font mutation.
// Compiled offline first. Execution remains behind the parent's native handoff.
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstdio>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace gp = Gdiplus;
namespace flat = Gdiplus::DllExports;
static const char* current_stage = "entry";
static void mark(const char* stage) {
    current_stage = stage;
    std::printf("STAGE|%s\n", stage);
    std::fflush(stdout);
}
static LONG WINAPI crash(EXCEPTION_POINTERS* info) {
    std::fprintf(stderr, "NATIVE_EXCEPTION|stage=%s|code=0x%08lX\n", current_stage,
                 info->ExceptionRecord->ExceptionCode);
    std::fflush(stderr);
    return EXCEPTION_EXECUTE_HANDLER;
}
static void need(bool ok, const char* what) {
    if (!ok) throw std::runtime_error(what);
}
static void status(gp::Status value, const char* what) {
    std::printf("STATUS|%s|%d\n", what, static_cast<int>(value));
    need(value == gp::Ok, what);
}
template<class F> static F bind(HMODULE module, const char* name) {
    auto result = reinterpret_cast<F>(GetProcAddress(module, name));
    need(result != nullptr, name);
    return result;
}
#define GP_FUNCTIONS(X) \
    X(GdipNewPrivateFontCollection) X(GdipPrivateAddFontFile) X(GdipPrivateAddMemoryFont) \
    X(GdipGetFontCollectionFamilyCount) X(GdipGetFontCollectionFamilyList) \
    X(GdipGetFamilyName) X(GdipCloneFontFamily) X(GdipCreateFont) X(GdipDeleteFont) \
    X(GdipDeleteFontFamily) X(GdipDeletePrivateFontCollection) \
    X(GdipCreateBitmapFromScan0) X(GdipGetImageGraphicsContext) X(GdipGraphicsClear) \
    X(GdipCreateSolidFill) X(GdipDrawString) X(GdipDeleteBrush) X(GdipDeleteGraphics) \
    X(GdipBitmapLockBits) X(GdipBitmapUnlockBits) X(GdipDisposeImage) X(GdipSetTextRenderingHint)
struct Api {
#define DECLARE(name) decltype(&flat::name) name = nullptr;
    GP_FUNCTIONS(DECLARE)
#undef DECLARE
    void load(HMODULE module) {
#define BIND(name) name = bind<decltype(name)>(module, #name);
        GP_FUNCTIONS(BIND)
#undef BIND
    }
};

static void draw(Api& api, gp::GpFont* font, const fs::path& output) {
    gp::GpBitmap* bitmap = nullptr;
    gp::GpGraphics* graphics = nullptr;
    gp::GpSolidFill* brush = nullptr;
    status(api.GdipCreateBitmapFromScan0(320, 100, 0, PixelFormat32bppARGB, nullptr, &bitmap), "bitmap");
    status(api.GdipGetImageGraphicsContext(bitmap, &graphics), "graphics");
    status(api.GdipGraphicsClear(graphics, 0xffffffff), "clear");
    status(api.GdipSetTextRenderingHint(graphics, gp::TextRenderingHintSingleBitPerPixelGridFit), "text-hint");
    status(api.GdipCreateSolidFill(0xff000000, &brush), "brush");
    const gp::RectF rect(4, 4, 312, 92);
    status(api.GdipDrawString(graphics, L"ABCD ABCD", 9, font, &rect, nullptr, brush), "draw");
    status(api.GdipDeleteBrush(brush), "delete-brush");
    status(api.GdipDeleteGraphics(graphics), "delete-graphics");
    const gp::Rect area(0, 0, 320, 100);
    gp::BitmapData data{};
    status(api.GdipBitmapLockBits(bitmap, &area, gp::ImageLockModeRead, PixelFormat32bppARGB, &data), "lock-bitmap");
    std::ofstream file(output, std::ios::binary);
    need(bool(file), "open full canvas");
    bool ink = false;
    for (int y = 0; y < 100; ++y) {
        auto* row = static_cast<const BYTE*>(data.Scan0) + static_cast<std::ptrdiff_t>(y) * data.Stride;
        for (int x = 0; x < 320 * 4; ++x) if (row[x] != 255) ink = true;
        file.write(reinterpret_cast<const char*>(row), 320 * 4);
    }
    need(bool(file) && ink, "complete nonblank canvas");
    status(api.GdipBitmapUnlockBits(bitmap, &data), "unlock-bitmap");
    status(api.GdipDisposeImage(bitmap), "dispose-bitmap");
}

int wmain(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    SetUnhandledExceptionFilter(crash);
    try {
        need(argc == 7, "args: font output-directory thread|hook file|memory level(0..3) safe|original-order");
        const fs::path source = fs::absolute(argv[1]), output = fs::absolute(argv[2]);
        const bool hook = std::wcscmp(argv[3], L"hook") == 0;
        need(hook || std::wcscmp(argv[3], L"thread") == 0, "notification mode");
        const bool memory = std::wcscmp(argv[4], L"memory") == 0;
        need(memory || std::wcscmp(argv[4], L"file") == 0, "source mode");
        const int level = _wtoi(argv[5]);
        need(level >= 0 && level <= 3, "bounded experiment level");
        const bool original_order = std::wcscmp(argv[6], L"original-order") == 0;
        need(original_order || std::wcscmp(argv[6], L"safe") == 0, "cleanup order");
        fs::create_directories(output);
        std::printf("CONFIG|mode=%s|source=%s|level=%d|order=%s\n", hook ? "hook" : "thread",
                    memory ? "memory" : "file", level, original_order ? "original" : "safe");
        mark("load-system-gdiplus");
        HMODULE module = LoadLibraryExW(L"gdiplus.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        need(module != nullptr, "system GDI+ loaded");
        auto startup = bind<decltype(&gp::GdiplusStartup)>(module, "GdiplusStartup");
        auto shutdown = bind<decltype(&gp::GdiplusShutdown)>(module, "GdiplusShutdown");
        Api api;
        api.load(module);
        ULONG_PTR token = 0, notification = 0;
        gp::GdiplusStartupInput input;
        input.SuppressBackgroundThread = hook ? TRUE : FALSE;
        gp::GdiplusStartupOutput notifications{};
        mark("startup");
        status(startup(&token, &input, hook ? &notifications : nullptr), "startup");
        if (hook) {
            need(notifications.NotificationHook && notifications.NotificationUnhook, "notification callbacks");
            mark("notification-hook");
            status(notifications.NotificationHook(&notification), "notification-hook");
        }
        std::vector<BYTE> bytes;
        gp::GpFontCollection* collection = nullptr;
        gp::GpFontFamily* family = nullptr;
        gp::GpFont* font = nullptr;
        mark("new-collection");
        status(api.GdipNewPrivateFontCollection(&collection), "new-collection");
        mark("add-font");
        if (memory) {
            std::ifstream file(source, std::ios::binary);
            need(bool(file), "read memory source");
            bytes.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
            need(!bytes.empty() && bytes.size() <= INT_MAX, "bounded memory font");
            status(api.GdipPrivateAddMemoryFont(collection, bytes.data(), static_cast<INT>(bytes.size())), "add-memory-font");
        } else {
            status(api.GdipPrivateAddFontFile(collection, source.c_str()), "add-file-font");
        }
        if (level >= 1) {
            mark("family");
            INT count = 0, found = 0;
            status(api.GdipGetFontCollectionFamilyCount(collection, &count), "family-count");
            need(count == 1, "exact one private family");
            gp::GpFontFamily* borrowed_family = nullptr;
            status(api.GdipGetFontCollectionFamilyList(collection, 1, &borrowed_family, &found), "family-list");
            need(found == 1 && borrowed_family, "family exists");
            // Flat enumeration returns a collection-owned family. Match the SDK's
            // FontCollection::GetFamilies: clone before taking deletion ownership.
            status(api.GdipCloneFontFamily(borrowed_family, &family), "clone-family");
            need(family != nullptr, "owned family clone reference");
            wchar_t name[LF_FACESIZE]{};
            status(api.GdipGetFamilyName(family, name, 0), "family-name");
            need(std::wcscmp(name, L"XCPriv_20261207_A") == 0, "exact private family, no fallback");
            std::printf("FAMILY|XCPriv_20261207_A\n");
        }
        if (level >= 2) {
            mark("font");
            status(api.GdipCreateFont(family, 24.0f, gp::FontStyleRegular, gp::UnitPixel, &font), "create-font");
        }
        if (level >= 3) {
            mark("draw");
            draw(api, font, output / L"canvas.bgra");
        }
        mark("destroy-font");
        if (font) status(api.GdipDeleteFont(font), "delete-font");
        if (!original_order) {
            mark("destroy-family");
            if (family) status(api.GdipDeleteFontFamily(family), "delete-family");
        }
        mark("destroy-collection");
        status(api.GdipDeletePrivateFontCollection(&collection), "delete-private-collection");
        if (original_order) {
            mark("destroy-family");
            if (family) status(api.GdipDeleteFontFamily(family), "delete-family");
        }
        mark("release-borrowed-input");
        bytes.clear(); bytes.shrink_to_fit();
        if (hook) {
            mark("notification-unhook");
            notifications.NotificationUnhook(notification);
        }
        mark("shutdown");
        shutdown(token);
        mark("unload-gdiplus");
        need(FreeLibrary(module) != FALSE, "release GDI+ reference");
        // This executable imports no GDI+ function, so a residual module is observable.
        need(GetModuleHandleW(L"gdiplus.dll") == nullptr, "actual GDI+ unload");
        mark("normal-process-exit");
        std::printf("RESULT=PASS\n");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL|stage=%s|message=%s\n", current_stage, error.what());
        return 1;
    }
}
