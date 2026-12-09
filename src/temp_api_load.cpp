// Independent XML-source adapters and template construction for six exports.
#include "temp_internal.h"
#include "temp_xml.h"
#include "resource_file.h"

#include <cwchar>
#include <stdexcept>
#include <string_view>

namespace xcgui::rebuild {
namespace {

enum class Source { file, memory };

[[noreturn]] void invalid(const char* message) {
    throw std::invalid_argument(message);
}

// Derived classification only: loading preserves the exact tag string and
// creates no GUI object. Values follow the SDK and its reverse-tag helper.
int node_type(std::wstring_view name) noexcept {
    struct Mapping { std::wstring_view tag; int type; };
    static constexpr Mapping mappings[] = {
        {L"elementUI", 21}, {L"layoutEleUI", 53}, {L"layoutFrameUI", 54},
        {L"buttonUI", 22}, {L"menuBarButtonUI", 44}, {L"textLinkUI", 41},
        {L"editUI", 45}, {L"editorUI", 46}, {L"richEditUI", 23},
        {L"richEditSetUI", 39}, {L"editSetUI", 39},
        {L"richEditColorUI", 38}, {L"editColorUI", 38},
        {L"richEditFileUI", 50}, {L"editFileUI", 50},
        {L"richEditFolderUI", 51}, {L"editFolderUI", 51},
        {L"comboBoxUI", 24}, {L"listBoxUI", 28}, {L"listUI", 27},
        {L"listHeaderUI", 52}, {L"treeUI", 30}, {L"listViewUI", 29},
        {L"scrollViewUI", 26}, {L"toolBarUI", 34}, {L"menuBarUI", 31},
        {L"scrollBarUI", 25}, {L"sliderBarUI", 32}, {L"progressBarUI", 33},
        {L"propertyGridUI", 37}, {L"tabBarUI", 40}, {L"monthCalUI", 35},
        {L"dateTimeUI", 36}, {L"paneUI", 42}, {L"paneSplitUI", 43},
        {L"layoutObject", 101}, {L"shapeText", 62}, {L"shapePicture", 63},
        {L"shapeGif", 68}, {L"shapeRect", 64}, {L"shapeEllipse", 65},
        {L"shapeLine", 66}, {L"shapeGroupBox", 67}, {L"shapeTable", 69},
        {L"windowUI", 1}, {L"modalWindowUI", 2}, {L"frameWindowUI", 3},
        {L"menuMainWindowUI", 12}, {L"menuChildWindowUI", 13},
        {L"comboBoxWindowUI", 11}, {L"menuUI", 81}, {L"bkInfoM", 116},
    };
    for (const auto& mapping : mappings) {
        if (mapping.tag == name) {
            return mapping.type;
        }
    }
    return 125;  // XC_EXTENSION; do not invent an inverse for floatWindowUI.
}

bool layout_root(const XmlElement& element) noexcept {
    return element.name == L"layoutEleUI" || element.name == L"layoutObject";
}

const XmlElement& document_root(const XmlDocument& document, std::wstring_view expected) {
    std::size_t index = 0;
    if (!document.roots.empty() && document.roots.front().name == L"head") {
        index = 1;
    }
    if (index >= document.roots.size() || document.roots[index].name != expected) {
        invalid("template root does not match the requested type");
    }
    return document.roots[index];
}

const XmlElement* section(const XmlElement& root, std::wstring_view name) noexcept {
    for (const auto& child : root.children) {
        if (child.name == name) {
            return &child;
        }
    }
    return nullptr;
}

const XmlElement& required_section(const XmlElement& root, std::wstring_view name) {
    const XmlElement* found = section(root, name);
    if (found == nullptr) {
        invalid("missing template section");
    }
    return *found;
}

const XmlElement& first_layout(const XmlElement& container) {
    if (container.children.empty() || !layout_root(container.children.front())) {
        invalid("first template child must be layoutEleUI or layoutObject");
    }
    return container.children.front();
}

std::unique_ptr<Node> copy_node(const XmlElement& element) {
    auto node = std::make_unique<Node>(node_type(element.name));
    node->set_type_label(element.name);
    for (const auto& attribute : element.attributes) {
        node->set_attribute(attribute.name, attribute.value);
    }
    for (const auto& child : element.children) {
        auto owned_child = copy_node(child);
        node->adopt_child(owned_child.release());
    }
    return node;
}

const std::wstring* attribute(const Node& node, std::wstring_view name) noexcept {
    for (const auto& entry : node.attributes()) {
        if (entry.name == name) {
            return &entry.value;
        }
    }
    return nullptr;
}

int decimal_prefix(const std::wstring& value) {
    static_assert(sizeof(long) == sizeof(int), "MSVC Windows integer model required");
    wchar_t* end = nullptr;
    const long number = std::wcstol(value.c_str(), &end, 10);
    return end == value.c_str() ? 0 : static_cast<int>(number);
}

void column_extension(Node& node) {
    const std::wstring* start = attribute(node, L"tempExtend.start");
    if (start == nullptr || start->empty()) {
        return;
    }
    const std::wstring* count = attribute(node, L"tempExtend.count");
    const int first = decimal_prefix(*start);
    const int number = count == nullptr || count->empty() ? 0 : decimal_prefix(*count);
    if (first < 0 || number < 0 || number > 999) {
        invalid("invalid Ex-list tempExtend metadata");
    }
    node.set_column_extension(ColumnExtension{first, number});
}

void columns(Template& destination, const XmlElement& container, bool extension) {
    for (const auto& child : container.children) {
        if (!layout_root(child)) {
            continue;
        }
        auto node = copy_node(child);
        if (extension) {
            column_extension(*node);
        }
        destination.adopt_root(node.release());
    }
}

std::unique_ptr<Template> make_template(int type, const XmlDocument& document, Source source) {
    auto result = std::make_unique<Template>(type);
    switch (type) {
        case 1:
        case 2: {
            const auto& root = document_root(document, type == 1 ? L"xc_template_tree" : L"xc_template_listBox");
            auto node = copy_node(first_layout(root));
            result->adopt_root(node.release());
            break;
        }
        case 4:
        case 8: {
            const auto& root = document_root(document, L"xc_template_list");
            const auto& selected = required_section(root, type == 4 ? L"listHeader_item" : L"list_Item");
            columns(*result, selected, false);
            // Confirmed original-source distinction, not a rendering policy.
            if (source == Source::memory && result->root_count() <= 1) {
                invalid("ordinary memory/string list loading requires at least two columns");
            }
            break;
        }
        case 16:
        case 32: {
            const auto& root = document_root(document, L"xc_template_listView");
            const auto& selected = required_section(root, type == 16 ? L"listView_Group" : L"listView_item");
            auto node = copy_node(first_layout(selected));
            result->adopt_root(node.release());
            break;
        }
        default:
            invalid("unsupported ordinary template type");
    }
    return result;
}

struct Pair {
    std::unique_ptr<Template> item;
    std::unique_ptr<Template> other;
};

Pair make_pair(int type, const XmlDocument& document) {
    if (type == 12) {
        const auto& root = document_root(document, L"xc_template_list");
        Pair pair{std::make_unique<Template>(8), std::make_unique<Template>(4)};
        columns(*pair.other, required_section(root, L"listHeader_item"), true);
        if (const auto* item = section(root, L"list_Item")) {
            columns(*pair.item, *item, true);
        }
        // Header is mandatory; item section is optional; zero columns is a
        // legitimate parsed result here, not an unparsed placeholder.
        return pair;
    }
    if (type == 48) {
        const auto& root = document_root(document, L"xc_template_listView");
        Pair pair{std::make_unique<Template>(32), std::make_unique<Template>(16)};
        auto group = copy_node(first_layout(required_section(root, L"listView_Group")));
        pair.other->adopt_root(group.release());
        auto item = copy_node(first_layout(required_section(root, L"listView_item")));
        pair.item->adopt_root(item.release());
        return pair;
    }
    invalid("unsupported Ex template type");
}

HTEMP load(int type, std::string_view bytes, Source source) {
    if (!is_valid_template_type(type)) {
        invalid("unsupported ordinary template type");
    }
    const XmlDocument document = parse_template_document(bytes);
    std::lock_guard<std::mutex> lock(registry().mutex);
    return make_template(type, document, source).release();
}

bool valid_outputs(HTEMP* item, HTEMP* other) noexcept {
    if (item != nullptr) { *item = nullptr; }
    if (other != nullptr) { *other = nullptr; }
    return item != nullptr && other != nullptr && item != other;
}

BOOL load_pair(int type, std::string_view bytes, HTEMP* item, HTEMP* other) {
    if (type != 12 && type != 48) {
        invalid("unsupported Ex template type");
    }
    const XmlDocument document = parse_template_document(bytes);
    std::lock_guard<std::mutex> lock(registry().mutex);
    Pair result = make_pair(type, document);
    *item = result.item.release();
    *other = result.other.release();
    return TRUE;
}

std::string_view memory(const void* data, int length) {
    if (data == nullptr || length <= 0 || static_cast<std::size_t>(length) > max_xml_bytes) {
        invalid("invalid XML memory span");
    }
    return {static_cast<const char*>(data), static_cast<std::size_t>(length)};
}

std::string_view string(const char* data) {
    if (data == nullptr) {
        invalid("NULL XML string");
    }
    std::size_t length = 0;
    while (length <= max_xml_bytes && data[length] != '\0') {
        ++length;
    }
    if (length > max_xml_bytes) {
        invalid("oversized XML string");
    }
    return {data, length};
}

class File {
public:
    explicit File(HANDLE handle) noexcept : handle_(handle) {}
    ~File() { if (handle_ != INVALID_HANDLE_VALUE) { CloseHandle(handle_); } }
    File(const File&) = delete;
    File& operator=(const File&) = delete;
    HANDLE get() const noexcept { return handle_; }
private:
    HANDLE handle_;
};

std::string read_file(const wchar_t* name) {
    if (name == nullptr || *name == L'\0' || (name[0] == L'\\' && name[1] == L'\\')) {
        invalid("a local XML filename is required; UNC/device paths are unsupported");
    }
    const auto resolved = resource_file::Resolve(name, resource_file::Usage::local_template);
    if (resolved.empty()) invalid("local XML file lookup failed");
    const DWORD required = GetFullPathNameW(resolved.c_str(), 0, nullptr, nullptr);
    if (required == 0 || required > 32768) {
        invalid("invalid local XML filename");
    }
    std::wstring path(required, L'\0');
    const DWORD length = GetFullPathNameW(resolved.c_str(), required, path.data(), nullptr);
    if (length == 0 || length >= required) {
        invalid("failed to resolve local XML filename");
    }
    path.resize(length);
    if (path.size() < 3 || path[1] != L':') {
        invalid("a local drive path is required");
    }
    const wchar_t drive[] = {path[0], L':', L'\\', L'\0'};
    if (GetDriveTypeW(drive) == DRIVE_REMOTE) {
        invalid("network drives are unsupported");
    }
    File file(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr));
    LARGE_INTEGER size{};
    if (file.get() == INVALID_HANDLE_VALUE || GetFileType(file.get()) != FILE_TYPE_DISK ||
        !GetFileSizeEx(file.get(), &size) || size.QuadPart <= 0 ||
        static_cast<unsigned long long>(size.QuadPart) > max_xml_bytes) {
        invalid("cannot read XML file or invalid file size");
    }
    std::string bytes(static_cast<std::size_t>(size.QuadPart), '\0');
    std::size_t read = 0;
    while (read < bytes.size()) {
        DWORD count = 0;
        if (!ReadFile(file.get(), bytes.data() + read, static_cast<DWORD>(bytes.size() - read), &count, nullptr) || count == 0) {
            invalid("incomplete XML file read");
        }
        read += count;
    }
    return bytes;
}

}  // namespace
}  // namespace xcgui::rebuild

extern "C" HTEMP WINAPI XTemp_Load(listItemTemp_type_ nType, const wchar_t* pFileName) {
    try {
        if (!xcgui::rebuild::is_valid_template_type(static_cast<int>(nType))) { return nullptr; }
        const auto bytes = xcgui::rebuild::read_file(pFileName);
        return xcgui::rebuild::load(static_cast<int>(nType), bytes, xcgui::rebuild::Source::file);
    } catch (...) { return nullptr; }
}

extern "C" BOOL WINAPI XTemp_LoadEx(listItemTemp_type_ nType, const wchar_t* pFileName, HTEMP* pOutTemp1, HTEMP* pOutTemp2) {
    if (!xcgui::rebuild::valid_outputs(pOutTemp1, pOutTemp2)) { return FALSE; }
    try {
        if (nType != listItemTemp_type_list && nType != listItemTemp_type_listView) { return FALSE; }
        const auto bytes = xcgui::rebuild::read_file(pFileName);
        return xcgui::rebuild::load_pair(static_cast<int>(nType), bytes, pOutTemp1, pOutTemp2);
    } catch (...) { return FALSE; }
}

extern "C" HTEMP WINAPI XTemp_LoadFromString(listItemTemp_type_ nType, const char* pStringXML) {
    try {
        return xcgui::rebuild::load(static_cast<int>(nType), xcgui::rebuild::string(pStringXML), xcgui::rebuild::Source::memory);
    } catch (...) { return nullptr; }
}

extern "C" BOOL WINAPI XTemp_LoadFromStringEx(listItemTemp_type_ nType, const char* pStringXML, HTEMP* pOutTemp1, HTEMP* pOutTemp2) {
    if (!xcgui::rebuild::valid_outputs(pOutTemp1, pOutTemp2)) { return FALSE; }
    try {
        return xcgui::rebuild::load_pair(static_cast<int>(nType), xcgui::rebuild::string(pStringXML), pOutTemp1, pOutTemp2);
    } catch (...) { return FALSE; }
}

extern "C" HTEMP WINAPI XTemp_LoadFromMem(listItemTemp_type_ nType, const void* data, int length) {
    try {
        return xcgui::rebuild::load(static_cast<int>(nType), xcgui::rebuild::memory(data, length), xcgui::rebuild::Source::memory);
    } catch (...) { return nullptr; }
}

extern "C" BOOL WINAPI XTemp_LoadFromMemEx(listItemTemp_type_ nType, const void* data, int length, HTEMP* pOutTemp1, HTEMP* pOutTemp2) {
    if (!xcgui::rebuild::valid_outputs(pOutTemp1, pOutTemp2)) { return FALSE; }
    try {
        return xcgui::rebuild::load_pair(static_cast<int>(nType), xcgui::rebuild::memory(data, length), pOutTemp1, pOutTemp2);
    } catch (...) { return FALSE; }
}
