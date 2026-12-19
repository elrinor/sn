#pragma once

#include <string>
#include <string_view>

#include <expected> // For std::unexpected.
#include <utility> // For std::move.

#include "sn/core/error.h"
#include "sn/core/expected.h"
#include "sn/core/tag.h"
#include "sn/core/type_name.h"
#include "sn/string/detail/string_dispatch.h"
#include "sn/string/detail/string_errors.h"

namespace sn {

/**
 * Serializes `src` into `*dst`.
 *
 * Extension points for your types have the same signature. Call this function from them to serialize nested values,
 * and pass `err` through.
 *
 * @param src                           Value to serialize.
 * @param dst                           Output. Overwritten on success, unspecified on failure.
 * @param err                           Error output, can be `nullptr`. Written only on failure, so one `sn::error`
 *                                      can be reused across calls.
 * @param tags                          Tags, if any.
 * @return                              Whether serialization succeeded.
 */
template<class T, sn::concepts::tag... Tags>
[[nodiscard]] bool to_string(const T &src, std::string *dst, sn::error *err, Tags... tags) {
    return sn::detail::do_to_string(src, dst, err, tags...);
}

/**
 * Serializes `src`.
 *
 * @param src                           Value to serialize.
 * @param tags                          Tags, if any.
 * @return                              Serialized value, or an error.
 */
template<class T, sn::concepts::tag... Tags>
[[nodiscard]] sn::expected<std::string> to_string(const T &src, Tags... tags) {
    sn::expected<std::string> result;
    sn::error error;
    if (!sn::detail::do_to_string(src, &*result, &error, tags...)) [[unlikely]] {
        if (error.message().empty()) // An extension point failed without saying why.
            error = sn::detail::make_to_string_error(sn::type_name<T>(), {});
        result = std::unexpected(std::move(error));
    }
    return result;
}

/**
 * Deserializes `src` into `*dst`.
 *
 * Extension points for your types have the same signature. Call this function from them to deserialize nested values,
 * and pass `err` through. Pass `nullptr` as `err` for speculative parsing. `sn` then doesn't build an error.
 *
 * @param src                           Value to deserialize.
 * @param dst                           Output. Overwritten on success, unspecified on failure.
 * @param err                           Error output, can be `nullptr`. Written only on failure, so one `sn::error`
 *                                      can be reused across calls.
 * @param tags                          Tags, if any.
 * @return                              Whether deserialization succeeded.
 */
template<class T, sn::concepts::tag... Tags>
[[nodiscard]] bool from_string(std::string_view src, T *dst, sn::error *err, Tags... tags) {
    return sn::detail::do_from_string(src, dst, err, tags...);
}

/**
 * Deserializes `src` as `T`.
 *
 * @param src                           Value to deserialize.
 * @param tags                          Tags, if any.
 * @return                              Deserialized value, or an error.
 */
template<class T, sn::concepts::tag... Tags>
[[nodiscard]] sn::expected<T> from_string(std::string_view src, Tags... tags) {
    sn::expected<T> result;
    sn::error error;
    if (!sn::detail::do_from_string(src, &*result, &error, tags...)) [[unlikely]] {
        if (error.message().empty()) // An extension point failed without saying why.
            error = sn::detail::make_from_string_error(src, sn::type_name<T>(), {});
        result = std::unexpected(std::move(error));
    }
    return result;
}

/**
 * Reports that `src` couldn't be serialized. Call it from a `to_string` extension point when serialization fails, and
 * pass the extension point's own `src`, `dst` and `err`.
 *
 * Writes an error that names `T` and `reason` into `*err`. Does nothing if `err` is `nullptr`.
 *
 * @param src                           Value that couldn't be serialized, only used to deduce `T`.
 * @param dst                           Output of the extension point, not used.
 * @param err                           Error output, can be `nullptr`.
 * @param reason                        Why it couldn't be serialized, can be empty.
 */
template<class T>
void report_to_string_error([[maybe_unused]] const T &src, [[maybe_unused]] std::string *dst, sn::error *err, std::string_view reason = {}) {
    if (err) [[unlikely]]
        *err = sn::detail::make_to_string_error(sn::type_name<T>(), reason);
}

/**
 * Reports that `src` couldn't be deserialized. Call it from a `from_string` extension point when deserialization
 * fails, and pass the extension point's own `src`, `dst` and `err`.
 *
 * Writes an error that names `src`, `T` and `reason` into `*err`. Does nothing if `err` is `nullptr`.
 *
 * @param src                           Value that couldn't be deserialized.
 * @param dst                           Output of the extension point, only used to deduce `T`.
 * @param err                           Error output, can be `nullptr`.
 * @param reason                        Why it couldn't be deserialized, can be empty.
 */
template<class T>
void report_from_string_error(std::string_view src, [[maybe_unused]] T *dst, sn::error *err, std::string_view reason = {}) {
    if (err) [[unlikely]]
        *err = sn::detail::make_from_string_error(src, sn::type_name<T>(), reason);
}

} // namespace sn
