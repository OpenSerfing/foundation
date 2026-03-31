# Foundation Roadmap

This document describes the planned evolution of the Foundation library.
Each milestone represents a coherent set of functionality. Scope may shift
based on real-world usage and community feedback.

## 0.1.0-alpha — Current

- [x] HTML tokenizer (open tags, close tags, self-closing tags, text nodes, comments, DOCTYPE)
- [x] DOM-like in-memory tree (`Node`, `Document`)
- [x] Element traversal: `getElementById`, `getElementsByTagName`, `children()`, `parent()`, `textContent()`
- [x] HTML serialization (`to_html()`)
- [x] Lightweight `Result<T, E>` type — no exceptions in the parsing core
- [x] Basic test suite
- [x] CMake build system with `Foundation::Foundation` export target

## 0.2.0 — CSS Selector Support

- [ ] `querySelector(std::string_view selector)` — return first matching element
- [ ] `querySelectorAll(std::string_view selector)` — return all matching elements
- [ ] Supported selectors: tag name, `.class`, `#id`, `[attr]`, `[attr=value]`, descendant (` `), child (`>`)

## 0.3.0 — Malformed HTML Recovery

- [ ] Error-tolerant parsing: recover from unclosed tags, missing closing tags, invalid nesting
- [ ] Configurable error reporting (collect warnings without aborting)
- [ ] Closer compliance with the HTML5 parsing error handling specification

## 0.4.0 — Basic XPath Support

- [ ] `evaluate(std::string_view xpath)` on `Document` and `Node`
- [ ] Supported axes: `child`, `descendant`, `self`
- [ ] Supported node tests: element name, `text()`, `*`
- [ ] Basic predicates: `[@attr]`, `[@attr='value']`, `[n]` (positional)

## 1.0.0 — Stable Public API

- [ ] Finalized, stable public API with a strong backwards-compatibility guarantee
- [ ] Full Doxygen-generated API reference
- [ ] Broader HTML5 compliance (entity references, CDATA sections, namespace-aware serialization)
- [ ] Packaging: pkg-config file, CMake install rules, version headers
- [ ] Comprehensive test suite including fuzz tests
