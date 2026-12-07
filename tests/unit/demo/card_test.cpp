#include "demo/ui/Card.h"

#include <cmath>

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/Button.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;
using testing::Width;

class CardTest : public ::testing::Test {
 protected:
  CardTest() : harness_([this] { Draw(); }) {}

  void Draw() {
    const CardResult result = Card("##card", props_);
    primary_ += result.primaryClicked ? 1 : 0;
    secondary_ += result.secondaryClicked ? 1 : 0;
  }

  // The centre of the footer's buttons' row, `from_right` pixels in from the card's right edge.
  [[nodiscard]] ImVec2 FooterPoint(float from_right) const {
    const Metrics& m = CurrentTheme().metrics;
    const dsb::testing::ItemRect card = harness_.LastItem();
    const float band = std::round(m.paddingLarge * 0.75F);
    return {card.max.x - m.paddingLarge - from_right,
            card.max.y - band - (m.ForSize(Size::Small).height * 0.5F)};
  }

  CardProps props_;
  int primary_ = 0;
  int secondary_ = 0;
  ComponentHarness harness_;
};

TEST_F(CardTest, TakesItsWidth) {
  harness_.Input().Frames(1);
  EXPECT_EQ(Width(harness_.LastItem()), 320.0F);
}

TEST_F(CardTest, GrowsWhenNarrower) {
  harness_.Input().Frames(1);
  const float wide = Height(harness_.LastItem());
  props_.width = 160.0F;
  harness_.Input().Frames(1);
  EXPECT_GT(Height(harness_.LastItem()), wide);
}

// A blank line between paragraphs is a line of its own: the body used to close up around it.
TEST_F(CardTest, KeepsABlankLineBetweenParagraphs) {
  props_.body = "First.\nThen.\nSecond.";
  harness_.Input().Frames(1);
  const float three_lines = Height(harness_.LastItem());
  props_.body = "First.\n\nSecond.";
  harness_.Input().Frames(1);
  EXPECT_EQ(Height(harness_.LastItem()), three_lines);
}

TEST_F(CardTest, ReportsThePrimaryButtonAtTheEnd) {
  props_.footer = CardFooter{};
  harness_.Input().Frames(2);
  harness_.Input().Click(FooterPoint(4.0F));
  EXPECT_EQ(primary_, 1);
  EXPECT_EQ(secondary_, 0);
}

TEST_F(CardTest, ReportsTheSecondaryButtonBeforeIt) {
  props_.footer = CardFooter{.primaryLabel = "Open report", .secondaryLabel = "Share"};
  harness_.Input().Frames(2);
  const float primary = ButtonWidth({.label = "Open report", .size = Size::Small});
  harness_.Input().Click(FooterPoint(primary + CurrentTheme().metrics.spacing + 4.0F));
  EXPECT_EQ(secondary_, 1);
  EXPECT_EQ(primary_, 0);
}

}  // namespace
}  // namespace demo::ui
