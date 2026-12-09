// Additional regression for the established pre-Init file contract. The two
// protected legacy template tests remain the independent predecessor checks.
#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include <cstdio>

namespace fs = std::filesystem;
using test_support::require;
namespace {
fs::path callback_input, callback_output;
unsigned callback_calls = 0;
std::wstring callback_argument;
BOOL CALLBACK create_template(const wchar_t* file) {
    ++callback_calls;
    callback_argument = file;
    return CopyFileW(callback_input.c_str(), callback_output.c_str(), TRUE);
}
BOOL CALLBACK reject_template(const wchar_t*) { ++callback_calls; return FALSE; }
void write(const fs::path& file, const std::string& text) {
    std::ofstream stream(file, std::ios::binary); stream.write(text.data(), static_cast<std::streamsize>(text.size()));
    require(bool(stream), "write template fixture");
}
void one(const wchar_t* path, int columns) {
    auto item = XTemp_Load(listItemTemp_type_list_item, path);
    require(item && XTemp_List_GetCount(item) == columns, "ordinary file actual columns");
    require(XTemp_Destroy(item) != FALSE, "ordinary template release");
    HTEMP a = nullptr, b = nullptr;
    require(XTemp_LoadEx(listItemTemp_type_list, path, &a, &b) && a && b, "Ex file load");
    require(XTemp_List_GetCount(a) == columns && XTemp_List_GetCount(b) == 1, "Ex actual item/header contents");
    require(XTemp_Destroy(a) && XTemp_Destroy(b), "Ex templates released");
}
void rejected(const wchar_t* path) {
    require(!XTemp_Load(listItemTemp_type_list_item, path), "ordinary invalid file returns null");
    HTEMP a = reinterpret_cast<HTEMP>(std::uintptr_t{1}), b = reinterpret_cast<HTEMP>(std::uintptr_t{2});
    require(!XTemp_LoadEx(listItemTemp_type_list, path, &a, &b) && !a && !b, "Ex failure zeros both outputs");
}
}
int wmain(int argc, wchar_t** argv) {
    try {
        require(argc == 2, "new private fixture directory argument");
        const auto root = fs::absolute(argv[1]) / ("run-" + std::to_string(GetCurrentProcessId()));
        require(!fs::exists(root), "preserve previous test files");
        fs::create_directories(root / "search");
        const auto old = fs::current_path();
        struct Restore { fs::path path; ~Restore() { fs::current_path(path); } } restore{old};
        fs::current_path(root);
        require(XC_IsInit() == FALSE, "no graphics prerequisite");
        const std::string header = "<xc_template_list><listHeader_item><layoutEleUI itemID=\"100\"/></listHeader_item><list_Item>";
        const std::string tail = "</list_Item></xc_template_list>";
        const std::string single = header + "<layoutEleUI itemID=\"201\"/>" + tail;
        const std::string double_column = header + "<layoutEleUI itemID=\"301\"/><layoutEleUI itemID=\"302\"/>" + tail;
        write(root / "direct.xml", single); write(root / "search/choice.xml", double_column);
        one((root / "direct.xml").c_str(), 1); one(L"direct.xml", 1);
        // File semantics permit one column even though the memory route does not.
        require(!XTemp_LoadFromString(listItemTemp_type_list_item, single.c_str()), "file vs memory parsing semantics retained");
        XC_AddFileSearchPath((root / "search").c_str());
        one((root / "direct.xml").c_str(), 1); one(L"direct.xml", 1); one(L"choice.xml", 2);
        callback_input = root / "direct.xml"; callback_output = root / "search/generated-ordinary.xml";
        XRes_EnableDelayLoad(1); XRes_SetLoadFileCallback(create_template);
        require(!fs::exists(callback_output), "ordinary callback input initially absent");
        auto generated = XTemp_Load(listItemTemp_type_list_item, L"generated-ordinary.xml");
        require(callback_calls == 1 && callback_argument == L"generated-ordinary.xml" && generated &&
                XTemp_List_GetCount(generated) == 1, "ordinary callback creates and reparses actual contents");
        require(XTemp_Destroy(generated), "ordinary callback template release");
        callback_output = root / "search/generated-ex.xml";
        require(!fs::exists(callback_output), "Ex callback input initially absent");
        HTEMP generated_item = nullptr, generated_header = nullptr;
        require(XTemp_LoadEx(listItemTemp_type_list, L"generated-ex.xml", &generated_item, &generated_header) &&
                callback_calls == 2 && callback_argument == L"generated-ex.xml" && generated_item && generated_header &&
                XTemp_List_GetCount(generated_item) == 1 && XTemp_List_GetCount(generated_header) == 1,
                "Ex callback creates and reparses both actual template contents");
        require(XTemp_Destroy(generated_item) && XTemp_Destroy(generated_header), "Ex callback template release");
        XRes_SetLoadFileCallback(reject_template); rejected((root / "missing.xml").c_str());
        require(callback_calls == 4, "both template file entry points invoke failed lookup callback");
        XRes_SetLoadFileCallback(nullptr); XRes_EnableDelayLoad(0);
        rejected(nullptr); rejected(L""); rejected(L"\\\\server.invalid\\share\\file.xml");
        rejected(L"\\\\?\\C:\\file.xml"); rejected(L"\\\\.\\C:\\file.xml"); rejected((root / "search").c_str());
        write(root / "empty.xml", ""); write(root / "broken.xml", "<broken");
        rejected((root / "empty.xml").c_str()); rejected((root / "broken.xml").c_str());
        std::string boundary = single; boundary.resize(16u * 1024u * 1024u, ' ');
        write(root / "limit.xml", boundary); one((root / "limit.xml").c_str(), 1);
        boundary.push_back(' '); write(root / "oversize.xml", boundary); rejected((root / "oversize.xml").c_str());
        HTEMP a = reinterpret_cast<HTEMP>(std::uintptr_t{1});
        require(!XTemp_LoadEx(listItemTemp_type_list, (root / "direct.xml").c_str(), &a, &a) && !a, "alias outputs rejected and zeroed");
        a = reinterpret_cast<HTEMP>(std::uintptr_t{1});
        require(!XTemp_LoadEx(listItemTemp_type_list, (root / "direct.xml").c_str(), &a, nullptr) && !a, "partial null output zeroed");
        require(XC_IsInit() == FALSE, "all direct template usage stayed pre-Init");
        for (const auto& file : {root / "direct.xml", root / "limit.xml", root / "oversize.xml", callback_output,
                                root / "search/generated-ordinary.xml"})
            require(DeleteFileW(file.c_str()) != FALSE, "template file handle released");
        require(test_support::absent(L"XCGUI.dll"), "candidate template isolation");
        std::printf("RESULT=PASS checks=%d failures=0\n", test_support::checks); return 0;
    } catch (const std::exception& error) { std::fprintf(stderr, "FAIL template file inputs: %s\n", error.what()); return 1; }
}
