#pragma once

// Types in this file are declared in sn::globals and brought into sn with using-declarations, for the same reason as
// sn::error. See docs/error_handling.md.

namespace sn::globals {

enum class case_sensitivity {
    case_sensitive,
    case_insensitive
};
using enum case_sensitivity;

} // namespace sn::globals

namespace sn {
using sn::globals::case_sensitivity;
using enum sn::globals::case_sensitivity;
} // namespace sn
