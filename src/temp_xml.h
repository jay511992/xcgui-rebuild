// Bounded UTF-8 XML fragment parser; no resource lookup or external entities.
#ifndef XCGUI_REBUILD_TEMP_XML_H
#define XCGUI_REBUILD_TEMP_XML_H

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace xcgui::rebuild {

inline constexpr std::size_t max_xml_bytes = 16 * 1024 * 1024;
inline constexpr std::size_t max_xml_depth = 128;
inline constexpr std::size_t max_xml_elements = 100000;
inline constexpr std::size_t max_xml_attributes = 4096;

struct XmlAttribute {
    std::wstring name;
    std::wstring value;
};

struct XmlElement {
    std::wstring name;
    std::vector<XmlAttribute> attributes;
    std::vector<XmlElement> children;
};

struct XmlDocument {
    // XCGUI files may have a <head/> sibling before the template element.
    std::vector<XmlElement> roots;
};

// Throws std::invalid_argument on malformed/unsupported input. An optional
// UTF-8 BOM and a single terminal NUL byte are accepted; embedded NULs are not.
// Text/CDATA content is not part of the template model: only whitespace text
// is accepted. Comments and ordinary processing instructions are ignored.
XmlDocument parse_template_document(std::string_view bytes);

}  // namespace xcgui::rebuild

#endif  // XCGUI_REBUILD_TEMP_XML_H
