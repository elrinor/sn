#pragma once

#include <cstdint>
#include <string_view>

#include "sn/core/error_fwd.h"

namespace sn::detail {

/**
 * @return                              "Cannot deserialize '<src>' as '<type_name>': <reason>", or the same without
 *                                      ": <reason>" if `reason` is empty.
 */
[[nodiscard]] sn::error make_from_string_error(std::string_view src, std::string_view type_name, std::string_view reason);

/**
 * @return                              "Cannot serialize value of type '<type_name>' to string: <reason>", or the same
 *                                      without ": <reason>" if `reason` is empty.
 */
[[nodiscard]] sn::error make_to_string_error(std::string_view type_name, std::string_view reason);

/**
 * @return                              "Cannot serialize provided enum value '<value>' of type '<type_name>' to string".
 *                                      `value` is printed as signed if `is_signed` is set.
 */
[[nodiscard]] sn::error make_enum_to_string_error(std::string_view type_name, std::uint64_t value, bool is_signed);

} // namespace sn::detail
