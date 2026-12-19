# Error handling in `sn`

## API

Each format has two functions per direction. For `std::string`:

```cpp
bool                      sn::to_string(const T &src, std::string *dst, sn::error *err, Tags... tags);
sn::expected<std::string> sn::to_string(const T &src, Tags... tags);

bool                      sn::from_string(std::string_view src, T *dst, sn::error *err, Tags... tags);
sn::expected<T>           sn::from_string<T>(std::string_view src, Tags... tags);
```

The first form returns `true` on success and `false` on failure. On success it overwrites `*dst` and doesn't touch
`*err`, so one `sn::error` can be reused across calls without clearing it. On failure it writes the reason into `*err`
and leaves `*dst` unspecified.

Pass `nullptr` as `err` if you don't need the reason, e.g. for speculative parsing. `sn` then doesn't build an error.

The second form returns `sn::expected`. Use it when you want the value itself:

```cpp
int x = sn::from_string<int>(s).value(); // Throws sn::bad_expected_access on failure.
std::string name = sn::to_string(monster_type::GOBLIN).value();

if (sn::expected<int> parsed = sn::from_string<int>(s)) {
    use(*parsed);
} else {
    log(parsed.error().what()); // E.g. "'zz' is not a number".
}
```

`sn::expected<bool>` converts to `bool` by whether it holds a value, not by the value itself. So
`if (sn::from_string<bool>("false"))` takes the branch. Use `.value()` or `*` to get the parsed `bool`.

`sn::error` holds a message. For errors in nested values it also holds the path to the value that failed. `what()`
returns both, e.g. `points[2].y: 'zz' is not a number`. Keys that aren't identifiers are quoted in the path, e.g.
`weapons["long sword"].damage`.

## `sn::expected`

`sn::expected<T>` is an alias for `std::expected<T, sn::error>`, and `sn::bad_expected_access` is an alias for
`std::bad_expected_access<sn::error>`.

`sn` specializes `std::bad_expected_access<sn::error>` so that its `what()` returns `sn::error::what()`, e.g.
`points[2].y: 'zz' is not a number`, instead of the generic string of the primary template. A handler that catches
`std::exception` sees the full error.

## Writing extension points

Extension points have the same signature as the `bool` form above:

```cpp
SN_DECLARE_STRING_FUNCTIONS(point) // Declares the two functions below.

bool to_string(const point &src, std::string *dst, sn::error *err);
bool from_string(std::string_view src, point *dst, sn::error *err);
```

Rules:
- On success, overwrite `*dst`, leave `*err` alone and return `true`
- On your own failure, call `sn::report_to_string_error(src, dst, err, reason)` or
  `sn::report_from_string_error(src, dst, err, reason)` and return `false`
- On a nested failure, add your part of the path with `sn::prepend_error_path(err, key)` or
  `sn::prepend_error_path(err, index)` and return `false`
- For speculative attempts that you recover from, e.g. trying one format and then another, pass `nullptr` as `err`

`*dst` can hold an earlier value, so replace it as a whole. Clear containers before filling them instead of appending.

Pass `err` through to nested calls. A nested call that fails has already written `*err`, so don't report it again.
Reporting replaces the error together with its path.

Every `false` needs a report, either your own or a nested one. Otherwise `*err` keeps whatever it held before the call.
The `sn::expected` form falls back to a generic message in this case, but the `bool` form can't.

`sn::report_from_string_error` writes "Cannot deserialize '<src>' as '<T>': <reason>" into `*err`.
`sn::report_to_string_error` writes "Cannot serialize value of type '<T>' to string: <reason>". `reason` is optional.
These helpers and `sn::prepend_error_path` do nothing if `err` is `nullptr`, so you don't need to check it yourself.

```cpp
bool from_string(std::string_view src, point *dst, sn::error *err) {
    std::size_t pos = src.find(',');
    if (pos == std::string_view::npos) {
        sn::report_from_string_error(src, dst, err, "missing a comma");
        return false;
    }

    if (!sn::from_string(src.substr(0, pos), &dst->x, err)) {
        sn::prepend_error_path(err, "x");
        return false;
    }

    if (!sn::from_string(src.substr(pos + 1), &dst->y, err)) {
        sn::prepend_error_path(err, "y");
        return false;
    }

    return true;
}
```

## Strictness

Conversions are strict in both directions. Serializing an enum value that is not in the enum's table fails, and so does
deserializing a number into an enum. `sn` reports an error instead of writing something that would not read back.

## Why `sn::error` is declared in `sn::errors`

`sn::error` is declared in `sn::errors` and brought into `sn` with a using-declaration.

Extension points take `sn::error *`, so the namespace where `sn::error` is declared becomes an associated namespace for
argument-dependent lookup at every extension point call, including the ones `sn` makes internally. If that namespace
were `sn`, ADL would find the user-facing `sn::from_string(std::string_view, T *, sn::error *, Tags...)`, which has
exactly the signature of an extension point. The compile-time check for unsupported types would then pass for every
type, and for a type without an extension point `sn` would call itself recursively at runtime.

The same happens for any type declared directly in `sn` that ends up in an extension point call, as the value itself or
as a template argument of it, e.g. `user::box<sn::case_sensitivity>`. So no class or enum type may be declared directly
in `sn`. Such types are declared in a nested namespace and brought into `sn` with a using-declaration, like `sn::error`.
The `unsupported` test in `src/sn/string/test/string_ut.cpp` fails to compile if one of them ends up directly in `sn`.

See also [extension_points.md](extension_points.md).
