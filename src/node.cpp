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

struct SimpleSelector {
    enum class Type { Tag, Class, Id, AttrPresence, AttrValue };
    Type type;
    std::string name;
    std::string value;
};

enum class Combinator { Descendant, Child };

struct SelectorStep {
    std::vector<SimpleSelector> parts;
    Combinator combinator;
};

using ParsedSelector = std::vector<SelectorStep>;

static ParsedSelector parse_selector(std::string_view s) {
    ParsedSelector result;
    std::size_t i = 0;

    auto skip_ws = [&]() {
        while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    };

    Combinator pending = Combinator::Descendant;

    while (i < s.size()) {
        skip_ws();
        if (i >= s.size()) break;

        if (s[i] == '>') {
            pending = Combinator::Child;
            ++i;
            continue;
        }

        SelectorStep step;
        step.combinator = pending;
        pending = Combinator::Descendant;

        while (i < s.size() && !std::isspace(static_cast<unsigned char>(s[i])) && s[i] != '>') {
            if (s[i] == '#') {
                ++i;
                std::size_t start = i;
                while (i < s.size() && !std::isspace(static_cast<unsigned char>(s[i]))
                       && s[i] != '>' && s[i] != '#' && s[i] != '.' && s[i] != '[')
                    ++i;
                if (i > start)
                    step.parts.push_back({SimpleSelector::Type::Id, std::string(s.substr(start, i - start)), {}});
            } else if (s[i] == '.') {
                ++i;
                std::size_t start = i;
                while (i < s.size() && !std::isspace(static_cast<unsigned char>(s[i]))
                       && s[i] != '>' && s[i] != '#' && s[i] != '.' && s[i] != '[')
                    ++i;
                if (i > start)
                    step.parts.push_back({SimpleSelector::Type::Class, std::string(s.substr(start, i - start)), {}});
            } else if (s[i] == '[') {
                ++i;
                std::size_t start = i;
                while (i < s.size() && s[i] != ']') ++i;
                std::string content(s.substr(start, i - start));
                if (i < s.size()) ++i;

                auto eq = content.find('=');
                if (eq == std::string::npos) {
                    step.parts.push_back({SimpleSelector::Type::AttrPresence, std::move(content), {}});
                } else {
                    std::string attr_name = content.substr(0, eq);
                    std::string attr_val  = content.substr(eq + 1);
                    if (!attr_val.empty() && (attr_val.front() == '"' || attr_val.front() == '\''))
                        attr_val = attr_val.substr(1);
                    if (!attr_val.empty() && (attr_val.back() == '"' || attr_val.back() == '\''))
                        attr_val.pop_back();
                    step.parts.push_back({SimpleSelector::Type::AttrValue, std::move(attr_name), std::move(attr_val)});
                }
            } else {
                std::size_t start = i;
                while (i < s.size() && !std::isspace(static_cast<unsigned char>(s[i]))
                       && s[i] != '>' && s[i] != '#' && s[i] != '.' && s[i] != '[')
                    ++i;
                if (i > start)
                    step.parts.push_back({SimpleSelector::Type::Tag, std::string(s.substr(start, i - start)), {}});
            }
        }

        if (!step.parts.empty())
            result.push_back(std::move(step));
    }

    return result;
}

static bool matches_simple(const Node& node, const SimpleSelector& sel) {
    switch (sel.type) {
    case SimpleSelector::Type::Tag:
        return node.tag_name() == sel.name;
    case SimpleSelector::Type::Class:
        return node.has_class(sel.name);
    case SimpleSelector::Type::Id:
        return node.id() == sel.name;
    case SimpleSelector::Type::AttrPresence:
        return node.has_attribute(sel.name);
    case SimpleSelector::Type::AttrValue:
        return node.attribute(sel.name) == sel.value;
    }
    return false;
}

static bool matches_compound(const Node& node, const std::vector<SimpleSelector>& parts) {
    if (!node.is_element()) return false;
    for (const auto& part : parts)
        if (!matches_simple(node, part)) return false;
    return true;
}

static bool matches_selector(const Node& node, const ParsedSelector& sel, int step) {
    if (!matches_compound(node, sel[static_cast<std::size_t>(step)].parts)) return false;
    if (step == 0) return true;

    if (sel[static_cast<std::size_t>(step)].combinator == Combinator::Child) {
        auto parent = node.parent();
        if (!parent) return false;
        return matches_selector(*parent, sel, step - 1);
    }

    auto ancestor = node.parent();
    while (ancestor) {
        if (matches_selector(*ancestor, sel, step - 1)) return true;
        ancestor = ancestor->parent();
    }
    return false;
}

static std::shared_ptr<Node> find_first_match(const std::shared_ptr<Node>& node,
                                               const ParsedSelector& sel) {
    if (node->is_element() && node->tag_name() != "#document") {
        if (matches_selector(*node, sel, static_cast<int>(sel.size()) - 1))
            return node;
    }
    for (const auto& child : node->children()) {
        if (auto result = find_first_match(child, sel)) return result;
    }
    return nullptr;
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

std::shared_ptr<Node> Node::querySelector(std::string_view selector) {
    auto parsed = parse_selector(selector);
    if (parsed.empty()) return nullptr;
    return find_first_match(shared_from_this(), parsed);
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
