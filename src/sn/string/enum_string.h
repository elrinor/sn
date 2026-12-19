#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "sn/core/error.h"
#include "sn/core/preprocessor.h"
#include "sn/core/type_name.h"
#include "sn/reflection/enum_reflection.h"
#include "sn/detail/codegen/tuple_types.h"
#include "sn/detail/enum_table/enum_table.h"
#include "sn/string/detail/frozen_enum_table.h"
#include "sn/string/detail/string_errors.h"

#include "string.h"
#include "string_fwd.h"

namespace sn::detail {

template<class T, class Table>
[[nodiscard]] bool enum_to_string(const Table &table, T src, std::string *dst, sn::error *err) {
    std::string_view name;
    if (!table.to_string(src, &name)) [[unlikely]] {
        if (err)
            *err = make_enum_to_string_error(sn::type_name<T>(), static_cast<std::uint64_t>(src), is_signed_ex_v<T>);
        return false;
    }

    dst->assign(name);
    return true;
}

template<class T, class Table>
[[nodiscard]] bool enum_from_string(const Table &table, std::string_view src, T *dst, sn::error *err) {
    if (!table.from_string(src, dst)) [[unlikely]] {
        sn::report_from_string_error(src, dst, err); // Reports the original string, not the lowercased one.
        return false;
    }

    return true;
}

} // namespace sn::detail

// TODO(elric): #cpp23 the magic below with _enum_table_container isn't needed in c++23, can just create a static
//              constexpr variable inside a function once we have P2647.

#define _SN_DEFINE_ENUM_STRING_FUNCTIONS_I(ENUM, CASE_SENSITIVITY, ATTRIBUTES, ... /* TAGS */)                          \
    template<class...>                                                                                                  \
    struct _enum_table_container;                                                                                       \
                                                                                                                        \
    template<>                                                                                                          \
    struct _enum_table_container<ENUM __VA_OPT__(,) __VA_ARGS__> {                                                      \
        static constexpr auto reflection = sn::reflect_enum<ENUM> _SN_PP_TUPLE_TYPES_TO_DEFALT_CTORS((__VA_ARGS__));    \
        _SN_DEFINE_ENUM_STRING_TABLE(value, ENUM, CASE_SENSITIVITY, reflection)                                         \
    };                                                                                                                  \
                                                                                                                        \
    [[nodiscard]] ATTRIBUTES bool to_string(const ENUM &src, std::string *dst, sn::error *err __VA_OPT__(,) __VA_ARGS__) { \
        return sn::detail::enum_to_string(_enum_table_container<ENUM __VA_OPT__(,) __VA_ARGS__>::value, src, dst, err); \
    }                                                                                                                   \
                                                                                                                        \
    [[nodiscard]] ATTRIBUTES bool from_string(std::string_view src, ENUM *dst, sn::error *err __VA_OPT__(,) __VA_ARGS__) { \
        return sn::detail::enum_from_string(_enum_table_container<ENUM __VA_OPT__(,) __VA_ARGS__>::value, src, dst, err); \
    }

#define SN_DEFINE_ENUM_STRING_FUNCTIONS(ENUM, CASE_SENSITIVITY, ... /* TAGS */)                                         \
    _SN_DEFINE_ENUM_STRING_FUNCTIONS_I(ENUM, CASE_SENSITIVITY, [[]] __VA_OPT__(,) __VA_ARGS__)

#define SN_DEFINE_INLINE_ENUM_STRING_FUNCTIONS(ENUM, CASE_SENSITIVITY, ... /* TAGS */)                                  \
    _SN_DEFINE_ENUM_STRING_FUNCTIONS_I(ENUM, CASE_SENSITIVITY, inline __VA_OPT__(,) __VA_ARGS__)

#define SN_DEFINE_STATIC_ENUM_STRING_FUNCTIONS(ENUM, CASE_SENSITIVITY, ... /* TAGS */)                                  \
    _SN_DEFINE_ENUM_STRING_FUNCTIONS_I(ENUM, CASE_SENSITIVITY, static __VA_OPT__(,) __VA_ARGS__)
