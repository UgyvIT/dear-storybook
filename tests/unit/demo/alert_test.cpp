#include "demo/ui/Alert.h"

#include <cmath>

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;

class AlertTest : public ::testing::Test {
 protected:
  AlertTest() : harness_([this] { Draw(); }) {}

  void Draw() {
    const AlertResult result = Alert("##alert", props_);
    dismissed_ += result.dismissed ? 1 : 0;
    actions_ += result.actionClicked ? 1 : 0;
  }

  // The close button's centre: at the top right, level with the first line of text.
  [[nodiscard]] ImVec2 CloseCentre() const {
    const Metrics& m = CurrentTheme().metrics;
    const dsb::testing::ItemRect box = harness_.LastItem();
    const float side = m.ForSize(Size::Small).height;
    return {box.max.x - std::round(m.padding * 0.5F) - (side * 0.5F),
            box.min.y + m.padding + (m.type.body * 0.5F)};
  }

  AlertProps props_;
  int dismissed_ = 0;
  int actions_ = 0;
  ComponentHarness harness_;
};

TEST_F(AlertTest, ReportsTheCloseButton) {
  props_.dismissible = true;
  harness_.Input().Frames(2);
  harness_.Input().Click(CloseCentre());
  EXPECT_EQ(dismissed_, 1);
}

// Without a title the first line is the message's, as for the icon: the button was centred on
// the top padding instead, half a line too high, out of reach of the line's lower half.
TEST_F(AlertTest, PutsTheCloseButtonOnTheMessageWithoutATitle) {
  props_.title = {};
  props_.dismissible = true;
  harness_.Input().Frames(2);
  const float side = CurrentTheme().metrics.ForSize(Size::Small).height;
  const ImVec2 centre = CloseCentre();
  harness_.Input().Click(ImVec2(centre.x, centre.y + (side * 0.5F) - 2.0F));  // its lower edge
  EXPECT_EQ(dismissed_, 1);
}

TEST_F(AlertTest, ReportsTheAction) {
  props_.actionLabel = "Update now";
  harness_.Input().Frames(2);
  const Metrics& m = CurrentTheme().metrics;
  const dsb::testing::ItemRect box = harness_.LastItem();
  const float left = m.padding + m.feedback.icon + m.spacing;
  const float bottom = m.padding + (m.ForSize(Size::Small).height * 0.5F);
  harness_.Input().Click(ImVec2(box.min.x + left + 10.0F, box.max.y - bottom));
  EXPECT_EQ(actions_, 1);
}

TEST_F(AlertTest, GrowsAsItsMessageWraps) {
  harness_.Input().Frames(1);
  const float short_height = Height(harness_.LastItem());
  props_.message =
      "On Saturday between 02:00 and 04:00 UTC the service is read-only while we move it to "
      "new servers, so finish or save your work before then.";
  harness_.Input().Frames(1);
  EXPECT_GT(Height(harness_.LastItem()), short_height);
}

}  // namespace
}  // namespace demo::ui
