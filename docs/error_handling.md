# Error handling in `sn`

## API

Each conversion comes in two forms. For `std::string`:

```cpp
bool                      sn::to_string(const T &src, std::string *dst, sn::error *err, Tags... tags);
sn::expected<std::string> sn::to_string(const T &src, Tags... tags);

bool                      sn::from_string(std::string_view src, T *dst, sn::error *err, Tags... tags);
sn::expected<T>           sn::from_string<T>(std::string_view src, Tags... tags);
```

The first form returns `true` on success and `false` on failure. On success it overwrites `*dst` and doesn't touch
`*err`. On failure it writes the reason into `*err` and leaves `*dst` unspecified.

Pass `nullptr` as `err` if you don't need the reason, e.g. for speculative parsing. `sn` then doesn't build an error.

The second form returns the value or the error as an `sn::expected`:

```cpp
int x = sn::from_string<int>(s).value(); // Throws sn::bad_expected_access on failure.
std::string name = sn::to_string(monster_type::GOBLIN).value();

if (sn::expected<int> parsed = sn::from_string<int>(s)) {
    use(*parsed);
} else {
    log_error(parsed.error().what()); // "'zz' is not a number" if s is "zz".
}
```

`sn::expected<bool>` converts to `bool` by whether it holds a value, not by the value itself. So
`if (sn::from_string<bool>("false"))` takes the branch. Use `.value()` or `*` to get the parsed `bool`.

`sn::error` holds a message. For errors in nested values it also holds the path to the value that failed. `what()`
returns both, e.g. `points[2].y: 'zz' is not a number`. Keys that aren't identifiers are quoted in the path, e.g.
`weapons["long sword"].damage`. Indices and integer keys are printed in brackets, e.g. `[2]`.

## `sn::expected`

`sn::expected<T>` is an alias for `std::expected<T, sn::error>`, and `sn::bad_expected_access` is an alias for
`std::bad_expected_access<sn::error>`.

`sn` specializes `std::bad_expected_access<sn::error>` so that its `what()` returns `sn::error::what()`, e.g.
`points[2].y: 'zz' is not a number`, instead of the generic string of the primary template. A handler that catches
`std::exception` sees the full error.

## Writing extension points

An extension point is a `to_string` / `from_string` pair for your type, declared in your type's namespace. `sn` finds
it with ADL. It has the signature of the `bool` form above, without the tags:

```cpp
bool to_string(const point &src, std::string *dst, sn::error *err);
bool from_string(std::string_view src, point *dst, sn::error *err);
```

`SN_DECLARE_STRING_FUNCTIONS(point)` from `sn/string/string_fwd.h` declares both. Implement them in a cpp file that
includes `sn/string/string.h`.

ADL only looks in the namespaces of the types involved, so you can't add extension points for types like
`std::map<std::string, int>` whose namespace is `std`.

Your implementations must:
- On success, overwrite `*dst`, leave `*err` alone and return `true`
- If your code finds the problem, call `sn::report_to_string_error(src, dst, err, reason)` or
  `sn::report_from_string_error(src, dst, err, reason)` and return `false`
- If a nested call fails, add your part of the path with `sn::prepend_error_path(err, key)` or
  `sn::prepend_error_path(err, index)` and return `false`

`*dst` can hold an earlier value, so replace it as a whole. Clear containers before filling them instead of appending.

Pass `err` through to nested calls, and pass `nullptr` for speculative attempts that you recover from, e.g. trying one
format and then another. A nested call that fails has already written `*err`. Don't report it again, because that
would replace the nested error and its path. Paths are built from the inside out, so for `points[2]` add the index
first and then the key.

To point at the part of your input that failed, report first and then add the path. Reporting replaces the path.

`sn::report_from_string_error` writes "Cannot deserialize '<src>' as '<T>': <reason>" into `*err`.
`sn::report_to_string_error` writes "Cannot serialize value of type '<T>' to string: <reason>". `reason` is optional.
Without it the message ends after the type name. These helpers and `sn::prepend_error_path` do nothing if `err` is
`nullptr`, so you don't need to check it yourself.

If an extension point returns `false` and leaves the message empty, `sn` fills in the generic message for its type. If
`*err` already held an older error, `sn` can't tell, and that error stays. So report every failure if callers reuse an
`sn::error` across calls.

```cpp
bool to_string(const point &src, std::string *dst, sn::error *err) {
    std::string y;
    if (!sn::to_string(src.x, dst, err) || !sn::to_string(src.y, &y, err))
        return false;
    *dst += ',';
    *dst += y;
    return true;
}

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

bool from_string(std::string_view src, polyline *dst, sn::error *err) {
    dst->points.clear();
    std::size_t index = 0;
    for (std::string_view part : split(src, ';')) { // split() is your own helper.
        point p;
        if (!sn::from_string(part, &p, err)) {
            sn::prepend_error_path(err, index);
            sn::prepend_error_path(err, "points");
            return false;
        }
        dst->points.push_back(p);
        index++;
    }
    return true;
}
```

`sn::from_string<polyline>("1,2;3,zz")` then fails with `points[1].y: 'zz' is not a number`.

## Strictness

Conversions are strict in both directions. Serializing an enum value that is not in the enum's table fails, because the
result would not read back. Deserializing a number into an enum fails too. Only the names in the table are accepted.

## Why `sn::error` is declared in `sn::errors`

`sn::error` is declared in `sn::errors` and brought into `sn` with a using-declaration.

Every extension point takes an `sn::error *`. So at every extension point call, including the ones `sn` makes, ADL also
looks in the namespace where `sn::error` is declared. If that namespace were `sn`, ADL would find the user-facing
`sn::from_string(std::string_view, T *, sn::error *, Tags...)`, which has exactly the signature of an extension point.
The compile-time check for unsupported types would then pass for every type, and for a type without an extension point
`sn` would call itself recursively at runtime.

The same happens for any type declared directly in `sn` that ends up in an extension point call, as the value's type or
as a template argument of that type, e.g. `user::box<sn::case_sensitivity>`. So no class or enum type may be declared
directly in `sn`. Such types are declared in a nested namespace and brought into `sn` with a using-declaration, like
`sn::error`. The `unsupported` test in `src/sn/string/test/string_ut.cpp` checks `sn::error` and the existing types.
Add new types to it.

See also [extension_points.md](extension_points.md).
