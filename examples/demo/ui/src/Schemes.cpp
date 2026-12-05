// The raw colours of the three schemes. The neutrals of the dark and light schemes are the
// DearStorybook workbench's greys, without a tint, so stories sit naturally in its canvas. The
// default accent, mono, is monochrome as well; the hued accents and the tones come in a lighter
// variant for dark backgrounds and a deeper one for light backgrounds. Every pairing meets the
// contrast the Palette documents (see the demo theme tests).

#include "Schemes.h"

namespace demo::ui::detail {
namespace {

// Mono: a light grey fill with near-black text, and a grey focus ring that stays apart from it.
//                     fill      hovered   active    onFill    text      focusRing
constexpr AccentSwatch kDarkMono{0xEDEDED, 0xFFFFFF, 0xD4D4D4, 0x111111, 0xEDEDED, 0xBDBDBD};
constexpr AccentSwatch kDarkBlue{0x4259DB, 0x4C63E6, 0x384DC4, 0xFFFFFF, 0x8DA2FF, 0x8DA2FF};
constexpr AccentSwatch kDarkTeal{0x0F766E, 0x11847B, 0x0C6760, 0xFFFFFF, 0x4FD1C1, 0x4FD1C1};
constexpr AccentSwatch kDarkViolet{0x7048E8, 0x7B57EA, 0x6239DB, 0xFFFFFF, 0xB49CFA, 0xB49CFA};

//                       indicator text      solid     hovered   active    onSolid
constexpr ToneSwatch kDarkNeutral{0x8F8F8F, 0xC4C4C4, 0x4A4A4A, 0x555555, 0x404040, 0xFFFFFF};
constexpr ToneSwatch kDarkInfo{0x4DB5E8, 0x7CC8F0, 0x1D6FA3, 0x237AB0, 0x1A6494, 0xFFFFFF};
constexpr ToneSwatch kDarkSuccess{0x3FB984, 0x6ED3A3, 0x167A52, 0x1A875B, 0x136C48, 0xFFFFFF};
constexpr ToneSwatch kDarkWarning{0xE5A63B, 0xF0BE68, 0xE5A63B, 0xEBB255, 0xD99A2E, 0x171717};
constexpr ToneSwatch kDarkDanger{0xEF5F6B, 0xF48A93, 0xC93545, 0xD13E4E, 0xB82E3D, 0xFFFFFF};

constexpr SchemeSwatches kDark{
    .neutrals = {.surface = 0x171717,
                 .raised = 0x1F1F1F,
                 .sunken = 0x111111,
                 .control = 0x262626,
                 .controlHovered = 0x2E2E2E,
                 .controlActive = 0x383838,
                 .border = 0x262626,
                 .borderStrong = 0x3A3A3A,
                 .track = 0x383838,
                 .text = 0xEDEDED,
                 .textSecondary = 0xA8A8A8,
                 .textMuted = 0x7A7A7A},
    .subtleHovered = 0.07F,
    .subtleActive = 0.12F,
    .softOpacity = 0.16F,
    .borderOpacity = 0.45F,
    .shadowOpacity = 0.45F,
    .accents = {kDarkMono, kDarkBlue, kDarkTeal, kDarkViolet},
    .tones = {kDarkNeutral, kDarkInfo, kDarkSuccess, kDarkWarning, kDarkDanger},
};

constexpr AccentSwatch kLightMono{0x1C1C1C, 0x000000, 0x383838, 0xFFFFFF, 0x1C1C1C, 0x525252};
constexpr AccentSwatch kLightBlue{0x3D5AFE, 0x2F4DF0, 0x2541D6, 0xFFFFFF, 0x3049E0, 0x3D5AFE};
constexpr AccentSwatch kLightTeal{0x0F766E, 0x0D6962, 0x0B5A54, 0xFFFFFF, 0x0F766E, 0x0F766E};
constexpr AccentSwatch kLightViolet{0x7C3AED, 0x6D2EE0, 0x5F24CC, 0xFFFFFF, 0x7C3AED, 0x7C3AED};

constexpr ToneSwatch kLightNeutral{0x737373, 0x525252, 0x525252, 0x404040, 0x333333, 0xFFFFFF};
constexpr ToneSwatch kLightInfo{0x1C8CC4, 0x0B6A99, 0x0B6A99, 0x095C85, 0x084F73, 0xFFFFFF};
constexpr ToneSwatch kLightSuccess{0x1F9D68, 0x11734B, 0x11734B, 0x0E6441, 0x0B5537, 0xFFFFFF};
constexpr ToneSwatch kLightWarning{0xB87A12, 0x8A5300, 0xF0B23E, 0xE9A52A, 0xDB991F, 0x171717};
constexpr ToneSwatch kLightDanger{0xD43D4B, 0xB4232F, 0xC62F3D, 0xB52A37, 0xA22532, 0xFFFFFF};

constexpr SchemeSwatches kLight{
    .neutrals = {.surface = 0xFFFFFF,
                 .raised = 0xFFFFFF,
                 .sunken = 0xF5F5F5,
                 .control = 0xFFFFFF,
                 .controlHovered = 0xF5F5F5,
                 .controlActive = 0xEBEBEB,
                 .border = 0xE5E5E5,
                 .borderStrong = 0xCCCCCC,
                 .track = 0xE5E5E5,
                 .text = 0x171717,
                 .textSecondary = 0x525252,
                 .textMuted = 0x737373},
    .subtleHovered = 0.05F,
    .subtleActive = 0.09F,
    .softOpacity = 0.10F,
    .borderOpacity = 0.45F,
    .shadowOpacity = 0.14F,
    .accents = {kLightMono, kLightBlue, kLightTeal, kLightViolet},
    .tones = {kLightNeutral, kLightInfo, kLightSuccess, kLightWarning, kLightDanger},
};

// High contrast: bright fills with black text and tone outlines at full strength. Mono is white
// with a white focus ring; the hued accents keep a yellow one.
constexpr AccentSwatch kContrastMono{0xFFFFFF, 0xE0E0E0, 0xC8C8C8, 0x000000, 0xFFFFFF, 0xFFFFFF};
constexpr AccentSwatch kContrastBlue{0x8AB4FF, 0xA8C7FF, 0x6E9CF5, 0x000000, 0x8AB4FF, 0xFFD60A};
constexpr AccentSwatch kContrastTeal{0x5EEAD4, 0x8BF1E0, 0x3FD6BF, 0x000000, 0x5EEAD4, 0xFFD60A};
constexpr AccentSwatch kContrastViolet{0xC4B5FD, 0xD6CCFE, 0xAF9CFA, 0x000000, 0xC4B5FD, 0xFFD60A};

constexpr ToneSwatch kContrastNeutral{0xBFBFBF, 0xFFFFFF, 0xFFFFFF, 0xE0E0E0, 0xC8C8C8, 0x000000};
constexpr ToneSwatch kContrastInfo{0x5CC8FF, 0x8AD8FF, 0x5CC8FF, 0x85D6FF, 0x3DB8F5, 0x000000};
constexpr ToneSwatch kContrastSuccess{0x4BE09A, 0x7DEBB8, 0x4BE09A, 0x75E8B2, 0x33CC85, 0x000000};
constexpr ToneSwatch kContrastWarning{0xFFC247, 0xFFD27A, 0xFFC247, 0xFFD27A, 0xF5B027, 0x000000};
constexpr ToneSwatch kContrastDanger{0xFF6B78, 0xFF9BA4, 0xFF6B78, 0xFF8F99, 0xF5525F, 0x000000};

constexpr SchemeSwatches kHighContrast{
    .neutrals = {.surface = 0x000000,
                 .raised = 0x0D0D0D,
                 .sunken = 0x000000,
                 .control = 0x000000,
                 .controlHovered = 0x1F1F1F,
                 .controlActive = 0x333333,
                 .border = 0x8A8A8A,
                 .borderStrong = 0xFFFFFF,
                 .track = 0x595959,
                 .text = 0xFFFFFF,
                 .textSecondary = 0xE6E6E6,
                 .textMuted = 0xBDBDBD},
    .subtleHovered = 0.12F,
    .subtleActive = 0.20F,
    .softOpacity = 0.22F,
    .borderOpacity = 1.0F,
    .shadowOpacity = 0.6F,
    .accents = {kContrastMono, kContrastBlue, kContrastTeal, kContrastViolet},
    .tones = {kContrastNeutral, kContrastInfo, kContrastSuccess, kContrastWarning, kContrastDanger},
};

}  // namespace

const SchemeSwatches& SwatchesFor(ColorScheme scheme) noexcept {
  switch (scheme) {
    case ColorScheme::Light:
      return kLight;
    case ColorScheme::HighContrast:
      return kHighContrast;
    case ColorScheme::Dark:
      break;
  }
  return kDark;
}

}  // namespace demo::ui::detail
