// Internal object model for the reconstructed template module.
#ifndef XCGUI_REBUILD_TEMP_INTERNAL_H
#define XCGUI_REBUILD_TEMP_INTERNAL_H

#include "xcgui_temp.h"

#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace xcgui::rebuild {

struct Attribute {
    std::wstring name;
    std::wstring value;
};

// Only the two statically confirmed Ex-list metadata values are modeled.
struct ColumnExtension {
    int start;
    int count;
};

class Node;
class Template;

struct Registry {
    std::mutex mutex;
    std::unordered_set<Template*> templates;
    std::unordered_set<Node*> nodes;
};

// The registry is intentionally process-lifetime so object destructors remain
// valid during DLL unload/static destruction.
Registry& registry();

bool is_valid_template_type(int type);
bool is_list_template_type(int type);
Template* as_template(HTEMP handle);
Node* as_node(void* handle);

class Node {
public:
    explicit Node(int type);
    ~Node();
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    int type() const noexcept { return type_; }
    const std::wstring& type_label() const noexcept { return type_label_; }
    void set_type_label(std::wstring label) { type_label_ = std::move(label); }
    const std::vector<Attribute>& attributes() const noexcept { return attributes_; }
    const std::optional<ColumnExtension>& column_extension() const noexcept { return column_extension_; }
    void set_column_extension(ColumnExtension value) { column_extension_ = value; }
    bool attached() const noexcept { return attached_; }
    void set_attached(bool value) noexcept { attached_ = value; }
    Node* parent() const noexcept { return parent_; }
    void set_parent(Node* parent) noexcept { parent_ = parent; }

    // Returns true for an update or an append. An empty name is a successful
    // no-op, matching the original attribute setter.
    bool set_attribute(const std::wstring& name, const std::wstring& value);

    // Depth-first search: self first, then children in list order.
    Node* find_by_item_id(int item_id);

    // Deep copy of type label, attributes and the complete child subtree.
    // The returned node is detached (not owned by a template or parent).
    std::unique_ptr<Node> clone() const;

    // True when candidate is this node or one of its descendants.
    bool contains(const Node* candidate) const;

    void adopt_child(Node* child);
    const std::vector<std::unique_ptr<Node>>& children() const noexcept { return children_; }

private:
    int type_;
    std::wstring type_label_;
    std::vector<Attribute> attributes_;
    Node* parent_ = nullptr;
    std::vector<std::unique_ptr<Node>> children_;
    bool attached_ = false;
    std::optional<ColumnExtension> column_extension_;
};

class Template {
public:
    explicit Template(int type);
    ~Template();
    Template(const Template&) = delete;
    Template& operator=(const Template&) = delete;

    int type() const noexcept { return type_; }
    bool is_list() const noexcept { return is_list_template_type(type_); }
    std::unique_ptr<Template> clone() const;

    bool can_add_root() const noexcept { return is_list() || !single_root_; }
    void adopt_root(Node* node);
    bool insert_root(std::size_t index, Node* node);
    void erase_root(std::size_t index);
    void move_root(std::size_t source, std::size_t destination);
    std::size_t root_count() const noexcept;
    Node* root_at(std::size_t index) const noexcept;

    // Private same-build inspection/loader helpers; not public DLL exports.
    const std::wstring& name() const noexcept { return name_; }
    const std::wstring& detail() const noexcept { return detail_; }
    Node* single_root() const noexcept { return single_root_.get(); }
    const std::vector<std::unique_ptr<Node>>& list_roots() const noexcept { return roots_; }

private:
    int type_;
    std::wstring name_;
    std::wstring detail_;
    std::unique_ptr<Node> single_root_;
    std::vector<std::unique_ptr<Node>> roots_;
};

}  // namespace xcgui::rebuild

#endif  // XCGUI_REBUILD_TEMP_INTERNAL_H
