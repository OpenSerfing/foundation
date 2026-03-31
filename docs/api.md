# API Reference

Include the umbrella header to access everything:

```cpp
#include <foundation/foundation.hpp>
```

All symbols live in the `foundation` namespace.

---

## parse()

```cpp
ParseResult parse(std::string_view html);
```

Parse an HTML string and return a `Result` containing either a `Document` or a `ParseError`.

- Tag and attribute names are normalised to **lowercase**.
- HTML entities are decoded in text nodes and attribute values (`&amp;`, `&#65;`, `&#x41;`, …).
- `<script>` and `<style>` content is treated as raw text and is not parsed as HTML.
- Comments and `<!DOCTYPE>` declarations are silently discarded.

```cpp
auto result = foundation::parse("<p>Hello</p>");
if (result.is_ok()) {
    auto& doc = result.value();
}
if (result.is_err()) {
    std::cerr << result.error().message << "\n";
}
```

---

## Result\<T, E\>

Lightweight result type. No exceptions are thrown by the parsing core.

| Method | Description |
|--------|-------------|
| `is_ok()` | Returns `true` if the result holds a success value |
| `is_err()` | Returns `true` if the result holds an error |
| `value()` | Returns a reference to the success value |
| `error()` | Returns a reference to the error |

`ParseResult` is an alias for `Result<Document, ParseError>`.

`ParseError` fields:
- `std::string message` — human-readable description
- `std::size_t offset` — byte offset in the input

---

## Document

Move-only. Returned by `parse()`.

### Document-level navigation

| Method | Returns | Description |
|--------|---------|-------------|
| `root()` | `shared_ptr<Node>` | Virtual `#document` root node |
| `document_element()` | `shared_ptr<Node>` | The `<html>` element, or `nullptr` |
| `head()` | `shared_ptr<Node>` | The `<head>` element, or `nullptr` |
| `body()` | `shared_ptr<Node>` | The `<body>` element, or `nullptr` |
| `title()` | `string` | Text content of `<title>`, or empty string |

### Search

| Method | Returns | Description |
|--------|---------|-------------|
| `get_element_by_id(id)` | `shared_ptr<Node>` | First element with matching `id` attribute |
| `get_elements_by_tag_name(tag)` | `vector<shared_ptr<Node>>` | All elements with matching tag name (lowercase) |
| `get_elements_by_class_name(cls)` | `vector<shared_ptr<Node>>` | All elements that carry the given class token |

### Factory

| Method | Returns | Description |
|--------|---------|-------------|
| `create_element(tag)` | `shared_ptr<Node>` | Detached element node |
| `create_text_node(text)` | `shared_ptr<Node>` | Detached text node |

### Serialization

| Method | Returns | Description |
|--------|---------|-------------|
| `to_html()` | `string` | Full document as HTML string |

---

## Node

Heap-allocated, reference-counted via `shared_ptr`. Every node has at most one parent.

### Type

| Method | Description |
|--------|-------------|
| `type()` | Returns `NodeType::Element` or `NodeType::Text` |
| `is_element()` | `true` if this is an element node |
| `is_text()` | `true` if this is a text node |
| `tag_name()` | Tag name (lowercase) for element nodes; empty for text nodes |
| `raw_text()` | Decoded character data for text nodes; empty for element nodes |
| `text_content()` | Concatenated text of this node and all descendants |

### Attributes

| Method | Description |
|--------|-------------|
| `attribute(name)` | `optional<string>` — value of the named attribute, or `nullopt` |
| `has_attribute(name)` | `bool` |
| `set_attribute(name, value)` | Set or replace an attribute |
| `remove_attribute(name)` | Remove an attribute; no-op if absent |
| `attributes()` | `const map<string, string>&` — all attributes in sorted order |
| `id()` | Value of the `id` attribute, or empty string |
| `class_name()` | Value of the `class` attribute, or empty string view |
| `has_class(cls)` | `bool` — true if the `class` attribute contains the given token |

### Tree navigation

| Method | Description |
|--------|-------------|
| `parent()` | Parent node, or `nullptr` |
| `children()` | Direct children (mutable and const overloads) |
| `first_child()` | First child of any type, or `nullptr` |
| `last_child()` | Last child of any type, or `nullptr` |
| `next_sibling()` | Next sibling of any type, or `nullptr` |
| `previous_sibling()` | Previous sibling of any type, or `nullptr` |
| `first_element_child()` | First element child, or `nullptr` |
| `last_element_child()` | Last element child, or `nullptr` |
| `next_element_sibling()` | Next element sibling, or `nullptr` |
| `previous_element_sibling()` | Previous element sibling, or `nullptr` |
| `child_count()` | Number of direct children of any type |
| `child_element_count()` | Number of direct element children |
| `is_empty()` | `true` if this node has no children |

### Search

| Method | Description |
|--------|-------------|
| `get_element_by_id(id)` | First matching descendant, or `nullptr` |
| `get_elements_by_tag_name(tag)` | All matching descendants (lowercase tag name) |
| `get_elements_by_class_name(cls)` | All descendants carrying the given class token |

### Mutation

| Method | Description |
|--------|-------------|
| `append_child(node)` | Append child at the end; detaches from previous parent if any |
| `prepend_child(node)` | Insert child before all existing children |
| `insert_before(node, reference)` | Insert `node` before `reference`; appends if `reference` is `nullptr` |
| `remove_child(node)` | Remove a direct child; no-op if not found |
| `remove()` | Detach this node from its parent |
| `clone_node(deep = true)` | Clone this node. Deep clone copies the entire subtree. The clone has no parent. |

### Serialization

| Method | Description |
|--------|-------------|
| `to_html()` | This node and its subtree as an HTML string (same as `outer_html()`) |
| `outer_html()` | This node and its subtree as an HTML string |
| `inner_html()` | Children of this node as an HTML string |

Text content is escaped (`&amp;`, `&lt;`, `&gt;`). Attribute values are escaped (`&amp;`, `&quot;`).
Void elements (`br`, `hr`, `img`, `input`, …) are serialized without a closing tag.

---

## NodeType

```cpp
enum class NodeType { Element, Text };
```
