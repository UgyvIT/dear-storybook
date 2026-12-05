#include <array>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/assets/icons_lucide.h"

#include "support/scripted_input.h"
#include "support/wcag.h"
#include "theme/color.h"
#include "ui_harness.h"
#include "widgets/button.h"
#include "widgets/icon_button.h"
#include "widgets/pill_dropdown.h"
#include "widgets/segmented.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::ScriptedInput;
using testing::UiHarness;

ImVec2 ItemCentre() {
  const ImVec2 min = ImGui::GetItemRectMin();
  const ImVec2 max = ImGui::GetItemRectMax();
  return {(min.x + max.x) * 0.5F, (min.y + max.y) * 0.5F};
}

bool AnyPopupOpen() {
  return ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId);
}

std::array<std::string, 3> Themes() {
  return {"dark", "light", "contrast"};
}

TEST(ButtonColors, KeepTextReadableOnEveryKind) {
  for (const ChromeTheme theme : {ChromeTheme::kDark, ChromeTheme::kLight}) {
    const Palette& p = PaletteOf(theme);
    for (const ButtonKind kind :
         {ButtonKind::kPrimary, ButtonKind::kSecondary, ButtonKind::kGhost, ButtonKind::kDanger}) {
      const ButtonColors colors = ButtonColorsOf(p, kind);
      // A transparent fill shows the panel behind it.
      const ImVec4 fill = colors.fill.w > 0.0F ? colors.fill : p.bg_panel;
      EXPECT_GE(dsb::testing::Contrast(ToU32(colors.text), ToU32(fill)),
                dsb::testing::kTextContrast)
          << ChromeThemeName(theme) << " kind " << static_cast<int>(kind);
    }
  }
}

TEST(Button, ReportsAClickOnce) {
  UiHarness ui;
  ImVec2 centre;
  int clicks = 0;
  ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                        clicks += Button(ui.Get(), "Save as story", ButtonKind::kPrimary) ? 1 : 0;
                        centre = ItemCentre();
                      }));
  input.Frames(2);
  input.Click(centre);
  input.Frames(3);
  EXPECT_EQ(clicks, 1);
}

TEST(IconButton, ReportsAClick) {
  UiHarness ui;
  ImVec2 centre;
  int clicks = 0;
  ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                        clicks += IconButton(ui.Get(), "grid", icons::kGrid3x3,
                                             {.tooltip = "Toggle grid", .keys = "G"})
                                      ? 1
                                      : 0;
                        centre = ItemCentre();
                      }));
  input.Frames(2);
  input.Click(centre);
  EXPECT_EQ(clicks, 1);
}

TEST(IconButton, IsASquareOfTheFrameHeight) {
  UiHarness ui;
  ImVec2 size;
  float frame = 0.0F;
  ui.Frames([&] {
    static_cast<void>(IconButton(ui.Get(), "copy", icons::kCopy));
    size = ImGui::GetItemRectSize();
    frame = ImGui::GetFrameHeight();
  });
  EXPECT_EQ(size.x, size.y);
  EXPECT_NEAR(size.x, frame, 0.5F);
}

TEST(Segmented, SelectsTheClickedSegment) {
  UiHarness ui;
  int selected = 0;
  int changes = 0;
  std::array<ImVec2, 3> centres{};
  ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                        changes += Segmented(ui.Get(), "theme", Themes(), selected) ? 1 : 0;
                        // The last item is the last segment; the others sit to its left.
                        centres[2] = ItemCentre();
                      }));
  input.Frames(2);
  input.Click(centres[2]);
  EXPECT_EQ(selected, 2);
  EXPECT_EQ(changes, 1);
  input.Click(centres[2]);  // the selected segment again: no change
  EXPECT_EQ(changes, 1);
}

TEST(Segmented, IsReachableWithTheKeyboard) {
  UiHarness ui;
  int selected = 0;
  ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                        static_cast<void>(Segmented(ui.Get(), "theme", Themes(), selected));
                      }));
  input.Frames(2);
  input.Tab(2);  // the second segment
  input.Press(ImGuiKey_Space);
  EXPECT_EQ(selected, 1);
}

TEST(PillDropdown, OpensOnTheCurrentValueAndPicksWithTheKeyboard) {
  UiHarness ui(ChromeTheme::kDark, 320, 240);
  int selected = 0;
  int changes = 0;
  bool open = false;
  ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                        changes +=
                            PillDropdown(ui.Get(), "theme", "Theme", Themes(), selected) ? 1 : 0;
                        open = AnyPopupOpen();
                      }));
  input.Frames(2);
  input.Tab();
  input.Press(ImGuiKey_Enter);
  ASSERT_TRUE(open);
  input.Press(ImGuiKey_DownArrow);
  input.Press(ImGuiKey_Enter);
  EXPECT_FALSE(open);
  EXPECT_EQ(selected, 1);
  EXPECT_EQ(changes, 1);
}

TEST(PillDropdown, ClosesOnEscapeWithoutChanging) {
  UiHarness ui(ChromeTheme::kDark, 320, 240);
  int selected = 1;
  ImVec2 pill;
  bool open = false;
  ScriptedInput input(
      ui.Fixture(), UiHarness::InPanel([&] {
        static_cast<void>(PillDropdown(ui.Get(), "theme", "Theme", Themes(), selected));
        pill = ItemCentre();
        open = AnyPopupOpen();
      }));
  input.Frames(2);
  input.Click(pill);
  ASSERT_TRUE(open);
  input.Press(ImGuiKey_Escape);
  EXPECT_FALSE(open);
  EXPECT_EQ(selected, 1);
}

TEST(PillDropdown, ToleratesAnOutOfRangeSelection) {
  UiHarness ui;
  int selected = 7;
  ui.Frames(
      [&] { static_cast<void>(PillDropdown(ui.Get(), "theme", "Theme", Themes(), selected)); });
  EXPECT_EQ(selected, 7);  // drawing alone never changes it
}

}  // namespace
}  // namespace dsb::app_ui
