// Independent XML syntax/UTF-8 layer. This never opens files or resolves URIs.
#include "temp_xml.h"

#include <windows.h>

#include <cstdint>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace xcgui::rebuild {
namespace {

[[noreturn]] void invalid(const char* message) {
    throw std::invalid_argument(message);
}

bool space(wchar_t value) noexcept {
    return value == L' ' || value == L'\t' || value == L'\r' || value == L'\n';
}

bool xml_character(std::uint32_t value) noexcept {
    return value == 9 || value == 10 || value == 13 ||
        (value >= 0x20 && value <= 0xD7FF) ||
        (value >= 0xE000 && value <= 0xFFFD) ||
        (value >= 0x10000 && value <= 0x10FFFF);
}

std::uint32_t code_point(const std::wstring& text, std::size_t position, std::size_t& width) {
    const std::uint32_t first = static_cast<std::uint16_t>(text[position]);
    width = 1;
    if (first >= 0xD800 && first <= 0xDBFF) {
        if (position + 1 >= text.size()) {
            invalid("unpaired UTF-16 surrogate");
        }
        const std::uint32_t second = static_cast<std::uint16_t>(text[position + 1]);
        if (second < 0xDC00 || second > 0xDFFF) {
            invalid("unpaired UTF-16 surrogate");
        }
        width = 2;
        return 0x10000 + ((first - 0xD800) << 10) + second - 0xDC00;
    }
    if (first >= 0xDC00 && first <= 0xDFFF) {
        invalid("unpaired UTF-16 surrogate");
    }
    return first;
}

bool name_start(std::uint32_t c) noexcept {
    return c == ':' || c == '_' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
        (c >= 0xC0 && c <= 0xD6) || (c >= 0xD8 && c <= 0xF6) ||
        (c >= 0xF8 && c <= 0x2FF) || (c >= 0x370 && c <= 0x37D) ||
        (c >= 0x37F && c <= 0x1FFF) || (c >= 0x200C && c <= 0x200D) ||
        (c >= 0x2070 && c <= 0x218F) || (c >= 0x2C00 && c <= 0x2FEF) ||
        (c >= 0x3001 && c <= 0xD7FF) || (c >= 0xF900 && c <= 0xFDCF) ||
        (c >= 0xFDF0 && c <= 0xFFFD) || (c >= 0x10000 && c <= 0xEFFFF);
}

bool name_character(std::uint32_t c) noexcept {
    return name_start(c) || c == '-' || c == '.' || (c >= '0' && c <= '9') ||
        c == 0xB7 || (c >= 0x300 && c <= 0x36F) || (c >= 0x203F && c <= 0x2040);
}

void append_character(std::wstring& destination, std::uint32_t value) {
    if (!xml_character(value)) {
        invalid("invalid XML character reference");
    }
    if (value <= 0xFFFF) {
        destination.push_back(static_cast<wchar_t>(value));
    } else {
        value -= 0x10000;
        destination.push_back(static_cast<wchar_t>(0xD800 + (value >> 10)));
        destination.push_back(static_cast<wchar_t>(0xDC00 + (value & 0x3FF)));
    }
}

std::wstring utf8(std::string_view bytes) {
    if (bytes.empty() || bytes.size() > max_xml_bytes) {
        invalid("empty or oversized XML input");
    }
    if (bytes.back() == '\0') {
        bytes.remove_suffix(1);
    }
    if (bytes.empty()) {
        invalid("empty XML input");
    }
    const int length = static_cast<int>(bytes.size());
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), length, nullptr, 0);
    if (count == 0) {
        invalid("input is not valid UTF-8");
    }
    std::wstring text(static_cast<std::size_t>(count), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), length, text.data(), count) != count) {
        invalid("UTF-8 conversion failed");
    }
    for (std::size_t position = 0; position < text.size();) {
        std::size_t width = 0;
        if (!xml_character(code_point(text, position, width))) {
            invalid("input contains an invalid XML character");
        }
        position += width;
    }
    return text;
}

std::wstring ascii_lower(std::wstring value) {
    for (wchar_t& c : value) {
        if (c >= L'A' && c <= L'Z') {
            c += L'a' - L'A';
        }
    }
    return value;
}

class Parser {
public:
    explicit Parser(std::wstring text) : text_(std::move(text)) {
        if (!text_.empty() && text_[0] == 0xFEFF) {
            position_ = 1;
        }
    }

    XmlDocument document() {
        whitespace();
        if (starts(L"<?xml") && position_ + 5 < text_.size() && space(text_[position_ + 5])) {
            declaration();
        }
        misc();
        XmlDocument result;
        while (position_ < text_.size()) {
            result.roots.push_back(element(0));
            misc();
        }
        if (result.roots.empty()) {
            invalid("XML contains no element");
        }
        return result;
    }

private:
    bool starts(std::wstring_view token) const noexcept {
        return std::wstring_view(text_).substr(position_, token.size()) == token;
    }

    void expect(std::wstring_view token) {
        if (!starts(token)) {
            invalid("unexpected XML token");
        }
        position_ += token.size();
    }

    bool whitespace() noexcept {
        const std::size_t before = position_;
        while (position_ < text_.size() && space(text_[position_])) {
            ++position_;
        }
        return before != position_;
    }

    std::wstring name() {
        if (position_ >= text_.size()) {
            invalid("missing XML name");
        }
        std::size_t width = 0;
        if (!name_start(code_point(text_, position_, width))) {
            invalid("invalid XML name");
        }
        const std::size_t begin = position_;
        position_ += width;
        while (position_ < text_.size() && name_character(code_point(text_, position_, width))) {
            position_ += width;
        }
        return text_.substr(begin, position_ - begin);
    }

    void entity(std::wstring& destination) {
        expect(L"&");
        const std::size_t end = text_.find(L';', position_);
        if (end == std::wstring::npos) {
            invalid("unterminated XML entity");
        }
        const std::wstring_view value(text_.data() + position_, end - position_);
        position_ = end + 1;
        if (value == L"amp") { destination.push_back(L'&'); }
        else if (value == L"lt") { destination.push_back(L'<'); }
        else if (value == L"gt") { destination.push_back(L'>'); }
        else if (value == L"quot") { destination.push_back(L'"'); }
        else if (value == L"apos") { destination.push_back(L'\''); }
        else if (!value.empty() && value[0] == L'#') {
            std::size_t cursor = 1;
            unsigned base = 10;
            if (cursor < value.size() && value[cursor] == L'x') {
                base = 16;
                ++cursor;
            }
            if (cursor == value.size()) {
                invalid("empty character reference");
            }
            std::uint32_t number = 0;
            for (; cursor < value.size(); ++cursor) {
                const wchar_t c = value[cursor];
                unsigned digit = 16;
                if (c >= L'0' && c <= L'9') { digit = c - L'0'; }
                else if (c >= L'a' && c <= L'f') { digit = c - L'a' + 10; }
                else if (c >= L'A' && c <= L'F') { digit = c - L'A' + 10; }
                if (digit >= base || number > (0x10FFFF - digit) / base) {
                    invalid("invalid character reference");
                }
                number = number * base + digit;
            }
            append_character(destination, number);
        } else {
            invalid("unknown XML entity; external entities are unsupported");
        }
    }

    std::wstring quoted_value(bool literal = false) {
        if (position_ == text_.size() || (text_[position_] != L'\'' && text_[position_] != L'"')) {
            invalid("XML attribute value must be quoted");
        }
        const wchar_t quote = text_[position_++];
        std::wstring result;
        while (position_ < text_.size() && text_[position_] != quote) {
            const wchar_t c = text_[position_];
            if (c == L'<') {
                invalid("raw '<' in attribute");
            }
            if (c == L'&') {
                if (literal) {
                    invalid("entity references are not allowed in XML declarations");
                }
                entity(result);
            } else {
                ++position_;
                if (!literal && c == L'\r' && position_ < text_.size() && text_[position_] == L'\n') {
                    ++position_;
                }
                result.push_back(!literal && space(c) ? L' ' : c);
            }
        }
        if (position_ == text_.size()) {
            invalid("unterminated XML attribute");
        }
        ++position_;
        return result;
    }

    std::vector<XmlAttribute> attributes(std::wstring_view close, bool literal = false) {
        std::vector<XmlAttribute> result;
        while (true) {
            const bool separated = whitespace();
            if (starts(close) || (close == L">" && starts(L"/>"))) {
                return result;
            }
            if (!separated || result.size() >= max_xml_attributes) {
                invalid("missing attribute separator or too many attributes");
            }
            std::wstring key = name();
            whitespace();
            expect(L"=");
            whitespace();
            result.push_back(XmlAttribute{std::move(key), quoted_value(literal)});
        }
    }

    void declaration() {
        expect(L"<?xml");
        // Declaration pseudo-attributes are literal, not ordinary XML attributes.
        const auto values = attributes(L"?>", true);
        std::unordered_set<std::wstring> declaration_names;
        for (const auto& value : values) {
            if (!declaration_names.insert(value.name).second) {
                invalid("duplicate XML declaration attribute");
            }
        }
        expect(L"?>");
        if (values.empty() || values.front().name != L"version" || values.front().value != L"1.0") {
            invalid("only XML 1.0 declarations are supported");
        }
        bool saw_standalone = false;
        for (std::size_t i = 1; i < values.size(); ++i) {
            const auto& attribute = values[i];
            if (attribute.name == L"encoding") {
                if (saw_standalone || ascii_lower(attribute.value) != L"utf-8") {
                    invalid("encoding must be UTF-8 and precede standalone");
                }
            } else if (attribute.name == L"standalone") {
                if (attribute.value != L"yes" && attribute.value != L"no") {
                    invalid("invalid standalone declaration");
                }
                saw_standalone = true;
            } else {
                invalid("unsupported XML declaration attribute");
            }
        }
    }

    void comment() {
        expect(L"<!--");
        const std::size_t end = text_.find(L"-->", position_);
        if (end == std::wstring::npos || text_.find(L"--", position_) != end) {
            invalid("invalid or unterminated XML comment");
        }
        position_ = end + 3;
    }

    void instruction() {
        expect(L"<?");
        const std::wstring target = name();
        if (ascii_lower(target) == L"xml") {
            invalid("misplaced XML declaration");
        }
        if (!starts(L"?>") && !whitespace()) {
            invalid("invalid processing instruction");
        }
        const std::size_t end = text_.find(L"?>", position_);
        if (end == std::wstring::npos) {
            invalid("unterminated processing instruction");
        }
        position_ = end + 2;
    }

    void misc() {
        while (true) {
            whitespace();
            if (starts(L"<!--")) { comment(); }
            else if (starts(L"<?")) { instruction(); }
            else if (starts(L"<!")) { invalid("DTD and external declarations are unsupported"); }
            else { return; }
        }
    }

    XmlElement element(std::size_t depth) {
        if (depth >= max_xml_depth || ++elements_ > max_xml_elements) {
            invalid("XML depth or element limit exceeded");
        }
        expect(L"<");
        XmlElement result;
        result.name = name();
        result.attributes = attributes(L">");
        if (starts(L"/>")) {
            position_ += 2;
            return result;
        }
        expect(L">");
        while (true) {
            if (position_ == text_.size()) {
                invalid("unclosed XML element");
            }
            if (starts(L"</")) {
                position_ += 2;
                if (name() != result.name) {
                    invalid("mismatched closing element");
                }
                whitespace();
                expect(L">");
                return result;
            }
            if (starts(L"<!--")) { comment(); }
            else if (starts(L"<?")) { instruction(); }
            else if (starts(L"<!")) { invalid("DTD/CDATA content is unsupported"); }
            else if (starts(L"<")) { result.children.push_back(element(depth + 1)); }
            else {
                std::wstring text;
                while (position_ < text_.size() && text_[position_] != L'<') {
                    if (text_[position_] == L'&') { entity(text); }
                    else { text.push_back(text_[position_++]); }
                }
                for (wchar_t c : text) {
                    if (!space(c)) {
                        invalid("non-whitespace text is outside the template model");
                    }
                }
            }
        }
    }

    std::wstring text_;
    std::size_t position_ = 0;
    std::size_t elements_ = 0;
};

}  // namespace

XmlDocument parse_template_document(std::string_view bytes) {
    return Parser(utf8(bytes)).document();
}

}  // namespace xcgui::rebuild
