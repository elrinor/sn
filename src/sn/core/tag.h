#pragma once

#include <type_traits>

namespace sn::tags {

/**
 * Base class for all `sn` tags. Derive all your tags from `sn::tags::tag`.
 */
struct tag {};

} // namespace sn::tags

namespace sn::concepts {

/**
 * Concept that recognizes `sn` tags.
 *
 * It's used in user-facing functions and classes in `sn` namespace to improve error reporting.
 *
 * For example, take a call `sn::to_string(x, &s)` that is missing the `sn::error *` argument. Without this concept, it
 * would match the overload that returns `sn::expected<std::string>` and treat `&s` as a tag. With the concept, it fails
 * to compile.
 */
template<class T>
concept tag = std::is_base_of_v<sn::tags::tag, T>;

} // namespace sn::concepts
