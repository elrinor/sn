//
// This header is auto-generated using the headergen tool in /tools.
//
#pragma once
@INCLUDES@
#include "sn/core/error_fwd.h"
#include "sn/core/preprocessor.h" // For __VA_OPT__.
@DECLS@
//
// A note on implementation.
//
// We used to have a single _SN_DECLARE_FUNCTIONS macro that did it all, and the macros in all *fwd.h headers were just
// invoking it. This was subsequently scrapped because we want the SN_DECLARE_* macros to be understandable for the
// people using them. People will come here, copy-paste the macro body, then paste it into their cpp file, and start
// implementing the functions.
//

/**
 * Generates `@TYPE@` function declarations for `TYPE` with tag types passed in varargs.
 *
 * The following declarations will be generated:
 * ```
 * [[nodiscard]] bool to_@LOWER@(const TYPE &src, @DST@, sn::error *err);
 * [[nodiscard]] bool from_@LOWER@(@SRC@, TYPE *dst, sn::error *err);
 * ```
 *
 * Your implementations must:
 * - On success, overwrite `*dst`, leave `*err` alone and return `true`
 * - If your code finds the problem, call `sn::report_to_@LOWER@_error` or `sn::report_from_@LOWER@_error` and return
 *   `false`
 * - If a nested call fails, add your part of the path with `sn::prepend_error_path` and return `false`
 *
 * Pass `err` through to nested calls. See `docs/error_handling.md`.
 *
 * If you pass any tag types to this macro, they are appended as additional arguments to the declared `@TYPE@`
 * functions. Tags are always passed by value.
 *
 * A typical way to use this macro is:
 * - Invoke it in a header file for your type
 * - Implement both functions in a cpp file
 *
 * @param TYPE                          Type to generate `@TYPE@` function declarations for.
 * @param ...                           Tags, if any.
 */
#define SN_DECLARE_@UPPER@_FUNCTIONS(TYPE, ... /* TAGS */) \
    [[nodiscard]] bool to_@LOWER@(const TYPE &src, @DST@, sn::error *err __VA_OPT__(,) __VA_ARGS__); \
    [[nodiscard]] bool from_@LOWER@(@SRC@, TYPE *dst, sn::error *err __VA_OPT__(,) __VA_ARGS__);

/**
 * Same as `SN_DECLARE_@UPPER@_FUNCTIONS`, but declares friend functions. To be used inside a class definition.
 *
 * @see SN_DECLARE_@UPPER@_FUNCTIONS
 */
#define SN_DECLARE_FRIEND_@UPPER@_FUNCTIONS(TYPE, ... /* TAGS */) \
    friend bool to_@LOWER@(const TYPE &src, @DST@, sn::error *err __VA_OPT__(,) __VA_ARGS__); \
    friend bool from_@LOWER@(@SRC@, TYPE *dst, sn::error *err __VA_OPT__(,) __VA_ARGS__);
