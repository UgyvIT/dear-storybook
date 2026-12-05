#include <cmath>

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/ProgressBar.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;
using testing::Width;

class ProgressBarTest : public ::testing::Test {
 protected:
  explicit ProgressBarTest(const ThemeOptions& options = {})
      : harness_([this] { ProgressBar("##progress", props_); }, options) {}

  ProgressBarProps props_;
  ComponentHarness harness_;
};

TEST_F(ProgressBarTest, IsOnlyTheTrackWithoutLabelAndPercent) {
  props_.label = {};
  props_.showPercent = false;
  harness_.Input().Frames(1);
  EXPECT_EQ(Height(harness_.LastItem()), 6.0F);
  EXPECT_GT(Width(harness_.LastItem()), 300.0F);
}

TEST_F(ProgressBarTest, AddsALabelLine) {
  harness_.Input().Frames(1);
  EXPECT_GT(Height(harness_.LastItem()), 6.0F + CurrentTheme().metrics.field.labelGap);
}

TEST_F(ProgressBarTest, ShowsNoPercentWhileIndeterminate) {
  props_.label = {};
  props_.indeterminate = true;
  harness_.Input().Frames(1);
  EXPECT_EQ(Height(harness_.LastItem()), 6.0F);
}

class ScaledProgressBarTest : public ProgressBarTest {
 protected:
  ScaledProgressBarTest() : ProgressBarTest({.scale = 1.5F}) {}
};

TEST_F(ScaledProgressBarTest, ScalesItsHeightWithTheTheme) {
  props_.label = {};
  props_.showPercent = false;
  harness_.Input().Frames(1);
  EXPECT_EQ(Height(harness_.LastItem()), 9.0F);
}

}  // namespace
}  // namespace demo::ui
