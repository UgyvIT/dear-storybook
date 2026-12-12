// PrimitiveLog::DamageTo (ADR 0005): nothing for the same frame, the boxes of what changed in
// both frames, what one frame draws beyond the other, and everything when it cannot compare.

#include "primitive_log.h"

#include <limits>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/imgui_fixture.h"

namespace dsb::harness {
namespace {

using testing::ImGuiFixture;

constexpr Rect kBounds{.x = 0, .y = 0, .width = 120, .height = 80};

PrimitiveLog LogOf(ImGuiFixture& imgui, const auto& draw) {
  imgui.Frames(draw);
  PrimitiveLog log;
  log.Assign(imgui.DrawData(), kBounds);
  return log;
}

void Square(ImU32 colour) {
  ImGui::GetBackgroundDrawList()->AddRectFilled({10, 10}, {30, 30}, IM_COL32(9, 9, 9, 255));
  ImGui::GetBackgroundDrawList()->AddRectFilled({60, 40}, {70, 50}, colour);
}

bool Covers(const Rect& outer, const Rect& inner) {
  return Intersect(outer, inner) == inner;
}

TEST(PrimitiveLog, TheSameFrameHasNoDamage) {
  ImGuiFixture imgui(120, 80);
  const PrimitiveLog before = LogOf(imgui, [] { Square(IM_COL32_WHITE); });
  const PrimitiveLog after = LogOf(imgui, [] { Square(IM_COL32_WHITE); });
  EXPECT_TRUE(before.DamageTo(after).Empty());
}

TEST(PrimitiveLog, AChangedColourDamagesOnlyItsPrimitive) {
  ImGuiFixture imgui(120, 80);
  const PrimitiveLog before = LogOf(imgui, [] { Square(IM_COL32_WHITE); });
  const PrimitiveLog after = LogOf(imgui, [] { Square(IM_COL32_BLACK); });
  const Rect damage = before.DamageTo(after);
  EXPECT_TRUE(Covers(damage, {.x = 60, .y = 40, .width = 10, .height = 10}));
  EXPECT_FALSE(damage.Contains(20, 20));  // the unchanged square
  EXPECT_LE(damage.width, 14);
}

TEST(PrimitiveLog, AMovedShapeDamagesWhereItWasAndWhereItIs) {
  ImGuiFixture imgui(120, 80);
  const auto at = [](float x) {
    return [x] { ImGui::GetBackgroundDrawList()->AddRectFilled({x, 5}, {x + 10, 15}, ~0U); };
  };
  const Rect damage = LogOf(imgui, at(5)).DamageTo(LogOf(imgui, at(90)));
  EXPECT_TRUE(Covers(damage, {.x = 5, .y = 5, .width = 95, .height = 10}));
}

TEST(PrimitiveLog, WhatOneFrameDrawsBeyondTheOtherIsDamage) {
  ImGuiFixture imgui(120, 80);
  const PrimitiveLog before = LogOf(imgui, [] { Square(IM_COL32_WHITE); });
  const PrimitiveLog after = LogOf(imgui, [] {
    Square(IM_COL32_WHITE);
    ImGui::GetForegroundDrawList()->AddRectFilled({100, 60}, {110, 70}, ~0U);
  });
  const Rect damage = before.DamageTo(after);
  EXPECT_TRUE(Covers(damage, {.x = 100, .y = 60, .width = 10, .height = 10}));
  EXPECT_FALSE(damage.Contains(20, 20));
  EXPECT_TRUE(Covers(after.DamageTo(before), {.x = 100, .y = 60, .width = 10, .height = 10}));
}

TEST(PrimitiveLog, ACutClipRectangleCutsTheDamage) {
  ImGuiFixture imgui(120, 80);
  const auto clipped = [](ImU32 colour) {
    return [colour] {
      ImDrawList* draw = ImGui::GetBackgroundDrawList();
      draw->PushClipRect({0, 0}, {40, 40});
      draw->AddRectFilled({10, 10}, {100, 70}, colour);
      draw->PopClipRect();
    };
  };
  const Rect damage = LogOf(imgui, clipped(~0U)).DamageTo(LogOf(imgui, clipped(IM_COL32_BLACK)));
  EXPECT_LE(damage.Right(), 41);
  EXPECT_LE(damage.Bottom(), 41);
}

TEST(PrimitiveLog, AClipThatIsNotANumberDrawsNothingAndDamagesNothing) {
  ImGuiFixture imgui(120, 80);
  const auto broken = [](float edge) {
    return [edge] {
      ImDrawList* draw = ImGui::GetBackgroundDrawList();
      draw->PushClipRect({0, 0}, {edge, 40});
      draw->AddRectFilled({10, 10}, {30, 30}, ~0U);
      draw->PopClipRect();
    };
  };
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  EXPECT_TRUE(LogOf(imgui, broken(nan)).DamageTo(LogOf(imgui, [] {})).Empty());
  // An infinite edge is clamped to the target, as the scissor does.
  const Rect damage = LogOf(imgui, broken(infinity)).DamageTo(LogOf(imgui, [] {}));
  EXPECT_TRUE(Covers(damage, {.x = 10, .y = 10, .width = 20, .height = 20}));
}

TEST(PrimitiveLog, ItCannotCompareAClearedLogOrAnotherTarget) {
  ImGuiFixture imgui(120, 80);
  const PrimitiveLog log = LogOf(imgui, [] { Square(IM_COL32_WHITE); });
  EXPECT_EQ(PrimitiveLog{}.DamageTo(log), kBounds);
  EXPECT_EQ(log.DamageTo(PrimitiveLog{}), kBounds);
  PrimitiveLog other;
  other.Assign(imgui.DrawData(), {.x = 0, .y = 0, .width = 240, .height = 160});
  EXPECT_EQ(log.DamageTo(other), (Rect{.x = 0, .y = 0, .width = 240, .height = 160}));
}

}  // namespace
}  // namespace dsb::harness
