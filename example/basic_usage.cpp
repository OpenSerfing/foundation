/**
 * @file basic_usage.cpp
 * @brief Demonstrates Foundation library usage: parsing, traversal, mutation, serialization.
 *
 * Part of the Foundation library — OpenSerfing ecosystem.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: AnmiTaliDev <anmitalidev@nuros.org>
 */
#include <foundation/foundation.hpp>

#include <iostream>
#include <string>

static void print_tree(const std::shared_ptr<foundation::Node>& node, int depth = 0) {
    std::string indent(depth * 2, ' ');
    if (node->is_text()) {
        std::string t = node->text_content();
        if (!t.empty()) std::cout << indent << "(text) \"" << t << "\"\n";
        return;
    }
    if (node->tag_name() == "#document") {
        for (const auto& child : node->children()) print_tree(child, depth);
        return;
    }
    std::cout << indent << "<" << node->tag_name();
    for (const auto& [name, value] : node->attributes()) {
        std::cout << " " << name;
        if (!value.empty()) std::cout << "=\"" << value << "\"";
    }
    std::cout << ">";
    if (node->child_element_count() == 0 && !node->is_empty()) {
        std::cout << " (text: \"" << node->text_content() << "\")";
    }
    std::cout << "\n";
    for (const auto& child : node->children()) {
        if (child->is_element()) print_tree(child, depth + 1);
    }
}

int main() {
    const std::string html = R"(<!DOCTYPE html>
<html lang="en">
  <head>
    <meta charset="UTF-8">
    <title>Foundation &mdash; Demo</title>
    <style>body { font-family: sans-serif; }</style>
  </head>
  <body>
    <h1 id="heading" class="title main-title">Hello, Foundation!</h1>
    <p class="intro">Prices start at &euro;9.99 &mdash; a &lt;bargain&gt;.</p>
    <ul id="list">
      <li class="item">Alpha</li>
      <li class="item active">Beta</li>
      <li class="item">Gamma</li>
    </ul>
    <img src="logo.png" alt="Logo">
    <script>console.log("raw <script> content is preserved");</script>
  </body>
</html>)";

    auto result = foundation::parse(html);
    if (result.is_err()) {
        std::cerr << "Parse error: " << result.error().message << "\n";
        return 1;
    }

    auto& doc = result.value();

    std::cout << "=== Element tree ===\n";
    print_tree(doc.root());

    std::cout << "\n=== Document structure ===\n";
    std::cout << "title:  " << doc.title() << "\n";
    std::cout << "head:   " << (doc.head()  ? doc.head()->tag_name()  : "(none)") << "\n";
    std::cout << "body:   " << (doc.body()  ? doc.body()->tag_name()  : "(none)") << "\n";

    std::cout << "\n=== getElementById(\"heading\") ===\n";
    auto heading = doc.get_element_by_id("heading");
    if (heading) {
        std::cout << "tag:        " << heading->tag_name()   << "\n";
        std::cout << "text:       " << heading->text_content() << "\n";
        std::cout << "has .title: " << heading->has_class("title") << "\n";
        std::cout << "class_name: " << heading->class_name() << "\n";
    }

    std::cout << "\n=== getElementsByClassName(\"item\") ===\n";
    for (const auto& item : doc.get_elements_by_class_name("item")) {
        std::cout << "  " << item->text_content()
                  << (item->has_class("active") ? "  [active]" : "") << "\n";
    }

    std::cout << "\n=== Entity decoding ===\n";
    auto intro = doc.get_elements_by_tag_name("p");
    if (!intro.empty()) std::cout << intro[0]->text_content() << "\n";

    std::cout << "\n=== Script content (raw) ===\n";
    auto scripts = doc.get_elements_by_tag_name("script");
    if (!scripts.empty()) std::cout << scripts[0]->text_content() << "\n";

    std::cout << "\n=== DOM mutation: add a fourth list item ===\n";
    auto list = doc.get_element_by_id("list");
    if (list) {
        auto li = doc.create_element("li");
        li->set_attribute("class", "item");
        li->append_child(doc.create_text_node("Delta"));
        list->append_child(li);
        std::cout << "item count: " << list->child_element_count() << "\n";
    }

    std::cout << "\n=== Sibling navigation ===\n";
    auto items = doc.get_elements_by_tag_name("li");
    if (!items.empty()) {
        auto first = items[0];
        std::cout << "first:  " << first->text_content() << "\n";
        auto next = first->next_element_sibling();
        if (next) std::cout << "second: " << next->text_content() << "\n";
        auto last = items.back();
        std::cout << "last:   " << last->text_content() << "\n";
    }

    std::cout << "\n=== clone_node(deep=true) ===\n";
    if (list) {
        auto clone = list->clone_node(true);
        std::cout << "clone child count: " << clone->child_element_count() << "\n";
        std::cout << "clone has parent:  " << (clone->parent() != nullptr ? "yes" : "no") << "\n";
    }

    std::cout << "\n=== inner_html of list ===\n";
    if (list) std::cout << list->inner_html() << "\n";

    std::cout << "\n=== Serialized document ===\n";
    std::cout << doc.to_html() << "\n";

    return 0;
}
