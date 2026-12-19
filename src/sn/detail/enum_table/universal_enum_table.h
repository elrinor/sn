#pragma once

#include <array>
#include <cassert>
#include <cstdint>
#include <utility> // For std::pair.
#include <string_view>

#include "sn/core/globals.h"

#include "lowercase_buffer.h"

namespace sn::detail {

/**
 * Type-erased enum table implementation. Uses `std::uint64_t` internally to store enum values.
 *
 * Looks up names by value and values by name, and doesn't know about any format. On failure it returns `false` or a
 * result with `ok == false`, and the caller writes the error.
 *
 * @tparam Base                         Base table. Needs to expose `to_string_map` and `from_string_map` fields, and
 *                                      `static constexpr std::size_t max_name_size` with the size of the longest name.
 */
template<class Base>
struct universal_enum_table {
public:
    template<class... Args>
    explicit constexpr universal_enum_table(case_sensitivity mode, Args &&... args):
        _mode(mode),
        _base(std::forward<Args>(args)...)
    {}

    // from_string returns a struct instead of taking a `dst` pointer. The System V x86_64 and arm64 ABIs return structs
    // of up to 16 bytes in registers, which gives better codegen.
    struct from_string_result {
        std::uint64_t value = 0;
        bool ok = false;
    };

    [[nodiscard]] bool to_string(std::uint64_t src, std::string_view *dst) const {
        auto pos = _base.to_string_map.find(src);
        if (pos == _base.to_string_map.end()) [[unlikely]]
            return false;

        *dst = std::string_view(pos->second.data(), pos->second.size());
        return true;
    }

    template<case_sensitivity mode>
    [[nodiscard]] from_string_result from_string(std::string_view src) const {
        assert(_mode == mode);

        // Longer input can't match any name. Returning early also keeps lowercase_buffer from allocating for long
        // input.
        if (src.size() > Base::max_name_size) [[unlikely]]
            return {0, false};

        auto run = [&] (std::string_view key) -> from_string_result {
            auto pos = _base.from_string_map.find(key);
            if (pos != _base.from_string_map.end()) {
                return {pos->second, true};
            } else {
                return {0, false};
            }
        };

        if constexpr (mode == case_insensitive) {
            return run(lowercase_buffer(src));
        } else {
            return run(src);
        }
    }

private:
    case_sensitivity _mode;
    Base _base;
};


/**
 * Type-erases an enum reflection array, producing an array that's suitable for usage with `universal_enum_table`.
 *
 * @param pairs                         Enum reflection array, as returned from `sn::reflect_enum`.
 * @return                              Type-erased enum reflection array, with enum values converted to `std::uint64_t`.
 */
template<class T, std::size_t size>
consteval auto type_erase_enum_reflection(const std::array<std::pair<T, std::string_view>, size> &pairs) {
    std::array<std::pair<std::uint64_t, std::string_view>, size> result = {{}};
    for (std::size_t i = 0; i < pairs.size(); i++)
        result[i] = {static_cast<std::uint64_t>(pairs[i].first), pairs[i].second};
    return result;
}

} // namespace sn::detail
