// Actual public-ABI calls for all six XML-loading exports.
// Private const inspectors observe this build's objects, not the original ABI.
// XML skeleton/selection/metadata evidence: docs/EVIDENCE.md and fixtures/.
#include "xcgui_temp.h"
#include "temp_internal.h"
#include "temp_xml.h"

#include <psapi.h>

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using xcgui::rebuild::Node;
using xcgui::rebuild::Template;
namespace fs = std::filesystem;

static int g_checks = 0;
static int g_failures = 0;
struct Calls { int success = 0; int failure = 0; };
static std::array<Calls, 6> g_calls{};
static const char* const api_names[] = {
    "XTemp_LoadFromString", "XTemp_LoadFromMem", "XTemp_Load",
    "XTemp_LoadFromStringEx", "XTemp_LoadFromMemEx", "XTemp_LoadEx",
};
static fs::path g_fixtures;
static fs::path g_temp;
static int g_files = 0;

#define CHECK(expression) do { \
    ++g_checks; \
    if (!(expression)) { ++g_failures; \
        std::fprintf(stderr, "FAIL XML line %d: %s\n", __LINE__, #expression); } \
} while (0)

class Owner {
public:
    explicit Owner(HTEMP value) noexcept : handle(value) {}
    ~Owner() { if (handle != nullptr) { CHECK(XTemp_Destroy(handle) == TRUE); } }
    Owner(const Owner&) = delete;
    Owner& operator=(const Owner&) = delete;
    HTEMP handle;
};

static void record(std::size_t index, bool result) {
    if (result) { ++g_calls[index].success; }
    else { ++g_calls[index].failure; }
}

static HTEMP from_string(int type, const char* text) {
    HTEMP result = XTemp_LoadFromString(static_cast<listItemTemp_type_>(type), text);
    record(0, result != nullptr);
    return result;
}
static HTEMP from_memory(int type, const void* data, int size) {
    HTEMP result = XTemp_LoadFromMem(static_cast<listItemTemp_type_>(type), data, size);
    record(1, result != nullptr);
    return result;
}
static HTEMP from_file(int type, const wchar_t* path) {
    HTEMP result = XTemp_Load(static_cast<listItemTemp_type_>(type), path);
    record(2, result != nullptr);
    return result;
}
static BOOL ex_string(int type, const char* text, HTEMP* first, HTEMP* second) {
    const BOOL result = XTemp_LoadFromStringEx(static_cast<listItemTemp_type_>(type), text, first, second);
    record(3, result == TRUE);
    return result;
}
static BOOL ex_memory(int type, const void* data, int size, HTEMP* first, HTEMP* second) {
    const BOOL result = XTemp_LoadFromMemEx(static_cast<listItemTemp_type_>(type), data, size, first, second);
    record(4, result == TRUE);
    return result;
}
static BOOL ex_file(int type, const wchar_t* path, HTEMP* first, HTEMP* second) {
    const BOOL result = XTemp_LoadEx(static_cast<listItemTemp_type_>(type), path, first, second);
    record(5, result == TRUE);
    return result;
}

static bool original_absent() {
    if (GetModuleHandleW(L"XCGUI.dll") != nullptr) { return false; }
    HMODULE modules[2048]{};
    DWORD needed = 0;
    if (!EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &needed) || needed > sizeof(modules)) {
        return false;
    }
    for (std::size_t i = 0; i < needed / sizeof(HMODULE); ++i) {
        wchar_t path[32768]{};
        const DWORD length = GetModuleFileNameW(modules[i], path, 32768);
        if (length == 0 || length == 32768) { return false; }
        const wchar_t* base = std::wcsrchr(path, L'\\');
        if (_wcsicmp(base == nullptr ? path : base + 1, L"XCGUI.dll") == 0) { return false; }
    }
    return true;
}

static std::string fixture(int type) {
    const wchar_t* name = type == 1 ? L"tree.xml" : type == 2 ? L"listbox.xml" :
        (type == 4 || type == 8 || type == 12) ? L"list.xml" : L"listview.xml";
    std::ifstream stream(g_fixtures / name, std::ios::binary);
    if (!stream) { throw std::runtime_error("cannot read XML fixture"); }
    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}

static fs::path write_input(const std::string& bytes) {
    const fs::path path = g_temp / (L"输入 模板 " + std::to_wstring(++g_files) + L".xml");
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) { throw std::runtime_error("cannot create scratch XML input"); }
    DWORD written = 0;
    const BOOL ok = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
    CloseHandle(file);
    if (!ok || written != bytes.size()) { throw std::runtime_error("incomplete scratch XML write"); }
    return path;
}

// Sources: 0=NUL-terminated string, 1=explicit span, 2=local file.
static HTEMP load(int source, int type, const std::string& bytes) {
    if (source == 0) { return from_string(type, bytes.c_str()); }
    if (source == 1) { return from_memory(type, bytes.data(), static_cast<int>(bytes.size())); }
    const auto path = write_input(bytes);
    return from_file(type, path.c_str());
}
static BOOL pair(int source, int type, const std::string& bytes, HTEMP* first, HTEMP* second) {
    if (source == 0) { return ex_string(type, bytes.c_str(), first, second); }
    if (source == 1) { return ex_memory(type, bytes.data(), static_cast<int>(bytes.size()), first, second); }
    const auto path = write_input(bytes);
    return ex_file(type, path.c_str(), first, second);
}

static Node* root(HTEMP handle, int index = 0) {
    if (handle == nullptr) { return nullptr; }
    const int type = static_cast<int>(XTemp_GetType(handle));
    if (type == 4 || type == 8) { return static_cast<Node*>(XTemp_List_GetNode(handle, index)); }
    return index == 0 ? static_cast<Template*>(handle)->single_root() : nullptr;
}
static std::wstring value(const Node* node, std::wstring_view name) {
    if (node != nullptr) {
        for (const auto& attribute : node->attributes()) {
            if (attribute.name == name) { return attribute.value; }
        }
    }
    return {};
}

static void compare_tree(const Node* original, const Node* copy) {
    CHECK(original != nullptr && copy != nullptr);
    if (original == nullptr || copy == nullptr) { return; }
    CHECK(original != copy);
    CHECK(original->type() == copy->type());
    CHECK(original->type_label() == copy->type_label());
    CHECK(original->attributes().size() == copy->attributes().size());
    if (original->attributes().size() == copy->attributes().size()) {
        for (std::size_t i = 0; i < original->attributes().size(); ++i) {
            CHECK(original->attributes()[i].name == copy->attributes()[i].name);
            CHECK(original->attributes()[i].value == copy->attributes()[i].value);
        }
    }
    CHECK(original->column_extension().has_value() == copy->column_extension().has_value());
    if (original->column_extension() && copy->column_extension()) {
        CHECK(original->column_extension()->start == copy->column_extension()->start);
        CHECK(original->column_extension()->count == copy->column_extension()->count);
    }
    CHECK(original->children().size() == copy->children().size());
    if (original->children().size() == copy->children().size()) {
        for (std::size_t i = 0; i < original->children().size(); ++i) {
            CHECK(copy->children()[i]->parent() == copy);
            CHECK(copy->children()[i]->attached());
            compare_tree(original->children()[i].get(), copy->children()[i].get());
        }
    }
}

static void verify_fixture(HTEMP handle, int type, bool metadata = false) {
    CHECK(handle != nullptr);
    if (handle == nullptr) { return; }
    CHECK(static_cast<int>(XTemp_GetType(handle)) == type);
    CHECK(static_cast<Template*>(handle)->name().empty());
    CHECK(static_cast<Template*>(handle)->detail().empty());
    Node* node = root(handle);
    CHECK(node != nullptr);
    if (node == nullptr) { return; }
    CHECK(node->attached());
    CHECK(node->parent() == nullptr);
    if (type == 1) {
        CHECK(node->type() == 53 && node->type_label() == L"layoutEleUI");
        CHECK(XTemp_GetNode(node, 100) == node);
        CHECK(value(node, L"name") == L"树根");
        CHECK(value(node, L"text") == L"中文 & < > \" ' A \U0001F642");
        CHECK(value(node, L"reference") == L"@未解析图标");
        CHECK(value(node, L"spacing") == L"  a  b  ");
        CHECK(node->children().size() == 3);
        CHECK(XTemp_GetNode(node, 999) == nullptr);
        Node* button = static_cast<Node*>(XTemp_GetNode(node, 101));
        Node* grand = static_cast<Node*>(XTemp_GetNode(node, 102));
        Node* unknown = static_cast<Node*>(XTemp_GetNode(node, 103));
        Node* chinese = static_cast<Node*>(XTemp_GetNode(node, 104));
        CHECK(button != nullptr && button->type() == 22 && button->parent() == node);
        CHECK(grand != nullptr && grand->type() == 21 && grand->parent() == button);
        CHECK(unknown != nullptr && unknown->type() == 125 && unknown->type_label() == L"customWidget");
        CHECK(value(unknown, L"resource") == L"资源.png");
        CHECK(chinese != nullptr && chinese->type_label() == L"未知标签");
        CHECK(value(chinese, L"属性") == L"字");
    } else if (type == 2) {
        CHECK(node->type() == 101 && node->type_label() == L"layoutObject");
        CHECK(XTemp_GetNode(node, 200) == node);
        CHECK(value(node, L"text") == L"行\n换\t列");
        Node* edit = static_cast<Node*>(XTemp_GetNode(node, 201));
        Node* shape = static_cast<Node*>(XTemp_GetNode(node, 202));
        CHECK(edit != nullptr && edit->type() == 45 && edit->parent() == node);
        CHECK(shape != nullptr && shape->type() == 62 && shape->parent() == edit);
    } else if (type == 4 || type == 8) {
        const int first = type == 4 ? 300 : 400;
        CHECK(XTemp_List_GetCount(handle) == 2);
        CHECK(XTemp_GetNode(node, first) == node);
        Node* second = root(handle, 1);
        CHECK(second != nullptr && XTemp_GetNode(second, first + 10) == second);
        CHECK(XTemp_List_GetNode(handle, 2) == nullptr);
        CHECK(XTemp_GetNode(node, 900) == nullptr);
        CHECK(node->column_extension().has_value() == metadata);
        if (metadata && node->column_extension()) {
            CHECK(node->column_extension()->start == (type == 4 ? 2 : 0));
            CHECK(node->column_extension()->count == (type == 4 ? 3 : 0));
        }
        CHECK(second != nullptr && !second->column_extension());
        if (type == 4) {
            Node* child = static_cast<Node*>(XTemp_GetNode(node, 301));
            CHECK(child != nullptr && !child->column_extension());
            CHECK(value(child, L"tempExtend.start") == L"-5");
            CHECK(value(second, L"tempExtend.start").empty());
            CHECK(value(second, L"tempExtend.count") == L"-1");
        }
    } else {
        const int id = type == 16 ? 500 : 600;
        CHECK(XTemp_GetNode(node, id) == node);
        CHECK(XTemp_List_GetCount(handle) == 0);
        CHECK(XTemp_GetNode(node, 599) == nullptr);
        Node* child = static_cast<Node*>(XTemp_GetNode(node, id + 1));
        CHECK(child != nullptr && child->parent() == node);
        CHECK(child != nullptr && child->type() == (type == 16 ? 62 : 63));
        if (type == 32) { CHECK(value(child, L"image") == L"@picture.png"); }
    }
}

static void clone_checks(HTEMP original) {
    Owner copy(XTemp_Clone(original));
    CHECK(copy.handle != nullptr && copy.handle != original);
    if (copy.handle == nullptr) { return; }
    CHECK(XTemp_GetType(copy.handle) == XTemp_GetType(original));
    const int type = static_cast<int>(XTemp_GetType(original));
    const int count = type == 4 || type == 8 ? XTemp_List_GetCount(original) : 1;
    CHECK(XTemp_List_GetCount(copy.handle) == XTemp_List_GetCount(original));
    for (int i = 0; i < count; ++i) { compare_tree(root(original, i), root(copy.handle, i)); }
    Node* before = root(original);
    Node* changed = root(copy.handle);
    if (before == nullptr || changed == nullptr) { return; }
    const std::wstring original_text = value(before, L"text");
    CHECK(XTemp_SetNodeAttribute(changed, L"text", L"克隆修改") == TRUE);
    CHECK(value(changed, L"text") == L"克隆修改");
    CHECK(value(before, L"text") == original_text);
    CHECK(XTemp_SetNodeAttribute(changed, L"itemID", L"80000") == TRUE);
    CHECK(XTemp_GetNode(changed, 80000) == changed);
    CHECK(XTemp_GetNode(before, 80000) == nullptr);
    if (!before->children().empty()) {
        Node* child = before->children().front().get();
        const int child_id = std::wcstol(value(child, L"itemID").c_str(), nullptr, 10);
        CHECK(XTemp_SetNodeAttributeEx(changed, child_id, L"text", L"后代修改") == TRUE);
        CHECK(value(child, L"text") != L"后代修改");
    }
    Node* detached = static_cast<Node*>(XTemp_CloneNode(before));
    CHECK(detached != nullptr && !detached->attached() && detached->parent() == nullptr);
    if (detached != nullptr) {
        compare_tree(before, detached);
        Owner parking(XTemp_Create(listItemTemp_type_list_head));
        CHECK(parking.handle != nullptr);
        CHECK(XTemp_AddNodeRoot(parking.handle, detached) == TRUE);
    }
}

static void success_matrix() {
    const int types[] = {1, 2, 4, 8, 16, 32};
    for (int source = 0; source < 3; ++source) {
        for (int bom = 0; bom < 2; ++bom) {
            for (int type : types) {
                std::string bytes = fixture(type);
                if (bom) { bytes.insert(0, "\xEF\xBB\xBF"); }
                const std::string before = bytes;
                Owner loaded(load(source, type, bytes));
                verify_fixture(loaded.handle, type);
                CHECK(bytes == before);
                if (source == 0 && bom == 0 && loaded.handle != nullptr) { clone_checks(loaded.handle); }
            }
            for (int type : {12, 48}) {
                std::string bytes = fixture(type);
                if (bom) { bytes.insert(0, "\xEF\xBB\xBF"); }
                HTEMP first = nullptr;
                HTEMP second = nullptr;
                CHECK(pair(source, type, bytes, &first, &second) == TRUE);
                Owner item(first), other(second);
                verify_fixture(first, type == 12 ? 8 : 32, type == 12);
                verify_fixture(second, type == 12 ? 4 : 16, type == 12);
                CHECK(first != second);
                if (source == 0 && bom == 0 && first != nullptr && second != nullptr) {
                    clone_checks(first);
                    clone_checks(second);
                }
            }
        }
    }
}

static std::string list_xml(int header, int item, const std::string& extra = {}) {
    std::string text = "<xc_template_list><listHeader_item>";
    for (int i = 0; i < header; ++i) {
        text += "<layoutEleUI itemID=\"" + std::to_string(10 + i) + "\" " + extra + "/>";
    }
    text += "</listHeader_item><list_Item>";
    for (int i = 0; i < item; ++i) { text += "<layoutEleUI itemID=\"" + std::to_string(20 + i) + "\"/>"; }
    return text + "</list_Item></xc_template_list>";
}

static void column_boundaries() {
    for (int source = 0; source < 3; ++source) {
        for (int count : {0, 1, 2, 4}) {
            const auto text = list_xml(count, count);
            for (int type : {4, 8}) {
                Owner loaded(load(source, type, text));
                const bool expected = source == 2 || count >= 2;
                CHECK((loaded.handle != nullptr) == expected);
                if (loaded.handle != nullptr) {
                    CHECK(XTemp_List_GetCount(loaded.handle) == count);
                    for (int i = 0; i < count; ++i) {
                        CHECK(XTemp_GetNode(root(loaded.handle, i), (type == 4 ? 10 : 20) + i) == root(loaded.handle, i));
                    }
                }
            }
            HTEMP first = nullptr, second = nullptr;
            CHECK(pair(source, 12, text, &first, &second) == TRUE);
            Owner item(first), header(second);
            CHECK(XTemp_List_GetCount(first) == count && XTemp_List_GetCount(second) == count);
            CHECK(static_cast<int>(XTemp_GetType(first)) == 8 && static_cast<int>(XTemp_GetType(second)) == 4);
        }
        HTEMP first = nullptr, second = nullptr;
        CHECK(pair(source, 12, "<xc_template_list><listHeader_item/></xc_template_list>", &first, &second) == TRUE);
        Owner item(first), header(second);
        CHECK(first != nullptr && second != nullptr);
        CHECK(XTemp_List_GetCount(first) == 0 && XTemp_List_GetCount(second) == 0);
    }
    Owner loaded(from_string(8, list_xml(0, 2).c_str()));
    CHECK(loaded.handle != nullptr);
    if (loaded.handle == nullptr) { return; }
    void* first = root(loaded.handle, 0);
    void* second = root(loaded.handle, 1);
    void* inserted = XTemp_CreateNode(XC_BUTTON);
    CHECK(inserted != nullptr);
    CHECK(XTemp_SetNodeAttribute(inserted, L"itemID", L"30") == TRUE);
    CHECK(XTemp_List_InsertNode(loaded.handle, 1, inserted) == TRUE);
    CHECK(XTemp_List_GetCount(loaded.handle) == 3);
    CHECK(XTemp_List_MoveColumn(loaded.handle, 2, 0) == TRUE);
    CHECK(root(loaded.handle, 0) == second && root(loaded.handle, 1) == first);
    CHECK(XTemp_List_DeleteNode(loaded.handle, 2) == TRUE);
    CHECK(XTemp_List_GetCount(loaded.handle) == 2);
    CHECK(XTemp_GetNode(root(loaded.handle, 0), 21) == second);
}

static void failure(int source, int type, const std::string& text, bool extended) {
    if (!extended) {
        Owner loaded(load(source, type, text));
        CHECK(loaded.handle == nullptr);
    } else {
        HTEMP first = reinterpret_cast<HTEMP>(static_cast<std::uintptr_t>(1));
        HTEMP second = reinterpret_cast<HTEMP>(static_cast<std::uintptr_t>(2));
        CHECK(pair(source, type, text, &first, &second) == FALSE);
        CHECK(first == nullptr && second == nullptr);
        Owner item(first), other(second);
    }
}

static void invalid_inputs() {
    const std::vector<std::string> invalid = {
        "", " \n\t", "<!-- only comment -->", "<head/>", "<head/><head/>",
        "<xc_template_tree/>", "<xc_template_tree><layoutEleUI></xc_template_tree>",
        "<xc_template_tree><layoutEleUI a=unquoted/></xc_template_tree>",
        "<xc_template_tree><layoutEleUI / a=\"1\"/></xc_template_tree>",
        "<xc_template_tree><layoutEleUI a=\"unterminated/></xc_template_tree>",
        "<xc_template_tree><layoutEleUI a=\"&unknown;\"/></xc_template_tree>",
        "<xc_template_tree><layoutEleUI a=\"&#0;\"/></xc_template_tree>",
        "<xc_template_tree><layoutEleUI a=\"&#xD800;\"/></xc_template_tree>",
        "<xc_template_tree><layoutEleUI a=\"&#x110000;\"/></xc_template_tree>",
        "<xc_template_tree><layoutEleUI a=\"&#xFFFFFFFFFFFFFFFF;\"/></xc_template_tree>",
        "<!DOCTYPE xc_template_tree SYSTEM \"https://example.invalid/template.dtd\"><xc_template_tree><layoutEleUI/></xc_template_tree>",
        "<!DOCTYPE xc_template_tree [<!ENTITY secret SYSTEM \"file:///C:/secret\">]><xc_template_tree><layoutEleUI a=\"&secret;\"/></xc_template_tree>",
        "<xc_template_tree><layoutEleUI><![CDATA[text]]></layoutEleUI></xc_template_tree>",
        "<xc_template_tree><layoutEleUI>unsupported text</layoutEleUI></xc_template_tree>",
        "<?xml version=\"1.0\" encoding=\"UTF-16\"?><xc_template_tree><layoutEleUI/></xc_template_tree>",
        "<?xml version=\"1.1\"?><xc_template_tree><layoutEleUI/></xc_template_tree>",
        "<?xml version=\"1&#46;0\"?><xc_template_tree><layoutEleUI/></xc_template_tree>",
        "<?xml version=\"1.0\" encoding=\"UTF&#45;8\"?><xc_template_tree><layoutEleUI/></xc_template_tree>",
        "<?xml version=\"1.0\" standalone=\"yes\" encoding=\"UTF-8\"?><xc_template_tree><layoutEleUI/></xc_template_tree>",
        "<!-- bad -- comment --><xc_template_tree><layoutEleUI/></xc_template_tree>",
        "<wrapper><xc_template_tree><layoutEleUI/></xc_template_tree></wrapper>",
        "<xc_template_tree><unknown/><layoutEleUI/></xc_template_tree>",
        "<xc_template_Tree><layoutEleUI/></xc_template_Tree>",
        std::string("\xC0\xAF", 2), std::string("\xED\xA0\x80", 3),
        std::string("\xFF\xFE<\0x\0", 6),
    };
    for (int source = 0; source < 3; ++source) {
        for (const auto& text : invalid) {
            failure(source, 1, text, false);
            failure(source, 12, text, true);
        }
        for (int type : {0, 3, 12, 48, 64, -1}) { failure(source, type, fixture(1), false); }
        for (int type : {0, 1, 2, 4, 8, 16, 32, 64, -1}) { failure(source, type, fixture(12), true); }
        failure(source, 2, fixture(1), false);
        failure(source, 16, "<xc_template_listView><listView_Group/></xc_template_listView>", false);
        failure(source, 32, "<xc_template_listView><listView_item><unknown/><layoutEleUI/></listView_item></xc_template_listView>", false);
        failure(source, 8, "<xc_template_list><list_item><layoutEleUI/><layoutEleUI/></list_item></xc_template_list>", false);
        failure(source, 12, "<xc_template_list><list_Item><layoutEleUI/></list_Item></xc_template_list>", true);
        failure(source, 48, "<xc_template_listView><listView_Group><layoutEleUI/></listView_Group></xc_template_listView>", true);
        failure(source, 48, "<xc_template_listView><listView_Group><layoutEleUI/></listView_Group><listView_item><unknown/></listView_item></xc_template_listView>", true);
    }
    CHECK(from_string(1, nullptr) == nullptr);
    CHECK(from_memory(1, nullptr, 1) == nullptr);
    CHECK(from_memory(1, "x", 0) == nullptr);
    CHECK(from_memory(1, "x", -1) == nullptr);
    CHECK(from_memory(1, "x", 0x7FFFFFFF) == nullptr);
    CHECK(from_file(1, nullptr) == nullptr);
    CHECK(from_file(1, L"") == nullptr);
    CHECK(from_file(1, (g_temp / L"不存在 missing.xml").c_str()) == nullptr);
    CHECK(from_file(1, L"\\\\example.invalid\\not-accessed.xml") == nullptr);
    std::string large(xcgui::rebuild::max_xml_bytes + 1, 'x');
    CHECK(from_string(1, large.c_str()) == nullptr);
    CHECK(from_memory(1, large.data(), static_cast<int>(large.size())) == nullptr);
    CHECK(from_file(1, write_input(large).c_str()) == nullptr);
    std::string deep = "<xc_template_tree>";
    for (int i = 0; i < 130; ++i) { deep += "<layoutEleUI>"; }
    for (int i = 0; i < 130; ++i) { deep += "</layoutEleUI>"; }
    deep += "</xc_template_tree>";
    CHECK(from_string(1, deep.c_str()) == nullptr);
}

static void output_boundaries() {
    const std::string text = fixture(12);
    const auto path = write_input(text);
    for (int source = 0; source < 3; ++source) {
        HTEMP first = reinterpret_cast<HTEMP>(1), second = reinterpret_cast<HTEMP>(2);
        CHECK(pair(source, 12, text, nullptr, &second) == FALSE);
        CHECK(second == nullptr);
        CHECK(pair(source, 12, text, &first, nullptr) == FALSE);
        CHECK(first == nullptr);
        first = reinterpret_cast<HTEMP>(1);
        CHECK(pair(source, 12, text, &first, &first) == FALSE);
        CHECK(first == nullptr);
        CHECK(pair(source, 12, text, nullptr, nullptr) == FALSE);
    }
    HTEMP first = reinterpret_cast<HTEMP>(1), second = reinterpret_cast<HTEMP>(2);
    CHECK(ex_string(12, nullptr, &first, &second) == FALSE && first == nullptr && second == nullptr);
    first = reinterpret_cast<HTEMP>(1); second = reinterpret_cast<HTEMP>(2);
    CHECK(ex_memory(12, nullptr, 1, &first, &second) == FALSE && first == nullptr && second == nullptr);
    first = reinterpret_cast<HTEMP>(1); second = reinterpret_cast<HTEMP>(2);
    CHECK(ex_memory(12, "x", -1, &first, &second) == FALSE && first == nullptr && second == nullptr);
    first = reinterpret_cast<HTEMP>(1); second = reinterpret_cast<HTEMP>(2);
    CHECK(ex_memory(12, "x", 0x7FFFFFFF, &first, &second) == FALSE && first == nullptr && second == nullptr);
    first = reinterpret_cast<HTEMP>(1); second = reinterpret_cast<HTEMP>(2);
    CHECK(ex_file(12, nullptr, &first, &second) == FALSE && first == nullptr && second == nullptr);
    first = reinterpret_cast<HTEMP>(1); second = reinterpret_cast<HTEMP>(2);
    CHECK(ex_file(12, (g_temp / L"不存在 missing-ex.xml").c_str(), &first, &second) == FALSE && first == nullptr && second == nullptr);
}

static void attribute_and_metadata() {
    // Numeric references allow arbitrary leading zeros within the input bound.
    // XML declarations use literal pseudo-attributes in version/encoding/standalone order.
    const std::string zeros(64, '0');
    const std::string escaped_tree = "<xc_template_tree><layoutEleUI decimal=\"&#" + zeros +
        "65;\" hex=\"&#x" + zeros + "42;\"/></xc_template_tree>";
    const char* declarations[] = {
        "<?xml version=\"1.0\"?>",
        "<?xml version='1.0' encoding='uTf-8' standalone='yes'?>",
        "<?xml version='1.0' standalone='no'?>",
    };
    for (int source = 0; source < 3; ++source) {
        for (const char* declaration : declarations) {
            Owner decoded(load(source, 1, std::string(declaration) + escaped_tree));
            CHECK(decoded.handle != nullptr);
            CHECK(value(root(decoded.handle), L"decimal") == L"A");
            CHECK(value(root(decoded.handle), L"hex") == L"B");
        }
    }
    const std::string attributes = "<xc_template_tree><layoutEleUI itemID=\"7\" itemID=\"8\" Name=\"A\" name=\"B\" a=\"a\t b\r\nc\nd\" itemID=\"9\">"
        "<buttonUI itemID=\"9\"/><buttonUI itemID=\"10\"/></layoutEleUI></xc_template_tree>";
    Owner loaded(from_string(1, attributes.c_str()));
    CHECK(loaded.handle != nullptr);
    Node* node = root(loaded.handle);
    if (node != nullptr) {
        CHECK(value(node, L"itemID") == L"9");
        CHECK(XTemp_GetNode(node, 9) == node);
        CHECK(value(node, L"Name") == L"A" && value(node, L"name") == L"B");
        CHECK(value(node, L"a") == L"a  b c d");
        CHECK(node->attributes().size() == 4 && node->attributes().front().name == L"itemID");
        CHECK(XTemp_SetNodeAttributeEx(node, 10, L"itemID", L"11") == TRUE);
        CHECK(XTemp_GetNode(node, 10) == nullptr && XTemp_GetNode(node, 11) != nullptr);
    }
    const std::vector<std::string> valid = {
        "tempExtend.start=\"0\"", "tempExtend.start=\"3\" tempExtend.count=\"999\"",
        "tempExtend.start=\"abc\" tempExtend.count=\" 2suffix\"",
        "tempExtend.start=\"\" tempExtend.count=\"-1\"", "tempExtend.count=\"-1\"",
    };
    const std::vector<std::string> invalid = {
        "tempExtend.start=\"-1\"", "tempExtend.start=\"0\" tempExtend.count=\"-1\"",
        "tempExtend.start=\"1\" tempExtend.count=\"1000\"",
    };
    for (int source = 0; source < 3; ++source) {
        for (const auto& metadata : valid) {
            HTEMP first = nullptr, second = nullptr;
            CHECK(pair(source, 12, list_xml(1, 0, metadata), &first, &second) == TRUE);
            Owner item(first), header(second);
            CHECK(XTemp_List_GetCount(second) == 1 && XTemp_List_GetCount(first) == 0);
        }
        for (const auto& metadata : invalid) {
            const std::string text = list_xml(2, 2, metadata);
            failure(source, 12, text, true);
            // Ordinary loading retains these values without interpreting them.
            Owner ordinary(load(source, 4, text));
            CHECK(ordinary.handle != nullptr && XTemp_List_GetCount(ordinary.handle) == 2);
            CHECK(root(ordinary.handle) != nullptr && !root(ordinary.handle)->column_extension());
        }
    }
    Owner float_tag(from_string(1, "<xc_template_tree><layoutEleUI><floatWindowUI itemID=\"1\"/></layoutEleUI></xc_template_tree>"));
    Node* floating = static_cast<Node*>(XTemp_GetNode(root(float_tag.handle), 1));
    CHECK(floating != nullptr && floating->type() == 125 && floating->type_label() == L"floatWindowUI");
}

static void span_boundaries() {
    const std::string tree = fixture(1);
    const std::string list = fixture(12);
    SYSTEM_INFO system{};
    GetSystemInfo(&system);
    const std::size_t page = system.dwPageSize;
    CHECK(tree.size() + 1 < page && list.size() + 1 < page);
    auto* memory = static_cast<char*>(VirtualAlloc(nullptr, page * 2, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    CHECK(memory != nullptr);
    if (memory == nullptr) { return; }
    DWORD old = 0;
    CHECK(VirtualProtect(memory + page, page, PAGE_NOACCESS, &old) != FALSE);
    const std::string inputs[] = {tree, list};
    for (int i = 0; i < 2; ++i) {
        CHECK(VirtualProtect(memory, page, PAGE_READWRITE, &old) != FALSE);
        char* data = memory + page - inputs[i].size();
        std::memcpy(data, inputs[i].data(), inputs[i].size());
        CHECK(VirtualProtect(memory, page, PAGE_READONLY, &old) != FALSE);
        if (i == 0) {
            Owner result(from_memory(1, data, static_cast<int>(inputs[i].size())));
            verify_fixture(result.handle, 1);
        } else {
            HTEMP first = nullptr, second = nullptr;
            CHECK(ex_memory(12, data, static_cast<int>(inputs[i].size()), &first, &second) == TRUE);
            Owner item(first), header(second);
            verify_fixture(first, 8, true);
            verify_fixture(second, 4, true);
        }
        CHECK(std::memcmp(data, inputs[i].data(), inputs[i].size()) == 0);
    }
    CHECK(VirtualProtect(memory, page, PAGE_READWRITE, &old) != FALSE);
    char* terminated = memory + page - tree.size() - 1;
    std::memcpy(terminated, tree.data(), tree.size());
    terminated[tree.size()] = '\0';
    CHECK(VirtualProtect(memory, page, PAGE_READONLY, &old) != FALSE);
    { Owner result(from_string(1, terminated)); verify_fixture(result.handle, 1); }
    { Owner result(from_memory(1, terminated, static_cast<int>(tree.size() + 1))); verify_fixture(result.handle, 1); }
    CHECK(VirtualFree(memory, 0, MEM_RELEASE) != FALSE);
    std::string padded = tree + "<broken";
    { Owner result(from_memory(1, padded.data(), static_cast<int>(tree.size()))); verify_fixture(result.handle, 1); }
    CHECK(from_memory(1, tree.data(), static_cast<int>(tree.size() - 3)) == nullptr);
    HTEMP first = reinterpret_cast<HTEMP>(1), second = reinterpret_cast<HTEMP>(2);
    CHECK(ex_memory(12, list.data(), static_cast<int>(list.size() - 3), &first, &second) == FALSE);
    CHECK(first == nullptr && second == nullptr);
    std::string embedded = "<xc_template_tree><layoutEleUI/></xc_template_tree>";
    embedded.insert(10, 1, '\0');
    CHECK(from_memory(1, embedded.data(), static_cast<int>(embedded.size())) == nullptr);
}

static void run_section(const char* name, void (*test)()) {
    const int before = g_checks;
    const int failures = g_failures;
    test();
    std::printf("%s XML %s (%d checks)\n", failures == g_failures ? "PASS" : "FAIL", name, g_checks - before);
}

int wmain(int argc, wchar_t** argv) {
    try {
        wchar_t executable[32768]{};
        if (GetModuleFileNameW(nullptr, executable, 32768) == 0) { throw std::runtime_error("missing executable path"); }
        g_fixtures = fs::path(executable).parent_path() / L"fixtures";
        if (argc == 3 && std::wcscmp(argv[1], L"--fixtures") == 0) { g_fixtures = argv[2]; }
        else if (argc != 1) { throw std::runtime_error("usage: xcgui_xml_test [--fixtures directory]"); }
        const DWORD scratch_size = GetEnvironmentVariableW(L"PI_SCRATCH_DIR", nullptr, 0);
        if (scratch_size == 0) {
            throw std::runtime_error("PI_SCRATCH_DIR is required; no system temporary fallback");
        }
        std::wstring scratch(scratch_size, L'\0');
        const DWORD scratch_length = GetEnvironmentVariableW(L"PI_SCRATCH_DIR", scratch.data(), scratch_size);
        if (scratch_length == 0 || scratch_length >= scratch_size) {
            throw std::runtime_error("cannot read PI_SCRATCH_DIR");
        }
        scratch.resize(scratch_length);
        if (!fs::path(scratch).is_absolute()) {
            throw std::runtime_error("absolute PI_SCRATCH_DIR is required");
        }
        g_temp = fs::path(scratch) / L"xcgui-xml-tests";
        fs::create_directories(g_temp);
        CHECK(original_absent());
        CHECK(GetModuleHandleW(L"XCGUI_rebuilt.dll") != nullptr);
        run_section("six APIs/all types/BOM/content/clones", success_matrix);
        run_section("file-vs-memory columns/list mutations", column_boundaries);
        run_section("malformed/unsupported/types/files/limits", invalid_inputs);
        run_section("Ex output clearing/NULL/alias", output_boundaries);
        run_section("attributes/case/entities/Ex metadata", attribute_and_metadata);
        run_section("read-only spans/guard pages/truncation", span_boundaries);
        CHECK(original_absent());
        CHECK(GetModuleHandleW(L"XCGUI_rebuilt.dll") != nullptr);
        for (std::size_t i = 0; i < g_calls.size(); ++i) {
            CHECK(g_calls[i].success > 0);
            CHECK(g_calls[i].failure > 0);
            std::printf("  %-28s success=%d failure=%d\n", api_names[i], g_calls[i].success, g_calls[i].failure);
        }
    } catch (const std::exception& error) {
        ++g_failures;
        std::fprintf(stderr, "FAIL XML test exception: %s\n", error.what());
    }
    std::printf("%s XML: %d checks, %d failures\n", g_failures == 0 ? "PASS" : "FAIL", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
