#pragma once

#include <cstdint>
#include <string_view>
#include <type_traits>
#include <utility> // For std::forward.

#include "sn/core/globals.h"

#include "universal_enum_table.h"

namespace sn::detail {

/**
 * Same as `std::is_signed_v`, but also works for enums.
 *
 * @tparam T                            Type to check.
 */
template<class T>
constexpr bool is_signed_ex_v = std::is_signed_v<typename std::conditional_t<std::is_enum_v<T>, std::underlying_type<T>, std::type_identity<T>>::type>;

/**
 * Enum table to be used by different enum table implementations. All the actual work is done in the type-erased
 * `universal_enum_table`. This class only converts between `T` and `std::uint64_t`.
 *
 * `to_string` and `from_string` return `false` if the value or the name is not in the table. The caller writes the
 * error, because only the caller knows the format.
 *
 * @tparam T                            Enum type.
 * @tparam mode                         Case sensitivity mode.
 * @tparam Base                         Base table to pass to `universal_enum_table`.
 */
template<class T, case_sensitivity mode, class Base>
class enum_table {
public:
    template<class... Args>
    explicit constexpr enum_table(Args &&... args) : _table(mode, std::forward<Args>(args)...) {}

    [[nodiscard]] bool to_string(T src, std::string_view *dst) const {
        return _table.to_string(static_cast<std::uint64_t>(src), dst);
    }

    [[nodiscard]] bool from_string(std::string_view src, T *dst) const {
        auto result = _table.template from_string<mode>(src);
        if (result.ok)
            *dst = static_cast<T>(result.value);
        return result.ok;
    }

private:
    universal_enum_table<Base> _table;
};

} // namespace sn::detail
