// Object lifetime, ownership and lookup for the template tree.
#include "temp_internal.h"

#include <cwchar>
#include <limits>

namespace xcgui::rebuild {
namespace {

int parse_item_id(const std::wstring& text) {
    wchar_t* end = nullptr;
    const long value = std::wcstol(text.c_str(), &end, 10);
    if (end == text.c_str()) {
        return 0;
    }
    if (value > std::numeric_limits<int>::max()) {
        return std::numeric_limits<int>::max();
    }
    if (value < std::numeric_limits<int>::min()) {
        return std::numeric_limits<int>::min();
    }
    return static_cast<int>(value);
}

}  // namespace

Registry& registry() {
    static Registry* instance = new Registry();
    return *instance;
}

bool is_valid_template_type(int type) {
    switch (type) {
        case listItemTemp_type_tree:
        case listItemTemp_type_listBox:
        case listItemTemp_type_list_head:
        case listItemTemp_type_list_item:
        case listItemTemp_type_listView_group:
        case listItemTemp_type_listView_item:
            return true;
        default:
            return false;
    }
}

bool is_list_template_type(int type) {
    return type == listItemTemp_type_list_head || type == listItemTemp_type_list_item;
}

Template* as_template(HTEMP handle) {
    if (handle == nullptr) {
        return nullptr;
    }
    auto& templates = registry().templates;
    const auto found = templates.find(static_cast<Template*>(handle));
    return found == templates.end() ? nullptr : *found;
}

Node* as_node(void* handle) {
    if (handle == nullptr) {
        return nullptr;
    }
    auto& nodes = registry().nodes;
    const auto found = nodes.find(static_cast<Node*>(handle));
    return found == nodes.end() ? nullptr : *found;
}

Node::Node(int type)
    : type_(type), type_label_(L"type:") {
    type_label_ += std::to_wstring(type);
    registry().nodes.insert(this);
}

Node::~Node() {
    registry().nodes.erase(this);
}

bool Node::set_attribute(const std::wstring& name, const std::wstring& value) {
    if (name.empty()) {
        return true;
    }
    for (Attribute& attribute : attributes_) {
        if (attribute.name == name) {
            attribute.value = value;
            return true;
        }
    }
    attributes_.push_back(Attribute{name, value});
    return true;
}

Node* Node::find_by_item_id(int item_id) {
    for (const Attribute& attribute : attributes_) {
        if (attribute.name == L"itemID" && parse_item_id(attribute.value) == item_id) {
            return this;
        }
    }
    for (const auto& child : children_) {
        if (Node* found = child->find_by_item_id(item_id)) {
            return found;
        }
    }
    return nullptr;
}

std::unique_ptr<Node> Node::clone() const {
    auto copy = std::make_unique<Node>(type_);
    copy->type_label_ = type_label_;
    copy->attributes_ = attributes_;
    copy->column_extension_ = column_extension_;
    copy->children_.reserve(children_.size());
    for (const auto& child : children_) {
        std::unique_ptr<Node> child_copy = child->clone();
        child_copy->parent_ = copy.get();
        child_copy->attached_ = true;
        copy->children_.push_back(std::move(child_copy));
    }
    return copy;
}

bool Node::contains(const Node* candidate) const {
    for (const Node* current = candidate; current != nullptr; current = current->parent_) {
        if (current == this) {
            return true;
        }
    }
    return false;
}

void Node::adopt_child(Node* child) {
    std::unique_ptr<Node> owned(child);
    owned->parent_ = this;
    owned->attached_ = true;
    children_.push_back(std::move(owned));
}

Template::Template(int type) : type_(type) {
    registry().templates.insert(this);
}

Template::~Template() {
    registry().templates.erase(this);
}

std::unique_ptr<Template> Template::clone() const {
    auto copy = std::make_unique<Template>(type_);
    copy->name_ = name_;
    copy->detail_ = detail_;
    if (is_list()) {
        copy->roots_.reserve(roots_.size());
        for (const auto& root : roots_) {
            std::unique_ptr<Node> root_copy = root->clone();
            root_copy->set_attached(true);
            copy->roots_.push_back(std::move(root_copy));
        }
    } else if (single_root_) {
        std::unique_ptr<Node> root_copy = single_root_->clone();
        root_copy->set_attached(true);
        copy->single_root_ = std::move(root_copy);
    }
    return copy;
}

void Template::adopt_root(Node* node) {
    std::unique_ptr<Node> owned(node);
    owned->set_attached(true);
    if (is_list()) {
        roots_.push_back(std::move(owned));
    } else {
        single_root_ = std::move(owned);
    }
}

bool Template::insert_root(std::size_t index, Node* node) {
    if (!is_list() || index > roots_.size() || node == nullptr) {
        return false;
    }
    std::unique_ptr<Node> owned(node);
    owned->set_attached(true);
    roots_.insert(roots_.begin() + static_cast<std::ptrdiff_t>(index), std::move(owned));
    return true;
}

void Template::erase_root(std::size_t index) {
    roots_.erase(roots_.begin() + static_cast<std::ptrdiff_t>(index));
}

void Template::move_root(std::size_t source, std::size_t destination) {
    std::unique_ptr<Node> moving = std::move(roots_[source]);
    roots_.erase(roots_.begin() + static_cast<std::ptrdiff_t>(source));
    const std::size_t target = destination > source ? destination - 1 : destination;
    roots_.insert(roots_.begin() + static_cast<std::ptrdiff_t>(target), std::move(moving));
}

std::size_t Template::root_count() const noexcept {
    return is_list() ? roots_.size() : (single_root_ ? 1 : 0);
}

Node* Template::root_at(std::size_t index) const noexcept {
    if (is_list()) {
        return index < roots_.size() ? roots_[index].get() : nullptr;
    }
    return index == 0 ? single_root_.get() : nullptr;
}

}  // namespace xcgui::rebuild
