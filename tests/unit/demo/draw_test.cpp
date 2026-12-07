#include "Draw.h"

#include <functional>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"

namespace demo::ui::detail {
namespace {

using testing::ComponentHarness;

constexpr std::string_view kText = "Northwind Traders";
constexpr const char* kEllipsis = "\xE2\x80\xA6";

// Runs `measure` in a frame of a harness, where ImGui can measure text: in its default font,
// since the harness loads none of the theme's, and FitText measures in whichever is current.
void InFrame(const std::function<void()>& measure) {
  ComponentHarness harness(measure);
  harness.Input().Frames(1);
}

TEST(DemoFitText, KeepsTextThatFits) {
  FittedText fitted;
  float width = 0.0F;
  InFrame([&] {
    width = ImGui::CalcTextSize(kText.data(), kText.data() + kText.size()).x;
    fitted = FitText(kText, width);
  });
  EXPECT_EQ(fitted.shown, kText);
  EXPECT_FALSE(fitted.truncated);
  EXPECT_EQ(fitted.width, width);
}

TEST(DemoFitText, CutsTextThatDoesNotFitBeforeAnEllipsis) {
  FittedText fitted;
  float room = 0.0F;
  InFrame([&] {
    room = ImGui::CalcTextSize(kText.data(), kText.data() + kText.size()).x * 0.5F;
    fitted = FitText(kText, room);
  });
  EXPECT_TRUE(fitted.truncated);
  EXPECT_FALSE(fitted.shown.empty());
  EXPECT_TRUE(kText.starts_with(fitted.shown));
  EXPECT_LE(fitted.width, room);
}

// Where not even the ellipsis fits, the ellipsis alone was returned, wider than the room: it
// spilt over what lies beside, such as a table header's sort arrow.
TEST(DemoFitText, ShowsNothingWhereNotEvenTheEllipsisFits) {
  FittedText fitted;
  float room = 0.0F;
  InFrame([&] {
    room = ImGui::CalcTextSize(kEllipsis).x * 0.5F;
    fitted = FitText(kText, room);
  });
  EXPECT_TRUE(fitted.shown.empty());
  EXPECT_FALSE(fitted.truncated);
  EXPECT_LE(fitted.width, room);
}

}  // namespace
}  // namespace demo::ui::detail
