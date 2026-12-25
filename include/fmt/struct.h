// Formatting library for C++ - formatting of structs
//
// Copyright (c) 2012 - present, Victor Zverovich and {fmt} contributors
// All rights reserved.
//
// For the license information refer to format.h.

// Reflection splices look like Objective-C to clang-format's language guess.
// clang-format Language: Cpp

#ifndef FMT_STRUCT_H_
#define FMT_STRUCT_H_

// Provides FMT_USE_REFLECTION and detail::is_annotated, and makes annotated
// enum members formattable.
#include "enum.h"

#if FMT_USE_REFLECTION && !defined(FMT_MODULE)
#  include <array>
#  include <meta>
#  include <ranges>
#  include <string_view>
#  include <tuple>
#  include <vector>
#endif

FMT_BEGIN_NAMESPACE

#if FMT_USE_REFLECTION

FMT_EXPORT struct as_members_t {};

/**
 * An annotation that makes a class format as its name followed by its
 * non-static data members, including those of its base classes.
 *
 * **Example**:
 *
 *     struct [[=fmt::as_members]] point { int x; int y; };
 *     auto s = fmt::format("{}", point{1, 2});  // s == "point{x: 1, y: 2}"
 *
 * Members are formatted with the debug format if they support it, so strings
 * are quoted and escaped.
 *
 * The output is intended for debugging and logging, not for parsing or
 * serialization: its details, such as the names of template specializations,
 * may vary between compilers and {fmt} versions. It is also deliberately
 * basic: output meant for end users typically needs finer control over the
 * order and format of members, which a `formatter` specialization provides.
 */
FMT_EXPORT inline constexpr auto as_members = as_members_t();

namespace detail {

// Appends the non-static data members of the class t, including those of its
// base classes, to `members` in declaration order with base classes first.
// Access is not checked because the annotation is applied by the class itself.
consteval void collect_members(std::meta::info t,
                               std::vector<std::meta::info>& members) {
  auto ctx = std::meta::access_context::unchecked();
  for (std::meta::info base : std::meta::bases_of(t, ctx))
    collect_members(std::meta::type_of(base), members);
  for (std::meta::info m : std::meta::nonstatic_data_members_of(t, ctx))
    members.push_back(m);
}

// Non-static data members of T as an array with static storage duration.
template <typename T>
inline constexpr auto members_of = [] {
  auto members = std::vector<std::meta::info>();
  collect_members(^^T, members);
  return std::define_static_array(members);
}();

// Returns the name of the type t: its identifier if it has one or, for example
// for template specializations, an implementation-defined representation.
consteval auto type_name(std::meta::info t) -> const char* {
  t = std::meta::dealias(t);
  return std::define_static_string(std::meta::has_identifier(t)
                                       ? std::meta::identifier_of(t)
                                       : std::meta::display_string_of(t));
}

// Returns a tuple type of formatters for the members of T.
template <typename T, typename Char>
consteval auto member_formatters() -> std::meta::info {
  auto formatter_of = [](std::meta::info m) {
    auto type = std::meta::remove_cvref(std::meta::type_of(m));
    // A variable because clang-format mistakes `^^formatter, {` for a block.
    auto args = std::array{type, ^^Char};
    return std::meta::substitute(^^formatter, args);
  };
  return std::meta::substitute(
      ^^std::tuple, members_of<T> | std::views::transform(formatter_of));
}

template <typename T, typename Char>
consteval auto are_members_formattable() -> bool {
  template for (constexpr std::meta::info m : members_of<T>) {
    using member_type = remove_cvref_t<typename[:std::meta::type_of(m):]>;
    if (!is_formattable<member_type, Char>::value) return false;
  }
  return true;
}

// Returns true if T is a class annotated with fmt::as_members whose members
// are all formattable.
template <typename T, typename Char, typename U = remove_cvref_t<T>>
consteval auto use_members() -> bool {
  if constexpr (std::is_class<U>::value) {
    return is_annotated<as_members_t, U>() &&
           are_members_formattable<U, Char>();
  } else {
    return false;
  }
}

}  // namespace detail

// A formatter for classes annotated with fmt::as_members.
template <typename T>
struct formatter<T, char, enable_if_t<detail::use_members<T, char>()>> {
 private:
  static constexpr auto members_ = detail::members_of<T>;

  typename[:detail::member_formatters<T, char>():] formatters_;
  detail::nested_format_specs<char> specs_;

  template <typename FormatContext>
  auto write_body(FormatContext& ctx, const T& value) const
      -> decltype(ctx.out()) {
    static constexpr const char* name = detail::type_name(^^T);
    auto out = detail::write(ctx.out(), string_view(name));
    ctx.advance_to(detail::write(out, string_view("{")));
    // Iterate over indices rather than members to get the matching formatter.
    template for (constexpr size_t i :
                  std::views::iota(size_t(0), members_.size())) {
      constexpr std::meta::info member = members_[i];
      static constexpr const char* member_name =
          std::define_static_string(std::meta::identifier_of(member));
      out = ctx.out();
      if (i > 0) out = detail::write(out, string_view(", "));
      out = detail::write(out, string_view(member_name));
      ctx.advance_to(detail::write(out, string_view(": ")));
      ctx.advance_to(std::get<i>(formatters_).format(value.[:member:], ctx));
    }
    return detail::write(ctx.out(), string_view("}"));
  }

  friend class detail::nested_format_specs<char>;

 public:
  FMT_CONSTEXPR auto parse(parse_context<char>& ctx) -> const char* {
    auto it = specs_.parse(ctx.begin(), ctx.end(), ctx);
    if (it != ctx.end() && *it != '}') report_error("invalid format specifier");
    ctx.advance_to(it);
    std::apply(
        [&](auto&... formatters) {
          ((formatters.parse(ctx),
            detail::maybe_set_debug_format(formatters, true)),
           ...);
        },
        formatters_);
    return it;
  }

  template <typename FormatContext>
  auto format(const T& value, FormatContext& ctx) const -> decltype(ctx.out()) {
    return specs_.write(ctx, *this, value);
  }
};

#endif  // FMT_USE_REFLECTION

FMT_END_NAMESPACE

#endif  // FMT_STRUCT_H_
