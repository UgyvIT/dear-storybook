#include <cmath>
#include <cstddef>

#include "Schemes.h"
#include "ThemeBuilders.h"

namespace demo::ui::detail {
namespace {

AccentColors MakeAccent(const AccentSwatch& swatch) noexcept {
  return {.fill = Opaque(swatch.fill),
          .fillHovered = Opaque(swatch.fillHovered),
          .fillActive = Opaque(swatch.fillActive),
          .onFill = Opaque(swatch.onFill),
          .text = Opaque(swatch.text),
          .focusRing = Opaque(swatch.focusRing)};
}

ToneColors MakeTone(const ToneSwatch& swatch, const SchemeSwatches& scheme,
                    ImU32 surface) noexcept {
  const ImU32 indicator = Opaque(swatch.indicator);
  return {.indicator = indicator,
          .text = Opaque(swatch.text),
          .soft = Mix(indicator, surface, scheme.softOpacity),
          .border = Mix(indicator, surface, scheme.borderOpacity),
          .solid = Opaque(swatch.solid),
          .solidHovered = Opaque(swatch.solidHovered),
          .solidActive = Opaque(swatch.solidActive),
          .onSolid = Opaque(swatch.onSolid)};
}

// Black at `opacity`: shadows darken whatever is under them without tinting it.
ImU32 Shadow(float opacity) noexcept {
  const auto alpha = static_cast<ImU32>(std::lround(opacity * 255.0F));
  return alpha << IM_COL32_A_SHIFT;
}

}  // namespace

Palette MakePalette(ColorScheme scheme, Accent accent) noexcept {
  const SchemeSwatches& swatches = SwatchesFor(scheme);
  const Neutrals& n = swatches.neutrals;
  Palette palette{.surface = Opaque(n.surface),
                  .raised = Opaque(n.raised),
                  .sunken = Opaque(n.sunken),
                  .control = Opaque(n.control),
                  .controlHovered = Opaque(n.controlHovered),
                  .controlActive = Opaque(n.controlActive),
                  .subtleHovered = Mix(Opaque(n.text), Opaque(n.surface), swatches.subtleHovered),
                  .subtleActive = Mix(Opaque(n.text), Opaque(n.surface), swatches.subtleActive),
                  .border = Opaque(n.border),
                  .borderStrong = Opaque(n.borderStrong),
                  .track = Opaque(n.track),
                  .text = Opaque(n.text),
                  .textSecondary = Opaque(n.textSecondary),
                  .textMuted = Opaque(n.textMuted),
                  .shadow = Shadow(swatches.shadowOpacity),
                  .accent = MakeAccent(swatches.accents[static_cast<std::size_t>(accent)]),
                  .tones = {}};
  for (std::size_t tone = 0; tone < kToneCount; ++tone) {
    palette.tones[tone] = MakeTone(swatches.tones[tone], swatches, palette.surface);
  }
  return palette;
}

}  // namespace demo::ui::detail
