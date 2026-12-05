#include <array>
#include <cmath>
#include <cstddef>

#include "ThemeBuilders.h"
#include "demo/ui/Tokens.h"

namespace demo::ui::detail {
namespace {

namespace t = tokens;

// The design sizes of one control size, before density and scale.
struct ControlTokens {
  float height;
  float paddingX;
  float gap;
  float rounding;
  float fontSize;
};

constexpr std::array<ControlTokens, kSizeCount> kControls{{
    {t::kControlHeightSmall, t::kControlPaddingSmall, t::kIconGapSmall, t::kRadiusSm,
     t::kFontSizeSmall},
    {t::kControlHeightMedium, t::kControlPaddingMedium, t::kIconGap, t::kRadiusMd,
     t::kFontSizeBody},
    {t::kControlHeightLarge, t::kControlPaddingLarge, t::kIconGap, t::kRadiusLg, t::kFontSizeLarge},
}};

// What a density changes: control heights by whole grid steps, paddings by a factor.
struct DensityRule {
  float heightSteps;
  float paddingFactor;
};

DensityRule RuleFor(Density density) noexcept {
  switch (density) {
    case Density::Compact:
      return {.heightSteps = -1.0F, .paddingFactor = t::kCompactPaddingFactor};
    case Density::Spacious:
      return {.heightSteps = 1.0F, .paddingFactor = t::kSpaciousPaddingFactor};
    case Density::Normal:
      break;
  }
  return {.heightSteps = 0.0F, .paddingFactor = 1.0F};
}

// Pixel sizes stay whole, so edges land on pixel boundaries and stay crisp.
float Px(float logical, float scale) noexcept {
  return std::round(logical * scale);
}

// Selection controls keep their size at every density: the rows they sit in follow the
// density instead, through the small control height.
ToggleMetrics MakeToggle(float scale) noexcept {
  return {
      .box = Px(t::kToggleSize, scale),
      .gap = Px(t::kToggleGap, scale),
      .switches = {{
          {.width = Px(t::kSwitchWidthSmall, scale), .height = Px(t::kSwitchHeightSmall, scale)},
          {.width = Px(t::kSwitchWidthMedium, scale), .height = Px(t::kSwitchHeightMedium, scale)},
          {.width = Px(t::kSwitchWidthLarge, scale), .height = Px(t::kSwitchHeightLarge, scale)},
      }}};
}

}  // namespace

Metrics MakeMetrics(Density density, float scale, ColorScheme scheme) noexcept {
  const DensityRule rule = RuleFor(density);
  const auto padded = [&](float padding) {
    return Px(std::round(padding * rule.paddingFactor), scale);
  };
  const float height_step = rule.heightSteps * t::kDensityHeightStep;
  const float border =
      scheme == ColorScheme::HighContrast ? t::kHighContrastBorderWidth : t::kBorderWidth;

  Metrics metrics{.spacing = padded(t::kSpaceSm),
                  .padding = padded(t::kSpaceMd),
                  .paddingLarge = padded(t::kSpaceLg),
                  .borderWidth = Px(border, scale),
                  .controls = {},
                  .badge = {.height = Px(t::kBadgeHeight + height_step * 0.5F, scale),
                            .paddingX = padded(t::kBadgePadding),
                            .dotSize = Px(t::kStatusDotSize, scale),
                            .gap = Px(t::kStatusDotGap, scale),
                            .fontSize = t::kFontSizeCaption},
                  .type = {.caption = t::kFontSizeCaption,
                           .small = t::kFontSizeSmall,
                           .body = t::kFontSizeBody,
                           .large = t::kFontSizeLarge},
                  .toggle = MakeToggle(scale),
                  .field = {.labelGap = Px(t::kFieldLabelGap, scale),
                            .helperGap = Px(t::kFieldHelperGap, scale),
                            .sliderTrack = Px(t::kSliderTrack, scale),
                            .sliderThumb = Px(t::kSliderThumb, scale)},
                  .feedback = {.icon = Px(t::kIconSize, scale),
                               .emptyIcon = Px(t::kEmptyIconSize, scale),
                               .emptyIconCompact = Px(t::kEmptyIconCompact, scale),
                               .emptyTextWidth = Px(t::kEmptyTextWidth, scale)}};
  for (std::size_t size = 0; size < kSizeCount; ++size) {
    const ControlTokens& base = kControls[size];
    metrics.controls[size] = {.height = Px(base.height + height_step, scale),
                              .paddingX = padded(base.paddingX),
                              .gap = Px(base.gap, scale),
                              .rounding = Px(base.rounding, scale),
                              .fontSize = base.fontSize};
  }
  return metrics;
}

}  // namespace demo::ui::detail
