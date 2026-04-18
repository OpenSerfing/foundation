/**
 * @file document.cpp
 * @brief Implementation of the Document class.
 *
 * Part of the Foundation library — OpenSerfing ecosystem.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: AnmiTaliDev <anmitalidev@nuros.org>
 */
#include "foundation/document.hpp"

#include "foundation/node.hpp"

namespace foundation {

Document::Document(std::shared_ptr<Node> root)
    : m_root(std::move(root)) {}

const std::shared_ptr<Node>& Document::root() const noexcept { return m_root; }

std::shared_ptr<Node> Document::document_element() const {
    return m_root->first_element_child();
}

std::shared_ptr<Node> Document::head() const {
    auto html = document_element();
    if (!html) return nullptr;
    for (const auto& child : html->children()) {
        if (child->is_element() && child->tag_name() == "head") return child;
    }
    return nullptr;
}

std::shared_ptr<Node> Document::body() const {
    auto html = document_element();
    if (!html) return nullptr;
    for (const auto& child : html->children()) {
        if (child->is_element() && child->tag_name() == "body") return child;
    }
    return nullptr;
}

std::string Document::title() const {
    auto titles = get_elements_by_tag_name("title");
    if (titles.empty()) return {};
    return titles[0]->text_content();
}

std::shared_ptr<Node> Document::get_element_by_id(std::string_view id) const {
    return m_root->get_element_by_id(id);
}

std::vector<std::shared_ptr<Node>> Document::get_elements_by_tag_name(std::string_view tag) const {
    return m_root->get_elements_by_tag_name(tag);
}

std::vector<std::shared_ptr<Node>> Document::get_elements_by_class_name(std::string_view cls) const {
    return m_root->get_elements_by_class_name(cls);
}

std::shared_ptr<Node> Document::querySelector(std::string_view selector) const {
    return m_root->querySelector(selector);
}

std::shared_ptr<Node> Document::create_element(std::string tag_name) const {
    return Node::create_element(std::move(tag_name));
}

std::shared_ptr<Node> Document::create_text_node(std::string content) const {
    return Node::create_text(std::move(content));
}

std::string Document::to_html() const { return m_root->to_html(); }

} // namespace foundation
