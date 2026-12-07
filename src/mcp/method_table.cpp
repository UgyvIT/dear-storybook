#include "method_table.h"

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace dsb::mcp {

void MethodTable::Add(std::string name, Method method) {
  methods_.insert_or_assign(std::move(name), std::move(method));
}

const Method* MethodTable::Find(std::string_view name) const {
  const auto it = methods_.find(name);
  if (it == methods_.end() || !it->second.IsAvailable()) {
    return nullptr;
  }
  return &it->second;
}

std::vector<std::string_view> MethodTable::AvailableNames() const {
  std::vector<std::string_view> names;
  for (const auto& [name, method] : methods_) {
    if (method.IsAvailable()) {
      names.emplace_back(name);
    }
  }
  return names;
}

}  // namespace dsb::mcp
