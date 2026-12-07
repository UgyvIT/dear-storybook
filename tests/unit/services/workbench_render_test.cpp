#include <string>
#include <utility>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"

namespace dsb::services {
namespace {

class WorkbenchRenderTest : public ::testing::Test {
 protected:
  WorkbenchRenderTest() : service_(stories_.Get(), nullptr, ProjectConfig{}) {}

  // The render; the test fails if there is none.
  [[nodiscard]] RenderResult Render(const RenderParams& params) const {
    Expected<RenderResult> result = service_.Render(params);
    if (!result) {
      ADD_FAILURE() << result.error().ToString();
      return {};
    }
    return std::move(result).value();
  }

  // The error of a render that must fail.
  [[nodiscard]] Error Refusal(const RenderParams& params) const {
    const Expected<RenderResult> result = service_.Render(params);
    if (result) {
      ADD_FAILURE() << "rendered " << params.story;
      return {};
    }
    return result.error();
  }

  dsb::testing::FixtureStorybook stories_;
  WorkbenchService service_;
};

TEST_F(WorkbenchRenderTest, RendersAStoryInTheDefaultMode) {
  const RenderResult result = Render({.story = "display-status-badge--default"});
  EXPECT_EQ(result.story, "display-status-badge--default");
  EXPECT_EQ(result.mode, "dark,normal,100");
  EXPECT_FALSE(result.image.Empty());
  EXPECT_EQ(result.metrics.image_width, result.image.Width());
  EXPECT_GT(result.metrics.vertices, 0);
  EXPECT_EQ(result.args.at("text"), "Received");
}

TEST_F(WorkbenchRenderTest, GivesTheSameImageEveryTime) {
  const RenderParams params{.story = "layout-card--default", .mode = "light"};
  EXPECT_EQ(Render(params).image, Render(params).image);
}

TEST_F(WorkbenchRenderTest, AppliesPartialArgs) {
  const RenderResult result =
      Render({.story = "display-status-badge--warning", .setup = {.args = {{"count", 7}}}});
  EXPECT_EQ(result.args.at("count"), 7);
  EXPECT_EQ(result.args.at("text"), "Waiting for truck");  // the story's own value stays
}

TEST_F(WorkbenchRenderTest, RefusesArgsThePropsDoNotHave) {
  const Error error =
      Refusal({.story = "display-status-badge--default", .setup = {.args = {{"colour", 1}}}});
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(error.context, "/colour");
}

TEST_F(WorkbenchRenderTest, RefusesAnUnknownStory) {
  const Error error = Refusal({.story = "layout-card--defualt"});
  EXPECT_EQ(error.code, ErrorCode::kNotFound);
  EXPECT_NE(error.message.find("'layout-card--default'"), std::string::npos) << error.message;
}

TEST_F(WorkbenchRenderTest, NamesTheCanonicalMode) {
  EXPECT_EQ(Render({.story = "layout-card--default", .mode = "150,LIGHT"}).mode,
            "light,normal,150");
}

TEST_F(WorkbenchRenderTest, RefusesAnUnknownMode) {
  EXPECT_NE(Refusal({.story = "layout-card--default", .mode = "drak"}).message.find("dark"),
            std::string::npos);
}

TEST_F(WorkbenchRenderTest, ReplacesTheModesViewport) {
  const RenderResult result = Render(
      {.story = "layout-card--default", .mode = "dark,tablet", .setup = {.viewport = "phone"}});
  EXPECT_EQ(result.image.Width(), 390);
  EXPECT_EQ(result.image.Height(), 844);
  EXPECT_NE(result.mode.find("phone"), std::string::npos) << result.mode;
}

TEST_F(WorkbenchRenderTest, TakesOnlyAViewportAsTheViewport) {
  EXPECT_EQ(Refusal({.story = "layout-card--default", .setup = {.viewport = "light"}}).code,
            ErrorCode::kInvalidArgument);
  // A comma would start a token of another axis: the light theme, or a scale.
  for (const char* const viewport : {"phone,light", "phone,200"}) {
    EXPECT_EQ(Refusal({.story = "layout-card--default", .setup = {.viewport = viewport}}).code,
              ErrorCode::kInvalidArgument)
        << viewport;
  }
}

TEST_F(WorkbenchRenderTest, ForcesStatesOntoTheTarget) {
  const RenderParams plain{.story = "layout-card--default"};
  RenderParams forced = plain;
  forced.setup.state = "disabled";
  EXPECT_NE(Render(plain).image, Render(forced).image);
  forced.setup.state = "hovr";  // hover, misspelt
  EXPECT_EQ(Refusal(forced).code, ErrorCode::kInvalidArgument);
}

TEST_F(WorkbenchRenderTest, DrawsOnTheChosenBackground) {
  const RenderResult result =
      Render({.story = "layout-card--default", .setup = {.background = "transparent"}});
  ASSERT_FALSE(result.image.Empty());
  EXPECT_EQ(result.image.At(0, 0).a, 0);
}

// The check ignores case, so the harness, which does not, must get the host's spelling.
TEST_F(WorkbenchRenderTest, DrawsOnABackgroundSpelledInAnotherCase) {
  const RenderResult result =
      Render({.story = "layout-card--default", .setup = {.background = "Transparent"}});
  ASSERT_FALSE(result.image.Empty());
  EXPECT_EQ(result.image.At(0, 0).a, 0);
}

TEST_F(WorkbenchRenderTest, RefusesAnUnknownBackground) {
  const Error error = Refusal({.story = "layout-card--default", .setup = {.background = "sunkn"}});
  EXPECT_EQ(error.context, "sunkn");
  EXPECT_NE(error.message.find("did you mean 'sunken'"), std::string::npos) << error.message;
}

TEST_F(WorkbenchRenderTest, ScalesTheImageDownButReportsTheFullSize) {
  const RenderResult result = Render(
      {.story = "layout-card--default", .setup = {.viewport = "phone"}, .max_image_side = 300});
  EXPECT_LE(result.image.Width(), 300);
  EXPECT_LE(result.image.Height(), 300);
  EXPECT_EQ(result.metrics.image_height, 844);
}

TEST_F(WorkbenchRenderTest, PassesOnLogsAndActions) {
  const RenderResult result = Render({.story = "display-status-badge--long-text"});
  ASSERT_FALSE(result.logs.empty());
  EXPECT_EQ(result.logs.front().message, "text wraps");
  ASSERT_FALSE(result.actions.empty());
  EXPECT_EQ(result.actions.front().name, "measured");
  EXPECT_EQ(result.actions.front().payload, "3");
  EXPECT_GT(result.metrics.warning_count, 0);
}

TEST_F(WorkbenchRenderTest, ReportsAStoryThatFailsWhileDrawing) {
  const Error error = Refusal({.story = "layout-card--default", .mode = "200"});
  EXPECT_NE(error.message.find("cards are not drawn at 200%"), std::string::npos) << error.message;
}

}  // namespace
}  // namespace dsb::services
