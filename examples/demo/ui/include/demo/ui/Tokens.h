#pragma once

// The design tokens of demo::ui: the scales every size comes from, in logical pixels at normal
// density and 100 % scale. MakeTheme turns them into the metrics of one density and scale, and
// components read those metrics from the theme rather than these constants.

namespace demo::ui::tokens {

// Spacing, on a 4 px grid.
inline constexpr float kSpaceXs = 4.0F;
inline constexpr float kSpaceSm = 8.0F;
inline constexpr float kSpaceMd = 12.0F;
inline constexpr float kSpaceLg = 16.0F;

// Corner radii.
inline constexpr float kRadiusSm = 4.0F;  ///< Small controls.
inline constexpr float kRadiusMd = 6.0F;  ///< Medium controls.
inline constexpr float kRadiusLg = 8.0F;  ///< Large controls, popups.

// Type scale. Dear ImGui scales fonts itself, so these stay unscaled in the theme too.
inline constexpr float kFontSizeCaption = 12.0F;  ///< Badges and hints.
inline constexpr float kFontSizeSmall = 13.0F;
inline constexpr float kFontSizeBody = 14.0F;
inline constexpr float kFontSizeLarge = 16.0F;

// Controls by Size: Small, Medium, Large.
inline constexpr float kControlHeightSmall = 26.0F;
inline constexpr float kControlHeightMedium = 32.0F;
inline constexpr float kControlHeightLarge = 40.0F;
inline constexpr float kControlPaddingSmall = 10.0F;
inline constexpr float kControlPaddingMedium = 14.0F;
inline constexpr float kControlPaddingLarge = 18.0F;
inline constexpr float kIconGapSmall = 6.0F;
inline constexpr float kIconGap = 8.0F;

// Badges.
inline constexpr float kBadgeHeight = 22.0F;
inline constexpr float kBadgePadding = 8.0F;
inline constexpr float kStatusDotSize = 6.0F;
inline constexpr float kStatusDotGap = 6.0F;

// Selection controls: checkboxes, radio buttons and switches.
inline constexpr float kToggleSize = 16.0F;  ///< The side of a checkbox, a radio button's diameter.
inline constexpr float kToggleGap = 8.0F;    ///< Between the control and its label.
inline constexpr float kSwitchWidthSmall = 28.0F;
inline constexpr float kSwitchWidthMedium = 36.0F;
inline constexpr float kSwitchWidthLarge = 44.0F;
inline constexpr float kSwitchHeightSmall = 16.0F;
inline constexpr float kSwitchHeightMedium = 20.0F;
inline constexpr float kSwitchHeightLarge = 24.0F;

// Form fields.
inline constexpr float kFieldLabelGap = 6.0F;   ///< Between a field's label and the field.
inline constexpr float kFieldHelperGap = 4.0F;  ///< Between a field and the helper text under it.
inline constexpr float kSliderTrack = 4.0F;     ///< The height of a slider's track.
inline constexpr float kSliderThumb = 16.0F;    ///< The diameter of a slider's thumb.

// Icons and feedback.
inline constexpr float kIconSize = 16.0F;          ///< Icons inline with body text.
inline constexpr float kEmptyIconSize = 48.0F;     ///< The icon disc of an empty state.
inline constexpr float kEmptyIconCompact = 32.0F;  ///< The same in a compact empty state.
inline constexpr float kEmptyTextWidth = 360.0F;   ///< The widest an empty state's message wraps.

// Density: compact and spacious move control heights by one 4 px step and scale paddings.
inline constexpr float kDensityHeightStep = 4.0F;
inline constexpr float kCompactPaddingFactor = 0.75F;
inline constexpr float kSpaciousPaddingFactor = 1.25F;

// Outlines and states.
inline constexpr float kBorderWidth = 1.0F;
inline constexpr float kHighContrastBorderWidth = 2.0F;  ///< Outlines must stand out there.
inline constexpr float kDisabledAlpha = 0.45F;

}  // namespace demo::ui::tokens
