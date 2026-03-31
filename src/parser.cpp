/**
 * @file parser.cpp
 * @brief Implementation of the HTML tokenizer and tree builder.
 *
 * Handles: open/close/self-closing tags, text nodes, comments, DOCTYPE,
 * named and numeric HTML entities, raw-text elements (script, style),
 * and void elements. Tag and attribute names are normalised to lowercase.
 *
 * Part of the Foundation library — OpenSerfing ecosystem.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: AnmiTaliDev <anmitalidev@nuros.org>
 */
#include "foundation/parser.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "foundation/document.hpp"
#include "foundation/node.hpp"

namespace foundation {

namespace {

const std::unordered_set<std::string>& void_elements() {
    static const std::unordered_set<std::string> kVoid = {
        "area", "base", "br", "col", "embed", "hr", "img", "input",
        "link", "meta", "param", "source", "track", "wbr"
    };
    return kVoid;
}

const std::unordered_set<std::string>& raw_text_elements() {
    static const std::unordered_set<std::string> kRaw = {"script", "style"};
    return kRaw;
}

bool is_void_element(const std::string& tag)     { return void_elements().count(tag) != 0; }
bool is_raw_text_element(const std::string& tag) { return raw_text_elements().count(tag) != 0; }

// Decode a single HTML entity starting just after '&'. Returns the decoded string
// and advances pos past the closing ';'. Returns nullopt if not a valid entity.
std::optional<std::string> decode_entity(std::string_view input, std::size_t& pos) {
    if (pos >= input.size()) return std::nullopt;

    if (input[pos] == '#') {
        ++pos;
        bool hex = false;
        if (pos < input.size() && (input[pos] == 'x' || input[pos] == 'X')) {
            hex = true;
            ++pos;
        }
        std::size_t num_start = pos;
        while (pos < input.size() &&
               (hex ? std::isxdigit(static_cast<unsigned char>(input[pos]))
                    : std::isdigit(static_cast<unsigned char>(input[pos])))) {
            ++pos;
        }
        if (pos == num_start || pos >= input.size() || input[pos] != ';')
            return std::nullopt;
        ++pos; // consume ';'

        std::uint32_t cp = 0;
        for (std::size_t i = num_start; i < pos - 1; ++i) {
            char c = input[i];
            cp = hex ? (cp * 16 + (std::isdigit(static_cast<unsigned char>(c))
                                       ? static_cast<std::uint32_t>(c - '0')
                                       : static_cast<std::uint32_t>(std::tolower(static_cast<unsigned char>(c)) - 'a' + 10)))
                     : (cp * 10 + static_cast<std::uint32_t>(c - '0'));
        }

        // Encode as UTF-8
        std::string utf8;
        if (cp < 0x80) {
            utf8 += static_cast<char>(cp);
        } else if (cp < 0x800) {
            utf8 += static_cast<char>(0xC0 | (cp >> 6));
            utf8 += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            utf8 += static_cast<char>(0xE0 | (cp >> 12));
            utf8 += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            utf8 += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp <= 0x10FFFF) {
            utf8 += static_cast<char>(0xF0 | (cp >> 18));
            utf8 += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            utf8 += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            utf8 += static_cast<char>(0x80 | (cp & 0x3F));
        }
        return utf8;
    }

    // Named entity
    std::size_t name_start = pos;
    while (pos < input.size() &&
           std::isalnum(static_cast<unsigned char>(input[pos]))) {
        ++pos;
    }
    if (pos == name_start || pos >= input.size() || input[pos] != ';')
        return std::nullopt;

    std::string_view name = input.substr(name_start, pos - name_start);
    ++pos; // consume ';'

    // A representative subset of named HTML entities
    static const std::unordered_map<std::string_view, std::string_view> kEntities = {
        {"amp",    "&"},
        {"lt",     "<"},
        {"gt",     ">"},
        {"quot",   "\""},
        {"apos",   "'"},
        {"nbsp",   "\xc2\xa0"},
        {"copy",   "\xc2\xa9"},
        {"reg",    "\xc2\xae"},
        {"trade",  "\xe2\x84\xa2"},
        {"hellip", "\xe2\x80\xa6"},
        {"mdash",  "\xe2\x80\x94"},
        {"ndash",  "\xe2\x80\x93"},
        {"laquo",  "\xc2\xab"},
        {"raquo",  "\xc2\xbb"},
        {"euro",   "\xe2\x82\xac"},
        {"pound",  "\xc2\xa3"},
        {"yen",    "\xc2\xa5"},
        {"cent",   "\xc2\xa2"},
        {"deg",    "\xc2\xb0"},
        {"plusmn", "\xc2\xb1"},
        {"times",  "\xc3\x97"},
        {"divide", "\xc3\xb7"},
        {"frac12", "\xc2\xbd"},
        {"frac14", "\xc2\xbc"},
        {"frac34", "\xc2\xbe"},
        {"alpha",  "\xce\xb1"},
        {"beta",   "\xce\xb2"},
        {"gamma",  "\xce\xb3"},
        {"delta",  "\xce\xb4"},
        {"pi",     "\xcf\x80"},
        {"infin",  "\xe2\x88\x9e"},
        {"ne",     "\xe2\x89\xa0"},
        {"le",     "\xe2\x89\xa4"},
        {"ge",     "\xe2\x89\xa5"},
        {"sum",    "\xe2\x88\x91"},
        {"rArr",   "\xe2\x87\x92"},
        {"lArr",   "\xe2\x87\x90"},
        {"rarr",   "\xe2\x86\x92"},
        {"larr",   "\xe2\x86\x90"},
        {"uarr",   "\xe2\x86\x91"},
        {"darr",   "\xe2\x86\x93"},
        {"bull",   "\xe2\x80\xa2"},
        {"middot", "\xc2\xb7"},
        {"acute",  "\xc2\xb4"},
        {"micro",  "\xc2\xb5"},
        {"para",   "\xc2\xb6"},
        {"sect",   "\xc2\xa7"},
    };

    auto it = kEntities.find(name);
    if (it == kEntities.end()) return std::nullopt;
    return std::string(it->second);
}

std::string decode_entities(std::string_view input) {
    std::string result;
    result.reserve(input.size());
    std::size_t pos = 0;
    while (pos < input.size()) {
        if (input[pos] != '&') {
            result += input[pos++];
            continue;
        }
        std::size_t saved = pos;
        ++pos; // skip '&'
        if (auto decoded = decode_entity(input, pos)) {
            result += *decoded;
        } else {
            // Not a valid entity — emit as-is
            result += input.substr(saved, pos - saved);
        }
    }
    return result;
}

struct Attribute {
    std::string name;
    std::string value;
};

enum class TokenKind { StartTag, EndTag, Text };

struct Token {
    TokenKind kind;
    std::string name;
    std::vector<Attribute> attributes;
    bool self_closing{false};
};

class Tokenizer {
public:
    explicit Tokenizer(std::string_view input)
        : m_input(input) {}

    bool at_end() const noexcept { return m_pos >= m_input.size(); }

    std::optional<Token> next() {
        if (at_end()) return std::nullopt;
        if (current() == '<') return read_markup();
        return read_text();
    }

    /// @brief Read raw text content until the closing tag for the given element.
    ///
    /// Used for script and style elements whose content is not parsed as HTML.
    /// @param end_tag Lowercase tag name of the enclosing element.
    /// @return The raw text content between the open and close tags.
    std::string read_raw_until(std::string_view end_tag) {
        std::string content;
        while (!at_end()) {
            if (current() == '<' && peek(1) == '/') {
                std::size_t mark = m_pos;
                advance(2); // skip '</'
                std::string name = read_name();
                skip_whitespace();
                if (name == end_tag && !at_end() && current() == '>') {
                    advance(); // consume '>'
                    return content;
                }
                // Not our close tag — add the consumed characters to content
                content += m_input.substr(mark, m_pos - mark);
            } else {
                content += current();
                advance();
            }
        }
        return content;
    }

private:
    std::string_view m_input;
    std::size_t m_pos{0};

    char current() const noexcept {
        return m_pos < m_input.size() ? m_input[m_pos] : '\0';
    }

    char peek(std::size_t offset = 1) const noexcept {
        auto p = m_pos + offset;
        return p < m_input.size() ? m_input[p] : '\0';
    }

    void advance(std::size_t n = 1) noexcept {
        m_pos = std::min(m_pos + n, m_input.size());
    }

    void skip_whitespace() {
        while (!at_end() && std::isspace(static_cast<unsigned char>(current()))) advance();
    }

    void skip_until_char(char c) {
        while (!at_end() && current() != c) advance();
        if (!at_end()) advance();
    }

    void skip_comment() {
        while (!at_end()) {
            if (current() == '-' && peek(1) == '-' && peek(2) == '>') {
                advance(3);
                return;
            }
            advance();
        }
    }

    std::string read_name() {
        std::string name;
        while (!at_end()) {
            char c = current();
            if (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == ':') {
                name += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                advance();
            } else {
                break;
            }
        }
        return name;
    }

    std::optional<Attribute> read_attribute() {
        std::string attr_name;
        while (!at_end()) {
            char c = current();
            if (std::isspace(static_cast<unsigned char>(c)) || c == '=' || c == '>' ||
                (c == '/' && peek() == '>')) {
                break;
            }
            attr_name += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            advance();
        }

        if (attr_name.empty()) {
            if (!at_end() && current() != '>' && !(current() == '/' && peek() == '>'))
                advance();
            return std::nullopt;
        }

        skip_whitespace();

        if (at_end() || current() != '=') {
            return Attribute{std::move(attr_name), ""};
        }

        advance(); // consume '='
        skip_whitespace();

        std::string value;
        if (!at_end() && (current() == '"' || current() == '\'')) {
            char quote = current();
            advance();
            while (!at_end() && current() != quote) {
                value += current();
                advance();
            }
            if (!at_end()) advance(); // consume closing quote
        } else {
            while (!at_end() && !std::isspace(static_cast<unsigned char>(current())) &&
                   current() != '>') {
                value += current();
                advance();
            }
        }

        return Attribute{std::move(attr_name), decode_entities(value)};
    }

    Token read_text() {
        std::size_t start = m_pos;
        while (!at_end() && current() != '<') advance();
        return Token{
            TokenKind::Text,
            decode_entities(m_input.substr(start, m_pos - start)),
            {},
            false
        };
    }

    std::optional<Token> read_start_tag() {
        std::string name = read_name();
        if (name.empty()) {
            skip_until_char('>');
            return next();
        }

        std::vector<Attribute> attributes;
        bool self_closing = false;
        skip_whitespace();

        while (!at_end() && current() != '>' && !(current() == '/' && peek() == '>')) {
            if (auto attr = read_attribute()) attributes.push_back(std::move(*attr));
            skip_whitespace();
        }

        if (!at_end() && current() == '/' && peek() == '>') {
            self_closing = true;
            advance(2);
        } else if (!at_end() && current() == '>') {
            advance();
        }

        return Token{TokenKind::StartTag, std::move(name), std::move(attributes), self_closing};
    }

    std::optional<Token> read_end_tag() {
        std::string name = read_name();
        if (name.empty()) {
            skip_until_char('>');
            return next();
        }
        skip_until_char('>');
        return Token{TokenKind::EndTag, std::move(name), {}, false};
    }

    std::optional<Token> read_markup() {
        advance(); // consume '<'
        if (at_end()) return std::nullopt;

        if (current() == '/') {
            advance();
            return read_end_tag();
        }

        if (current() == '!') {
            advance();
            if (current() == '-' && peek() == '-') {
                advance(2);
                skip_comment();
            } else {
                skip_until_char('>');
            }
            return next();
        }

        if (current() == '?') {
            skip_until_char('>');
            return next();
        }

        return read_start_tag();
    }
};

} // namespace

ParseResult parse(std::string_view html) {
    auto root = Node::create_element("#document");

    std::vector<std::shared_ptr<Node>> stack;
    stack.push_back(root);

    Tokenizer tokenizer(html);

    while (true) {
        auto maybe_token = tokenizer.next();
        if (!maybe_token) break;

        Token& token = *maybe_token;
        auto& current_node = stack.back();

        if (token.kind == TokenKind::Text) {
            if (!token.name.empty()) {
                current_node->append_child(Node::create_text(std::move(token.name)));
            }
        } else if (token.kind == TokenKind::StartTag) {
            auto elem = Node::create_element(token.name);
            for (auto& attr : token.attributes) {
                elem->set_attribute(std::move(attr.name), std::move(attr.value));
            }
            current_node->append_child(elem);

            if (token.self_closing || is_void_element(token.name)) {
                // No children expected — do not push onto the stack.
            } else if (is_raw_text_element(token.name)) {
                // Read the body as a single raw text node; do not push onto the stack.
                std::string raw = tokenizer.read_raw_until(token.name);
                if (!raw.empty()) {
                    elem->append_child(Node::create_text(std::move(raw)));
                }
            } else {
                stack.push_back(std::move(elem));
            }
        } else if (token.kind == TokenKind::EndTag) {
            // Pop the stack back to (but not including) the matching open element.
            for (std::size_t i = stack.size(); i > 1; --i) {
                if (stack[i - 1]->tag_name() == token.name) {
                    stack.resize(i - 1);
                    break;
                }
            }
        }
    }

    return ParseResult::ok(Document(std::move(root)));
}

} // namespace foundation
