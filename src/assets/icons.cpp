#include "dsb/assets/icons.h"

#include <algorithm>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "dsb/base/utf8.h"

namespace dsb::assets {

std::optional<char32_t> FindLucideIcon(std::string_view name) noexcept {
  const std::span<const IconInfo> icons = LucideIcons();
  const auto found = std::ranges::lower_bound(icons, name, {}, &IconInfo::name);
  if (found == icons.end() || found->name != name) {
    return std::nullopt;
  }
  return found->code_point;
}

std::string IconUtf8(char32_t code_point) {
  std::string text;
  utf8::AppendEncoded(text, code_point);
  return text;
}

}  // namespace dsb::assets
