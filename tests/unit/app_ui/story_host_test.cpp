#include "story_host.h"

#include <cstdint>
#include <optional>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/core/component.h"
#include "dsb/core/registry.h"
#include "dsb/describe/json_codec.h"
#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"
#include "support/sample_components.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

class StoryHostTest : public ::testing::Test {
 protected:
  StoryHostTest() : service_(stories_.Get(), nullptr, services::ProjectConfig{}), host_(service_) {}

  // Steps the host `frames` workbench frames.
  void Tick(int frames = 2) {
    ui_.Frames([this] { host_.Tick({}); }, frames);
  }

  [[nodiscard]] std::string Text() {
    return describe::ToJson(host_.Session()->Args().Reflect()).at("text").get<std::string>();
  }

  UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  StoryHost host_;  // declared last: its texture goes while the harness context exists
};

TEST_F(StoryHostTest, ShowsTheOpenedStoryInItsTexture) {
  host_.Open({.story = "display-status-badge--warning"});
  Tick();
  ASSERT_NE(host_.Session(), nullptr);
  EXPECT_FALSE(host_.Failure().has_value());
  EXPECT_FALSE(host_.Texture().Empty());
  EXPECT_EQ(host_.Texture().Size().x, static_cast<float>(host_.Session()->Capture().Width()));
  EXPECT_GT(host_.Metrics().vertices, 0);
  EXPECT_EQ(ImGui::GetCurrentContext(), &ui_.Fixture().Context()) << "the story's context leaked";
}

TEST_F(StoryHostTest, ReportsAStoryItCannotOpen) {
  host_.Open({.story = "display-status-badge--missing"});
  Tick();
  EXPECT_EQ(host_.Session(), nullptr);
  const std::optional<Error>& failure = host_.Failure();
  ASSERT_TRUE(failure.has_value());
  EXPECT_EQ(failure.value_or(Error{}).code, ErrorCode::kNotFound);
  EXPECT_EQ(host_.Params().story, "display-status-badge--missing");
}

// The card fails on its first frame: the badge's picture must not show under its failure.
TEST_F(StoryHostTest, DropsThePictureOfTheStoryItLeaves) {
  host_.Open({.story = "display-status-badge--warning"});
  Tick();
  ASSERT_FALSE(host_.Texture().Empty());
  host_.Open({.story = "layout-card--default", .mode = {.scale_percent = 200}});
  Tick();
  ASSERT_TRUE(host_.Failure().has_value());
  EXPECT_TRUE(host_.Texture().Empty());
  EXPECT_EQ(host_.PictureSize().x, 0.0F);
}

TEST_F(StoryHostTest, StopsAtAFailedFrameUntilRestarted) {
  // The fixture's card throws at 200 %.
  host_.Open({.story = "layout-card--default", .mode = {.scale_percent = 200}});
  Tick();
  ASSERT_TRUE(host_.Failure().has_value());
  EXPECT_NE(host_.Session(), nullptr);
  host_.Restart();
  EXPECT_FALSE(host_.Failure().has_value());
}

// The new run starts with its logs empty: the old run's counts, its warnings among them, must
// not stay in the status bar until (or, should it fail at once, after) its first frame.
TEST_F(StoryHostTest, ForgetsTheOldRunsFrameCostsOnRestart) {
  host_.Open({.story = "display-status-badge--warning"});
  Tick();
  ASSERT_GT(host_.Metrics().vertices, 0);
  host_.Restart();
  EXPECT_EQ(host_.Metrics().vertices, 0);
  EXPECT_EQ(host_.Metrics().draw_commands, 0);
}

TEST_F(StoryHostTest, KeepsTheArgsAcrossAModeChange) {
  host_.Open({.story = "display-status-badge--warning"});
  ASSERT_TRUE(host_.Session()->ApplyArgsJson(Json{{"text", "Shipped"}}));
  host_.Reconfigure({.theme = "light"}, {.hover = true}, "sunken");
  ASSERT_NE(host_.Session(), nullptr);
  EXPECT_EQ(Text(), "Shipped");
  EXPECT_EQ(host_.Session()->CurrentMode().theme, "light");
  EXPECT_EQ(host_.Params().background, "sunken");
}

// Reopening the story in another mode carries its args back whole, read-only ones too: they are
// the props' own values, not a request to set them.
TEST_F(StoryHostTest, KeepsTheArgsOfAStoryWithReadOnlyPropsAcrossAModeChange) {
  {
    const ScopedRegistrationTarget target(stories_.Edit());
    const Component<sample::SettingsProps> settings{
        .title = "Forms/Settings",
        .render = [](sample::SettingsProps& /*props*/,
                     Ctx& /*ctx*/) { ImGui::TextUnformatted("x"); },
    };
  }
  host_.Open({.story = "forms-settings--default"});
  ASSERT_NE(host_.Session(), nullptr);
  ASSERT_TRUE(host_.Session()->ApplyArgsJson(Json{{"columns", 6}}));
  host_.Reconfigure({.theme = "light"}, {}, "");
  ASSERT_NE(host_.Session(), nullptr) << host_.Failure().value_or(Error{}).message;
  const Json args = describe::ToJson(host_.Session()->Args().Reflect());
  EXPECT_EQ(args.at("columns"), 6);
  EXPECT_EQ(args.at("version"), "1.0");
}

TEST_F(StoryHostTest, ResetsArgs) {
  host_.Open({.story = "display-status-badge--warning", .args = Json{{"text", "Shipped"}}});
  host_.ResetArgs();
  EXPECT_EQ(Text(), "Waiting for truck");
}

// The canvas holds a story's picture in place within one generation, and the Controls panel
// reloads the args within one args generation: each must grow on what it stands for, only.
TEST_F(StoryHostTest, CountsWhatTheWorkbenchChanges) {
  host_.Open({.story = "display-status-badge--warning"});
  Tick();
  std::uint64_t generation = host_.Generation();
  std::uint64_t args = host_.ArgsGeneration();
  const auto grew = [&](bool both) {
    const bool shown = host_.Generation() > generation;
    const bool reloaded = host_.ArgsGeneration() > args;
    generation = host_.Generation();
    args = host_.ArgsGeneration();
    return shown && reloaded == both;
  };
  Tick();
  EXPECT_EQ(host_.Generation(), generation) << "the story's own frames change nothing";
  host_.Reconfigure({.theme = "light"}, {}, "");
  EXPECT_TRUE(grew(false)) << "Reconfigure";
  host_.Restart();
  EXPECT_TRUE(grew(false)) << "Restart";
  host_.ResetArgs();
  EXPECT_TRUE(grew(true)) << "ResetArgs";
  host_.Open({.story = "display-status-badge--warning"});
  EXPECT_TRUE(grew(true)) << "Open";
  host_.Close();
  EXPECT_TRUE(grew(false)) << "Close";
}

TEST_F(StoryHostTest, ClosesTheStory) {
  host_.Open({.story = "display-status-badge--warning"});
  Tick();
  ASSERT_FALSE(host_.Texture().Empty());
  host_.Close();
  Tick(1);
  EXPECT_EQ(host_.Session(), nullptr);
  EXPECT_TRUE(host_.Params().story.empty());
  EXPECT_TRUE(host_.Texture().Empty()) << "its picture goes with it";
  EXPECT_EQ(host_.PictureSize().x, 0.0F);
}

}  // namespace
}  // namespace dsb::app_ui
