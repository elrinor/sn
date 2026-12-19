#include <cstdint>

#include <gtest/gtest.h> // NOLINT: not a C system header.

#include "sn/core/error.h"

TEST(error, empty) {
    sn::error e;
    EXPECT_EQ(e.message(), "");
    EXPECT_EQ(e.path(), "");
    EXPECT_EQ(e.what(), "");
}

TEST(error, message) {
    sn::error e("'zz' is not a number");
    EXPECT_EQ(e.message(), "'zz' is not a number");
    EXPECT_EQ(e.path(), "");
    EXPECT_EQ(e.what(), "'zz' is not a number");
}

TEST(error, path) {
    // Paths are built innermost segment first, while unwinding from the value that failed.
    sn::error e("'zz' is not a number");
    e.prepend_path("y");
    e.prepend_path(2);
    e.prepend_path("points");
    EXPECT_EQ(e.message(), "'zz' is not a number");
    EXPECT_EQ(e.path(), "points[2].y");
    EXPECT_EQ(e.what(), "points[2].y: 'zz' is not a number");
}

TEST(error, path_starting_with_index) {
    sn::error e("x");
    e.prepend_path("a");
    e.prepend_path(1);
    e.prepend_path(0);
    EXPECT_EQ(e.path(), "[0][1].a");
}

TEST(error, prepend_error_path) {
    sn::error e("x");
    sn::prepend_error_path(&e, "a");
    sn::prepend_error_path(&e, 0);
    EXPECT_EQ(e.path(), "[0].a");

    // Does nothing for nullptr.
    sn::prepend_error_path(nullptr, "a");
    sn::prepend_error_path(nullptr, 0);
}

TEST(error, path_without_message) {
    sn::error e;
    e.prepend_path("y");
    e.prepend_path("x");
    EXPECT_EQ(e.message(), "");
    EXPECT_EQ(e.path(), "x.y");
    EXPECT_EQ(e.what(), "x.y: ");
}

TEST(error, equality) {
    sn::error a("x");
    sn::error b("x");
    sn::error c("y");
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a == c);

    b.prepend_path("k");
    EXPECT_FALSE(a == b);
}

TEST(error, quoted_keys) {
    // Keys that aren't identifiers are quoted, so that the path can be read back unambiguously.
    sn::error a("x");
    a.prepend_path("b");
    a.prepend_path("a");
    EXPECT_EQ(a.path(), "a.b");

    sn::error b("x");
    b.prepend_path("a.b");
    EXPECT_EQ(b.path(), "[\"a.b\"]");

    sn::error c("x");
    c.prepend_path("damage");
    c.prepend_path("long sword");
    c.prepend_path("weapons");
    EXPECT_EQ(c.path(), "weapons[\"long sword\"].damage");
    EXPECT_EQ(c.what(), "weapons[\"long sword\"].damage: x");

    sn::error d("x");
    d.prepend_path("y");
    d.prepend_path("");
    EXPECT_EQ(d.path(), "[\"\"].y");

    sn::error e("x");
    e.prepend_path("2");
    e.prepend_path(2);
    EXPECT_EQ(e.path(), "[2][\"2\"]");
}

TEST(error, escaped_keys) {
    sn::error e("x");
    e.prepend_path("a\"b\\c\nd\x01");
    EXPECT_EQ(e.path(), "[\"a\\\"b\\\\c\\nd\\u0001\"]");
}

template<class T>
concept prependable = requires(sn::error e, sn::error *err, T segment) {
    e.prepend_path(segment);
    sn::prepend_error_path(err, segment);
};

TEST(error, index_types) {
    sn::error e("x");
    e.prepend_path(std::uint8_t(3));
    e.prepend_path(2ull);
    e.prepend_path(1);
    EXPECT_EQ(e.path(), "[1][2][3]");

    // Negative integer keys are fine.
    sn::error n("x");
    n.prepend_path(-1);
    EXPECT_EQ(n.path(), "[-1]");

    // bool, char, wchar_t and the charN_t types are rejected, so that 'k' isn't printed as [107].
    static_assert(prependable<int>);
    static_assert(prependable<const char *>);
    static_assert(!prependable<bool>);
    static_assert(!prependable<char>);
    static_assert(!prependable<char8_t>);
}
