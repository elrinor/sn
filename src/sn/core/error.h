#pragma once

#include <concepts> // For std::integral, std::same_as.
#include <cstddef>
#include <expected>
#include <string>
#include <string_view>
#include <utility> // For std::move, std::forward_like.

#include "error_fwd.h"

namespace sn::concepts {

/**
 * Integer types that can be used as an index or an integer key in an error path.
 *
 * Excludes `bool`, `char`, `wchar_t`, `char8_t`, `char16_t` and `char32_t`, so that `'k'` isn't printed as `[107]`.
 * `signed char` and `unsigned char` are allowed, because `std::int8_t` and `std::uint8_t` are usually aliases for them.
 */
template<class T>
concept error_path_index = std::integral<T> && !std::same_as<T, bool> && !std::same_as<T, char> &&
    !std::same_as<T, wchar_t> && !std::same_as<T, char8_t> && !std::same_as<T, char16_t> && !std::same_as<T, char32_t>;

} // namespace sn::concepts

namespace sn::detail {
void fill_empty_error_message(sn::error *err, std::string_view message);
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
    explicit error(std::string message) : _text(std::move(message)) {}

    /**
     * @return                          Message that says what went wrong, without the path.
     */
    [[nodiscard]] std::string_view message() const {
        std::string_view text = _text;
        return _path_size == 0 ? text : text.substr(_path_size + separator.size());
    }

    /**
     * Keys that are identifiers are printed as is. An identifier is ASCII letters, digits and `_`, and doesn't start
     * with a digit. Other keys are printed in brackets and quotes with JSON escapes, e.g.
     * `weapons["long sword"].damage`, so that a key like `a.b` can't be mistaken for two keys. Indices and integer keys
     * are printed in brackets, e.g. `[2]`.
     *
     * @return                          Path to the value that failed, e.g. `points[2].y`. Empty if the error is about
     *                                  the top-level value.
     */
    [[nodiscard]] std::string_view path() const {
        return std::string_view(_text).substr(0, _path_size);
    }

    /**
     * @return                          Path and message as one string, e.g. `points[2].y: 'zz' is not a number`, or
     *                                  only the message if the path is empty.
     */
    [[nodiscard]] const std::string &what() const {
        return _text;
    }

    /**
     * Adds a key, e.g. a struct field name or a map key, to the front of the path.
     *
     * In extension points, use `sn::prepend_error_path` instead. It takes an `sn::error *` and does nothing if it's
     * `nullptr`.
     *
     * @param key                       Key to add.
     */
    void prepend_path(std::string_view key) {
        if (is_identifier(key)) {
            prepend_segment(key);
        } else {
            std::string segment = "[\"";
            append_escaped(&segment, key);
            segment += "\"]";
            prepend_segment(segment);
        }
    }

    /**
     * Adds an index, e.g. an array element index, or an integer key to the front of the path.
     *
     * In extension points, use `sn::prepend_error_path` instead. It takes an `sn::error *` and does nothing if it's
     * `nullptr`.
     *
     * @param index                     Index or integer key to add.
     */
    template<sn::concepts::error_path_index Index>
    void prepend_path(Index index) {
        prepend_segment("[" + std::to_string(index) + "]");
    }

    friend bool operator==(const error &l, const error &r) = default;

private:
    friend void sn::detail::fill_empty_error_message(sn::error *err, std::string_view message);

    static constexpr std::string_view separator = ": ";

    static bool is_identifier(std::string_view key) {
        if (key.empty() || (key[0] >= '0' && key[0] <= '9'))
            return false;
        for (char c : key)
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'))
                return false;
        return true;
    }

    // Escapes the key so that it's a valid JSON string body.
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
        // If the path was empty, the new segment is followed by ": " and the message. Otherwise a key that follows the
        // new segment is separated from it with a dot. Indices and quoted keys start with '[' and need no separator.
        std::string_view glue;
        if (_path_size == 0) {
            glue = separator;
        } else if (_text.front() != '[') {
            glue = ".";
        }

        // Build the new text first, so that *this stays unchanged if an allocation throws.
        std::string text;
        text.reserve(segment.size() + glue.size() + _text.size());
        text += segment;
        text += glue;
        text += _text;

        _text = std::move(text);
        _path_size += segment.size() + (_path_size == 0 ? 0 : glue.size());
    }

    std::string _text; // Path, then ": " and the message. Only the message if the path is empty.
    std::size_t _path_size = 0;
};

} // namespace sn::errors

namespace sn::detail {

/**
 * Sets the message of `*err` if it's empty, keeping the path. Used when an extension point fails without saying why.
 */
inline void fill_empty_error_message(sn::error *err, std::string_view message) {
    if (err->message().empty())
        err->_text += message;
}

} // namespace sn::detail

namespace std {

/**
 * Exception thrown by `std::expected<T, sn::error>::value()`. Its `what()` returns `sn::error::what()`, e.g.
 * `points[2].y: 'zz' is not a number`.
 */
// Keep this right after sn::error. Every use of std::expected<T, sn::error> must see it. Specializing it for a
// program-defined type is allowed as long as it meets the requirements of the primary template ([namespace.std]).
template<>
class bad_expected_access<sn::error> : public bad_expected_access<void> {
public:
    explicit bad_expected_access(sn::error error) : _error(std::move(error)) {}

    [[nodiscard]] const char *what() const noexcept override {
        return _error.what().c_str();
    }

    template<class Self>
    [[nodiscard]] auto &&error(this Self &&self) noexcept {
        return std::forward_like<Self>(self._error);
    }

private:
    sn::error _error;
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
 * Adds an index, e.g. an array element index, or an integer key to the front of the path of `*err`. Call it from an
 * extension point for a composite type when a nested value fails.
 *
 * Does nothing if `err` is `nullptr`.
 *
 * @param err                           Error output, can be `nullptr`.
 * @param index                         Index or integer key to add.
 */
template<sn::concepts::error_path_index Index>
void prepend_error_path(sn::error *err, Index index) {
    if (err)
        err->prepend_path(index);
}

} // namespace sn
