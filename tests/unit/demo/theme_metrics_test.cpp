#include <cmath>
#include <limits>

#include <gtest/gtest.h>

#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

Metrics MetricsOf(const ThemeOptions& options) {
  return MakeTheme(options).metrics;
}

TEST(ThemeMetrics, UsesTheDesignSizesAtNormalDensity) {
  const Metrics m = MetricsOf({});
  EXPECT_EQ(m.ForSize(Size::Small).height, 26.0F);
  EXPECT_EQ(m.ForSize(Size::Medium).height, 32.0F);
  EXPECT_EQ(m.ForSize(Size::Large).height, 40.0F);
  EXPECT_EQ(m.ForSize(Size::Medium).paddingX, 14.0F);
  EXPECT_EQ(m.ForSize(Size::Medium).rounding, 6.0F);
  EXPECT_EQ(m.badge.height, 22.0F);
  EXPECT_EQ(m.spacing, 8.0F);
  EXPECT_EQ(m.borderWidth, 1.0F);
}

TEST(ThemeMetrics, MovesHeightsByOneGridStepPerDensity) {
  const Metrics compact = MetricsOf({.density = Density::Compact});
  const Metrics spacious = MetricsOf({.density = Density::Spacious});
  EXPECT_EQ(compact.ForSize(Size::Medium).height, 28.0F);
  EXPECT_EQ(spacious.ForSize(Size::Medium).height, 36.0F);
  EXPECT_EQ(compact.badge.height, 20.0F);
  EXPECT_EQ(spacious.badge.height, 24.0F);
}

TEST(ThemeMetrics, ScalesPaddingsByDensityOnWholePixels) {
  const Metrics compact = MetricsOf({.density = Density::Compact});
  const Metrics spacious = MetricsOf({.density = Density::Spacious});
  EXPECT_EQ(compact.ForSize(Size::Medium).paddingX, 11.0F);   // 10.5, rounded
  EXPECT_EQ(spacious.ForSize(Size::Medium).paddingX, 18.0F);  // 17.5, rounded
  EXPECT_EQ(compact.spacing, 6.0F);
  EXPECT_EQ(spacious.spacing, 10.0F);
  EXPECT_EQ(compact.ForSize(Size::Medium).rounding, spacious.ForSize(Size::Medium).rounding);
}

TEST(ThemeMetrics, ScalesEveryLengthButNotFontSizes) {
  const Metrics normal = MetricsOf({});
  const Metrics doubled = MetricsOf({.scale = 2.0F});
  EXPECT_EQ(doubled.ForSize(Size::Medium).height, 2.0F * normal.ForSize(Size::Medium).height);
  EXPECT_EQ(doubled.ForSize(Size::Large).paddingX, 2.0F * normal.ForSize(Size::Large).paddingX);
  EXPECT_EQ(doubled.badge.dotSize, 2.0F * normal.badge.dotSize);
  EXPECT_EQ(doubled.ForSize(Size::Medium).fontSize, normal.ForSize(Size::Medium).fontSize);
}

TEST(ThemeMetrics, RoundsScaledLengthsToWholePixels) {
  const Metrics m = MetricsOf({.density = Density::Compact, .scale = 1.25F});
  for (const ControlMetrics& control : m.controls) {
    for (const float length : {control.height, control.paddingX, control.gap, control.rounding}) {
      EXPECT_EQ(length, std::round(length));
    }
  }
  EXPECT_EQ(m.badge.height, std::round(m.badge.height));
}

TEST(ThemeMetrics, GrowsFromSmallToLarge) {
  const Metrics m = MetricsOf({});
  EXPECT_LT(m.ForSize(Size::Small).height, m.ForSize(Size::Medium).height);
  EXPECT_LT(m.ForSize(Size::Medium).height, m.ForSize(Size::Large).height);
  EXPECT_LT(m.ForSize(Size::Small).fontSize, m.ForSize(Size::Large).fontSize);
}

TEST(ThemeMetrics, ThickensOutlinesInHighContrast) {
  EXPECT_EQ(MetricsOf({.scheme = ColorScheme::HighContrast}).borderWidth, 2.0F);
  EXPECT_EQ(MetricsOf({.scheme = ColorScheme::Light}).borderWidth, 1.0F);
}

TEST(ThemeMetrics, ClampsTheScale) {
  EXPECT_EQ(MakeTheme({.scale = 10.0F}).options.scale, 4.0F);
  EXPECT_EQ(MakeTheme({.scale = 0.0F}).options.scale, 0.25F);
  EXPECT_EQ(MakeTheme({.scale = std::numeric_limits<float>::quiet_NaN()}).options.scale, 1.0F);
}

}  // namespace
}  // namespace demo::ui
