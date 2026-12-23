// Formatting library for C++ - tests of FMT_CHECK_UNUSED_ARGS
//
// Copyright (c) 2012 - present, Victor Zverovich and {fmt} contributors
// All rights reserved.
//
// For the license information refer to format.h.

#include "fmt/format.h"
#include "fmt/xchar.h"
#include "gtest/gtest.h"

// Checks that valid format strings still compile; the errors are covered by
// compile-error-test.
TEST(unused_args_test, automatic_indexing) {
  EXPECT_EQ(fmt::format("{} {}", 1, 2), "1 2");
  EXPECT_EQ(fmt::format("{:{}.{}f}", 1.0, 6, 2), "  1.00");
}

TEST(unused_args_test, manual_indexing) {
  EXPECT_EQ(fmt::format("{1} {0} {1}", 1, 2), "2 1 2");
  EXPECT_EQ(fmt::format("{0:{1}}", 1, 3), "  1");
}

TEST(unused_args_test, named_args_are_not_checked) {
  EXPECT_EQ(fmt::format("{a}", fmt::arg("a", 1), fmt::arg("b", 2)), "1");
}

TEST(unused_args_test, runtime_format_string_is_not_checked) {
  EXPECT_EQ(fmt::format(fmt::runtime("{}"), 1, 2), "1");
}

TEST(unused_args_test, wide_format_string) {
  EXPECT_EQ(fmt::format(L"{} {}", 1, 2), L"1 2");
}
