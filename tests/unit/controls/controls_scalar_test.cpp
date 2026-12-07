#include <cmath>
#include <cstdint>
#include <limits>

#include <gtest/gtest.h>
#include <imgui.h>

#include "controls_harness.h"
#include "support/sample_components.h"

namespace dsb::controls {
namespace {

using testing::ControlsHarness;

// BadgeProps in Tab order: text, tone (combo), filled, maxWidth (slider), count (slider),
// limit (drag), ratio (slider, step 0.05), note, tooltip (text, then its options button).
constexpr int kTone = 2;
constexpr int kFilled = 3;
constexpr int kMaxWidth = 4;
constexpr int kCount = 5;
constexpr int kLimit = 6;
constexpr int kRatio = 7;

class ScalarControlsTest : public ::testing::Test {
 protected:
  void SetUp() override { panel_.Input().Frames(2); }

  // Tabs to a slider or drag box (which opens it as text), replaces the text and confirms.
  void TypeInto(int tab_stops, const char* text) {
    panel_.Input().Tab(tab_stops);
    panel_.Input().Press(dsb::testing::WithCtrl(ImGuiKey_A));
    panel_.Input().Type(text);
    panel_.Input().Press(ImGuiKey_Enter);
  }

  ControlsHarness<sample::BadgeProps> panel_;
};

TEST_F(ScalarControlsTest, TogglesABoolWithTheCheckbox) {
  panel_.Input().Tab(kFilled);
  panel_.Input().Press(ImGuiKey_Space);
  EXPECT_FALSE(panel_.Value().filled);
  EXPECT_EQ(panel_.ChangedFrames(), 1);
}

TEST_F(ScalarControlsTest, DragsASliderOnlyWithinItsRange) {
  panel_.Input().Tab(kMaxWidth);
  panel_.Input().Press(ImGuiKey_Escape);  // Tab opened it as text; keep only the focus
  const dsb::testing::ItemRect slider = panel_.Input().FocusedRect();
  const ImVec2 centre = slider.Centre();
  panel_.Input().Drag(centre, ImVec2(slider.max.x + 200.0F, centre.y));
  EXPECT_FLOAT_EQ(panel_.Value().maxWidth, 400.0F);
  panel_.Input().Drag(centre, ImVec2(slider.min.x - 200.0F, centre.y));
  EXPECT_FLOAT_EQ(panel_.Value().maxWidth, 0.0F);
}

TEST_F(ScalarControlsTest, ClampsTypedNumbersToTheRange) {
  TypeInto(kCount, "150");
  EXPECT_EQ(panel_.Value().count, 99);
}

TEST_F(ScalarControlsTest, SnapsTypedNumbersToTheStep) {
  TypeInto(kRatio, "0.33");
  EXPECT_DOUBLE_EQ(panel_.Value().ratio, 0.35);
}

TEST_F(ScalarControlsTest, EditsANumberWithoutARangeInItsDragBox) {
  TypeInto(kLimit, "42");
  EXPECT_EQ(panel_.Value().limit, 42U);
}

// As a range clamps them: the type holds no more.
TEST_F(ScalarControlsTest, ClampsTypedNumbersToWhatTheTypeHolds) {
  TypeInto(kLimit, "99999999999");  // more than an unsigned int holds
  EXPECT_EQ(panel_.Value().limit, std::numeric_limits<unsigned int>::max());
  EXPECT_EQ(panel_.ChangedFrames(), 1);
}

// Args travel as JSON, which holds no NaN: typed, it is refused as text that is not a number
// is, though a range clamps it no more than it does the field's value.
TEST_F(ScalarControlsTest, RefusesATypedNaN) {
  TypeInto(kMaxWidth, "nan");
  EXPECT_FLOAT_EQ(panel_.Value().maxWidth, 0.0F);
  EXPECT_EQ(panel_.ChangedFrames(), 0);
}

TEST_F(ScalarControlsTest, PicksAnEnumeratorFromTheCombo) {
  panel_.Input().Tab(kTone);
  panel_.Input().Press(ImGuiKey_Space);  // opens it on the current value, Info
  panel_.Input().Frames(2);
  panel_.Input().Press(ImGuiKey_DownArrow);
  panel_.Input().Press(ImGuiKey_DownArrow);
  panel_.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(panel_.Value().tone, sample::Tone::Warning);
}

// Three enumerators fit a segmented control.
enum class Align { kStart, kCentre, kEnd };

struct AlignProps {
  Align align = Align::kStart;
  int columns = 4;
};

template <class V>
void Describe(AlignProps& p, V& v) {
  v.field("align", p.align);
  v.field("columns", p.columns).range(2, 12).step(2);
}

class SegmentedControlTest : public ::testing::Test {
 protected:
  void SetUp() override { panel_.Input().Frames(2); }

  ControlsHarness<AlignProps> panel_;
};

TEST_F(SegmentedControlTest, PicksAnEnumeratorFromItsSegments) {
  panel_.Input().Tab(2);  // kStart, kCentre
  panel_.Input().Press(ImGuiKey_Space);
  EXPECT_EQ(panel_.Value().align, Align::kCentre);
}

TEST_F(SegmentedControlTest, StepsIntegersFromTheMinimum) {
  panel_.Input().Tab(4);  // three segments, then the slider
  panel_.Input().Press(dsb::testing::WithCtrl(ImGuiKey_A));
  panel_.Input().Type("7");
  panel_.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(panel_.Value().columns, 8);
}

// A narrow integer without a range of its own.
struct NarrowProps {
  std::int8_t level = 100;
};

template <class V>
void Describe(NarrowProps& p, V& v) {
  v.field("level", p.level);
}

// Set refuses what an int8_t cannot hold: a fast drag, which jumps past the limit, must stop at
// it rather than short of it.
TEST(NarrowIntegerControls, DragsUpToTheTypesLimits) {
  ControlsHarness<NarrowProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab();
  panel.Input().Press(ImGuiKey_Escape);  // Tab opened it as text; keep only the focus
  const ImVec2 level = panel.Input().FocusedRect().Centre();
  panel.Input().Drag(level, ImVec2(level.x + 160.0F, level.y));  // 40 a step, 1 per pixel
  EXPECT_EQ(static_cast<int>(panel.Value().level), 127);
  const ImVec2 beside(level.x - 20.0F, level.y);  // a second press on the spot would double-click
  panel.Input().Drag(beside, ImVec2(beside.x - 300.0F, beside.y));
  EXPECT_EQ(static_cast<int>(panel.Value().level), -128);
}

struct SteppedNarrowProps {
  std::int8_t level = 100;
};

template <class V>
void Describe(SteppedNarrowProps& p, V& v) {
  v.field("level", p.level).step(5);
}

// The nearest step of 5 to -128 is -130, which an int8_t does not hold: the value stops on the
// last step it does.
TEST(NarrowIntegerControls, StepsWithinTheTypesLimits) {
  ControlsHarness<SteppedNarrowProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab();  // opens it as text
  panel.Input().Press(dsb::testing::WithCtrl(ImGuiKey_A));
  panel.Input().Type("-128");
  panel.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(static_cast<int>(panel.Value().level), -125);
}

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

// "Any value from 0": ranges as wide as their types, too wide for a slider.
struct WideRangeProps {
  double size = 10.0;
  std::uint64_t id = 7;
};

template <class V>
void Describe(WideRangeProps& p, V& v) {
  v.field("size", p.size).range(0.0, std::numeric_limits<double>::max());
  v.field("id", p.id).range(0.0, static_cast<double>(std::numeric_limits<std::uint64_t>::max()));
}

// They get drags at their type's own speed: a slider would assert, and a speed from the range
// would cover it in 200 pixels.
TEST(WideRangeControls, DragsAtTheTypesOwnSpeed) {
  ControlsHarness<WideRangeProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab();
  panel.Input().Press(ImGuiKey_Escape);  // Tab opened it as text; keep only the focus
  const ImVec2 size = panel.Input().FocusedRect().Centre();
  panel.Input().Tab();
  panel.Input().Press(ImGuiKey_Escape);
  const ImVec2 id = panel.Input().FocusedRect().Centre();
  panel.Input().Drag(size, ImVec2(size.x, size.y + 40.0F));  // across the drag's axis
  EXPECT_DOUBLE_EQ(panel.Value().size, 10.0);
  const ImVec2 beside(size.x - 20.0F, size.y);  // a second press on the spot would double-click
  panel.Input().Drag(beside, ImVec2(beside.x + 40.0F, beside.y));
  EXPECT_DOUBLE_EQ(panel.Value().size, 14.0);  // 0.1 per pixel
  panel.Input().Drag(id, ImVec2(id.x + 40.0F, id.y));
  EXPECT_EQ(panel.Value().id, 47U);  // 1 per pixel
}

// Numbers without a range, which nothing clamps, and a default JSON cannot hold.
struct OpenProps {
  double scale = 1.0;
  sample::Size2 offset{};
  double gap = std::numeric_limits<double>::quiet_NaN();  // "none", as a story may mean it
};

template <class V>
void Describe(OpenProps& p, V& v) {
  v.field("scale", p.scale);
  v.field("offset", p.offset);
  v.field("gap", p.gap);
}

// Tabs to the next drag box (which opens it as text), replaces the text and confirms.
void TypeIntoNext(dsb::testing::ScriptedInput& input, const char* text) {
  input.Tab();
  input.Press(dsb::testing::WithCtrl(ImGuiKey_A));
  input.Type(text);
  input.Press(ImGuiKey_Enter);
}

TEST(UnboundedNumberControls, RefuseInfinityAndNaN) {
  ControlsHarness<OpenProps> panel;
  panel.Input().Frames(2);
  TypeIntoNext(panel.Input(), "inf");
  EXPECT_EQ(panel.Value().scale, 1.0);
  TypeIntoNext(panel.Input(), "nan");  // the offset's x
  EXPECT_EQ(panel.Value().offset.x, 0.0F);
  EXPECT_EQ(panel.ChangedFrames(), 0);
}

// What the controls refuse from the user, they still reset to when the story's default holds it.
TEST(UnboundedNumberControls, ResetToADefaultJsonCannotHold) {
  ControlsHarness<OpenProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab(3);  // scale, the offset's x and y
  TypeIntoNext(panel.Input(), "3");
  ASSERT_EQ(panel.Value().gap, 3.0);
  panel.Input().Press(dsb::testing::WithShift(ImGuiKey_Tab));  // back to the row's reset button
  panel.Input().Press(ImGuiKey_Space);
  EXPECT_TRUE(std::isnan(panel.Value().gap));
  EXPECT_EQ(panel.ChangedFrames(), 2);
}

TEST(ControlsVisibility, SkipsHiddenFieldsUnlessAsked) {
  ControlsHarness<sample::SettingsProps> plain;
  ControlsHarness<sample::SettingsProps> all(ControlsOptions{.show_hidden = true});
  plain.Input().Frames(2);
  all.Input().Frames(2);
  EXPECT_GT(all.ContentHeight(), plain.ContentHeight());
}

TEST(ControlsVisibility, LeavesReadOnlyFieldsOutOfTheTabOrder) {
  // columns, opacity, then version (read-only), skipped for accent's checkbox two rows down.
  ControlsHarness<sample::SettingsProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab();
  const float columns = panel.Input().FocusedRect().min.y;
  panel.Input().Tab();
  const float opacity = panel.Input().FocusedRect().min.y;
  panel.Input().Tab();
  EXPECT_FLOAT_EQ(panel.Input().FocusedRect().min.y - opacity, 2.0F * (opacity - columns));
}

}  // namespace
}  // namespace dsb::controls
