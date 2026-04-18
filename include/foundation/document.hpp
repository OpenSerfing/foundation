/**
 * @file document.hpp
 * @brief Document class — the root of a parsed HTML document tree.
 *
 * Part of the Foundation library — OpenSerfing ecosystem.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: AnmiTaliDev <anmitalidev@nuros.org>
 */
#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace foundation {

class Node;

/// @brief The root object representing a parsed HTML document.
///
/// Document owns the virtual root node of the DOM tree and provides
/// document-level navigation shortcuts. Use get_element_by_id(),
/// get_elements_by_tag_name(), or the structural accessors (body(), head())
/// for common lookups. For full traversal, use root() directly.
///
/// Document objects are move-only; copying is intentionally disabled to prevent
/// accidental duplication of large trees.
class Document {
public:
    /// @brief Construct a Document with the given root node.
    /// @param root The virtual root of the parsed tree. Must not be null.
    explicit Document(std::shared_ptr<Node> root);

    Document(const Document&)            = delete;
    Document& operator=(const Document&) = delete;
    Document(Document&&) noexcept        = default;
    Document& operator=(Document&&) noexcept = default;

    /// @brief Return the virtual root node ("#document") of the document tree.
    ///
    /// The root is an internal "#document" node whose children are the
    /// top-level nodes of the parsed HTML (typically the \<html\> element and
    /// any text nodes between them).
    const std::shared_ptr<Node>& root() const noexcept;

    /// @brief Return the document element (the \<html\> element), or nullptr if absent.
    ///
    /// This is the first element child of the root node.
    std::shared_ptr<Node> document_element() const;

    /// @brief Return the \<head\> element, or nullptr if absent.
    std::shared_ptr<Node> head() const;

    /// @brief Return the \<body\> element, or nullptr if absent.
    std::shared_ptr<Node> body() const;

    /// @brief Return the text content of the \<title\> element, or an empty string if absent.
    std::string title() const;

    /// @brief Search the entire tree for an element whose "id" attribute equals the given value.
    /// @param id The id attribute value to search for.
    /// @return The first matching element in tree order, or nullptr if not found.
    std::shared_ptr<Node> get_element_by_id(std::string_view id) const;

    /// @brief Collect all elements in the tree whose tag name equals the given value.
    /// @param tag Lowercase tag name (tag names are stored lowercase after parsing).
    /// @return All matching elements in tree order.
    std::vector<std::shared_ptr<Node>> get_elements_by_tag_name(std::string_view tag) const;

    /// @brief Collect all elements in the tree that carry the given class name.
    /// @param cls A single class name token (no leading dot).
    /// @return All matching elements in tree order.
    std::vector<std::shared_ptr<Node>> get_elements_by_class_name(std::string_view cls) const;

    /// @brief Return the first element in the document tree that matches the CSS selector.
    ///
    /// Supported simple selectors: tag name, .class, #id, [attr], [attr=value].
    /// Supported combinators: descendant (space) and child (>).
    /// @param selector A CSS selector string.
    /// @return The first matching element in tree order, or nullptr if not found.
    std::shared_ptr<Node> querySelector(std::string_view selector) const;

    /// @brief Create a detached element node with the given tag name.
    ///
    /// The node is not attached to the tree. Use Node::append_child() or similar
    /// to insert it.
    /// @param tag_name The tag name, stored lowercase.
    std::shared_ptr<Node> create_element(std::string tag_name) const;

    /// @brief Create a detached text node with the given content.
    ///
    /// The node is not attached to the tree.
    /// @param content The decoded text content.
    std::shared_ptr<Node> create_text_node(std::string content) const;

    /// @brief Serialize the entire document back to an HTML string.
    /// @return The HTML representation of the document.
    std::string to_html() const;

private:
    std::shared_ptr<Node> m_root;
};

} // namespace foundation
