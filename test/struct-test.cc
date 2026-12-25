// Formatting library for C++ - struct formatting tests
//
// Copyright (c) 2012 - present, Victor Zverovich and {fmt} contributors
// All rights reserved.
//
// For the license information refer to format.h.

#include "fmt/struct.h"

#include <string>
#include <vector>

#include "fmt/ranges.h"
#include "gtest-extra.h"  // EXPECT_THROW_MSG

#if !FMT_USE_REFLECTION
TEST(struct_test, no_reflection) {
  fmt::print("Reflection is not supported.\n");
}
#else

// clang-format doesn't support annotations yet.
// clang-format off
struct [[=fmt::as_members]] point { int x; int y; };
struct point_without_annotation { int x; int y; };
struct [[=fmt::as_members]] empty {};
struct [[=fmt::as_members]] line { point from; point to; };
struct [[=fmt::as_members]] person {
  std::string name;
  char initial;
  std::vector<int> scores;
};

enum class [[=fmt::as_identifiers]] color { red, green };
struct [[=fmt::as_members]] pixel { point pos; color c; };

class [[=fmt::as_members]] with_private {
 public:
  int visible = 1;

 private:
  int hidden = 2;
};

struct [[=fmt::as_members]] with_bit_fields {
  unsigned a : 3;
  unsigned : 0;
  unsigned b : 5;
};

struct [[=fmt::as_members]] with_static {
  static constexpr int ignored = 1;
  int value;
};

struct [[=fmt::as_members]] with_cvref {
  const int c;
  const int& r;
};

struct [[=fmt::as_members]] with_arrays {
  char name[4];
  int values[2];
};

struct base { int b; };
struct [[=fmt::as_members]] derived : base { int d; };
struct [[=fmt::as_members]] privately_derived : private base {
  explicit privately_derived(int v) : base{v} {}
};

template <typename T> struct [[=fmt::as_members]] box { T value; };
using point_alias = point;

struct unformattable {};
struct [[=fmt::as_members]] with_unformattable { unformattable u; };
// clang-format on

TEST(struct_test, format_struct) {
  EXPECT_EQ(fmt::format("{}", point{1, 2}), "point{x: 1, y: 2}");
  EXPECT_EQ(fmt::format("{}", point_alias{3, 4}), "point{x: 3, y: 4}");
  EXPECT_EQ(fmt::format("{}", empty()), "empty{}");
}

TEST(struct_test, format_nested_struct) {
  EXPECT_EQ(fmt::format("{}", line{{1, 2}, {3, 4}}),
            "line{from: point{x: 1, y: 2}, to: point{x: 3, y: 4}}");
  EXPECT_EQ(fmt::format("{}", pixel{{1, 2}, color::green}),
            "pixel{pos: point{x: 1, y: 2}, c: green}");
}

TEST(struct_test, format_debug_members) {
  // Members are written with the debug format like elements of a tuple.
  EXPECT_EQ(fmt::format("{}", person{"Ann\n", 'A', {1, 2}}),
            "person{name: \"Ann\\n\", initial: 'A', scores: [1, 2]}");
}

TEST(struct_test, format_private_members) {
  EXPECT_EQ(fmt::format("{}", with_private()),
            "with_private{visible: 1, hidden: 2}");
}

TEST(struct_test, format_bit_fields) {
  // Unnamed bit-fields are skipped.
  EXPECT_EQ(fmt::format("{}", with_bit_fields{5, 17}),
            "with_bit_fields{a: 5, b: 17}");
}

TEST(struct_test, format_static_members) {
  EXPECT_EQ(fmt::format("{}", with_static{42}), "with_static{value: 42}");
}

TEST(struct_test, format_cvref_members) {
  int i = 2;
  EXPECT_EQ(fmt::format("{}", with_cvref{1, i}), "with_cvref{c: 1, r: 2}");
}

TEST(struct_test, format_array_members) {
  EXPECT_EQ(fmt::format("{}", with_arrays{"abc", {1, 2}}),
            "with_arrays{name: \"abc\", values: [1, 2]}");
}

TEST(struct_test, format_base_members) {
  // Members of base classes come first.
  EXPECT_EQ(fmt::format("{}", derived{{1}, 2}), "derived{b: 1, d: 2}");
  EXPECT_EQ(fmt::format("{}", privately_derived(3)), "privately_derived{b: 3}");
}

TEST(struct_test, format_template) {
  EXPECT_EQ(fmt::format("{}", box<int>{42}), "box<int>{value: 42}");
}

TEST(struct_test, format_specs) {
  EXPECT_EQ(fmt::format("{:>20}", point{1, 2}), "   point{x: 1, y: 2}");
  EXPECT_EQ(fmt::format("{:*^20}", point{1, 2}), "*point{x: 1, y: 2}**");
  EXPECT_EQ(fmt::format("{:>{}}", point{1, 2}, 18), " point{x: 1, y: 2}");
}

TEST(struct_test, invalid_specs) {
  EXPECT_THROW_MSG((void)fmt::format(fmt::runtime("{:x}"), point{1, 2}),
                   fmt::format_error, "invalid format specifier");
  EXPECT_THROW_MSG((void)fmt::format(fmt::runtime("{:>10x}"), point{1, 2}),
                   fmt::format_error, "invalid format specifier");
}

TEST(struct_test, format_range) {
  auto v = std::vector<point>{{1, 2}, {3, 4}};
  EXPECT_EQ(fmt::format("{}", v), "[point{x: 1, y: 2}, point{x: 3, y: 4}]");
}

TEST(struct_test, annotation_is_required) {
  EXPECT_TRUE(fmt::is_formattable<point>::value);
  EXPECT_FALSE(fmt::is_formattable<point_without_annotation>::value);
  EXPECT_FALSE((fmt::is_formattable<point, wchar_t>::value));
}

TEST(struct_test, members_must_be_formattable) {
  EXPECT_FALSE(fmt::is_formattable<with_unformattable>::value);
}
#endif  // FMT_USE_REFLECTION
