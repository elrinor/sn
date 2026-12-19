#pragma once

#include <cassert>
#include <concepts> // For std::integral, std::same_as.
#include <cstddef>
#include <expected>
#include <string>
#include <string_view>
#include <type_traits> // For std::is_signed_v.
#include <utility> // For std::move, std::forward_like.

#include "error_fwd.h"

namespace sn::detail {

/**
 * Integer types that can be used as an index in an error path. Excludes `bool` and character types, so that a `char`
 * key isn't silently printed as `[107]`.
 */
template<class T>
concept error_path_index = std::integral<T> && !std::same_as<T, bool> && !std::same_as<T, char> &&
    !std::same_as<T, wchar_t> && !std::same_as<T, char8_t> && !std::same_as<T, char16_t> && !std::same_as<T, char32_t>;

} // namespace sn::detail

namespace sn::errors {

/**
 * Error reported by `sn` conversion functions.
 *
 * Holds a message that says what went wrong. For errors in nested values, also holds the path to the value that
 * failed, e.g. `points[2].y`. `what()` returns both as one string, e.g. `points[2].y: 'zz' is not a number`.
 *
 * This class is declared in `sn::errors` and brought into `sn` with a using-declaration. Extension points take an
 * `sn::error *`, so ADL looks in the namespace of `sn::error` at every extension point call. If that namespace were
 * `sn`, ADL would find the user-facing `sn` functions, which have the same signatures as extension points. See
 * `docs/error_handling.md`.
 */
class error {
public:
    /**
     * Creates an error with an empty message and an empty path.
     */
    error() = default;

    /**
     * Creates an error with the given message and an empty path.
     *
     * @param message                   Message that says what went wrong.
     */
    explicit error(std::string message) : _message(std::move(message)) {}

    /**
     * @return                          Message that says what went wrong, without the path.
     */
    [[nodiscard]] const std::string &message() const {
        return _message;
    }

    /**
     * Keys that aren't identifiers are printed in brackets and quotes, e.g. `weapons["long sword"].damage`, so that a
     * key like `a.b` can't be mistaken for two keys.
     *
     * @return                          Path to the value that failed, e.g. `points[2].y`. Empty if the error is about
     *                                  the top-level value.
     */
    [[nodiscard]] const std::string &path() const {
        return _path;
    }

    /**
     * @return                          New string with the path and the message, e.g.
     *                                  `points[2].y: 'zz' is not a number`, or only the message if the path is empty.
     */
    [[nodiscard]] std::string what() const {
        if (_path.empty())
            return _message;
        return _path + ": " + _message;
    }

    /**
     * Adds a key, e.g. a struct field name or a map key, to the front of the path.
     *
     * In extension points, use `sn::prepend_error_path` instead. It does nothing if the error is `nullptr`.
     *
     * @param key                       Key to add.
     */
    void prepend_path(std::string_view key) {
        std::string segment;
        if (is_identifier(key)) {
            segment = key;
        } else {
            segment = "[\"";
            append_escaped(&segment, key);
            segment += "\"]";
        }
        prepend_segment(segment);
    }

    /**
     * Adds an index, e.g. an array element index, to the front of the path.
     *
     * In extension points, use `sn::prepend_error_path` instead. It does nothing if the error is `nullptr`.
     *
     * @param index                     Index to add, must not be negative.
     */
    template<sn::detail::error_path_index Index>
    void prepend_path(Index index) {
        if constexpr (std::is_signed_v<Index>)
            assert(index >= 0);
        prepend_segment("[" + std::to_string(index) + "]");
    }

    friend bool operator==(const error &l, const error &r) = default;

private:
    static bool is_identifier(std::string_view key) {
        if (key.empty() || (key[0] >= '0' && key[0] <= '9'))
            return false;
        for (char c : key)
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'))
                return false;
        return true;
    }

    // Escapes the key the same way JSON escapes strings.
    static void append_escaped(std::string *dst, std::string_view key) {
        static constexpr std::string_view hex = "0123456789abcdef";
        for (char c : key) {
            unsigned char u = static_cast<unsigned char>(c);
            if (c == '"' || c == '\\') {
                *dst += '\\';
                *dst += c;
            } else if (c == '\n') {
                *dst += "\\n";
            } else if (c == '\r') {
                *dst += "\\r";
            } else if (c == '\t') {
                *dst += "\\t";
            } else if (u < 0x20 || u == 0x7f) {
                *dst += "\\u00";
                *dst += hex[u >> 4];
                *dst += hex[u & 0xf];
            } else {
                *dst += c;
            }
        }
    }

    void prepend_segment(std::string_view segment) {
        // A key that follows another segment is separated from it with a dot. Indices and quoted keys start with '['
        // and need no separator.
        if (!_path.empty() && _path.front() != '[')
            _path.insert(0, 1, '.');
        _path.insert(0, segment);
    }

    std::string _message;
    std::string _path;
};

} // namespace sn::errors

namespace std {

/**
 * Exception thrown by `std::expected<T, sn::error>::value()`.
 *
 * Its `what()` returns `sn::error::what()`, e.g. `points[2].y: 'zz' is not a number`. The primary template returns a
 * generic string. Specializing a standard class template for a program-defined type is allowed as long as the
 * specialization meets the requirements of the original template ([namespace.std]).
 *
 * It's declared right after `sn::error`, so that it's visible wherever `std::expected<T, sn::error>` can be used.
 */
template<>
class bad_expected_access<sn::error> : public bad_expected_access<void> {
public:
    explicit bad_expected_access(sn::error error) : _error(std::move(error)), _what(_error.what()) {}

    [[nodiscard]] const char *what() const noexcept override {
        return _what.c_str();
    }

    template<class Self>
    [[nodiscard]] auto &&error(this Self &&self) noexcept {
        return std::forward_like<Self>(self._error);
    }

private:
    sn::error _error;
    std::string _what;
};

} // namespace std

namespace sn {

/**
 * Adds a key, e.g. a struct field name or a map key, to the front of the path of `*err`. Call it from an extension
 * point for a composite type when a nested value fails.
 *
 * Does nothing if `err` is `nullptr`.
 *
 * @param err                           Error output, can be `nullptr`.
 * @param key                           Key to add.
 */
inline void prepend_error_path(sn::error *err, std::string_view key) {
    if (err)
        err->prepend_path(key);
}

/**
 * Adds an index, e.g. an array element index, to the front of the path of `*err`. Call it from an extension point for
 * a composite type when a nested value fails.
 *
 * Does nothing if `err` is `nullptr`.
 *
 * @param err                           Error output, can be `nullptr`.
 * @param index                         Index to add, must not be negative.
 */
template<sn::detail::error_path_index Index>
void prepend_error_path(sn::error *err, Index index) {
    if (err)
        err->prepend_path(index);
}

} // namespace sn
