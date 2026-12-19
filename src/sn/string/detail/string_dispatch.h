//
// This header is auto-generated using the headergen tool in /tools.
//
#pragma once

#include <string>
#include <string_view>

#include "sn/core/error.h"
#include "sn/core/tag.h"
#include "sn/core/type_name.h"
#include "sn/string/string_concepts.h"

#include "string_builtins.h"
#include "string_errors.h"

namespace sn::detail {

template<class T, sn::concepts::tag... Tags>
consteval void validate_to_string() {
    if constexpr (sizeof...(Tags) == 0) {
        static_assert(sn::concepts::to_stringable<T>,
                      "Type T is not supported. Did you forget to declare `bool to_string(const T &src, std::string *dst, sn::error *err)` in T's namespace?");
    } else {
        static_assert(sn::concepts::to_stringable<T, Tags...>,
                      "Type T with provided Tags is not supported. Did you forget to declare `bool to_string(const T &src, std::string *dst, sn::error *err, Tags...)` in T's namespace?");
    }
}

template<class T, sn::concepts::tag... Tags>
consteval void validate_from_string() {
    if constexpr (sizeof...(Tags) == 0) {
        static_assert(sn::concepts::from_stringable<T>,
                      "Type T is not supported. Did you forget to declare `bool from_string(std::string_view src, T *dst, sn::error *err)` in T's namespace?");
    } else {
        static_assert(sn::concepts::from_stringable<T, Tags...>,
                      "Type T with provided Tags is not supported. Did you forget to declare `bool from_string(std::string_view src, T *dst, sn::error *err, Tags...)` in T's namespace?");
    }
}

// The do_* functions fill in a generic message if the extension point failed without saying why. This runs at every
// nesting level, so the message names the type that failed. Any path that's already there is kept.

template<class T, sn::concepts::tag... Tags>
[[nodiscard]] bool do_to_string(const T &src, std::string *dst, sn::error *err, Tags... tags) {
    validate_to_string<T, Tags...>();
    using sn::detail::builtins::to_string;
    if (to_string(src, dst, err, tags...))
        return true;

    if (err && err->message().empty()) [[unlikely]]
        sn::detail::fill_empty_error_message(err, make_to_string_error(sn::type_name<T>(), {}).message());
    return false;
}

template<class T, sn::concepts::tag... Tags>
[[nodiscard]] bool do_from_string(std::string_view src, T *dst, sn::error *err, Tags... tags) {
    validate_from_string<T, Tags...>();
    using sn::detail::builtins::from_string;
    if (from_string(src, dst, err, tags...))
        return true;

    if (err && err->message().empty()) [[unlikely]]
        sn::detail::fill_empty_error_message(err, make_from_string_error(src, sn::type_name<T>(), {}).message());
    return false;
}

} // namespace sn::detail
