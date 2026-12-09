// The executable is compiled offline; execution requires the parent's GUI release.
// Observations are collected before any expected values are frozen from the original.
#include "image_file_inputs_probe.h"
#include <imm.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cwctype>
#include <iomanip>
#include <type_traits>

static_assert(std::is_same_v<funLoadFile, BOOL (CALLBACK*)(const wchar_t*)>);
namespace file_probe {
std::map<std::string, unsigned> calls;
std::map<std::string, std::string> observations;
std::vector<std::string> callbacks;
std::string stage;
unsigned checks = 0, failures = 0;
decltype(&::XShape_GetRect) shape_rect = nullptr;
#ifdef IMAGE_FILE_INPUTS_LINKED
#define DEFINE(name) Tracked<decltype(&::name)> p_##name{#name, &::name};
#else
#define DEFINE(name) Tracked<decltype(&::name)> p_##name{#name};
#endif
FILE_INPUT_APIS(DEFINE)
#undef DEFINE
static std::vector<std::pair<std::wstring, std::string>> roots;
static int callback_action = 0;
static fs::path callback_source, callback_destination;

void need(bool value, const char* message) { test_support::require(value, message); }
void check(bool value, const std::string& message) {
    ++checks;
    if (!value) { ++failures; std::printf("FAIL|%s\n", message.c_str()); }
}
std::string utf8(const std::wstring& value) {
    if (value.empty()) return {};
    const int count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    need(count > 0, "valid Unicode path");
    std::string text(static_cast<std::size_t>(count), '\0');
    need(WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()),
        text.data(), count, nullptr, nullptr) == count, "complete UTF8 path");
    return text;
}
std::string label(const wchar_t* value) {
    if (!value) return "<null>";
    std::wstring text(value);
    // Only known fixture roots are normalized. Preserve relative names, suffixes,
    // case and separators, which are part of the observable lookup contract.
    for (const auto& root : roots) {
        if (text.compare(0, root.first.size(), root.first) == 0 &&
            (text.size() == root.first.size() || text[root.first.size()] == L'\\' || text[root.first.size()] == L'/'))
            return root.second + utf8(text.substr(root.first.size()));
    }
    return utf8(text);
}
void mark(const std::string& value) { stage = value; observe(value + ".events-before", callbacks.size()); }
void file_copy(const fs::path& from, const fs::path& to) {
    need(CopyFileW(from.c_str(), to.c_str(), FALSE) != FALSE, "copy local fixture");
}
static BOOL callback_impl(const wchar_t* file, const char* identity) {
    const int action = callback_action;
    BOOL result = action == 0 ? FALSE : TRUE;
    DWORD error = 0;
    if (action == 2 || action == 3) {
        // Destination is preselected by the test, never derived from DLL input.
        SetLastError(0);
        result = CopyFileW(callback_source.c_str(), callback_destination.c_str(), action == 2);
        if (!result) error = GetLastError();
    }
    callbacks.push_back(stage + ";" + identity + ";" + label(file) + ";action=" + std::to_string(action)
        + ";result=" + std::to_string(result) + ";error=" + std::to_string(error));
    return result;
}
static BOOL CALLBACK callback_primary(const wchar_t* file) { return callback_impl(file, "primary"); }
static BOOL CALLBACK callback_secondary(const wchar_t* file) { return callback_impl(file, "secondary"); }
void callback_mode(int mode, const fs::path& source, const fs::path& destination) {
    callback_action = mode; callback_source = source; callback_destination = destination;
    p_XRes_SetLoadFileCallback(callback_primary);
}
void callback_alternate() { p_XRes_SetLoadFileCallback(callback_secondary); }
void callback_clear() { p_XRes_SetLoadFileCallback(nullptr); }

Paths::Paths(const fs::path& out, const fs::path& data) : output(out), fixtures(data) {
    wchar_t path[32768]{};
    need(GetModuleFileNameW(nullptr, path, 32768) != 0, "probe executable path");
    exe = fs::path(path).parent_path();
    need(exe.filename() == L"exe" && fs::equivalent(exe.parent_path(), output.parent_path()),
         "probe copied to this run's private exe directory");
    initial = output / "initial"; changed = output / "changed";
    a = output / "search-a"; b = output / "search-b"; callback = output / "callback";
    for (const auto& item : {std::pair<fs::path, std::string>{exe,"<exe>"}, {initial,"<initial>"},
            {changed,"<changed>"}, {a,"<search-a>"}, {b,"<search-b>"}, {callback,"<callback>"}}) {
        fs::create_directories(item.first); roots.emplace_back(item.first.wstring(), item.second);
    }
    roots.emplace_back(output.wstring(), "<output>");
    need(SetCurrentDirectoryW(initial.c_str()) != FALSE, "initial CWD");
}
void Paths::populate(const wchar_t* name, const wchar_t* extension, unsigned mask) const {
    const fs::path directories[] = {exe, initial, changed, a, b, callback};
    const wchar_t* variants[] = {L"exe", L"initial", L"changed", L"search-a", L"search-b", L"callback"};
    for (unsigned i = 0; i != 6; ++i) if (mask & (1u << i))
        file_copy(fixtures / (std::wstring(variants[i]) + extension), directories[i] / name);
}
Pair::~Pair() { reset(); }
void Pair::reset() {
    if (peer) { p_XImage_Release(peer); peer = nullptr; }
    if (frame) { p_XImage_Release(frame); frame = nullptr; }
    if (source) { p_XImgSrc_Release(source); source = nullptr; }
}
void Pair::load(int loader, const fs::path& path, int x, int y, int width, int height) {
    need(!source && !frame && loader >= 0 && loader < 4, "fresh independent source and valid loader");
    if (loader == 0) source = p_XImgSrc_LoadFile(path.c_str());
    else if (loader == 1) source = p_XImgSrc_LoadFileRect(path.c_str(), x, y, width, height);
    else if (loader == 2) frame = p_XImage_LoadFileAdaptive(path.c_str(), 2, 1, 3, 2);
    else frame = p_XImage_LoadFileRect(path.c_str(), x, y, width, height);
    if (frame) source = p_XImage_GetImageSrc(frame);
    if (source) p_XImgSrc_AddRef(source);
    if (source && !frame) frame = p_XImage_LoadSrc(source);
    if (frame) p_XImage_AddRef(frame);
    observe(stage + ".published", source != nullptr, ',', frame != nullptr);
    observe(stage + ".events-after", callbacks.size());
    if (source) {
        observe(stage + ".source-file", label(p_XImgSrc_GetFile(source)));
        observe(stage + ".frame-source-identity", p_XImage_GetImageSrc(frame) == source);
    }
}
void Pair::share() {
    need(source && !peer, "source for independent peer");
    peer = p_XImage_LoadSrc(source); need(peer != nullptr, "peer frame"); p_XImage_AddRef(peer);
}
void Pair::modify(bool via_frame, const std::string& key) {
    const std::array<std::uint32_t, 12> source_data{0xff17395bu,0x804070a0u,0xff1122ccu,0xff88aa33u,
        0xff754113u,0xffc03070u,0x402080b0u,0xff654321u,0xff204060u,0xff987612u,0xff102030u,0xffabcdefu};
    // The replacement exceeds the adaptive frame's 2/1/3/2 margins, so its
    // corners and center remain visible as well as differing from source_data.
    std::array<std::uint32_t, 48> frame_data{};
    for (unsigned y = 0; y < 6; ++y) for (unsigned x = 0; x < 8; ++x)
        frame_data[y*8+x] = ((x == 2 && y == 1 ? 0x80u : 0xffu) << 24) |
            (((31 + x*23 + y*7) % 256) << 16) | (((167 + x*11 + y*29) % 256) << 8) | ((53 + x*41 + y*13) % 256);
    mark(key);
    const BOOL result = via_frame ? p_XImage_ModifyData(frame, frame_data.data(), 8, 6) :
        p_XImgSrc_ModifyData(source, source_data.data(), 4, 3);
    observe(key + ".result", result); check(result != FALSE, key + " ModifyData");
    raw_native(key, source, frame); dimensions(key, source, frame);
    if (peer) observe(key + ".peer-size", p_XImage_GetWidth(peer), ',', p_XImage_GetHeight(peer));
}
void raw_native(const std::string& key, HIMAGE source, HIMAGE frame, bool pixels) {
    if (!source) { observe(key + ".native", "absent-source"); return; }
    const auto before = callbacks.size();
    const auto gdi = p_XImgSrc_GetGdiplusBitmap(source), wic = p_XImgSrc_GetWicBitMap(source);
    const auto fgdi = p_XImage_GetGdiplusBitmap(frame), fwic = p_XImage_GetWicBitMap(frame);
    observe(key + ".native-present", gdi != 0, ',', wic != 0, ',', fgdi != 0, ',', fwic != 0);
    observe(key + ".native-events", before, ',', callbacks.size());
    observe(key + ".native-identity", gdi == fgdi && wic == fwic);
    if (pixels) observe(key + ".native", DescribeFilePixels(gdi, wic));
}
void dimensions(const std::string& key, HIMAGE source, HIMAGE frame) {
    if (!source) return;
    mark(key + ".source-width"); const auto sw = p_XImgSrc_GetWidth(source);
    observe(stage + ".result", sw, ',', callbacks.size());
    mark(key + ".source-height"); const auto sh = p_XImgSrc_GetHeight(source);
    observe(stage + ".result", sh, ',', callbacks.size());
    mark(key + ".frame-width"); const auto fw = p_XImage_GetWidth(frame);
    observe(stage + ".result", fw, ',', callbacks.size());
    mark(key + ".frame-height"); const auto fh = p_XImage_GetHeight(frame);
    observe(stage + ".result", fh, ',', callbacks.size());
    observe(key + ".refs", p_XImgSrc_GetRefCount(source), ',', p_XImage_GetRefCount(frame));
}

static void search(const Paths& paths, const std::string& which) {
    unsigned mask = 63;
    if (which == "initial") mask = 62;
    else if (which == "changed") mask = 60;
    else if (which == "a-b" || which == "b-a" || which == "preadd") mask = 24;
    else if (which.rfind("duplicate-", 0) == 0 || which == "missing") mask = 0;
    paths.populate(L"choice.png", L".png", mask);
    if (which == "b-a") { p_XC_AddFileSearchPath(paths.b.c_str()); p_XC_AddFileSearchPath(paths.a.c_str()); }
    else { p_XC_AddFileSearchPath(paths.a.c_str()); p_XC_AddFileSearchPath(paths.b.c_str()); }
    if (which == "duplicate-exact") p_XC_AddFileSearchPath(paths.a.c_str());
    if (which == "duplicate-slash") p_XC_AddFileSearchPath((paths.a.wstring() + L"\\").c_str());
    if (which == "duplicate-case") {
        auto upper = paths.a.wstring(); std::transform(upper.begin(), upper.end(), upper.begin(), towupper);
        // Register the spelling too, so normalization keeps its suffix and distinguishes the alias.
        roots.insert(roots.begin(), {upper, "<SEARCH-A>"}); p_XC_AddFileSearchPath(upper.c_str());
    }
    need(SetCurrentDirectoryW(paths.changed.c_str()) != FALSE, "changed CWD");
    if (mask == 0) { p_XRes_EnableDelayLoad(1); callback_mode(0); }
    for (int loader = 0; loader < 4; ++loader) {
        Pair pair; mark("search.load" + std::to_string(loader));
        pair.load(loader, which == "absolute" ? paths.a / "choice.png" : fs::path("choice.png"));
        raw_native(stage + ".first", pair.source, pair.frame); dimensions("search.load" + std::to_string(loader), pair.source, pair.frame);
    }
}
static void extensions(const Paths& paths) {
    const wchar_t* names[] = {L"lower.png", L"upper.PNG", L"mixed.PnG", L"mismatch.jpg", L"noextension", L"corrupt.png"};
    for (const auto* name : names) {
        file_copy(paths.fixtures / (std::wstring(name) == L"corrupt.png" ? L"corrupt.png" : L"initial.png"), paths.a / name);
        for (int loader = 0; loader < 4; ++loader) {
            const auto key = "extension." + utf8(name) + ".load" + std::to_string(loader);
            Pair pair; mark(key); pair.load(loader, paths.a / name); raw_native(key, pair.source, pair.frame);
        }
    }
}
static void s1(const Paths& paths) {
    for (int first = 0; first < 5; ++first) {
        const auto key = "s1.first" + std::to_string(first);
        const auto file = paths.a / (key + ".png"); file_copy(paths.fixtures / "initial.png", file);
        p_XRes_EnableDelayLoad(2); callback_mode(1);
        Pair pair; mark(key + ".load"); pair.load(0, file); need(pair.source && pair.frame, "S1 valid source");
        mark(key + ".consume");
        if (first == 0) raw_native(key + ".consume", pair.source, pair.frame);
        if (first == 1) observe(key + ".value", p_XImgSrc_GetWidth(pair.source));
        if (first == 2) observe(key + ".value", p_XImgSrc_GetHeight(pair.source));
        if (first == 3) observe(key + ".value", p_XImage_GetWidth(pair.frame));
        if (first == 4) observe(key + ".value", p_XImage_GetHeight(pair.frame));
        observe(key + ".events-after", callbacks.size()); raw_native(key + ".after", pair.source, pair.frame);
    }
}
static void delay(const Paths& paths) {
    for (int loader = 0; loader < 4; ++loader) {
        {
            const auto key = "pending-clear.load" + std::to_string(loader);
            const auto file = paths.a / (key + ".png"); file_copy(paths.fixtures / "initial.png", file);
            p_XRes_EnableDelayLoad(1); callback_mode(1);
            Pair pair; mark(key + ".load"); pair.load(loader, file);
            raw_native(key + ".published", pair.source, pair.frame, false);
            callback_clear(); mark(key + ".cleared");
            observe(key + ".cleared.width", pair.source ? p_XImgSrc_GetWidth(pair.source) : -1);
            observe(key + ".cleared.events-after", callbacks.size());
            raw_native(key + ".after-clear", pair.source, pair.frame);
            callback_mode(1); callback_alternate(); mark(key + ".retry");
            observe(key + ".retry.height", pair.frame ? p_XImage_GetHeight(pair.frame) : -1);
            observe(key + ".retry.events-after", callbacks.size());
            raw_native(key + ".after-retry", pair.source, pair.frame);
        }
        for (int first = 0; first < 5; ++first) for (int mode : {-1, 0, 1}) {
            const auto key = "delay.load" + std::to_string(loader) + ".first" + std::to_string(first) + ".callback" + std::to_string(mode);
            const auto file = paths.a / (key + ".png"); file_copy(paths.fixtures / "initial.png", file);
            p_XRes_EnableDelayLoad(first == 3 ? 2 : first == 4 ? -1 : 1);
            if (mode == -1) callback_clear(); else callback_mode(mode);
            Pair pair; mark(key + ".load"); pair.load(loader, file);
            // first=0 observes raw source/frame pointers. The other four cases
            // make exactly one width/height call on their own fresh source.
            mark(key + ".first");
            if (pair.source) {
                if (first == 0) raw_native(key + ".first", pair.source, pair.frame);
                if (first == 1) observe(key + ".first.value", p_XImgSrc_GetWidth(pair.source));
                if (first == 2) observe(key + ".first.value", p_XImgSrc_GetHeight(pair.source));
                if (first == 3) observe(key + ".first.value", p_XImage_GetWidth(pair.frame));
                if (first == 4) observe(key + ".first.value", p_XImage_GetHeight(pair.frame));
                observe(key + ".first.events-after", callbacks.size());
                raw_native(key + ".after-first", pair.source, pair.frame);
                mark(key + ".retry-false"); callback_mode(0); observe(stage + ".width", p_XImgSrc_GetWidth(pair.source));
                mark(key + ".retry-true"); callback_mode(1); callback_alternate(); observe(stage + ".height", p_XImgSrc_GetHeight(pair.source));
                raw_native(key + ".after-retry", pair.source, pair.frame);
                callback_clear(); mark(key + ".cleared"); observe(stage + ".width", p_XImage_GetWidth(pair.frame));
            }
        }
        for (int action : {0, 2}) {
            const auto key = "missing.load" + std::to_string(loader) + ".action" + std::to_string(action);
            const auto file = paths.a / (key + ".png");
            p_XRes_EnableDelayLoad(1); callback_mode(action, paths.fixtures / "callback.png", file);
            Pair pair; mark(key + ".load"); pair.load(loader, file);
            raw_native(key + ".before", pair.source, pair.frame);
            dimensions(key, pair.source, pair.frame); raw_native(key + ".after", pair.source, pair.frame);
        }
        for (bool via_frame : {false, true}) for (bool loaded : {false, true}) {
            const auto key = "modify.load" + std::to_string(loader) + (via_frame ? ".frame" : ".source") + (loaded ? ".loaded" : ".pending");
            const auto file = paths.a / (key + ".bmp"); file_copy(paths.fixtures / "initial.bmp", file);
            p_XRes_EnableDelayLoad(1); callback_mode(1);
            Pair pair; mark(key + ".load"); pair.load(loader, file); if (!pair.source) continue;
            pair.share();
            p_XImage_SetScaleSize(pair.peer, 23, 19); p_XImage_SetSplitEqual(pair.peer, 2, 1);
            p_XImage_SetRotateAngle(pair.peer, 27.0f); p_XImage_EnableTranColor(pair.peer, TRUE);
            p_XImage_SetTranColorEx(pair.peer, RGB(17,34,51), BYTE{255});
            if (loaded) dimensions(key + ".preload", pair.source, pair.frame);
            mark(key + ".failed-modify");
            const auto failed = via_frame ? p_XImage_ModifyData(pair.frame, nullptr, 4, 3) : p_XImgSrc_ModifyData(pair.source, nullptr, 4, 3);
            observe(key + ".failed-result", failed); raw_native(key + ".failed", pair.source, pair.frame);
            pair.modify(via_frame, key + ".success");
            observe(key + ".label", label(p_XImgSrc_GetFile(pair.source)));
            p_XRes_EnableDelayLoad(0); dimensions(key + ".disabled", pair.source, pair.frame);
            p_XRes_EnableDelayLoad(1); callback_mode(3, paths.fixtures / "changed.bmp", file);
            dimensions(key + ".enabled", pair.source, pair.frame); raw_native(key + ".final", pair.source, pair.frame);
        }
        {
            const auto key = "toggle.load" + std::to_string(loader);
            const auto file = paths.a / (key + ".png"); file_copy(paths.fixtures / "initial.png", file);
            p_XRes_EnableDelayLoad(1); callback_mode(1); Pair pair; mark(key + ".load"); pair.load(loader, file);
            p_XRes_EnableDelayLoad(0); dimensions(key + ".disabled", pair.source, pair.frame);
            p_XRes_EnableDelayLoad(1); dimensions(key + ".enabled", pair.source, pair.frame);
            raw_native(key + ".final", pair.source, pair.frame);
        }
    }
}
static void crop(const Paths& paths) {
    const int rectangles[][4] = {{2,1,7,5},{-2,1,7,5},{2,-1,7,5},{14,8,7,5},{20,20,3,2},
        {0,0,0,5},{0,0,5,0},{0,0,-1,5},{0,0,5,-1}};
    for (int loader : {1,3}) for (int index = 0; index < 9; ++index) {
        const auto key = "crop.load" + std::to_string(loader) + ".rect" + std::to_string(index);
        const auto file = paths.a / (key + ".png"); file_copy(paths.fixtures / "initial.png", file);
        Pair pair; mark(key); const auto& r = rectangles[index]; pair.load(loader, file, r[0],r[1],r[2],r[3]);
        raw_native(key, pair.source, pair.frame); dimensions(key, pair.source, pair.frame);
    }
}
static void lock_attempt(const fs::path& file, int operation, const std::string& key, const Paths& paths) {
    SetLastError(0); BOOL success = FALSE;
    const auto moved = file.wstring() + L".moved";
    if (operation == 0) success = DeleteFileW(file.c_str());
    else if (operation == 1) success = MoveFileW(file.c_str(), moved.c_str());
    else success = CopyFileW((paths.fixtures / "changed.png").c_str(), file.c_str(), FALSE);
    const auto error = success ? 0 : GetLastError();
    observe(key, success, ',', error);
    if (success && operation == 1) need(MoveFileW(moved.c_str(), file.c_str()) != FALSE, "restore renamed fixture");
    if (success && operation == 0) file_copy(paths.fixtures / "initial.png", file);
}
static void locks(const Paths& paths, bool wic) {
    for (int loader = 0; loader < 4; ++loader) for (int operation = 0; operation < 3; ++operation) {
        const auto key = "lock.load" + std::to_string(loader) + ".op" + std::to_string(operation);
        const auto file = paths.a / (key + ".png"); file_copy(paths.fixtures / "initial.png", file);
        p_XRes_EnableDelayLoad(0); callback_clear(); Pair pair; mark(key + ".load"); pair.load(loader, file);
        need(pair.source != nullptr, "valid file for lock experiment");
        lock_attempt(file, operation, key + ".before-pixels", paths);
        raw_native(key + ".decoded", pair.source, pair.frame);
        lock_attempt(file, operation, key + ".after-pixels", paths);
        const auto held = wic ? p_XImgSrc_GetWicBitMap(pair.source) : 0;
        if (held) RetainFileWic(held);
        pair.reset(); lock_attempt(file, operation, key + ".source-destroyed", paths);
        if (held) {
            observe(key + ".retained-pixels", DescribeFilePixels(0, held));
            observe(key + ".release-native", ReleaseFileWic(held));
        }
        lock_attempt(file, operation, key + ".released", paths);
        const auto cleanup = DeleteFileW(file.c_str()); observe(key + ".cleanup", cleanup);
        check(cleanup != FALSE, key + " final file release");
    }
    for (int loader : {0, 2}) for (int first : {0, 1}) for (int operation = 0; operation < 3; ++operation) {
        const auto key = "lock-delayed.load" + std::to_string(loader) + ".first" + std::to_string(first) + ".op" + std::to_string(operation);
        const auto file = paths.a / (key + ".png"); file_copy(paths.fixtures / "initial.png", file);
        p_XRes_EnableDelayLoad(1); callback_mode(1);
        Pair pair; mark(key + ".load"); pair.load(loader, file); need(pair.source && pair.frame, "delayed lock source");
        lock_attempt(file, operation, key + ".published", paths);
        raw_native(key + ".observer", pair.source, pair.frame, false);
        lock_attempt(file, operation, key + ".after-observer", paths);
        mark(key + ".consume");
        if (first == 0) observe(key + ".first.width", p_XImgSrc_GetWidth(pair.source));
        else paint_file_lock(pair, key);
        observe(key + ".consume.events-after", callbacks.size());
        raw_native(key + ".decoded", pair.source, pair.frame);
        lock_attempt(file, operation, key + ".after-decode", paths);
        if (pair.peer) { p_XImage_Release(pair.peer); pair.peer = nullptr; }
        p_XImage_Release(pair.frame); pair.frame = nullptr;
        lock_attempt(file, operation, key + ".frames-released", paths);
        const auto held = wic ? p_XImgSrc_GetWicBitMap(pair.source) : 0;
        if (held) RetainFileWic(held);
        pair.reset(); lock_attempt(file, operation, key + ".source-released", paths);
        if (held) {
            observe(key + ".retained-pixels", DescribeFilePixels(0, held));
            observe(key + ".release-native", ReleaseFileWic(held));
        }
        lock_attempt(file, operation, key + ".released", paths);
        p_XRes_EnableDelayLoad(0); callback_clear();
        { Pair replacement; mark(key + ".replacement"); replacement.load(loader, file);
          raw_native(key + ".replacement", replacement.source, replacement.frame); }
        const auto cleanup = DeleteFileW(file.c_str()); observe(key + ".cleanup", cleanup);
        check(cleanup != FALSE, key + " complete delayed release");
    }
}
static void template_content(const std::string& key, HTEMP temp) {
    observe(key + ".present", temp != nullptr);
    if (!temp) return;
    const auto count = p_XTemp_List_GetCount(temp); observe(key + ".columns", count);
    for (int i = 0; i < count; ++i) {
        auto node = p_XTemp_List_GetNode(temp, i); need(node != nullptr, "template column");
        observe(key + ".column" + std::to_string(i), node != nullptr);
    }
    check(p_XTemp_Destroy(temp) != FALSE, key + " template destroyed");
}
static void template_load(const std::string& key, const fs::path& file) {
    mark(key + ".ordinary"); template_content(key + ".ordinary", p_XTemp_Load(listItemTemp_type_list_item, file.c_str()));
    HTEMP item = nullptr, header = nullptr; mark(key + ".ex");
    observe(key + ".ex-result", p_XTemp_LoadEx(listItemTemp_type_list, file.c_str(), &item, &header));
    template_content(key + ".item", item); template_content(key + ".header", header);
}
static void templates_before(const Paths& paths) {
    check(p_XC_IsInit() == FALSE, "templates before graphical initialization");
    file_copy(paths.fixtures / "initial.xml", paths.initial / "preinit.xml");
    template_load("template.preinit-absolute", paths.initial / "preinit.xml");
    template_load("template.preinit-relative", "preinit.xml");
}
static void templates_after(const Paths& paths) {
    paths.populate(L"choice.xml", L".xml", 63); p_XC_AddFileSearchPath(paths.a.c_str()); p_XC_AddFileSearchPath(paths.b.c_str());
    need(SetCurrentDirectoryW(paths.changed.c_str()) != FALSE, "template changed CWD");
    template_load("template.search", "choice.xml"); template_load("template.absolute", paths.a / "choice.xml");
    p_XRes_EnableDelayLoad(1); callback_mode(0);
    template_load("template.callback-false", paths.callback / "missing.xml");
    const auto ordinary = paths.callback / "created-ordinary.xml", ex = paths.callback / "created-ex.xml";
    need(!fs::exists(ordinary) && !fs::exists(ex), "independent initially absent callback templates");
    callback_mode(2, paths.fixtures / "callback.xml", ordinary); mark("template.callback-create.ordinary");
    template_content("template.callback-create.ordinary", p_XTemp_Load(listItemTemp_type_list_item, ordinary.c_str()));
    callback_mode(2, paths.fixtures / "callback.xml", ex); mark("template.callback-create.ex");
    HTEMP item = nullptr, header = nullptr;
    observe("template.callback-create.ex-result", p_XTemp_LoadEx(listItemTemp_type_list, ex.c_str(), &item, &header));
    template_content("template.callback-create.item", item); template_content("template.callback-create.header", header);
    callback_clear(); template_load("template.corrupt", paths.fixtures / "corrupt.xml");
}
static void lifecycle_first(const Paths& paths) {
    file_copy(paths.fixtures / "search-a.png", paths.a / "remember.png");
    file_copy(paths.fixtures / "initial.png", paths.initial / "cwd.png");
    p_XC_AddFileSearchPath(paths.a.c_str()); p_XRes_EnableDelayLoad(2); callback_mode(1);
    Pair pair; mark("life.first"); pair.load(0, "remember.png"); raw_native("life.first", pair.source, pair.frame);
}
static void lifecycle_again(const std::string& key) {
    Pair pair; mark(key + ".search"); pair.load(0, "remember.png"); raw_native(key + ".raw", pair.source, pair.frame);
    dimensions(key, pair.source, pair.frame); raw_native(key + ".after", pair.source, pair.frame);
    Pair cwd; mark(key + ".old-cwd"); cwd.load(0, "cwd.png"); dimensions(key + ".cwd", cwd.source, cwd.frame);
    raw_native(key + ".cwd-final", cwd.source, cwd.frame);
}
static void reload_defaults(const Paths& paths) {
    { Pair absolute; mark("reload.default-delay"); absolute.load(0, paths.a / "remember.png");
      raw_native("reload.default-delay.before", absolute.source, absolute.frame);
      dimensions("reload.default-delay", absolute.source, absolute.frame);
      raw_native("reload.default-delay.after", absolute.source, absolute.frame); }
    p_XRes_EnableDelayLoad(1);
    { Pair missing; mark("reload.old-callback"); missing.load(0, paths.a / "reload-missing.png");
      dimensions("reload.old-callback", missing.source, missing.frame);
      observe("reload.old-callback.consume.events-after", callbacks.size());
      raw_native("reload.old-callback.after", missing.source, missing.frame); }
    const auto file = paths.a / "reload-positive.png";
    callback_mode(3, paths.fixtures / "callback.png", file); callback_alternate();
    { Pair positive; mark("reload.new-callback"); positive.load(0, file);
      dimensions("reload.new-callback", positive.source, positive.frame);
      observe("reload.new-callback.consume.events-after", callbacks.size());
      raw_native("reload.new-callback.after", positive.source, positive.frame); }
    callback_clear(); p_XRes_EnableDelayLoad(0);
}

static std::string json_text(const std::string& value) {
    std::ostringstream out; out << '"';
    for (const unsigned char c : value) {
        if (c == '"' || c == '\\') out << '\\' << c;
        else if (c < 0x20) out << "\\u" << std::hex << std::setfill('0') << std::setw(4) << unsigned(c) << std::dec;
        else out << c;
    }
    out << '"'; return out.str();
}
static void receipt(const fs::path& output, const std::string& role, const std::string& suite, bool wic,
                    bool unloaded, bool gate, unsigned lifecycle_unloads) {
    if (output.empty()) return;
    std::ofstream file(output / "receipt.json");
    file << "{\n\"schema\":1,\"status\":\"" << (failures ? "FAIL" : "PASS") << "\",\"role\":" << json_text(role)
         << ",\"suite\":" << json_text(suite) << ",\"backend\":\"" << (wic ? "wic" : "gdi") << "\",\"checks\":" << checks
         << ",\"failures\":" << failures << ",\"unloaded\":" << (unloaded ? "true" : "false")
         << ",\"lifecycle_unloads\":" << lifecycle_unloads << ",\"original_gate\":"
         << (gate ? "\"fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d\"" : "null")
         << ",\"ordinals\":{\"XC_AddFileSearchPath\":312,\"XRes_EnableDelayLoad\":1457,\"XRes_SetLoadFileCallback\":1464,"
            "\"XImgSrc_LoadFile\":997,\"XImgSrc_LoadFileRect\":998,\"XImage_LoadFileAdaptive\":956,\"XImage_LoadFileRect\":957}"
         << ",\"observations\":{";
    bool first = true;
    for (const auto& item : observations) {
        file << (first ? "" : ",") << '\n' << json_text(item.first) << ':' << json_text(item.second); first = false;
    }
    file << "\n},\"callbacks\":["; first = true;
    for (const auto& event : callbacks) { file << (first ? "" : ",") << '\n' << json_text(event); first = false; }
    file << "\n],\"calls\":{"; first = true;
    for (const auto& item : calls) { file << (first ? "" : ",") << '\n' << json_text(item.first) << ':' << item.second; first = false; }
    file << "\n}}\n"; need(bool(file), "receipt saved");
}
static void bind(HMODULE module, bool original) {
#ifndef IMAGE_FILE_INPUTS_LINKED
#define LOAD(name) p_##name.fn = reinterpret_cast<decltype(p_##name.fn)>(GetProcAddress(module, #name)); need(p_##name.fn != nullptr, "missing " #name);
    FILE_INPUT_APIS(LOAD)
#undef LOAD
#endif
    for (const auto& item : {std::pair<const char*, int>{"XC_AddFileSearchPath",312},{"XRes_EnableDelayLoad",1457},
        {"XRes_SetLoadFileCallback",1464},{"XImgSrc_LoadFile",997},{"XImgSrc_LoadFileRect",998},
        {"XImage_LoadFileAdaptive",956},{"XImage_LoadFileRect",957}}) {
        const auto symbol = GetProcAddress(module, item.first);
        need(symbol && symbol == GetProcAddress(module, MAKEINTRESOURCEA(item.second)), "seven fixed original ordinals");
    }
    if (original) {
        shape_rect = reinterpret_cast<decltype(shape_rect)>(GetProcAddress(module, "XShape_GetRect"));
        auto suppress = reinterpret_cast<decltype(&::XC_EnableErrorMessageBox)>(GetProcAddress(module, "XC_EnableErrorMessageBox"));
        need(shape_rect && suppress, "original observation functions"); suppress(FALSE);
    } else shape_rect = reinterpret_cast<decltype(shape_rect)>(p_XEle_GetRect.fn);
}
} // namespace file_probe

int wmain(int argc, wchar_t** argv) {
    using namespace file_probe;
    setvbuf(stdout, nullptr, _IONBF, 0);
    HMODULE module = nullptr; bool initialized = false, com = false, wic = false, unloaded = false, gate = false;
    unsigned lifecycle_unloads = 0;
    fs::path output, dll, old_cwd = fs::current_path(); std::string role = "rebuilt", suite;
    try {
        need(argc == 6, "<absolute-dll> <new-output> <gdi|wic> <fixtures> <suite-or-render-case>");
        dll = argv[1]; need(dll.is_absolute(), "absolute DLL");
        output = fs::absolute(argv[2]); need(!fs::exists(output), "preserve existing output"); fs::create_directories(output);
        suite = utf8(argv[5]); wic = std::wstring(argv[3]) == L"wic";
        need(wic || std::wstring(argv[3]) == L"gdi", "known backend");
        const Paths paths(output, fs::absolute(argv[4]));
        const bool original = _wcsicmp(dll.filename().c_str(), L"XCGUI.dll") == 0;
#ifdef IMAGE_FILE_INPUTS_LINKED
        need(!original && test_support::absent(L"XCGUI.dll"), "linked original isolation"); role = "linked";
        module = GetModuleHandleW(L"XCGUI_rebuilt.dll");
        wchar_t actual[32768]{};
        need(module && GetModuleFileNameW(module, actual, 32768) && fs::equivalent(dll, actual), "actual linked package DLL");
        need(suite != "reload", "reload is a dynamic consumer case");
#else
        need(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "isolated target process");
        if (original) {
            role = "original";
            need(test_support::digest_file(dll) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "fixed original gate"); gate = true;
            std::puts("ORIGINAL_LOAD|sha256=fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d");
        }
        module = LoadLibraryW(dll.c_str()); need(module != nullptr, "target DLL loaded");
#endif
        bind(module, original);
        if (suite == "templates") templates_before(paths);
        if (suite == "search-preadd") p_XC_AddFileSearchPath(paths.a.c_str());
        ImmDisableIME(GetCurrentThreadId()); need(InitializeFileConsumerCom(), "consumer COM"); com = true;
        need(p_XInitXCGUI(wic) != FALSE, "graphics initialization"); initialized = true;
        observe("backend.is-d2d", p_XC_IsEnableD2D()); check((p_XC_IsEnableD2D() != FALSE) == wic, "actual backend");
        const auto baseline = p_XC_GetHandleCount();
        if (suite.rfind("search-", 0) == 0) search(paths, suite.substr(7));
        else if (suite == "extensions") extensions(paths);
        else if (suite == "s1") s1(paths);
        else if (suite == "delay") delay(paths);
        else if (suite == "crop") crop(paths);
        else if (suite == "locks") locks(paths, wic);
        else if (suite == "templates") templates_after(paths);
        else if (suite == "lifecycle" || suite == "reload") {
            lifecycle_first(paths); check(p_XC_GetHandleCount() == baseline, "safe lifecycle destruction order");
            p_XExitXCGUI(); initialized = false;
            need(SetCurrentDirectoryW(paths.changed.c_str()) != FALSE, "next lifecycle CWD");
            if (suite == "reload") {
#ifndef IMAGE_FILE_INPUTS_LINKED
                need(FreeLibrary(module) && test_support::absent(dll.filename().c_str()), "real lifecycle DLL unload");
                module = nullptr; ++lifecycle_unloads;
                module = LoadLibraryW(dll.c_str()); need(module != nullptr, "fresh module reload"); bind(module, original);
#endif
            }
            need(p_XInitXCGUI(wic) != FALSE, "second graphics lifetime"); initialized = true;
            if (suite == "reload") reload_defaults(paths);
            lifecycle_again(suite == "reload" ? "life.reloaded" : "life.reinit");
        } else {
            bool found = false;
            for (bool clip : {false,true}) for (const auto& scene : file_inputs::scenes(clip)) if (scene.name == suite) {
                render_file_scene(paths, scene); found = true;
            }
            need(found, "known immutable suite or render scene");
        }
        observe("cleanup.registry-delta", p_XC_GetHandleCount() - baseline);
        check(p_XC_GetHandleCount() == baseline, "all source/frame/template/window handles recovered");
    } catch (const std::exception& error) { ++failures; std::printf("ERROR|%s\n", error.what()); }
    if (initialized) p_XExitXCGUI();
#ifdef IMAGE_FILE_INPUTS_LINKED
    check(module && !test_support::absent(L"XCGUI_rebuilt.dll"), "linked DLL remains mapped");
#else
    if (module) { unloaded = FreeLibrary(module) && test_support::absent(dll.filename().c_str()); check(unloaded, "real final DLL unload"); }
#endif
    if (com) UninitializeFileConsumerCom();
    fs::current_path(old_cwd);
    receipt(output, role, suite, wic, unloaded, gate, lifecycle_unloads);
    std::printf("RESULT=%s|checks=%u|failures=%u|callbacks=%zu\n", failures ? "FAIL" : "PASS", checks, failures, callbacks.size());
    return failures ? 1 : 0;
}
