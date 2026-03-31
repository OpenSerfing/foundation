/**
 * @file parser.hpp
 * @brief HTML parser that produces a Document tree from an HTML string.
 *
 * Part of the Foundation library — OpenSerfing ecosystem.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: AnmiTaliDev <anmitalidev@nuros.org>
 */
#pragma once

#include <string>
#include <string_view>
#include <variant>

#include "foundation/document.hpp"

namespace foundation {

/// @brief Describes an error encountered during HTML parsing.
struct ParseError {
    /// @brief A human-readable description of the error.
    std::string message;

    /// @brief The zero-based byte offset in the input where the error was detected.
    std::size_t offset{0};
};

/// @brief Lightweight result type that holds either a success value or an error.
///
/// Used throughout the parsing API to avoid exceptions.
/// Accessing value() when is_err() is true, or error() when is_ok() is true,
/// is undefined behaviour.
///
/// @tparam T The success value type.
/// @tparam E The error value type.
template <typename T, typename E>
class Result {
public:
    /// @brief Construct a successful result holding the given value.
    /// @param value The success value.
    static Result ok(T value) {
        return Result(std::variant<T, E>(std::in_place_type<T>, std::move(value)));
    }

    /// @brief Construct an error result holding the given error.
    /// @param error The error value.
    static Result err(E error) {
        return Result(std::variant<T, E>(std::in_place_type<E>, std::move(error)));
    }

    /// @brief Return true if this result holds a success value.
    bool is_ok() const noexcept { return std::holds_alternative<T>(m_data); }

    /// @brief Return true if this result holds an error.
    bool is_err() const noexcept { return std::holds_alternative<E>(m_data); }

    /// @brief Return a reference to the success value.
    T&       value() &       { return std::get<T>(m_data); }
    /// @brief Return a const reference to the success value.
    const T& value() const&  { return std::get<T>(m_data); }
    /// @brief Return an rvalue reference to the success value (enables move on temporaries).
    T&&      value() &&      { return std::get<T>(std::move(m_data)); }

    /// @brief Return a reference to the error.
    E&       error() &       { return std::get<E>(m_data); }
    /// @brief Return a const reference to the error.
    const E& error() const&  { return std::get<E>(m_data); }
    /// @brief Return an rvalue reference to the error (enables move on temporaries).
    E&&      error() &&      { return std::get<E>(std::move(m_data)); }

private:
    explicit Result(std::variant<T, E> data) : m_data(std::move(data)) {}

    std::variant<T, E> m_data;
};

/// @brief Convenience alias for parse results.
using ParseResult = Result<Document, ParseError>;

/// @brief Parse an HTML string and return a Document or a ParseError.
///
/// The parser handles a well-formed subset of HTML5: open tags, close tags,
/// self-closing tags, text nodes, element attributes, comments, and DOCTYPE
/// declarations. Tag names and attribute names are normalised to lowercase.
/// Attribute values preserve their original case.
///
/// Malformed input will not cause crashes but may produce unexpected trees.
/// Error recovery is planned for a future release (see ROADMAP.md).
///
/// @param html The HTML source to parse.
/// @return A ParseResult containing either the parsed Document or a ParseError.
ParseResult parse(std::string_view html);

} // namespace foundation
