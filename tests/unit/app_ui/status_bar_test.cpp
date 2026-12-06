#include "status_bar.h"

#include <gtest/gtest.h>

#include "dsb/services/workbench_service.h"

#include "app_context.h"
#include "commands.h"
#include "story_host.h"
#include "support/fixture_storybook.h"
#include "support/golden_image.h"
#include "ui_harness.h"
#include "workbench_bars.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

// The status bar alone, across a window `width` pixels wide, over the fixture storybook.
class StatusBarTest : public ::testing::Test {
 protected:
  explicit StatusBarTest(int width = 480)
      : ui_(ChromeTheme::kDark, width, 24),
        service_(stories_.Get(), nullptr, services::ProjectConfig{}),
        host_(service_) {}

  void Open(const std::string& story) {
    state_.selected_story_id = story;
    host_.Open({.story = story});
  }

  [[nodiscard]] Image Draw() {
    ui_.Fixture().Frames(
        [this] {  // the bar is a window of its own, not inside a panel
          const AppContext app{.state = &state_,
                               .service = &service_,
                               .story = &host_,
                               .commands = &commands_,
                               .tokens = &ui_.Get()};
          if (BeginStatusBar(ui_.Get())) {
            DrawStatusBar(app, false);
          }
          EndStatusBar();
          host_.Tick({});
        },
        3);
    return ui_.Render();
  }

  UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  StoryHost host_;
  AppState state_;
  CommandRegistry commands_;
};

// The readings at the right end keep their place: the story's mode goes first, then its path
// is cut, rather than run under them.
TEST_F(StatusBarTest, CutsTheStoryToLeaveTheReadingsTheirRoom) {
  Open("display-status-badge--long-text");
  state_.probe = CanvasProbe{.x = 1234, .y = 567, .color = {.r = 30, .g = 30, .b = 30, .a = 255}};
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("app_ui/status_bar_narrow_dark.png", Draw()));
}

}  // namespace
}  // namespace dsb::app_ui
