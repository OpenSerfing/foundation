/**
 * @file node.cpp
 * @brief Implementation of the Node class.
 *
 * Part of the Foundation library — OpenSerfing ecosystem.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: AnmiTaliDev <anmitalidev@nuros.org>
 */
#include "foundation/node.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_set>

namespace foundation {

namespace {

const std::unordered_set<std::string>& void_elements() {
    static const std::unordered_set<std::string> kVoid = {
        "area", "base", "br", "col", "embed", "hr", "img", "input",
        "link", "meta", "param", "source", "track", "wbr"
    };
    return kVoid;
}

bool is_void_element(const std::string& tag) {
    return void_elements().count(tag) != 0;
}

std::string escape_text(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;";  break;
        case '>': out += "&gt;";  break;
        default:  out += c;       break;
        }
    }
    return out;
}

std::string escape_attr(std::string_view value) {
    std::string out;
    out.reserve(value.size());
    for (char c : value) {
        switch (c) {
        case '&': out += "&amp;";  break;
        case '"': out += "&quot;"; break;
        default:  out += c;        break;
        }
    }
    return out;
}

bool class_list_contains(const std::string& class_attr, std::string_view cls) {
    std::size_t pos = 0;
    while (pos < class_attr.size()) {
        while (pos < class_attr.size() && std::isspace(static_cast<unsigned char>(class_attr[pos])))
            ++pos;
        std::size_t start = pos;
        while (pos < class_attr.size() && !std::isspace(static_cast<unsigned char>(class_attr[pos])))
            ++pos;
        if (pos > start && class_attr.compare(start, pos - start, cls.data(), cls.size()) == 0)
            return true;
    }
    return false;
}

} // namespace

Node::Node(NodeType type, std::string data)
    : m_type(type) {
    if (type == NodeType::Element) {
        m_tag_name = std::move(data);
    } else {
        m_text = std::move(data);
    }
}

std::shared_ptr<Node> Node::create_element(std::string tag_name) {
    return std::shared_ptr<Node>(new Node(NodeType::Element, std::move(tag_name)));
}

std::shared_ptr<Node> Node::create_text(std::string content) {
    return std::shared_ptr<Node>(new Node(NodeType::Text, std::move(content)));
}

NodeType Node::type() const noexcept { return m_type; }

std::string_view Node::tag_name() const noexcept { return m_tag_name; }

std::string_view Node::raw_text() const noexcept { return m_text; }

bool Node::is_element() const noexcept { return m_type == NodeType::Element; }

bool Node::is_text() const noexcept { return m_type == NodeType::Text; }

bool Node::is_empty() const noexcept { return m_children.empty(); }

std::size_t Node::child_count() const noexcept { return m_children.size(); }

std::size_t Node::child_element_count() const noexcept {
    std::size_t count = 0;
    for (const auto& child : m_children) {
        if (child->m_type == NodeType::Element) ++count;
    }
    return count;
}

std::string Node::text_content() const {
    if (m_type == NodeType::Text) {
        return m_text;
    }
    std::string result;
    for (const auto& child : m_children) {
        result += child->text_content();
    }
    return result;
}

void Node::set_attribute(std::string name, std::string value) {
    m_attributes[std::move(name)] = std::move(value);
}

void Node::remove_attribute(std::string_view name) {
    m_attributes.erase(std::string(name));
}

std::optional<std::string> Node::attribute(std::string_view name) const {
    auto it = m_attributes.find(std::string(name));
    if (it == m_attributes.end()) return std::nullopt;
    return it->second;
}

bool Node::has_attribute(std::string_view name) const {
    return m_attributes.count(std::string(name)) != 0;
}

const std::map<std::string, std::string>& Node::attributes() const noexcept {
    return m_attributes;
}

std::string_view Node::class_name() const noexcept {
    auto it = m_attributes.find("class");
    if (it == m_attributes.end()) return {};
    return it->second;
}

bool Node::has_class(std::string_view cls) const {
    auto it = m_attributes.find("class");
    if (it == m_attributes.end()) return false;
    return class_list_contains(it->second, cls);
}

std::string Node::id() const {
    auto it = m_attributes.find("id");
    if (it == m_attributes.end()) return {};
    return it->second;
}

void Node::append_child(std::shared_ptr<Node> child) {
    if (auto old_parent = child->m_parent.lock()) {
        old_parent->remove_child(child);
    }
    child->m_parent = shared_from_this();
    m_children.push_back(std::move(child));
}

void Node::prepend_child(std::shared_ptr<Node> child) {
    if (auto old_parent = child->m_parent.lock()) {
        old_parent->remove_child(child);
    }
    child->m_parent = shared_from_this();
    m_children.insert(m_children.begin(), std::move(child));
}

void Node::insert_before(std::shared_ptr<Node> new_node, const std::shared_ptr<Node>& reference) {
    if (!reference) {
        append_child(std::move(new_node));
        return;
    }
    if (auto old_parent = new_node->m_parent.lock()) {
        old_parent->remove_child(new_node);
    }
    auto it = std::find(m_children.begin(), m_children.end(), reference);
    new_node->m_parent = shared_from_this();
    m_children.insert(it, std::move(new_node));
}

void Node::remove_child(const std::shared_ptr<Node>& child) {
    auto it = std::find(m_children.begin(), m_children.end(), child);
    if (it != m_children.end()) {
        (*it)->m_parent.reset();
        m_children.erase(it);
    }
}

void Node::remove() {
    if (auto p = m_parent.lock()) {
        p->remove_child(shared_from_this());
    }
}

std::shared_ptr<Node> Node::clone_node(bool deep) const {
    std::shared_ptr<Node> clone;
    if (m_type == NodeType::Element) {
        clone = Node::create_element(m_tag_name);
        for (const auto& [name, value] : m_attributes) {
            clone->set_attribute(name, value);
        }
    } else {
        clone = Node::create_text(m_text);
    }
    if (deep) {
        for (const auto& child : m_children) {
            clone->append_child(child->clone_node(true));
        }
    }
    return clone;
}

const std::vector<std::shared_ptr<Node>>& Node::children() const noexcept { return m_children; }

std::vector<std::shared_ptr<Node>>& Node::children() noexcept { return m_children; }

std::shared_ptr<Node> Node::parent() const noexcept { return m_parent.lock(); }

std::shared_ptr<Node> Node::first_child() const noexcept {
    return m_children.empty() ? nullptr : m_children.front();
}

std::shared_ptr<Node> Node::last_child() const noexcept {
    return m_children.empty() ? nullptr : m_children.back();
}

std::shared_ptr<Node> Node::next_sibling() const noexcept {
    auto p = m_parent.lock();
    if (!p) return nullptr;
    const auto& siblings = p->m_children;
    for (std::size_t i = 0; i + 1 < siblings.size(); ++i) {
        if (siblings[i].get() == this) return siblings[i + 1];
    }
    return nullptr;
}

std::shared_ptr<Node> Node::previous_sibling() const noexcept {
    auto p = m_parent.lock();
    if (!p) return nullptr;
    const auto& siblings = p->m_children;
    for (std::size_t i = 1; i < siblings.size(); ++i) {
        if (siblings[i].get() == this) return siblings[i - 1];
    }
    return nullptr;
}

std::shared_ptr<Node> Node::first_element_child() const noexcept {
    for (const auto& child : m_children) {
        if (child->m_type == NodeType::Element) return child;
    }
    return nullptr;
}

std::shared_ptr<Node> Node::last_element_child() const noexcept {
    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it) {
        if ((*it)->m_type == NodeType::Element) return *it;
    }
    return nullptr;
}

std::shared_ptr<Node> Node::next_element_sibling() const noexcept {
    auto p = m_parent.lock();
    if (!p) return nullptr;
    const auto& siblings = p->m_children;
    bool found = false;
    for (const auto& s : siblings) {
        if (found && s->m_type == NodeType::Element) return s;
        if (s.get() == this) found = true;
    }
    return nullptr;
}

std::shared_ptr<Node> Node::previous_element_sibling() const noexcept {
    auto p = m_parent.lock();
    if (!p) return nullptr;
    const auto& siblings = p->m_children;
    std::shared_ptr<Node> prev;
    for (const auto& s : siblings) {
        if (s.get() == this) return prev;
        if (s->m_type == NodeType::Element) prev = s;
    }
    return nullptr;
}

std::shared_ptr<Node> Node::get_element_by_id(std::string_view id) {
    if (m_type == NodeType::Element && m_tag_name != "#document") {
        auto it = m_attributes.find("id");
        if (it != m_attributes.end() && it->second == id) return shared_from_this();
    }
    for (auto& child : m_children) {
        if (auto result = child->get_element_by_id(id)) return result;
    }
    return nullptr;
}

std::vector<std::shared_ptr<Node>> Node::get_elements_by_tag_name(std::string_view tag) {
    std::vector<std::shared_ptr<Node>> results;
    collect_by_tag(tag, results);
    return results;
}

std::vector<std::shared_ptr<Node>> Node::get_elements_by_class_name(std::string_view cls) {
    std::vector<std::shared_ptr<Node>> results;
    collect_by_class(cls, results);
    return results;
}

void Node::collect_by_tag(std::string_view tag, std::vector<std::shared_ptr<Node>>& out) {
    if (m_type == NodeType::Element && m_tag_name == tag) out.push_back(shared_from_this());
    for (auto& child : m_children) child->collect_by_tag(tag, out);
}

void Node::collect_by_class(std::string_view cls, std::vector<std::shared_ptr<Node>>& out) {
    if (m_type == NodeType::Element && has_class(cls)) out.push_back(shared_from_this());
    for (auto& child : m_children) child->collect_by_class(cls, out);
}

std::string Node::serialize() const {
    if (m_type == NodeType::Text) {
        return escape_text(m_text);
    }

    if (m_tag_name == "#document") {
        std::string result;
        for (const auto& child : m_children) result += child->serialize();
        return result;
    }

    std::string result = "<";
    result += m_tag_name;

    for (const auto& [name, value] : m_attributes) {
        result += ' ';
        result += name;
        if (!value.empty()) {
            result += "=\"";
            result += escape_attr(value);
            result += '"';
        }
    }

    if (is_void_element(m_tag_name)) {
        result += '>';
        return result;
    }

    result += '>';
    for (const auto& child : m_children) result += child->serialize();
    result += "</";
    result += m_tag_name;
    result += '>';
    return result;
}

std::string Node::inner_html() const {
    std::string result;
    for (const auto& child : m_children) result += child->serialize();
    return result;
}

std::string Node::outer_html() const { return serialize(); }

std::string Node::to_html() const { return serialize(); }

} // namespace foundation
