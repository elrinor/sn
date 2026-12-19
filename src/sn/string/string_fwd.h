//
// This header is auto-generated using the headergen tool in /tools.
//
#pragma once

#include <string>
#include <string_view>

#include "sn/core/error_fwd.h"
#include "sn/core/preprocessor.h" // For __VA_OPT__.

//
// A note on implementation.
//
// We used to have a single _SN_DECLARE_FUNCTIONS macro that did it all, and the macros in all *fwd.h headers were just
// invoking it. This was subsequently scrapped because we want the SN_DECLARE_* macros to be understandable for the
// people using them. People will come here, copy-paste the macro body, then paste it into their cpp file, and start
// implementing the functions.
//

/**
 * Generates `std::string` function declarations for `TYPE` with tag types passed in varargs.
 *
 * The following declarations will be generated:
 * ```
 * [[nodiscard]] bool to_string(const TYPE &src, std::string *dst, sn::error *err);
 * [[nodiscard]] bool from_string(std::string_view src, TYPE *dst, sn::error *err);
 * ```
 *
 * On success, both functions overwrite `*dst`, leave `*err` alone and return `true`. On failure, they report the
 * reason with `sn::report_to_string_error` or `sn::report_from_string_error` and return `false`. Pass `err` through
 * to nested calls. A nested call that fails has already reported the reason, so only add your part of the path with
 * `sn::prepend_error_path`. See `docs/error_handling.md`.
 *
 * If you pass any tag types to this macro, they are appended as additional arguments to the declared `std::string`
 * functions. Tags are always passed by value.
 *
 * A typical way to use this macro is:
 * - Invoke it in a header file for your type
 * - Implement both functions in a cpp file
 *
 * @param TYPE                          Type to generate `std::string` function declarations for.
 * @param ...                           Tags, if any.
 */
#define SN_DECLARE_STRING_FUNCTIONS(TYPE, ... /* TAGS */) \
    [[nodiscard]] bool to_string(const TYPE &src, std::string *dst, sn::error *err __VA_OPT__(,) __VA_ARGS__); \
    [[nodiscard]] bool from_string(std::string_view src, TYPE *dst, sn::error *err __VA_OPT__(,) __VA_ARGS__);

/**
 * Same as `SN_DECLARE_STRING_FUNCTIONS`, but declares friend functions. To be used inside a class definition.
 *
 * @see SN_DECLARE_STRING_FUNCTIONS
 */
#define SN_DECLARE_FRIEND_STRING_FUNCTIONS(TYPE, ... /* TAGS */) \
    friend bool to_string(const TYPE &src, std::string *dst, sn::error *err __VA_OPT__(,) __VA_ARGS__); \
    friend bool from_string(std::string_view src, TYPE *dst, sn::error *err __VA_OPT__(,) __VA_ARGS__);
