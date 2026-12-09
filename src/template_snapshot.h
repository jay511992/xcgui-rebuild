#pragma once
#include <string>
#include <utility>
#include <vector>

namespace xcgui::ui {
struct TemplateNode {
    int type = 0;
    std::vector<std::pair<std::wstring, std::wstring>> attributes;
    std::vector<TemplateNode> children;
};
struct TemplateDefinition {
    int type = 0;
    TemplateNode root;
};
// The template registry and element registry are separate public handle domains.
bool SnapshotTemplate(void* handle, TemplateDefinition& result);
std::wstring Attribute(const TemplateNode& node, const wchar_t* name, const wchar_t* fallback = L"");
}
