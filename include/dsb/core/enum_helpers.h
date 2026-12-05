#pragma once

#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/describe/enum_traits.h"

namespace dsb {

/// Every enumerator of E in ascending value order, for stories that show all variants:
///
///     for (Tone t : dsb::EnumValues<Tone>()) { p.tone = t; StatusBadge(dsb::Id(t), p); }
template <class E>
[[nodiscard]] const std::vector<E>& EnumValues() {
  static const std::vector<E> kValues = [] {
    std::vector<E> values;
    for (const describe::EnumEntry& entry : describe::EnumInfoOf<E>().entries) {
      values.push_back(static_cast<E>(entry.value));
    }
    return values;
  }();
  return kValues;
}

/// The enumerator's name ("Warning"), or an empty view for a value without one.
template <class E>
[[nodiscard]] std::string_view EnumName(E value) {
  const describe::EnumEntry* entry =
      describe::EnumInfoOf<E>().FindByValue(static_cast<std::int64_t>(value));
  return entry == nullptr ? std::string_view() : entry->name;
}

/// A stable, hidden ImGui id per enumerator ("##Warning"), so variants drawn in a loop do not
/// collide. Values without a name get "##<integer>". The pointer stays valid for the program's
/// lifetime.
template <class E>
[[nodiscard]] const char* Id(E value) {
  static std::mutex mutex;
  static std::map<std::int64_t, std::string> ids;  // node-based: c_str() pointers stay valid
  const auto key = static_cast<std::int64_t>(value);
  const std::scoped_lock lock(mutex);
  const auto [entry, inserted] = ids.try_emplace(key);
  if (inserted) {
    const std::string_view name = EnumName(value);
    entry->second = "##" + (name.empty() ? std::to_string(key) : std::string(name));
  }
  return entry->second.c_str();
}

}  // namespace dsb
