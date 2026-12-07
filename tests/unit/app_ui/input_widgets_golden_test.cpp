// The search box, an empty state with a snippet and a splitter, in both chrome themes.

#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/assets/icons_lucide.h"

#include "support/golden_image.h"
#include "ui_harness.h"
#include "widgets/empty_state.h"
#include "widgets/search_box.h"
#include "widgets/splitter.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

constexpr std::string_view kSnippet =
    "DSB_STORIES(StatusBadge) {\n"
    "  stories.Add(\"Default\");\n"
    "}";

void DrawSample(const Tokens& t) {
  std::string empty;
  static_cast<void>(SearchBox(t, "idle", empty, {.hint = "Search stories", .keys = "/"}));
  std::string query = "badge";
  static_cast<void>(SearchBox(t, "typed", query, {.hint = "Search stories", .keys = "/"}));
  ImGui::BeginChild("left", ImVec2(150.0F, 0.0F));
  static_cast<void>(EmptyState(t, {.icon = icons::kSearchX,
                                   .title = "No stories match 'zebra'",
                                   .body = "Check the spelling or search by category.",
                                   .action = "Clear search"}));
  ImGui::EndChild();
  ImGui::SameLine(0.0F, 0.0F);
  float width = 150.0F;
  static_cast<void>(
      Splitter(t, "split", SplitAxis::kVertical, width, {.min = 100.0F, .max = 300.0F}));
  ImGui::SameLine(0.0F, 0.0F);
  ImGui::BeginChild("right");
  static_cast<void>(EmptyState(t, {.icon = icons::kBookOpen,
                                   .title = "No stories yet",
                                   .body = "Add a stories file next to your component:",
                                   .code = kSnippet}));
  ImGui::EndChild();
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

class InputWidgetsGolden : public ::testing::TestWithParam<ChromeTheme> {};

TEST_P(InputWidgetsGolden, MatchesTheBaseline) {
  UiHarness ui(GetParam(), 520, 340);
  ui.Frames([&ui] { DrawSample(ui.Get()); });
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/input_widgets_" + std::string(ChromeThemeName(GetParam())) + ".png", ui.Render()));
}

INSTANTIATE_TEST_SUITE_P(Themes, InputWidgetsGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
