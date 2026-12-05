#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/StatusBadge.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;
using testing::Width;

constexpr const char* kLongText = "Waiting for the truck from the northern warehouse";

// Draws one badge with `props` and keeps its last result.
class StatusBadgeTest : public ::testing::Test {
 protected:
  explicit StatusBadgeTest(const ThemeOptions& options = {})
      : harness_([this] { Draw(); }, options) {}

  void Draw() {
    result_ = StatusBadge("##badge", props_);
    if (result_.clicked) {
      ++clicks_;
    }
  }

  float WidthWith(StatusBadgeProps props) {
    props_ = props;
    harness_.Input().Frames(1);
    return Width(harness_.LastItem());
  }

  StatusBadgeProps props_;
  StatusBadgeResult result_;
  int clicks_ = 0;
  ComponentHarness harness_;
};

TEST_F(StatusBadgeTest, TakesTheBadgeHeight) {
  harness_.Input().Frames(1);
  EXPECT_EQ(Height(harness_.LastItem()), CurrentTheme().metrics.badge.height);
}

TEST_F(StatusBadgeTest, GrowsWithItsText) {
  EXPECT_GT(WidthWith({.text = "Out for delivery"}), WidthWith({.text = "Sent"}));
}

TEST_F(StatusBadgeTest, KeepsShortTextWhole) {
  const float natural = WidthWith({.text = "Sent"});
  EXPECT_EQ(WidthWith({.text = "Sent", .maxWidth = 300.0F}), natural);
  EXPECT_FALSE(result_.truncated);
}

TEST_F(StatusBadgeTest, TruncatesTextBeyondMaxWidth) {
  const float width = WidthWith({.text = kLongText, .maxWidth = 160.0F});
  EXPECT_LE(width, 160.0F);
  EXPECT_GT(width, 120.0F);
  EXPECT_TRUE(result_.truncated);
}

TEST_F(StatusBadgeTest, DoesNotChangeSizeWhenHovered) {
  const float idle = WidthWith({.text = "Sent", .filled = false});
  harness_.Input().MoveMouse(harness_.LastItem().Centre());
  harness_.Input().Frames(1);
  EXPECT_TRUE(result_.hovered);
  EXPECT_EQ(Width(harness_.LastItem()), idle);
}

TEST_F(StatusBadgeTest, ReportsAClick) {
  harness_.Input().Frames(2);
  harness_.Input().Click(harness_.LastItem().Centre());
  EXPECT_EQ(clicks_, 1);
}

class ScaledStatusBadgeTest : public StatusBadgeTest {
 protected:
  ScaledStatusBadgeTest() : StatusBadgeTest({.scale = 2.0F}) {}
};

TEST_F(ScaledStatusBadgeTest, ScalesMaxWidthWithTheTheme) {
  const float width = WidthWith({.text = kLongText, .maxWidth = 160.0F});
  EXPECT_LE(width, 320.0F);
  EXPECT_GT(width, 160.0F);
  EXPECT_TRUE(result_.truncated);
}

}  // namespace
}  // namespace demo::ui
