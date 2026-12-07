// Number fields dragged with the mouse: ImGui rounds a dragged value to what its box shows,
// which the controls keep it from where that is not the field's grid.

#include <gtest/gtest.h>
#include <imgui.h>

#include "controls_harness.h"

namespace dsb::controls {
namespace {

using testing::ControlsHarness;

struct DistanceProps {
  double distance = 1234567.0;
};

template <class V>
void Describe(DistanceProps& p, V& v) {
  v.field("distance", p.distance);
}

// Without a step the box shows "%g", whose 6 significant digits ImGui would round a dragged
// value to: 1234571 would become 1234570.
TEST(NumberControls, DragsWithoutRoundingToWhatTheBoxShows) {
  ControlsHarness<DistanceProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab();
  panel.Input().Press(ImGuiKey_Escape);  // Tab opened it as text; keep only the focus
  const ImVec2 distance = panel.Input().FocusedRect().Centre();
  panel.Input().Drag(distance, ImVec2(distance.x + 40.0F, distance.y));  // 0.1 per pixel
  EXPECT_NEAR(panel.Value().distance, 1234571.0, 1e-3);
}

struct FineStepProps {
  double ratio = 1.0;
};

template <class V>
void Describe(FineStepProps& p, V& v) {
  v.field("ratio", p.ratio).step(2.5e-7);
}

// A step finer than six decimals is shown with "%g" too, whose 6 significant digits make 1 of
// 1.000004: the value stuck there, and then jumped by many steps at once.
TEST(NumberControls, DragsByAStepFinerThanWhatTheBoxShows) {
  ControlsHarness<FineStepProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab();
  panel.Input().Press(ImGuiKey_Escape);  // Tab opened it as text; keep only the focus
  const ImVec2 ratio = panel.Input().FocusedRect().Centre();
  panel.Input().Drag(ratio, ImVec2(ratio.x + 16.0F, ratio.y));  // a step per pixel
  EXPECT_NEAR(panel.Value().ratio, 1.000004, 1e-12);
}

struct HalfwayProps {
  int level = 4;
};

template <class V>
void Describe(HalfwayProps& p, V& v) {
  v.field("level", p.level).range(-0.5, 9.5);
}

// An int holds no 9.5: the ends of the range round inwards, to the integers inside it. Rounded
// to the nearest, they were -1 and 10, past the range.
TEST(NumberControls, KeepsAnIntegerInsideARangeWithFractionalEnds) {
  ControlsHarness<HalfwayProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab();
  panel.Input().Press(ImGuiKey_Escape);  // Tab opened it as text; keep only the focus
  const dsb::testing::ItemRect slider = panel.Input().FocusedRect();
  const ImVec2 centre = slider.Centre();
  panel.Input().Drag(centre, ImVec2(slider.max.x + 200.0F, centre.y));
  EXPECT_EQ(panel.Value().level, 9);
  panel.Input().Drag(centre, ImVec2(slider.min.x - 200.0F, centre.y));
  EXPECT_EQ(panel.Value().level, 0);
}

}  // namespace
}  // namespace dsb::controls
