/**
 * @file test_basic.cpp
 * @brief Test suite for the Foundation library.
 *
 * Part of the Foundation library — OpenSerfing ecosystem.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: AnmiTaliDev <anmitalidev@nuros.org>
 */
#include <foundation/foundation.hpp>

#include <iostream>
#include <string>

static int g_failures = 0;

#define CHECK(expr)                                                                        \
    do {                                                                                   \
        if (!(expr)) {                                                                     \
            std::cerr << "FAIL [" __FILE__ ":" << __LINE__ << "]: " #expr "\n";           \
            ++g_failures;                                                                  \
        }                                                                                  \
    } while (false)

#define CHECK_EQ(a, b)                                                                     \
    do {                                                                                   \
        auto&& _a = (a);                                                                   \
        auto&& _b = (b);                                                                   \
        if (!(_a == _b)) {                                                                 \
            std::cerr << "FAIL [" __FILE__ ":" << __LINE__ << "]: " #a " == " #b "\n"    \
                      << "  left:  " << _a << "\n"                                        \
                      << "  right: " << _b << "\n";                                       \
            ++g_failures;                                                                  \
        }                                                                                  \
    } while (false)

// Parsing

void test_parse_returns_ok() {
    CHECK(foundation::parse("<!DOCTYPE html><html></html>").is_ok());
}

void test_parse_empty_string() {
    auto r = foundation::parse("");
    CHECK(r.is_ok());
    CHECK(r.value().root() != nullptr);
}

void test_root_not_null() {
    CHECK(foundation::parse("<html></html>").value().root() != nullptr);
}

// getElementById

void test_get_element_by_id_found() {
    auto doc = foundation::parse(R"(<html><body><div id="main">x</div></body></html>)").value();
    auto elem = doc.get_element_by_id("main");
    CHECK(elem != nullptr);
    if (elem) CHECK_EQ(std::string(elem->tag_name()), std::string("div"));
}

void test_get_element_by_id_not_found() {
    auto doc = foundation::parse("<html><body><div>x</div></body></html>").value();
    CHECK(doc.get_element_by_id("missing") == nullptr);
}

void test_get_element_by_id_nested() {
    auto doc = foundation::parse(
        R"(<html><body><section><div id="inner">y</div></section></body></html>)").value();
    auto elem = doc.get_element_by_id("inner");
    CHECK(elem != nullptr);
    if (elem) CHECK_EQ(std::string(elem->tag_name()), std::string("div"));
}

// getElementsByTagName

void test_get_elements_by_tag_name_count() {
    auto doc = foundation::parse("<ul><li>a</li><li>b</li><li>c</li></ul>").value();
    CHECK_EQ(doc.get_elements_by_tag_name("li").size(), std::size_t(3));
}

void test_get_elements_by_tag_name_none() {
    auto doc = foundation::parse("<div><p>x</p></div>").value();
    CHECK(doc.get_elements_by_tag_name("span").empty());
}

// getElementsByClassName

void test_get_elements_by_class_name() {
    const std::string html =
        R"(<div class="box hero">A</div><div class="box">B</div><div class="hero">C</div>)";
    auto doc = foundation::parse(html).value();
    CHECK_EQ(doc.get_elements_by_class_name("box").size(),  std::size_t(2));
    CHECK_EQ(doc.get_elements_by_class_name("hero").size(), std::size_t(2));
    CHECK_EQ(doc.get_elements_by_class_name("other").size(), std::size_t(0));
}

// has_class / class_name

void test_has_class() {
    auto doc = foundation::parse(R"(<p class="foo bar baz">text</p>)").value();
    auto p = doc.get_elements_by_tag_name("p");
    CHECK(!p.empty());
    if (!p.empty()) {
        CHECK(p[0]->has_class("foo"));
        CHECK(p[0]->has_class("bar"));
        CHECK(p[0]->has_class("baz"));
        CHECK(!p[0]->has_class("qux"));
    }
}

// Attributes

void test_attribute_read() {
    auto doc = foundation::parse(R"(<a href="https://example.com" target="_blank">link</a>)").value();
    auto links = doc.get_elements_by_tag_name("a");
    CHECK(!links.empty());
    if (!links.empty()) {
        auto href = links[0]->attribute("href");
        CHECK(href.has_value());
        if (href) CHECK_EQ(*href, std::string("https://example.com"));
        CHECK(links[0]->has_attribute("target"));
        CHECK(!links[0]->has_attribute("rel"));
    }
}

void test_attribute_set_remove() {
    auto doc = foundation::parse("<p>text</p>").value();
    auto p = doc.get_elements_by_tag_name("p");
    CHECK(!p.empty());
    if (!p.empty()) {
        p[0]->set_attribute("id", "para1");
        CHECK(p[0]->has_attribute("id"));
        CHECK_EQ(p[0]->id(), std::string("para1"));

        p[0]->remove_attribute("id");
        CHECK(!p[0]->has_attribute("id"));
    }
}

void test_boolean_attribute() {
    auto doc = foundation::parse("<input type=\"checkbox\" checked disabled>").value();
    auto inputs = doc.get_elements_by_tag_name("input");
    CHECK(!inputs.empty());
    if (!inputs.empty()) {
        CHECK(inputs[0]->has_attribute("checked"));
        CHECK(inputs[0]->has_attribute("disabled"));
    }
}

// text_content

void test_text_content_simple() {
    auto doc = foundation::parse("<p>Hello World</p>").value();
    auto p = doc.get_elements_by_tag_name("p");
    CHECK(!p.empty());
    if (!p.empty()) CHECK_EQ(p[0]->text_content(), std::string("Hello World"));
}

void test_text_content_nested() {
    auto doc = foundation::parse("<p>Hello <strong>beautiful</strong> world</p>").value();
    auto p = doc.get_elements_by_tag_name("p");
    CHECK(!p.empty());
    if (!p.empty()) CHECK_EQ(p[0]->text_content(), std::string("Hello beautiful world"));
}

// HTML entity decoding

void test_entity_named() {
    auto doc = foundation::parse("<p>A &amp; B &lt; C &gt; D</p>").value();
    auto p = doc.get_elements_by_tag_name("p");
    CHECK(!p.empty());
    if (!p.empty()) CHECK_EQ(p[0]->text_content(), std::string("A & B < C > D"));
}

void test_entity_numeric_decimal() {
    auto doc = foundation::parse("<p>&#65;&#66;&#67;</p>").value();
    auto p = doc.get_elements_by_tag_name("p");
    CHECK(!p.empty());
    if (!p.empty()) CHECK_EQ(p[0]->text_content(), std::string("ABC"));
}

void test_entity_numeric_hex() {
    auto doc = foundation::parse("<p>&#x41;&#x42;&#x43;</p>").value();
    auto p = doc.get_elements_by_tag_name("p");
    CHECK(!p.empty());
    if (!p.empty()) CHECK_EQ(p[0]->text_content(), std::string("ABC"));
}

void test_entity_in_attribute() {
    auto doc = foundation::parse(R"(<a href="search?q=foo&amp;lang=en">link</a>)").value();
    auto a = doc.get_elements_by_tag_name("a");
    CHECK(!a.empty());
    if (!a.empty()) {
        auto href = a[0]->attribute("href");
        CHECK(href.has_value());
        if (href) CHECK_EQ(*href, std::string("search?q=foo&lang=en"));
    }
}

// Tree navigation

void test_parent_link() {
    auto doc = foundation::parse("<div><span>x</span></div>").value();
    auto spans = doc.get_elements_by_tag_name("span");
    CHECK(!spans.empty());
    if (!spans.empty()) {
        auto parent = spans[0]->parent();
        CHECK(parent != nullptr);
        if (parent) CHECK_EQ(std::string(parent->tag_name()), std::string("div"));
    }
}

void test_first_last_child() {
    auto doc = foundation::parse("<ul><li>a</li><li>b</li><li>c</li></ul>").value();
    auto ul = doc.get_elements_by_tag_name("ul");
    CHECK(!ul.empty());
    if (!ul.empty()) {
        auto first = ul[0]->first_element_child();
        auto last  = ul[0]->last_element_child();
        CHECK(first != nullptr);
        CHECK(last  != nullptr);
        if (first) CHECK_EQ(first->text_content(), std::string("a"));
        if (last)  CHECK_EQ(last->text_content(),  std::string("c"));
    }
}

void test_next_previous_sibling() {
    auto doc = foundation::parse("<div><p>one</p><p>two</p><p>three</p></div>").value();
    auto ps = doc.get_elements_by_tag_name("p");
    CHECK(ps.size() == 3);
    if (ps.size() == 3) {
        auto next = ps[0]->next_element_sibling();
        CHECK(next != nullptr);
        if (next) CHECK_EQ(next->text_content(), std::string("two"));

        auto prev = ps[2]->previous_element_sibling();
        CHECK(prev != nullptr);
        if (prev) CHECK_EQ(prev->text_content(), std::string("two"));

        CHECK(ps[0]->previous_element_sibling() == nullptr);
        CHECK(ps[2]->next_element_sibling() == nullptr);
    }
}

void test_child_counts() {
    auto doc = foundation::parse("<ul><li>a</li><li>b</li></ul>").value();
    auto ul = doc.get_elements_by_tag_name("ul");
    CHECK(!ul.empty());
    if (!ul.empty()) {
        CHECK_EQ(ul[0]->child_element_count(), std::size_t(2));
        CHECK(!ul[0]->is_empty());
    }
}

// DOM mutation

void test_append_child() {
    auto doc = foundation::parse("<div></div>").value();
    auto div = doc.get_elements_by_tag_name("div");
    CHECK(!div.empty());
    if (!div.empty()) {
        auto span = doc.create_element("span");
        span->append_child(doc.create_text_node("hello"));
        div[0]->append_child(span);

        CHECK_EQ(div[0]->child_element_count(), std::size_t(1));
        CHECK_EQ(div[0]->text_content(), std::string("hello"));
    }
}

void test_prepend_child() {
    auto doc = foundation::parse("<ul><li>second</li></ul>").value();
    auto ul = doc.get_elements_by_tag_name("ul");
    CHECK(!ul.empty());
    if (!ul.empty()) {
        auto first_li = doc.create_element("li");
        first_li->append_child(doc.create_text_node("first"));
        ul[0]->prepend_child(first_li);

        CHECK_EQ(ul[0]->child_element_count(), std::size_t(2));
        auto first = ul[0]->first_element_child();
        CHECK(first != nullptr);
        if (first) CHECK_EQ(first->text_content(), std::string("first"));
    }
}

void test_insert_before() {
    auto doc = foundation::parse("<ul><li>a</li><li>c</li></ul>").value();
    auto ul = doc.get_elements_by_tag_name("ul");
    CHECK(!ul.empty());
    if (!ul.empty()) {
        auto b = doc.create_element("li");
        b->append_child(doc.create_text_node("b"));
        auto c = ul[0]->last_element_child();
        ul[0]->insert_before(b, c);

        auto items = doc.get_elements_by_tag_name("li");
        CHECK_EQ(items.size(), std::size_t(3));
        if (items.size() == 3) {
            CHECK_EQ(items[0]->text_content(), std::string("a"));
            CHECK_EQ(items[1]->text_content(), std::string("b"));
            CHECK_EQ(items[2]->text_content(), std::string("c"));
        }
    }
}

void test_remove_child() {
    auto doc = foundation::parse("<ul><li>a</li><li>b</li></ul>").value();
    auto ul = doc.get_elements_by_tag_name("ul");
    CHECK(!ul.empty());
    if (!ul.empty()) {
        auto first = ul[0]->first_element_child();
        ul[0]->remove_child(first);
        CHECK_EQ(ul[0]->child_element_count(), std::size_t(1));
        if (first) CHECK(first->parent() == nullptr);
    }
}

void test_remove_self() {
    auto doc = foundation::parse("<div><span>remove me</span><p>keep</p></div>").value();
    auto span = doc.get_elements_by_tag_name("span");
    CHECK(!span.empty());
    if (!span.empty()) {
        span[0]->remove();
        CHECK(doc.get_elements_by_tag_name("span").empty());
    }
}

void test_clone_node_deep() {
    auto doc = foundation::parse("<div><p>hello</p></div>").value();
    auto div = doc.get_elements_by_tag_name("div");
    CHECK(!div.empty());
    if (!div.empty()) {
        auto clone = div[0]->clone_node(true);
        CHECK(clone != div[0]);
        CHECK(clone->parent() == nullptr);
        CHECK_EQ(clone->text_content(), std::string("hello"));
    }
}

void test_clone_node_shallow() {
    auto doc = foundation::parse("<div><p>hello</p></div>").value();
    auto div = doc.get_elements_by_tag_name("div");
    CHECK(!div.empty());
    if (!div.empty()) {
        auto clone = div[0]->clone_node(false);
        CHECK(clone->is_empty());
    }
}

// Serialization

void test_inner_html() {
    auto doc = foundation::parse("<div><p>hello</p></div>").value();
    auto div = doc.get_elements_by_tag_name("div");
    CHECK(!div.empty());
    if (!div.empty()) {
        std::string inner = div[0]->inner_html();
        CHECK(inner.find("<p>") != std::string::npos);
        CHECK(inner.find("hello") != std::string::npos);
        CHECK(inner.find("</p>") != std::string::npos);
        CHECK(inner.find("<div>") == std::string::npos);
    }
}

void test_outer_html() {
    auto doc = foundation::parse("<div><p>hello</p></div>").value();
    auto div = doc.get_elements_by_tag_name("div");
    CHECK(!div.empty());
    if (!div.empty()) {
        std::string outer = div[0]->outer_html();
        CHECK(outer.find("<div>") != std::string::npos);
        CHECK(outer.find("</div>") != std::string::npos);
    }
}

void test_serialization_escapes_text() {
    // Text with '<' and '>' must be escaped in the serialized output
    auto doc = foundation::parse("<p>A &lt;b&gt; tag</p>").value();
    auto p = doc.get_elements_by_tag_name("p");
    CHECK(!p.empty());
    if (!p.empty()) {
        CHECK_EQ(p[0]->text_content(), std::string("A <b> tag"));
        std::string html = p[0]->to_html();
        CHECK(html.find("&lt;") != std::string::npos);
        CHECK(html.find("&gt;") != std::string::npos);
    }
}

void test_serialization_roundtrip() {
    const std::string html = "<div><p>Hello</p></div>";
    auto first = foundation::parse(html).value();
    auto second = foundation::parse(first.to_html()).value();
    auto p = second.get_elements_by_tag_name("p");
    CHECK(!p.empty());
    if (!p.empty()) CHECK_EQ(p[0]->text_content(), std::string("Hello"));
}

// Void elements

void test_void_elements_no_close_tag() {
    auto doc = foundation::parse("<html><body><br><hr><img src=\"x.png\"></body></html>").value();
    std::string out = doc.to_html();
    CHECK(out.find("</br>")  == std::string::npos);
    CHECK(out.find("</hr>")  == std::string::npos);
    CHECK(out.find("</img>") == std::string::npos);
}

// Self-closing tags

void test_self_closing_tag() {
    auto doc = foundation::parse("<div><br/><span>text</span></div>").value();
    auto span = doc.get_elements_by_tag_name("span");
    CHECK(!span.empty());
    if (!span.empty()) CHECK_EQ(span[0]->text_content(), std::string("text"));
}

// Comments and DOCTYPE

void test_comment_stripped() {
    auto doc = foundation::parse("<div><!-- secret -->visible</div>").value();
    auto div = doc.get_elements_by_tag_name("div");
    CHECK(!div.empty());
    if (!div.empty()) {
        CHECK(div[0]->text_content().find("secret") == std::string::npos);
        CHECK(div[0]->text_content().find("visible") != std::string::npos);
    }
}

void test_doctype_stripped() {
    auto doc = foundation::parse("<!DOCTYPE html><html><body><p>OK</p></body></html>").value();
    auto p = doc.get_elements_by_tag_name("p");
    CHECK(!p.empty());
    if (!p.empty()) CHECK_EQ(p[0]->text_content(), std::string("OK"));
}

// Raw text elements

void test_script_content_not_parsed() {
    const std::string html = R"(<html><body><script>if (x < y && a > b) { }</script></body></html>)";
    auto doc = foundation::parse(html).value();
    auto scripts = doc.get_elements_by_tag_name("script");
    CHECK(!scripts.empty());
    if (!scripts.empty()) {
        std::string content = scripts[0]->text_content();
        CHECK(content.find("if") != std::string::npos);
        CHECK(content.find("<") != std::string::npos); // raw — not entity-escaped in storage
    }
    // Importantly, '<' and '>' inside script must not break the outer tree
    auto body = doc.body();
    CHECK(body != nullptr);
}

void test_style_content_not_parsed() {
    const std::string html = R"(<html><head><style>body > p { color: red; }</style></head></html>)";
    auto doc = foundation::parse(html).value();
    auto styles = doc.get_elements_by_tag_name("style");
    CHECK(!styles.empty());
    if (!styles.empty()) {
        CHECK(styles[0]->text_content().find("color") != std::string::npos);
    }
}

// Document structural accessors

void test_document_element() {
    auto doc = foundation::parse("<!DOCTYPE html><html><head></head><body></body></html>").value();
    auto html = doc.document_element();
    CHECK(html != nullptr);
    if (html) CHECK_EQ(std::string(html->tag_name()), std::string("html"));
}

void test_document_head() {
    auto doc = foundation::parse("<html><head><title>Test</title></head><body></body></html>").value();
    CHECK(doc.head() != nullptr);
}

void test_document_body() {
    auto doc = foundation::parse("<html><head></head><body><p>hi</p></body></html>").value();
    auto body = doc.body();
    CHECK(body != nullptr);
    if (body) {
        auto p = body->get_elements_by_tag_name("p");
        CHECK(!p.empty());
    }
}

void test_document_title() {
    auto doc = foundation::parse("<html><head><title>My Page</title></head><body></body></html>").value();
    CHECK_EQ(doc.title(), std::string("My Page"));
}

// Factory methods

void test_create_element_and_attach() {
    auto doc = foundation::parse("<div></div>").value();
    auto div = doc.get_elements_by_tag_name("div");
    CHECK(!div.empty());
    if (!div.empty()) {
        auto p = doc.create_element("p");
        p->append_child(doc.create_text_node("created"));
        div[0]->append_child(p);
        CHECK_EQ(div[0]->text_content(), std::string("created"));
    }
}

int main() {
    test_parse_returns_ok();
    test_parse_empty_string();
    test_root_not_null();

    test_get_element_by_id_found();
    test_get_element_by_id_not_found();
    test_get_element_by_id_nested();

    test_get_elements_by_tag_name_count();
    test_get_elements_by_tag_name_none();

    test_get_elements_by_class_name();
    test_has_class();

    test_attribute_read();
    test_attribute_set_remove();
    test_boolean_attribute();

    test_text_content_simple();
    test_text_content_nested();

    test_entity_named();
    test_entity_numeric_decimal();
    test_entity_numeric_hex();
    test_entity_in_attribute();

    test_parent_link();
    test_first_last_child();
    test_next_previous_sibling();
    test_child_counts();

    test_append_child();
    test_prepend_child();
    test_insert_before();
    test_remove_child();
    test_remove_self();
    test_clone_node_deep();
    test_clone_node_shallow();

    test_inner_html();
    test_outer_html();
    test_serialization_escapes_text();
    test_serialization_roundtrip();

    test_void_elements_no_close_tag();
    test_self_closing_tag();
    test_comment_stripped();
    test_doctype_stripped();

    test_script_content_not_parsed();
    test_style_content_not_parsed();

    test_document_element();
    test_document_head();
    test_document_body();
    test_document_title();

    test_create_element_and_attach();

    if (g_failures == 0) {
        std::cout << "All tests passed.\n";
        return 0;
    }
    std::cerr << g_failures << " test(s) failed.\n";
    return 1;
}
