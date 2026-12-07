// The display widgets in both chrome themes: text roles, headings, section labels, badges, key
// hints and a tooltip.

#include <string>
#include <utility>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/golden_image.h"
#include "ui_harness.h"
#include "widgets/badge.h"
#include "widgets/key_hint.h"
#include "widgets/text.h"
#include "widgets/tooltip.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

void DrawTexts(const Tokens& t) {
  Heading(t, "Status badge", 1);
  Heading(t, "Props", 2);
  Heading(t, "Usage", 3);
  Text(t, "Primary text: the value itself.");
  Text(t, "Secondary text: what the value means.", TextTone::kSecondary);
  Text(t, "Muted text: a hint or a count.", TextTone::kMuted);
  Text(t, "Accent", TextTone::kAccent);
  for (const auto& [text, tone] :
       {std::pair{"Passed", TextTone::kSuccess}, std::pair{"Changed", TextTone::kWarning},
        std::pair{"Failed", TextTone::kDanger}}) {
    ImGui::SameLine();
    Text(t, text, tone);
  }
  MonoText(t, "display-status-badge--long-text");
  WrappedText(t,
              "Wrapped text breaks at the panel edge, so a long description never runs out "
              "of sight.");
}

void DrawChips(const Tokens& t) {
  SectionLabel(t, "Display");
  Text(t, "Status badge");
  ImGui::SameLine();
  Badge(t, "3");
  ImGui::SameLine();
  Badge(t, "New", BadgeTone::kAccent);
  ImGui::SameLine();
  Badge(t, "2 failed", BadgeTone::kDanger);
  for (const char* keys : {"/", "Ctrl+K", "F1", "Alt+Down"}) {
    KeyHint(t, keys);
    ImGui::SameLine();
  }
  ImGui::NewLine();
}

void DrawSample(const Tokens& t) {
  DrawTexts(t);
  ImGui::Spacing();
  DrawChips(t);
  ImGui::SetNextWindowPos(ImVec2(12.0F, 352.0F));
  ShowTooltip(t, "Copy the story link", "Ctrl+L");
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

class DisplayWidgetsGolden : public ::testing::TestWithParam<ChromeTheme> {};

TEST_P(DisplayWidgetsGolden, MatchesTheBaseline) {
  UiHarness ui(GetParam(), 380, 400);
  ui.Frames([&ui] { DrawSample(ui.Get()); });
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/display_widgets_" + std::string(ChromeThemeName(GetParam())) + ".png", ui.Render()));
}

INSTANTIATE_TEST_SUITE_P(Themes, DisplayWidgetsGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
