#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/EmptyState.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;

class EmptyStateTest : public ::testing::Test {
 protected:
  EmptyStateTest() : harness_([this] { Draw(); }) {}

  void Draw() {
    if (EmptyState("##empty", props_).actionClicked) {
      ++clicks_;
    }
  }

  EmptyStateProps props_;
  int clicks_ = 0;
  ComponentHarness harness_;
};

TEST_F(EmptyStateTest, ReportsTheAction) {
  props_.actionLabel = "Create project";
  harness_.Input().Frames(2);
  const Metrics& m = CurrentTheme().metrics;
  const dsb::testing::ItemRect area = harness_.LastItem();
  const float bottom = (2.0F * m.padding) + (m.ForSize(Size::Medium).height * 0.5F);
  harness_.Input().Click(ImVec2(area.Centre().x, area.max.y - bottom));
  EXPECT_EQ(clicks_, 1);
}

TEST_F(EmptyStateTest, IsSmallerWhenCompact) {
  harness_.Input().Frames(1);
  const float normal = Height(harness_.LastItem());
  props_.compact = true;
  harness_.Input().Frames(1);
  EXPECT_LT(Height(harness_.LastItem()), normal);
}

}  // namespace
}  // namespace demo::ui
