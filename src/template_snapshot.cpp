#include "temp_internal.h"
#include "template_snapshot.h"

namespace xcgui::ui {
namespace {
TemplateNode CopyNode(const rebuild::Node& node) {
    TemplateNode result;
    result.type = node.type();
    for (const auto& attr : node.attributes()) result.attributes.emplace_back(attr.name, attr.value);
    for (const auto& child : node.children()) result.children.push_back(CopyNode(*child));
    return result;
}
}
bool SnapshotTemplate(void* handle, TemplateDefinition& result) {
    std::lock_guard<std::mutex> lock(rebuild::registry().mutex);
    auto* temp = rebuild::as_template(handle);
    if (!temp || !temp->single_root()) return false;
    TemplateDefinition copy;
    copy.type = temp->type();
    copy.root = CopyNode(*temp->single_root());
    result = std::move(copy);
    return true;
}
std::wstring Attribute(const TemplateNode& node, const wchar_t* name, const wchar_t* fallback) {
    for (const auto& attr : node.attributes) if (attr.first == name) return attr.second;
    return fallback;
}
}
