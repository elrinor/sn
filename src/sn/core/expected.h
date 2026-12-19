#pragma once

#include <expected>

#include "error.h"

namespace sn {

/**
 * Result of `sn` conversion functions, a value or an `sn::error`.
 *
 * `value()` throws `sn::bad_expected_access` if there's no value. The exception's `what()` returns `sn::error::what()`.
 * See the specialization of `std::bad_expected_access` in `error.h`.
 *
 * @tparam T                            Value type.
 */
template<class T>
using expected = std::expected<T, sn::error>;

/**
 * Exception thrown by `sn::expected<T>::value()`.
 */
using bad_expected_access = std::bad_expected_access<sn::error>;

} // namespace sn
