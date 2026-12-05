#pragma once

#include <string_view>

namespace dsb {

/// The qualified name of T as spelled by the compiler, e.g. "demo::ui::StatusBadgeProps".
/// Computed at compile time from the function signature. Spelling of standard-library templates
/// differs between compilers; use it for user types (props, enums).
template <class T>
[[nodiscard]] constexpr std::string_view TypeName() noexcept {
#ifdef __clang__
  // "std::string_view dsb::TypeName() [T = demo::ui::StatusBadgeProps]"
  std::string_view name = __PRETTY_FUNCTION__;
  constexpr std::string_view kPrefix = "[T = ";
  name.remove_prefix(name.find(kPrefix) + kPrefix.size());
  name.remove_suffix(1);
#elif defined(__GNUC__)
  // "constexpr std::string_view dsb::TypeName() [with T = demo::ui::StatusBadgeProps; ...]"
  std::string_view name = __PRETTY_FUNCTION__;
  constexpr std::string_view kPrefix = "[with T = ";
  name.remove_prefix(name.find(kPrefix) + kPrefix.size());
  name = name.substr(0, name.find_first_of(";]"));
#elif defined(_MSC_VER)
  // "class std::basic_string_view<...> __cdecl dsb::TypeName<struct demo::ui::X>(void) noexcept"
  std::string_view name = __FUNCSIG__;
  constexpr std::string_view kPrefix = "TypeName<";
  name.remove_prefix(name.find(kPrefix) + kPrefix.size());
  name = name.substr(0, name.rfind(">(void)"));
  for (const std::string_view keyword : {"struct ", "class ", "enum "}) {
    if (name.starts_with(keyword)) {
      name.remove_prefix(keyword.size());
    }
  }
#else
#error "dsb::TypeName: unsupported compiler"
#endif
  return name;
}

/// The last component of a qualified name outside template arguments:
/// "demo::ui::StatusBadgeProps" -> "StatusBadgeProps", "a::B<c::D>" -> "B<c::D>".
[[nodiscard]] constexpr std::string_view UnqualifiedName(std::string_view name) noexcept {
  int depth = 0;
  std::size_t start = 0;
  for (std::size_t i = 0; i < name.size(); ++i) {
    const char c = name[i];
    if (c == '<') {
      ++depth;
    } else if (c == '>') {
      --depth;
    } else if (depth == 0 && c == ':' && i + 1 < name.size() && name[i + 1] == ':') {
      start = i + 2;
    }
  }
  return name.substr(start);
}

}  // namespace dsb
