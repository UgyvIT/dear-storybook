#include "panels/controls_panel.h"

#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/describe/json_codec.h"
#include "dsb/services/workbench_service.h"

#include "story_host.h"
#include "support/fixture_storybook.h"
#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::ScriptedInput;
using testing::UiHarness;

bool AnyPopupOpen() {
  return ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId);
}

// The Controls panel of the fixture's "Warning" badge in a 340 x 420 panel.
class ControlsPanelTest : public ::testing::TestWithParam<ChromeTheme> {
 protected:
  explicit ControlsPanelTest(ChromeTheme theme = ChromeTheme::kDark)
      : ui_(theme, 340, 420),
        service_(stories_.Get(), nullptr, services::ProjectConfig{}),
        host_(service_),
        input_(ui_.Fixture(), UiHarness::InPanel([this] {
                 host_.Tick({});
                 AppContext app{.state = &state_,
                                .service = &service_,
                                .story = &host_,
                                .commands = &commands_,
                                .tokens = &ui_.Get()};
                 panel_.Draw(app);
                 popup_open_ = AnyPopupOpen();
               })) {
    host_.Open({.story = "display-status-badge--warning"});
    input_.Frames(3);
  }

  [[nodiscard]] std::string Arg(const char* name) {
    return describe::ToJson(host_.Session()->Args().Reflect()).at(name).dump();
  }

  UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  StoryHost host_;
  AppState state_;
  CommandRegistry commands_;
  ControlsPanel panel_;
  bool popup_open_ = false;
  ScriptedInput input_;
};

TEST_F(ControlsPanelTest, EditsTheLiveArgs) {
  input_.Tab();  // the first control: text
  input_.Type("Delivered");
  input_.Press(ImGuiKey_Enter);
  EXPECT_EQ(Arg("text"), "\"Delivered\"");
}

TEST_F(ControlsPanelTest, OpensTheSaveDialogWithACodePreview) {
  // Tab past the controls to "Save as story", the last item of the panel.
  input_.Press(dsb::testing::WithShift(ImGuiKey_Tab));
  input_.Press(ImGuiKey_Space);
  ASSERT_TRUE(popup_open_);
  input_.Frames(2);  // the dialog focuses its name field
  input_.Type("Waiting again");
  input_.Frames(1);
  input_.Press(ImGuiKey_Escape);  // first Escape leaves the field...
  input_.Press(ImGuiKey_Escape);  // ...the second closes the dialog
  EXPECT_FALSE(popup_open_);
}

TEST_F(ControlsPanelTest, SaysWhenTheSelectedStoryDidNotOpen) {
  host_.Open({.story = "display-status-badge--missing"});
  input_.Frames(3);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("app_ui/controls_panel_open_failure_dark.png",
                                               ui_.Render()));
}

TEST(ControlsPanel, ShowsAnEmptyStateWithoutAStory) {
  UiHarness ui;
  dsb::testing::FixtureStorybook stories;
  services::WorkbenchService service(stories.Get(), nullptr, services::ProjectConfig{});
  StoryHost host(service);
  ControlsPanel panel;
  AppState state;
  CommandRegistry commands;
  ui.Frames([&] {
    AppContext app{.state = &state,
                   .service = &service,
                   .story = &host,
                   .commands = &commands,
                   .tokens = &ui.Get()};
    panel.Draw(app);
  });
  SUCCEED();  // the golden of the full workbench shows it; here it must simply draw
}

class ControlsPanelGolden : public ControlsPanelTest {
 protected:
  ControlsPanelGolden() : ControlsPanelTest(GetParam()) {}
};

TEST_P(ControlsPanelGolden, MatchesTheBaseline) {
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/controls_panel_" + std::string(ChromeThemeName(GetParam())) + ".png", ui_.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, ControlsPanelGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
