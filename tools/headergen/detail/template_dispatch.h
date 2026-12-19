//
// This header is auto-generated using the headergen tool in /tools.
//
#pragma once
@INCLUDES@
#include "sn/core/error.h"
#include "sn/core/tag.h"
#include "sn/core/type_name.h"
#include "sn/@LOWER@/@LOWER@_concepts.h"

#include "@LOWER@_builtins.h"
#include "@LOWER@_errors.h"

namespace sn::detail {

template<class T, sn::concepts::tag... Tags>
consteval void validate_to_@LOWER@() {
    if constexpr (sizeof...(Tags) == 0) {
        static_assert(sn::concepts::to_@LOWER@able<T>,
                      "Type T is not supported. Did you forget to declare `bool to_@LOWER@(const T &src, @DST@, sn::error *err)` in T's namespace?");
    } else {
        static_assert(sn::concepts::to_@LOWER@able<T, Tags...>,
                      "Type T with provided Tags is not supported. Did you forget to declare `bool to_@LOWER@(const T &src, @DST@, sn::error *err, Tags...)` in T's namespace?");
    }
}

template<class T, sn::concepts::tag... Tags>
consteval void validate_from_@LOWER@() {
    if constexpr (sizeof...(Tags) == 0) {
        static_assert(sn::concepts::from_@LOWER@able<T>,
                      "Type T is not supported. Did you forget to declare `bool from_@LOWER@(@SRC@, T *dst, sn::error *err)` in T's namespace?");
    } else {
        static_assert(sn::concepts::from_@LOWER@able<T, Tags...>,
                      "Type T with provided Tags is not supported. Did you forget to declare `bool from_@LOWER@(@SRC@, T *dst, sn::error *err, Tags...)` in T's namespace?");
    }
}

// The do_* functions fill in a generic message if the extension point failed without saying why. This runs at every
// nesting level, so the message names the type that failed. Any path that's already there is kept.

template<class T, sn::concepts::tag... Tags>
[[nodiscard]] bool do_to_@LOWER@(const T &src, @DST@, sn::error *err, Tags... tags) {
    validate_to_@LOWER@<T, Tags...>();
    using sn::detail::builtins::to_@LOWER@;
    if (to_@LOWER@(src, dst, err, tags...))
        return true;

    if (err && err->message().empty()) [[unlikely]]
        sn::detail::fill_empty_error_message(err, make_to_@LOWER@_error(sn::type_name<T>(), {}).message());
    return false;
}

template<class T, sn::concepts::tag... Tags>
[[nodiscard]] bool do_from_@LOWER@(@SRC@, T *dst, sn::error *err, Tags... tags) {
    validate_from_@LOWER@<T, Tags...>();
    using sn::detail::builtins::from_@LOWER@;
    if (from_@LOWER@(src, dst, err, tags...))
        return true;

    if (err && err->message().empty()) [[unlikely]]
        sn::detail::fill_empty_error_message(err, make_from_@LOWER@_error(src, sn::type_name<T>(), {}).message());
    return false;
}

} // namespace sn::detail
