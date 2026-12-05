#pragma once

#include <array>
#include <cstddef>

#include "Color.h"
#include "demo/ui/Theme.h"
#include "demo/ui/Tone.h"

namespace demo::ui::detail {

/// The number of accents, for tables indexed by Accent.
inline constexpr std::size_t kAccentCount = 4;

/// The neutral colours of a scheme.
struct Neutrals {
  Rgb surface;
  Rgb raised;
  Rgb sunken;
  Rgb control;
  Rgb controlHovered;
  Rgb controlActive;
  Rgb border;
  Rgb borderStrong;
  Rgb track;
  Rgb text;
  Rgb textSecondary;
  Rgb textMuted;
};

/// One accent in one scheme.
struct AccentSwatch {
  Rgb fill;
  Rgb fillHovered;
  Rgb fillActive;
  Rgb onFill;
  Rgb text;
  Rgb focusRing;
};

/// One tone in one scheme. Its soft background and border are mixed from the indicator.
struct ToneSwatch {
  Rgb indicator;
  Rgb text;
  Rgb solid;
  Rgb solidHovered;
  Rgb solidActive;
  Rgb onSolid;
};

/// The raw colours of a ColorScheme, from which MakePalette derives a Palette.
struct SchemeSwatches {
  Neutrals neutrals;
  float subtleHovered;  ///< Opacity of the text colour over the surface: ghost hover.
  float subtleActive;
  float softOpacity;    ///< Opacity of a tone's indicator over the surface: ToneColors::soft.
  float borderOpacity;  ///< The same for ToneColors::border.
  float shadowOpacity;  ///< Of the black in Palette::shadow.
  std::array<AccentSwatch, kAccentCount> accents;  ///< By Accent.
  std::array<ToneSwatch, kToneCount> tones;        ///< By Tone.
};

/// The swatches of `scheme`.
[[nodiscard]] const SchemeSwatches& SwatchesFor(ColorScheme scheme) noexcept;

}  // namespace demo::ui::detail
