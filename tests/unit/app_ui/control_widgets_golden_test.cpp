// The control widgets in both chrome themes: the four button kinds, disabled buttons, icon
// buttons, a segmented control, pills and an open pill dropdown.

#include <array>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/assets/icons_lucide.h"

#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "ui_harness.h"
#include "widgets/button.h"
#include "widgets/icon_button.h"
#include "widgets/pill_dropdown.h"
#include "widgets/scopes.h"
#include "widgets/segmented.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

std::array<std::string, 3> Themes() {
  return {"dark", "light", "contrast"};
}

std::array<std::string, 4> Viewports() {
  return {"Auto", "Phone", "Tablet", "Desktop"};
}

void DrawButtons(const Tokens& t) {
  static_cast<void>(Button(t, "Save as story", ButtonKind::kPrimary));
  ImGui::SameLine();
  static_cast<void>(Button(t, "Copy", ButtonKind::kSecondary, icons::kCopy));
  ImGui::SameLine();
  static_cast<void>(Button(t, "Reset all", ButtonKind::kGhost, icons::kRotateCcw));
  ImGui::SameLine();
  static_cast<void>(Button(t, "Delete", ButtonKind::kDanger));
  const DisabledScope disabled;
  static_cast<void>(Button(t, "Append to file", ButtonKind::kPrimary));
  ImGui::SameLine();
  static_cast<void>(Button(t, "Accept", ButtonKind::kSecondary, icons::kCheck));
}

void DrawToggles(const Tokens& t) {
  static_cast<void>(IconButton(t, "grid", icons::kGrid3x3, {.selected = true}));
  ImGui::SameLine();
  static_cast<void>(IconButton(t, "rulers", icons::kRuler));
  ImGui::SameLine();
  static_cast<void>(IconButton(t, "copy", icons::kCopy));
  ImGui::SameLine();
  static_cast<void>(IconButton(t, "link", icons::kLink));
  ImGui::SameLine();
  int theme = 1;
  static_cast<void>(Segmented(t, "theme", Themes(), theme));
}

void DrawPills(const Tokens& t, int& viewport) {
  static_cast<void>(PillButton(t, "theme", "Theme", "dark"));
  ImGui::SameLine();
  static_cast<void>(PillButton(t, "density", "Density", "normal"));
  ImGui::SameLine();
  static_cast<void>(PillButton(t, "scale", "", "100%"));
  static_cast<void>(PillDropdown(t, "viewport", "Viewport", Viewports(), viewport));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

class ControlWidgetsGolden : public ::testing::TestWithParam<ChromeTheme> {};

TEST_P(ControlWidgetsGolden, MatchesTheBaseline) {
  UiHarness ui(GetParam(), 440, 300);
  int viewport = 1;
  ImVec2 dropdown;
  dsb::testing::ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                                      DrawButtons(ui.Get());
                                      ImGui::Spacing();
                                      DrawToggles(ui.Get());
                                      ImGui::Spacing();
                                      DrawPills(ui.Get(), viewport);
                                      dropdown = ImGui::GetItemRectMin();
                                    }));
  input.Frames(2);
  input.Click(ImVec2(dropdown.x + 8.0F, dropdown.y + 8.0F));
  input.MoveMouse(ImVec2(430.0F, 290.0F));  // nothing hovered
  input.Frames(2);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/control_widgets_" + std::string(ChromeThemeName(GetParam())) + ".png", ui.Render()));
}

INSTANTIATE_TEST_SUITE_P(Themes, ControlWidgetsGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
