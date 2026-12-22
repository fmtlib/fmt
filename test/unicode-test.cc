// Formatting library for C++ - Unicode tests
//
// Copyright (c) 2012 - present, Victor Zverovich and {fmt} contributors
// All rights reserved.
//
// For the license information refer to format.h.

#include <iomanip>
#include <iterator>
#include <locale>
#include <vector>

#include "fmt/chrono.h"
#include "gmock/gmock.h"
#include "gtest-extra.h"  // EXPECT_THROW_MSG
#include "util.h"         // get_locale

using testing::Contains;

TEST(unicode_test, use_utf8) { EXPECT_TRUE(fmt::detail::use_utf8); }

TEST(unicode_test, legacy_locale) {
  auto loc = get_locale("be_BY.CP1251", "Belarusian_Belarus.1251");
  if (loc == std::locale::classic()) GTEST_SKIP() << "no CP1251 locale";

  auto s = std::string();
  try {
    s = fmt::format(loc, "Дзень тыдня: {:L}", fmt::weekday(1));
  } catch (const fmt::format_error& e) {
#if !defined(_WIN32) && !defined(__STDC_ISO_10646__)
    // wchar_t may not be Unicode here, so only UTF-8 is accepted.
    GTEST_SKIP() << e.what();
#else
    FAIL() << e.what();
#endif
  }

#if !FMT_GCC_VERSION || FMT_GCC_VERSION >= 500
  auto&& os = std::ostringstream();
  os.imbue(loc);
  auto tm = std::tm();
  tm.tm_wday = 1;
  os << std::put_time(&tm, "%a");
  auto wd = os.str();
  if (wd == "??") {
    EXPECT_EQ(s, "Дзень тыдня: ??");
    fmt::print("std::locale gives ?? as a weekday.\n");
    return;
  }
#endif
  EXPECT_THAT((std::vector<std::string>{"Дзень тыдня: пн", "Дзень тыдня: Пан"}),
              Contains(s));
}

// Belarusian "так" and "не" in CP1251.
struct cp1251_bool_names : std::numpunct<char> {
 protected:
  std::string do_truename() const override;
  std::string do_falsename() const override { return "\xed\xe5"; }
};

std::string cp1251_bool_names::do_truename() const { return "\xf2\xe0\xea"; }

TEST(unicode_test, legacy_locale_bool) {
  auto loc = get_locale("be_BY.CP1251", "Belarusian_Belarus.1251");
  if (loc == std::locale::classic()) GTEST_SKIP() << "no CP1251 locale";
  loc = std::locale(loc, new cp1251_bool_names());
#if !defined(_WIN32) && !defined(__STDC_ISO_10646__)
  // wchar_t may not be Unicode here, so only UTF-8 is accepted.
  EXPECT_THROW_MSG((void)fmt::format(loc, "{:L}", true), fmt::format_error,
                   "failed to format bool");
#else
  EXPECT_EQ(fmt::format(loc, "{:L} {:L} {:4L}|", true, false, false),
            "так не не  |");
#endif
}

// Converts each byte to the code point with the same value (Latin-1).
struct latin1_codecvt : std::codecvt<wchar_t, char, std::mbstate_t> {
 protected:
  result do_in(std::mbstate_t&, const char* from, const char* from_end,
               const char*& from_next, wchar_t* to, wchar_t* to_end,
               wchar_t*& to_next) const override;
};

auto latin1_codecvt::do_in(std::mbstate_t&, const char* from,
                           const char* from_end, const char*& from_next,
                           wchar_t* to, wchar_t* to_end,
                           wchar_t*& to_next) const -> result {
  while (from != from_end && to != to_end)
    *to++ = static_cast<wchar_t>(static_cast<unsigned char>(*from++));
  from_next = from;
  to_next = to;
  return from == from_end ? ok : partial;
}

// Spanish "sí" and "no" in Latin-1.
struct latin1_bool_names : std::numpunct<char> {
 protected:
  std::string do_truename() const override;
  std::string do_falsename() const override { return "no"; }
};

std::string latin1_bool_names::do_truename() const { return "s\xed"; }

// Writes a time zone name as %Z does.
template <typename Char>
auto zone_name(const char* name,
               const std::locale& loc = std::locale::classic())
    -> std::basic_string<Char> {
  auto s = std::basic_string<Char>();
  fmt::detail::write_tm_str<Char>(std::back_inserter(s), name, loc);
  return s;
}

TEST(unicode_test, localized_bool_and_zone) {
#if !defined(_WIN32) && !defined(__STDC_ISO_10646__)
  GTEST_SKIP() << "char strings use the codecvt only if wchar_t is Unicode";
#endif
  auto loc = std::locale(std::locale::classic(), new latin1_codecvt());
  loc = std::locale(loc, new latin1_bool_names());
  EXPECT_EQ(fmt::format(loc, "{:L} {:L} {:3L}|", true, false, true),
            "sí no sí |");

  EXPECT_EQ(zone_name<char>("\xe9", loc), "é");
  EXPECT_EQ(zone_name<wchar_t>("\xe9", loc), L"é");
  EXPECT_EQ(zone_name<char16_t>("\xe9", loc), u"é");
  EXPECT_EQ(zone_name<char32_t>("\xe9", loc), U"é");
#ifdef __cpp_char8_t
  EXPECT_EQ(zone_name<char8_t>("\xe9", loc), u8"é");
#endif

  auto tm = std::tm();
  char zone[] = "\xe9";
  if (fmt::detail::set_tm_zone(tm, zone)) {
    EXPECT_EQ(fmt::format(loc, fmt::runtime("{:L%Z}"), tm), "é");
  }
}

// An empty name and a name longer than the conversion buffers, in Latin-1.
struct sized_bool_names : std::numpunct<char> {
 protected:
  std::string do_truename() const override;
  std::string do_falsename() const override;
};

std::string sized_bool_names::do_truename() const { return ""; }
std::string sized_bool_names::do_falsename() const {
  return std::string(70, '\xe9');
}

TEST(unicode_test, bool_name_size) {
#if !defined(_WIN32) && !defined(__STDC_ISO_10646__)
  GTEST_SKIP() << "char strings use the codecvt only if wchar_t is Unicode";
#endif
  auto loc = std::locale(std::locale::classic(), new latin1_codecvt());
  loc = std::locale(loc, new sized_bool_names());
  EXPECT_EQ(fmt::format(loc, "{:2L}|", true), "  |");
  auto name = std::string();
  for (int i = 0; i < 70; ++i) name += "é";
  EXPECT_EQ(fmt::format(loc, "{:L}|{:>72L}", false, false),
            name + "|  " + name);
}

// "sí" and "no" in UTF-8.
struct utf8_bool_names : std::numpunct<char> {
 protected:
  std::string do_truename() const override;
  std::string do_falsename() const override { return "no"; }
};

std::string utf8_bool_names::do_truename() const { return "sí"; }

TEST(unicode_test, classic_codecvt) {
  // The locale converts with the classic facet, so its strings stay UTF-8.
  auto loc = std::locale(std::locale::classic(), new utf8_bool_names());
  EXPECT_EQ(fmt::format(loc, "{:L} {:L}", true, false), "sí no");
  EXPECT_EQ(zone_name<char>("A😀é", loc), "A😀é");
  EXPECT_EQ(zone_name<char16_t>("A😀é", loc), u"A😀é");
  EXPECT_EQ(zone_name<char32_t>("A😀é", loc), U"A😀é");
#ifdef _WIN32
  // MSVC's facet for copies of the classic locale maps bytes to code points.
  loc = std::locale(loc, new latin1_codecvt());
  EXPECT_EQ(fmt::format(loc, "{:L} {:L}", true, false), "sí no");
#endif
}

struct rejecting_codecvt : std::codecvt<wchar_t, char, std::mbstate_t> {
 protected:
  result do_in(std::mbstate_t&, const char* from, const char* from_end,
               const char*& from_next, wchar_t* to, wchar_t* to_end,
               wchar_t*& to_next) const override;
};

auto rejecting_codecvt::do_in(std::mbstate_t&, const char* from, const char*,
                              const char*& from_next, wchar_t* to, wchar_t*,
                              wchar_t*& to_next) const -> result {
  from_next = from;
  to_next = to;
  return error;
}

TEST(unicode_test, conversion_error) {
  auto loc = std::locale(std::locale::classic(), new rejecting_codecvt());
  loc = std::locale(loc, new latin1_bool_names());
  EXPECT_THROW_MSG((void)fmt::format(loc, "{:L}", true), fmt::format_error,
                   "failed to format bool");
  EXPECT_THROW_MSG((void)zone_name<wchar_t>("UTC", loc), fmt::format_error,
                   "failed to format time");
  EXPECT_THROW_MSG((void)zone_name<char>("\xe9", loc), fmt::format_error,
                   "failed to format time");
  EXPECT_THROW_MSG((void)zone_name<char16_t>("\xe9", loc), fmt::format_error,
                   "failed to format time");
  // Valid UTF-8 is kept if it cannot be converted.
  EXPECT_EQ(zone_name<char>("é", loc), "é");
  EXPECT_EQ(zone_name<char16_t>("é", loc), u"é");
  loc = std::locale(loc, new utf8_bool_names());
  EXPECT_EQ(fmt::format(loc, "{:L} {:L}", true, false), "sí no");
}

class global_locale_guard {
 private:
  std::locale old_;

 public:
  explicit global_locale_guard(const std::locale& loc)
      : old_(std::locale::global(loc)) {}
  ~global_locale_guard() { std::locale::global(old_); }
};

// Replaces the global locale while the name is looked up.
struct switching_bool_names : std::numpunct<char> {
 protected:
  std::string do_truename() const override;
};

std::string switching_bool_names::do_truename() const {
  std::locale::global(std::locale::classic());
  return "s\xed";
}

TEST(unicode_test, global_locale_bool) {
#if !defined(_WIN32) && !defined(__STDC_ISO_10646__)
  GTEST_SKIP() << "char strings use the codecvt only if wchar_t is Unicode";
#endif
  auto loc = std::locale(std::locale::classic(), new latin1_codecvt());
  {
    global_locale_guard guard(std::locale(loc, new latin1_bool_names()));
    EXPECT_EQ(fmt::format("{:L} {} {:L}", true, true, false), "sí true no");
  }
  {
    // The name is converted with the locale it was looked up in.
    global_locale_guard guard(std::locale(loc, new switching_bool_names()));
    EXPECT_EQ(fmt::format("{:L}", true), "sí");
  }
}

TEST(unicode_test, zone_utf16_utf32) {
  // Not localized: the zone name is UTF-8.
  EXPECT_EQ(zone_name<char16_t>("A😀é"), u"A😀é");
  EXPECT_EQ(zone_name<char32_t>("A😀é"), U"A😀é");
#ifdef __cpp_char8_t
  EXPECT_EQ(zone_name<char8_t>("A😀é"), u8"A😀é");
#endif
  EXPECT_THROW_MSG((void)zone_name<char16_t>("\xff"), fmt::format_error,
                   "failed to format time");
}
