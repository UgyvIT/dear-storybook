#pragma once

// Lookup of the Lucide icons by name, for icon properties given as text (JSON args, the icon
// picker) and for drawing icons as ImGui text. The constants live in dsb/assets/icons_lucide.h.

#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace dsb::assets {

struct IconInfo {
  std::string_view name;  ///< The Lucide name, e.g. "chevron-down".
  char32_t code_point = 0;
};

/// Every Lucide icon name, aliases included, sorted by name. Aliases share a code point.
[[nodiscard]] std::span<const IconInfo> LucideIcons() noexcept;

/// The code point of the Lucide icon called `name`; std::nullopt for unknown names.
[[nodiscard]] std::optional<char32_t> FindLucideIcon(std::string_view name) noexcept;

/// `code_point` as UTF-8 text, as ImGui expects it:
///
///     ImGui::TextUnformatted(IconUtf8(icons::kSearch).c_str());
[[nodiscard]] std::string IconUtf8(char32_t code_point);

}  // namespace dsb::assets
