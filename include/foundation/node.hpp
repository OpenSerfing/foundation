/**
 * @file node.hpp
 * @brief DOM Node class for the Foundation HTML parsing library.
 *
 * Part of the Foundation library — OpenSerfing ecosystem.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: AnmiTaliDev <anmitalidev@nuros.org>
 */
#pragma once

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace foundation {

/// @brief Describes the kind of a DOM node.
enum class NodeType {
    Element, ///< An HTML element node, e.g. \<div\>.
    Text     ///< A text node containing decoded character data.
};

/// @brief A node in the DOM-like in-memory tree produced by the parser.
///
/// Nodes are always heap-allocated and reference-counted via std::shared_ptr.
/// Parent links are stored as std::weak_ptr to avoid reference cycles.
/// All mutations keep the parent/sibling relationships consistent.
class Node : public std::enable_shared_from_this<Node> {
public:
    /// @brief Create an element node with the given tag name.
    /// @param tag_name The HTML tag name (e.g. "div", "span"). Stored in lowercase.
    /// @return A shared_ptr to the newly created element node.
    static std::shared_ptr<Node> create_element(std::string tag_name);

    /// @brief Create a text node with the given character content.
    /// @param content Decoded text content (HTML entities already resolved).
    /// @return A shared_ptr to the newly created text node.
    static std::shared_ptr<Node> create_text(std::string content);

    /// @brief Return the type of this node.
    NodeType type() const noexcept;

    /// @brief Return the tag name for element nodes, or an empty view for text nodes.
    std::string_view tag_name() const noexcept;

    /// @brief Return the decoded character data for text nodes, or empty for element nodes.
    std::string_view raw_text() const noexcept;

    /// @brief Return the concatenated text of this node and all descendants in tree order.
    ///
    /// For text nodes this is equivalent to raw_text().
    /// For element nodes all descendant text nodes are concatenated in document order.
    std::string text_content() const;

    /// @brief Return true if this is an element node.
    bool is_element() const noexcept;

    /// @brief Return true if this is a text node.
    bool is_text() const noexcept;

    /// @brief Return true if this element node has no children.
    bool is_empty() const noexcept;

    /// @brief Return the number of direct children of any type.
    std::size_t child_count() const noexcept;

    /// @brief Return the number of direct element children (text nodes excluded).
    std::size_t child_element_count() const noexcept;

    /// @brief Set or replace an attribute on this element node.
    /// @param name  The attribute name (stored lowercase as per HTML5 spec).
    /// @param value The attribute value (stored as-is).
    void set_attribute(std::string name, std::string value);

    /// @brief Remove the named attribute if present. No-op if absent.
    /// @param name The attribute name.
    void remove_attribute(std::string_view name);

    /// @brief Return the value of the named attribute, or std::nullopt if absent.
    /// @param name The attribute name.
    std::optional<std::string> attribute(std::string_view name) const;

    /// @brief Return true if this node has the named attribute.
    /// @param name The attribute name.
    bool has_attribute(std::string_view name) const;

    /// @brief Return a read-only view of all attributes in sorted (alphabetical) order.
    const std::map<std::string, std::string>& attributes() const noexcept;

    /// @brief Return the value of the "class" attribute, or an empty view if absent.
    std::string_view class_name() const noexcept;

    /// @brief Return true if the "class" attribute contains the given class token.
    /// @param cls A single class name (not a selector, no leading dot).
    bool has_class(std::string_view cls) const;

    /// @brief Return the "id" attribute value, or an empty string if absent.
    std::string id() const;

    /// @brief Append a child node, setting its parent pointer to this node.
    ///
    /// If the child already has a parent, it is detached first.
    /// @param child The node to append. Must not be null.
    void append_child(std::shared_ptr<Node> child);

    /// @brief Prepend a child node, inserting it before all existing children.
    /// @param child The node to prepend. Must not be null.
    void prepend_child(std::shared_ptr<Node> child);

    /// @brief Insert new_node immediately before the reference child.
    ///
    /// If reference is null, new_node is appended at the end.
    /// @param new_node  The node to insert.
    /// @param reference An existing child of this node, or nullptr.
    void insert_before(std::shared_ptr<Node> new_node, const std::shared_ptr<Node>& reference);

    /// @brief Remove the given direct child from this node.
    ///
    /// Clears the removed child's parent pointer.
    /// @param child A direct child of this node. No-op if not found.
    void remove_child(const std::shared_ptr<Node>& child);

    /// @brief Detach this node from its parent. No-op if this node has no parent.
    void remove();

    /// @brief Create a deep or shallow copy of this node.
    ///
    /// A deep clone copies the entire subtree. A shallow clone copies only
    /// this node and its attributes, producing a childless element.
    /// The clone has no parent.
    ///
    /// @param deep If true (default), the entire subtree is cloned.
    /// @return The cloned node.
    std::shared_ptr<Node> clone_node(bool deep = true) const;

    /// @brief Return a read-only view of this node's direct children.
    const std::vector<std::shared_ptr<Node>>& children() const noexcept;

    /// @brief Return a mutable view of this node's direct children.
    std::vector<std::shared_ptr<Node>>& children() noexcept;

    /// @brief Return this node's parent, or nullptr if this node has no parent.
    std::shared_ptr<Node> parent() const noexcept;

    /// @brief Return the first child of any type, or nullptr if there are no children.
    std::shared_ptr<Node> first_child() const noexcept;

    /// @brief Return the last child of any type, or nullptr if there are no children.
    std::shared_ptr<Node> last_child() const noexcept;

    /// @brief Return the next sibling of any type, or nullptr if this is the last child.
    std::shared_ptr<Node> next_sibling() const noexcept;

    /// @brief Return the previous sibling of any type, or nullptr if this is the first child.
    std::shared_ptr<Node> previous_sibling() const noexcept;

    /// @brief Return the first direct element child, or nullptr if none.
    std::shared_ptr<Node> first_element_child() const noexcept;

    /// @brief Return the last direct element child, or nullptr if none.
    std::shared_ptr<Node> last_element_child() const noexcept;

    /// @brief Return the next sibling that is an element, or nullptr if none.
    std::shared_ptr<Node> next_element_sibling() const noexcept;

    /// @brief Return the previous sibling that is an element, or nullptr if none.
    std::shared_ptr<Node> previous_element_sibling() const noexcept;

    /// @brief Search this node and all descendants for an element whose "id" attribute
    ///        equals the given value. Returns the first match in tree order.
    /// @param id The id attribute value to search for.
    std::shared_ptr<Node> get_element_by_id(std::string_view id);

    /// @brief Collect all descendant elements (and this node) whose tag name matches.
    /// @param tag Lowercase tag name. Tag names are stored lowercase after parsing.
    std::vector<std::shared_ptr<Node>> get_elements_by_tag_name(std::string_view tag);

    /// @brief Collect all descendant elements (and this node) that carry the given class.
    /// @param cls A single class name token (no leading dot).
    std::vector<std::shared_ptr<Node>> get_elements_by_class_name(std::string_view cls);

    /// @brief Return the first descendant element (or this element) that matches the CSS selector.
    ///
    /// Supported simple selectors: tag name, .class, #id, [attr], [attr=value].
    /// Supported combinators: descendant (space) and child (>).
    /// @param selector A CSS selector string.
    /// @return The first matching element in tree order, or nullptr if not found.
    std::shared_ptr<Node> querySelector(std::string_view selector);

    /// @brief Serialize the children of this node to an HTML string (innerHTML semantics).
    /// @return The serialized HTML of the subtree children.
    std::string inner_html() const;

    /// @brief Serialize this node and its subtree to an HTML string (outerHTML semantics).
    /// @return The serialized HTML of this node and its subtree.
    std::string outer_html() const;

    /// @brief Alias for outer_html() — serialize this node and its subtree.
    std::string to_html() const;

private:
    explicit Node(NodeType type, std::string data);

    void collect_by_tag(std::string_view tag, std::vector<std::shared_ptr<Node>>& out);
    void collect_by_class(std::string_view cls, std::vector<std::shared_ptr<Node>>& out);
    std::string serialize() const;

    NodeType m_type;
    std::string m_tag_name;
    std::string m_text;
    std::map<std::string, std::string> m_attributes;
    std::vector<std::shared_ptr<Node>> m_children;
    std::weak_ptr<Node> m_parent;
};

} // namespace foundation
