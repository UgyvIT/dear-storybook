#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

#include <magic_enum/magic_enum.hpp>

#include "dsb/base/type_name.h"

namespace dsb::describe {

/// One enumerator: its C++ name and integer value.
struct EnumEntry {
  std::string_view name{};
  std::int64_t value = 0;
  bool operator==(const EnumEntry&) const = default;
};

/// The enumerators of an enum type. Enum values are exchanged by name everywhere (JSON args,
/// deep links, MCP, schemas), so a renamed enumerator is a visible, reviewable change.
struct EnumInfo {
  std::string_view type_name{};       ///< Unqualified name used in code snippets: "Tone".
  std::string_view qualified_name{};  ///< "demo::ui::Tone".
  std::vector<EnumEntry> entries{};   ///< In ascending value order.

  [[nodiscard]] const EnumEntry* FindByName(std::string_view name) const;
  [[nodiscard]] const EnumEntry* FindByValue(std::int64_t value) const;
  [[nodiscard]] std::vector<std::string_view> Names() const;
};

/// Customization point. The default uses magic_enum, which sees enumerators whose values lie
/// in [-128, 127] unless magic_enum::customize::enum_range<E> widens the range. Specialize
/// EnumTraits<E>::Make() for enums that need anything else.
template <class E>
struct EnumTraits {
  static EnumInfo Make() {
    EnumInfo info;
    info.type_name = magic_enum::enum_type_name<E>();
    info.qualified_name = TypeName<E>();
    for (const auto& [value, name] : magic_enum::enum_entries<E>()) {
      info.entries.push_back({name, static_cast<std::int64_t>(magic_enum::enum_integer(value))});
    }
    return info;
  }
};

/// The EnumInfo of E, built once and shared.
template <class E>
[[nodiscard]] const EnumInfo& EnumInfoOf() {
  static const EnumInfo kInfo = EnumTraits<E>::Make();
  return kInfo;
}

}  // namespace dsb::describe
