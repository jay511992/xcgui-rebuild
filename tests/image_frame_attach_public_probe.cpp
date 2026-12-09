// Public-only probe. This executable is prepared offline; running it requires
// the owner's explicit GUI/native transfer. Expectations are collected later.
#include "xcgui_rebuild.h"
#include "xcgui_undocumented.h"
#include "oracle_support.h"
#include "image_frame_attach_cases.h"
#include "image_file_inputs_native.h"
#include <imm.h>
#include <objidl.h>
#include <gdiplus.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <iomanip>
#include <map>
#include <sstream>
#include <type_traits>

#define ATTACH_APIS(X) \
 X(XInitXCGUI) X(XExitXCGUI) X(XC_IsEnableD2D) X(XC_GetHandleCount) X(XObj_GetTypeBase) \
 X(XImgSrc_LoadFromData) X(XImgSrc_AddRef) X(XImgSrc_Release) X(XImgSrc_Destroy) X(XImgSrc_GetRefCount) \
 X(XImgSrc_GetGdiplusBitmap) X(XImgSrc_GetWicBitMap) X(XImage_LoadSrc) X(XImage_GetImageSrc) \
 X(XImage_AddRef) X(XImage_GetRefCount) X(XImage_EnableAutoDestroy) X(XImage_Destroy) \
 X(XImage_GetWidth) X(XImage_GetHeight) X(XImage_GetGdiplusBitmap) X(XImage_GetWicBitMap)

namespace {
namespace fs = std::filesystem;
std::map<std::string, unsigned> calls;
std::map<std::string, std::string> observations, raw;
std::map<std::string, std::string> fixture_runtime, resource_stages;
unsigned checks = 0, failures = 0;
template<class F> struct Tracked {
    const char* name;
    F fn = nullptr;
    template<class... A> auto operator()(A... args) const -> decltype(fn(args...)) {
        ++calls[name]; return fn(args...);
    }
};
#ifdef IMAGE_FRAME_ATTACH_LINKED
#define DEFINE(name) Tracked<decltype(&::name)> p_##name{#name, &::name};
#else
#define DEFINE(name) Tracked<decltype(&::name)> p_##name{#name};
#endif
ATTACH_APIS(DEFINE)
#undef DEFINE
using Attach = void (WINAPI*)(HIMAGE*, HIMAGE);
static_assert(std::is_same_v<Attach, decltype(&ImgFrame_Attach)>);
Attach named = nullptr, ordinal = nullptr;
void need(bool value, const char* message) { test_support::require(value, message); }
void check(bool value, const char* message) {
    ++checks;
    if (!value) { ++failures; std::printf("FAIL|%s\n", message); }
}
void resource_stage(const char* name) {
    GdiFlush();
    resource_stages[name] = "gdi=" + std::to_string(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS)) +
        ";user=" + std::to_string(GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS));
}
BOOL CALLBACK count_hook_window(HWND window, LPARAM data) {
    DWORD pid = 0; GetWindowThreadProcessId(window, &pid);
    if (pid == GetCurrentProcessId()) {
        wchar_t name[256]{}; GetClassNameW(window, name, 256);
        if (std::wcscmp(name, L"GDI+ Hook Window Class") == 0) ++*reinterpret_cast<unsigned*>(data);
    }
    return TRUE;
}
unsigned hook_windows() {
    unsigned count = 0;
    EnumWindows(count_hook_window, reinterpret_cast<LPARAM>(&count));
    HWND child = nullptr;
    while ((child = FindWindowExW(HWND_MESSAGE, child, nullptr, nullptr)) != nullptr)
        count_hook_window(child, reinterpret_cast<LPARAM>(&count));
    return count;
}
struct FixtureRuntime {
    Gdiplus::GdiplusStartupOutput output{};
    ULONG_PTR startup_token = 0, hook_token = 0;
    bool hooked = false;
    void start() {
        fixture_runtime["premise"] = "caller-sync-notifications-v1";
        // Same caller-owned synchronous notification fixture as the repository's
        // publication tests. Startup's default worker is otherwise asynchronous.
        const Gdiplus::GdiplusStartupInput input(nullptr, TRUE, FALSE);
        need(Gdiplus::GdiplusStartup(&startup_token, &input, &output) == Gdiplus::Ok, "fixture GDI+ startup");
        fixture_runtime["startup"] = "1";
        need(output.NotificationHook && output.NotificationUnhook &&
             output.NotificationHook(&hook_token) == Gdiplus::Ok, "fixture synchronous notifications");
        hooked = true; fixture_runtime["hook"] = "1";
        resource_stage("fixture-hooked");
    }
    void stop() {
        if (hooked) {
            output.NotificationUnhook(hook_token); hooked = false;
            fixture_runtime["unhook"] = "1"; resource_stage("fixture-unhooked");
        }
        if (startup_token) {
            Gdiplus::GdiplusShutdown(startup_token); startup_token = 0;
            fixture_runtime["shutdown"] = "1"; resource_stage("fixture-shutdown");
        }
        const auto remaining = hook_windows();
        fixture_runtime["remaining-hook-windows"] = std::to_string(remaining);
        check(remaining == 0, "test-owned GDI+ hook windows recovered");
    }
};
template<class... A> void observe(const std::string& key, A... args) {
    std::ostringstream stream; ((stream << args), ...);
    need(observations.emplace(key, stream.str()).second, "unique observation");
}
std::string hex64(std::uint64_t value) {
    std::ostringstream stream;
    stream << std::hex << std::setfill('0') << std::setw(16) << value;
    return stream.str();
}
std::uint64_t bits(HIMAGE handle) { return reinterpret_cast<std::uintptr_t>(handle); }
HIMAGE alias(HIMAGE value) { return reinterpret_cast<HIMAGE>(bits(value) | 0x0000000100000000ull); }
constexpr std::uint64_t before_guard = 0x1248ace0d159bf37ull, after_guard = 0xfedcba9876543210ull;
struct GuardedSlot { std::uint64_t before = before_guard; HIMAGE value = nullptr; std::uint64_t after = after_guard; };
static_assert(offsetof(GuardedSlot, value) == 8 && offsetof(GuardedSlot, after) == 16 && sizeof(GuardedSlot) == 24);

struct Fixture {
    HIMAGE source_a = nullptr, source_b = nullptr, a = nullptr, b = nullptr;
    std::intptr_t held_gdi = 0, held_wic = 0;
    bool source_hold = false;
    std::map<std::intptr_t, unsigned> natives;

    int type(HIMAGE value) { return static_cast<int>(p_XObj_GetTypeBase(value)); }
    unsigned native_id(std::intptr_t value) {
        if (!value) return 0;
        return natives.emplace(value, static_cast<unsigned>(natives.size() + 1)).first->second;
    }
    std::string token(HIMAGE value) const {
        if (!value) return "zero";
        const std::pair<HIMAGE, const char*> known[] = {{a,"a"},{b,"b"},{source_a,"source_a"},{source_b,"source_b"}};
        for (const auto& item : known) if (static_cast<std::uint32_t>(bits(value)) == static_cast<std::uint32_t>(bits(item.first)))
            return std::string(item.second) + ":" + hex64(bits(value) & 0xffffffff00000000ull);
        return "literal:" + hex64(bits(value));
    }
    HIMAGE value(attach_cases::Value input) const {
        using attach_cases::Value;
        switch (input) {
        case Value::zero: return nullptr;
        case Value::a: return a;
        case Value::b: return b;
        case Value::alias_a: return alias(a);
        case Value::source: return source_a;
        case Value::alias_source: return alias(source_a);
        case Value::invalid: return reinterpret_cast<HIMAGE>(0x000000007fffffffull);
        }
        throw std::runtime_error("known input");
    }
    void setup(const attach_cases::Case& item, bool wic) {
        constexpr std::array<std::uint32_t, 6> pixels_a{{0xff17395b,0x804070a0,0xff1122cc,0xff88aa33,0x402080b0,0xffabcdef}};
        constexpr std::array<std::uint32_t, 6> pixels_b{{0xffcc8822,0xff091827,0x80a06020,0xff987654,0xff203040,0x406080a0}};
        source_a = p_XImgSrc_LoadFromData(pixels_a.data(), 3, 2); need(source_a != nullptr, "source A");
        source_b = item.shared ? source_a : p_XImgSrc_LoadFromData(pixels_b.data(), 3, 2);
        need(source_b != nullptr, "source B");
        a = p_XImage_LoadSrc(source_a); b = p_XImage_LoadSrc(source_b); need(a && b, "two frames");
        for (int i = 0; i < item.a_refs; ++i) p_XImage_AddRef(a);
        p_XImage_EnableAutoDestroy(a, item.a_auto);
        raw["handle.a"] = hex64(bits(a)); raw["handle.b"] = hex64(bits(b));
        raw["handle.source_a"] = hex64(bits(source_a)); raw["handle.source_b"] = hex64(bits(source_b));
        if (item.external_native) {
            held_gdi = p_XImgSrc_GetGdiplusBitmap(source_a); held_wic = p_XImgSrc_GetWicBitMap(source_a);
            if (wic) RetainFileWic(held_wic);
            else { p_XImgSrc_AddRef(source_a); source_hold = true; }
            observe("external.before", DescribeFilePixels(held_gdi, held_wic));
            observe("external.hold", wic ? "IWICBitmapSource::AddRef" : "XImgSrc_AddRef");
        }
        if (item.destroy_a) p_XImage_Destroy(a);
    }
    void snapshot(const std::string& phase, const GuardedSlot& slot) {
        raw[phase + ".slot"] = hex64(bits(slot.value));
        raw[phase + ".guard-before"] = hex64(slot.before); raw[phase + ".guard-after"] = hex64(slot.after);
        observe(phase + ".slot", token(slot.value));
        observe(phase + ".guards", slot.before == before_guard, ',', slot.after == after_guard);
        check(slot.before == before_guard && slot.after == after_guard, "slot guards intact");
        const std::pair<HIMAGE, const char*> handles[] = {{a,"a"},{b,"b"},{source_a,"source_a"},{source_b,"source_b"}};
        for (const auto& object : handles) {
            const auto key = phase + "." + object.second;
            const int kind = type(object.first);
            observe(key + ".type", kind);
            if (kind == 88) observe(key + ".refs", p_XImage_GetRefCount(object.first));
            else if (kind == 82) observe(key + ".refs", p_XImgSrc_GetRefCount(object.first));
            else observe(key + ".refs", "dead");
        }
        const int slot_type = type(slot.value);
        observe(phase + ".slot-type", slot_type);
        if (slot_type == 88) {
            const auto source = p_XImage_GetImageSrc(slot.value);
            observe(phase + ".slot-source", token(source));
            observe(phase + ".size", p_XImage_GetWidth(slot.value), ',', p_XImage_GetHeight(slot.value));
            const auto gdi = p_XImage_GetGdiplusBitmap(slot.value), wic = p_XImage_GetWicBitMap(slot.value);
            raw[phase + ".native-gdi"] = hex64(static_cast<std::uint64_t>(gdi));
            raw[phase + ".native-wic"] = hex64(static_cast<std::uint64_t>(wic));
            observe(phase + ".native-id", native_id(gdi ? gdi : wic));
            observe(phase + ".native-source-identity", gdi == p_XImgSrc_GetGdiplusBitmap(source) && wic == p_XImgSrc_GetWicBitMap(source));
            observe(phase + ".pixels", DescribeFilePixels(gdi, wic));
        }
    }
    void cleanup() {
        if (a && type(a) == 88) p_XImage_Destroy(a);
        if (b && type(b) == 88) p_XImage_Destroy(b);
        if (held_gdi || held_wic) {
            observe("external.after-frames", DescribeFilePixels(held_gdi, held_wic));
            observe("external.source-type", type(source_a));
            if (held_wic) observe("external.native-release", ReleaseFileWic(held_wic));
            if (source_hold) { p_XImgSrc_Release(source_a); source_hold = false; }
            held_gdi = held_wic = 0;
        }
        if (source_a && type(source_a) == 82) p_XImgSrc_Destroy(source_a);
        if (source_b != source_a && source_b && type(source_b) == 82) p_XImgSrc_Destroy(source_b);
    }
};
void attach(const char* phase, GuardedSlot& slot, HIMAGE value, bool by_ordinal) {
    raw[std::string(phase) + ".input"] = hex64(bits(value));
    ++calls[by_ordinal ? "ImgFrame_Attach@22" : "ImgFrame_Attach"];
#ifdef IMAGE_FRAME_ATTACH_LINKED
    if (!by_ordinal) { ::ImgFrame_Attach(&slot.value, value); return; }
#endif
    (by_ordinal ? ordinal : named)(&slot.value, value);
}
std::string quote(const std::string& text) {
    std::ostringstream out; out << '"';
    for (const unsigned char c : text) {
        if (c == '"' || c == '\\') out << '\\' << c;
        else if (c < 0x20) out << "\\u" << std::hex << std::setfill('0') << std::setw(4) << unsigned(c) << std::dec;
        else out << c;
    }
    out << '"'; return out.str();
}
template<class T> void mapping(std::ostream& out, const std::map<std::string, T>& values) {
    out << '{'; bool first = true;
    for (const auto& item : values) {
        out << (first ? "" : ",") << '\n' << quote(item.first) << ':';
        if constexpr (std::is_same_v<T, std::string>) out << quote(item.second); else out << item.second;
        first = false;
    }
    out << '\n' << '}';
}
void bind(HMODULE module, bool original) {
#ifndef IMAGE_FRAME_ATTACH_LINKED
#define LOAD(name) p_##name.fn = reinterpret_cast<decltype(p_##name.fn)>(GetProcAddress(module, #name)); need(p_##name.fn != nullptr, "missing " #name);
    ATTACH_APIS(LOAD)
#undef LOAD
#endif
    named = reinterpret_cast<Attach>(GetProcAddress(module, "ImgFrame_Attach"));
    ordinal = reinterpret_cast<Attach>(GetProcAddress(module, MAKEINTRESOURCEA(22)));
    need(named && named == ordinal, "ImgFrame_Attach name/ordinal22 identical");
    if (original) {
        auto suppress = reinterpret_cast<decltype(&XC_EnableErrorMessageBox)>(GetProcAddress(module, "XC_EnableErrorMessageBox"));
        need(suppress != nullptr, "original diagnostic control"); suppress(FALSE);
    }
}
} // namespace

int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    HMODULE module = nullptr;
    bool initialized = false, com = false, unloaded = false, gate = false, wic = false;
    fs::path output, dll;
    std::string role, name;
    Fixture fixture;
    FixtureRuntime runtime;
    try {
        need(argc == 6, "<absolute-dll> <new-output> <gdi|wic> <case> <original|rebuilt|linked>");
        dll = argv[1]; need(dll.is_absolute(), "absolute DLL");
        output = fs::absolute(argv[2]); need(!fs::exists(output), "fresh output"); fs::create_directories(output);
        wic = std::wstring(argv[3]) == L"wic"; need(wic || std::wstring(argv[3]) == L"gdi", "backend");
        name = fs::path(argv[4]).string(); role = fs::path(argv[5]).string();
        const attach_cases::Case* selected = nullptr;
        for (const auto& item : attach_cases::all) if (name == item.name) selected = &item;
        need(selected != nullptr, "known case");
        const bool original = role == "original";
#ifdef IMAGE_FRAME_ATTACH_LINKED
        need(role == "linked" && test_support::absent(L"XCGUI.dll"), "linked original isolation");
        module = GetModuleHandleW(L"XCGUI_rebuilt.dll");
#else
        need(role == "original" || role == "rebuilt", "dynamic role");
        need(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "isolated process");
        if (original) {
#ifdef XCGUI_ATTACH_ORIGINAL_PATH
            need(fs::equivalent(dll, fs::u8path(XCGUI_ATTACH_ORIGINAL_PATH)), "fixed absolute original path");
#else
            need(false, "original execution is not enabled for package consumers");
#endif
            need(test_support::digest_file(dll) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "fixed original integrity");
            gate = true;
            std::puts("ORIGINAL_LOAD|sha256=fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d");
        } else need(_wcsicmp(dll.filename().c_str(), L"XCGUI_rebuilt.dll") == 0, "rebuilt DLL name");
        module = LoadLibraryW(dll.c_str());
#endif
        wchar_t actual[32768]{};
        need(module && GetModuleFileNameW(module, actual, 32768) && fs::equivalent(dll, actual), "actual target DLL path");
        bind(module, original);
        // Keep default IME windows out of this isolated image consumer process.
        ImmDisableIME(static_cast<DWORD>(-1)); need(InitializeFileConsumerCom(), "COM initialization"); com = true;
        resource_stage("com-initialized"); runtime.start();
        need(p_XInitXCGUI(wic) != FALSE, "XCGUI initialization"); initialized = true;
        observe("backend.is-d2d", p_XC_IsEnableD2D());
        // Exercise the actual backend source path before measuring ownership.
        const auto warm_handles = p_XC_GetHandleCount();
        constexpr std::uint32_t warm_pixel = 0xff123456;
        const auto warm_source = p_XImgSrc_LoadFromData(&warm_pixel, 1, 1);
        need(warm_source != nullptr, "backend warm source");
        p_XImgSrc_Destroy(warm_source);
        need(p_XC_GetHandleCount() == warm_handles, "backend warm source recovered");
        const auto baseline = p_XC_GetHandleCount();
        const auto gdi_baseline = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        const auto user_baseline = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        resource_stage("case-baseline");
        fixture.setup(*selected, wic);
        GuardedSlot slot; slot.value = fixture.value(selected->old_value);
        fixture.snapshot("before", slot);
        attach("main", slot, fixture.value(selected->new_value), false);
        fixture.snapshot("after", slot);
        attach("clear", slot, nullptr, true);
        fixture.snapshot("cleared", slot);
        fixture.cleanup();
        observe("cleanup.registry-delta", p_XC_GetHandleCount() - baseline);
        observe("cleanup.gdi-delta", static_cast<int>(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS)) - static_cast<int>(gdi_baseline));
        observe("cleanup.user-delta", static_cast<int>(GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS)) - static_cast<int>(user_baseline));
        check(p_XC_GetHandleCount() == baseline, "all frame/source handles recovered");
        resource_stage("case-cleanup");
    } catch (const std::exception& error) {
        ++failures; std::printf("ERROR|%s\n", error.what());
        if (initialized) { try { fixture.cleanup(); } catch (...) { std::puts("ERROR|cleanup failed"); } }
    }
    if (initialized) p_XExitXCGUI();
    resource_stage("library-exited");
#ifdef IMAGE_FRAME_ATTACH_LINKED
    check(module && !test_support::absent(L"XCGUI_rebuilt.dll"), "linked DLL mapped until process exit");
#else
    if (module) { unloaded = FreeLibrary(module) && test_support::absent(dll.filename().c_str()); check(unloaded, "real dynamic unload"); }
#endif
    resource_stage("library-unloaded-or-linked");
    runtime.stop();
    if (com) UninitializeFileConsumerCom();
    resource_stage("com-uninitialized");
    if (!output.empty()) {
        std::ofstream out(output / "receipt.json");
        out << "{\n\"schema\":1,\"status\":\"" << (failures ? "FAIL" : "PASS") << "\",\"role\":" << quote(role)
            << ",\"case\":" << quote(name) << ",\"backend\":\"" << (wic ? "wic" : "gdi") << "\",\"ordinal\":22"
            << ",\"checks\":" << checks << ",\"failures\":" << failures << ",\"unloaded\":" << (unloaded ? "true" : "false")
            << ",\"original_gate\":" << (gate ? "\"fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d\"" : "null")
            << ",\"observations\":"; mapping(out, observations);
        out << ",\"fixture_runtime\":"; mapping(out, fixture_runtime);
        out << ",\"resource_stages\":"; mapping(out, resource_stages);
        out << ",\"raw\":"; mapping(out, raw); out << ",\"calls\":"; mapping(out, calls); out << "\n}\n";
        if (!out) { ++failures; std::puts("ERROR|receipt write"); }
    }
    std::printf("RESULT=%s|checks=%u|failures=%u\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
