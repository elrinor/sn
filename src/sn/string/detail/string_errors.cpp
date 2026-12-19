#include "string_errors.h"

#include <string>

#include "sn/core/error.h"
#include "sn/detail/format/format.h"

namespace sn::detail {

sn::error make_from_string_error(std::string_view src, std::string_view type_name, std::string_view reason) {
    if (reason.empty())
        return sn::error(sn::detail::format("Cannot deserialize '{}' as '{}'", src, type_name));
    return sn::error(sn::detail::format("Cannot deserialize '{}' as '{}': {}", src, type_name, reason));
}

sn::error make_to_string_error(std::string_view type_name, std::string_view reason) {
    if (reason.empty())
        return sn::error(sn::detail::format("Cannot serialize value of type '{}' to string", type_name));
    return sn::error(sn::detail::format("Cannot serialize value of type '{}' to string: {}", type_name, reason));
}

sn::error make_enum_to_string_error(std::string_view type_name, std::uint64_t value, bool is_signed) {
    // enum_to_string() casts the value to std::uint64_t. Cast it back for signed enums so that negative values print
    // correctly.
    std::string value_string = is_signed ? sn::detail::format("{}", static_cast<std::int64_t>(value)) : sn::detail::format("{}", value);
    return sn::error(sn::detail::format("Cannot serialize provided enum value '{}' of type '{}' to string", value_string, type_name));
}

} // namespace sn::detail
