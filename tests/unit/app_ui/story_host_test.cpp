#include "story_host.h"

#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/json_codec.h"
#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"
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

TEST_F(StoryHostTest, StopsAtAFailedFrameUntilRestarted) {
  // The fixture's card throws at 200 %.
  host_.Open({.story = "layout-card--default", .mode = {.scale_percent = 200}});
  Tick();
  ASSERT_TRUE(host_.Failure().has_value());
  EXPECT_NE(host_.Session(), nullptr);
  host_.Restart();
  EXPECT_FALSE(host_.Failure().has_value());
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

TEST_F(StoryHostTest, ResetsArgs) {
  host_.Open({.story = "display-status-badge--warning", .args = Json{{"text", "Shipped"}}});
  host_.ResetArgs();
  EXPECT_EQ(Text(), "Waiting for truck");
}

TEST_F(StoryHostTest, ClosesTheStory) {
  host_.Open({.story = "display-status-badge--warning"});
  host_.Close();
  Tick(1);
  EXPECT_EQ(host_.Session(), nullptr);
  EXPECT_TRUE(host_.Params().story.empty());
}

}  // namespace
}  // namespace dsb::app_ui
