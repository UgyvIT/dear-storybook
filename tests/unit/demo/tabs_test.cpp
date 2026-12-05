#include "demo/ui/Tabs.h"

#include <array>
#include <cmath>

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;
using testing::Width;

constexpr std::array<TabItem, 3> kThree{
    {{.label = "Overview"}, {.label = "Reports", .disabled = true}, {.label = "Settings"}}};

class TabsTest : public ::testing::Test {
 protected:
  TabsTest() : harness_([this] { Draw(); }) { props_.tabs = kThree; }

  void Draw() {
    const TabsResult result = Tabs("##tabs", props_);
    if (result.changed) {
      props_.active = result.active;
      ++changes_;
    }
    hovered_ = result.hovered;
  }

  // A point in tab `index`, when the tabs share the width equally.
  [[nodiscard]] ImVec2 FilledTabCentre(int index) const {
    const dsb::testing::ItemRect row = harness_.LastItem();
    const float width = std::floor(Width(row) / 3.0F);
    return {row.min.x + (width * (static_cast<float>(index) + 0.5F)), row.Centre().y};
  }

  TabsProps props_;
  int changes_ = 0;
  int hovered_ = -1;
  ComponentHarness harness_;
};

TEST_F(TabsTest, IsAsTallAsAMediumControl) {
  harness_.Input().Frames(1);
  EXPECT_EQ(Height(harness_.LastItem()), CurrentTheme().metrics.ForSize(Size::Medium).height);
}

TEST_F(TabsTest, SelectsAClickedTab) {
  props_.fill = true;
  harness_.Input().Frames(2);
  harness_.Input().Click(FilledTabCentre(2));
  EXPECT_EQ(changes_, 1);
  EXPECT_EQ(props_.active, 2);
}

TEST_F(TabsTest, IgnoresADisabledTab) {
  props_.fill = true;
  harness_.Input().Frames(2);
  harness_.Input().Click(FilledTabCentre(1));
  EXPECT_EQ(changes_, 0);
  EXPECT_EQ(props_.active, 0);
}

TEST_F(TabsTest, ReportsNoChangeForTheSelectedTab) {
  props_.fill = true;
  harness_.Input().Frames(2);
  harness_.Input().Click(FilledTabCentre(0));
  EXPECT_EQ(changes_, 0);
  EXPECT_EQ(hovered_, 0);
}

}  // namespace
}  // namespace demo::ui
