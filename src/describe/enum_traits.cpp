#include "dsb/describe/enum_traits.h"

#include <algorithm>
#include <cstdint>
#include <string_view>
#include <vector>

namespace dsb::describe {

const EnumEntry* EnumInfo::FindByName(std::string_view name) const {
  const auto it = std::ranges::find(entries, name, &EnumEntry::name);
  return it == entries.end() ? nullptr : &*it;
}

const EnumEntry* EnumInfo::FindByValue(std::int64_t value) const {
  const auto it = std::ranges::find(entries, value, &EnumEntry::value);
  return it == entries.end() ? nullptr : &*it;
}

std::vector<std::string_view> EnumInfo::Names() const {
  std::vector<std::string_view> names;
  names.reserve(entries.size());
  for (const EnumEntry& entry : entries) {
    names.push_back(entry.name);
  }
  return names;
}

}  // namespace dsb::describe
