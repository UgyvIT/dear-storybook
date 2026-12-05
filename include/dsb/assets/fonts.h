#pragma once

// The fonts compiled into DearStorybook; assets/fonts/README.md records their origin, version
// and licence. They are part of the snapshot contract: every machine renders with the same
// bytes, and fonts are never taken from the system.

#include <array>
#include <span>
#include <string_view>

namespace dsb::assets {

enum class Font {
  kInterRegular,          ///< Body text of the workbench and the default story theme.
  kInterSemiBold,         ///< Titles, categories and table headers.
  kJetBrainsMonoRegular,  ///< Code, identifiers and numeric values.
  kLucideIcons,           ///< Icons in the private use area; see dsb/assets/icons_lucide.h.
};

inline constexpr std::array kAllFonts{Font::kInterRegular, Font::kInterSemiBold,
                                      Font::kJetBrainsMonoRegular, Font::kLucideIcons};

/// The TrueType bytes of `font`, in static storage for the whole program, so an ImGui font
/// atlas may use them in place (ImFontConfig::FontDataOwnedByAtlas = false).
[[nodiscard]] std::span<const unsigned char> FontBytes(Font font) noexcept;

/// The font's file name under assets/fonts/, e.g. "Inter-Regular.ttf".
[[nodiscard]] std::string_view FontFileName(Font font) noexcept;

}  // namespace dsb::assets
