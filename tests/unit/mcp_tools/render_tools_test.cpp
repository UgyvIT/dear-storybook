#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/json.h"
#include "dsb/core/forced_state.h"

#include "render_arguments.h"
#include "workbench_server.h"

namespace dsb::mcp_tools {
namespace {

using testing::WorkbenchServerTest;

class RenderToolsTest : public WorkbenchServerTest {
 protected:
  // What the service draws for the same request, scaled as the tools scale by default.
  [[nodiscard]] Image ServiceImage(services::RenderParams params) const {
    params.max_image_side = Service().Config().mcp_image_max_side;
    Expected<services::RenderResult> result = Service().Render(params);
    if (!result) {
      ADD_FAILURE() << result.error().ToString();
      return {};
    }
    return std::move(result->image);
  }

  // The single image of a successful call.
  [[nodiscard]] Image OnlyImage(std::string_view tool, const Json& arguments) {
    const Json result = CallTool(tool, arguments);
    EXPECT_FALSE(result.value("isError", false)) << result.dump(2);
    const std::vector<Image> images = ImagesOf(result);
    EXPECT_EQ(images.size(), 1U);
    return images.empty() ? Image{} : images.front();
  }
};

TEST_F(RenderToolsTest, RendersAStoryWithItsImage) {
  const Json result = Structured("render", {{"story", "layout-card--default"}});
  EXPECT_EQ(result.at("story"), "layout-card--default");
  EXPECT_EQ(result.at("mode"), "dark,normal,100");
  const Image image = OnlyImage("render", {{"story", "layout-card--default"}});
  EXPECT_EQ(image, ServiceImage({.story = "layout-card--default"}));
  EXPECT_EQ(result.at("image"), Json({{"width", image.Width()}, {"height", image.Height()}}));
}

TEST_F(RenderToolsTest, AppliesEverySetupArgument) {
  const Json arguments = {{"story", "layout-card--default"},
                          {"args", {{"title", "Order 7"}}},
                          {"mode", "light,150"},
                          {"viewport", "phone"},
                          {"state", {"disabled", "focus"}},
                          {"background", "sunken"}};
  const Json result = Structured("render", arguments);
  EXPECT_EQ(result.at("args").at("title"), "Order 7");
  EXPECT_EQ(OnlyImage("render", arguments), ServiceImage({.story = "layout-card--default",
                                                          .mode = "light,150",
                                                          .setup = {.args = {{"title", "Order 7"}},
                                                                    .viewport = "phone",
                                                                    .state = "disabled,focus",
                                                                    .background = "sunken"}}));
}

TEST_F(RenderToolsTest, ScalesTheImageDownButReportsTheFullSize) {
  const Json badge = Structured(
      "render",
      {{"story", "display-status-badge--long-text"}, {"mode", "dark,200"}, {"maxImageSize", 64}});
  EXPECT_LE(badge.at("image").at("width").get<int>(), 64);
  EXPECT_LE(badge.at("image").at("height").get<int>(), 64);
  EXPECT_GT(badge.at("metrics").at("imageWidth").get<int>(), 64);
}

TEST_F(RenderToolsTest, ReturnsWhatTheStoryLoggedAndReported) {
  const Json result = Structured("render", {{"story", "display-status-badge--long-text"}});
  EXPECT_EQ(result.at("logs").at(0).at("message"), "text wraps");
  EXPECT_EQ(result.at("logs").at(0).at("level"), "warn");
  EXPECT_EQ(result.at("actions").at(0).at("name"), "measured");
}

TEST_F(RenderToolsTest, ExplainsWhatIsWrongWithTheArguments) {
  EXPECT_EQ(
      ToolErrorOf("render", {{"story", "layout-card--default"}, {"args", "big"}}).at("context"),
      "/args");
  EXPECT_EQ(
      ToolErrorOf("render", {{"story", "layout-card--default"}, {"state", "hover"}}).at("context"),
      "/state");
  EXPECT_EQ(ToolErrorOf("render", {{"story", "layout-card--default"}, {"maxImageSize", 10}})
                .at("context"),
            "/maxImageSize");
  EXPECT_EQ(
      ToolErrorOf("render", {{"story", "layout-card--default"}, {"mode", "sepia"}}).at("code"),
      "invalid_argument");
  const Json state =
      ToolErrorOf("render", {{"story", "layout-card--default"}, {"state", {"hovr"}}});
  EXPECT_NE(state.at("message").get<std::string>().find("hover"), std::string::npos)
      << state.dump();
}

TEST_F(RenderToolsTest, ReportsAStoryThatFailsWhileDrawing) {
  const Json error = ToolErrorOf("render", {{"story", "layout-card--default"}, {"mode", "200"}});
  EXPECT_NE(error.at("message").get<std::string>().find("cards are not drawn"), std::string::npos);
}

TEST_F(RenderToolsTest, RendersAMatrixOnOneSheet) {
  const Json arguments = {{"story", "display-status-badge--default"},
                          {"modes", {"dark,light"}},
                          {"scales", {"100", "150"}},
                          {"columns", 2}};
  const Json result = Structured("render_matrix", arguments);
  ASSERT_EQ(result.at("cells").size(), 4U);
  EXPECT_EQ(result.at("cells").at(1).at("mode"), "dark,normal,150");
  const Image sheet = OnlyImage("render_matrix", arguments);
  EXPECT_EQ(result.at("sheet"), Json({{"width", sheet.Width()}, {"height", sheet.Height()}}));
}

TEST_F(RenderToolsTest, UsesTheStorysTestModesForAMatrixByDefault) {
  const Json result = Structured("render_matrix", {{"story", "display-status-badge--long-text"}});
  ASSERT_EQ(result.at("cells").size(), 2U);
  EXPECT_EQ(result.at("cells").at(1).at("mode"), "light,compact,100");
}

TEST_F(RenderToolsTest, RecordsAModeTheStoryFailsIn) {
  const Json result = Structured(
      "render_matrix",
      {{"story", "layout-card--default"}, {"modes", {"dark"}}, {"scales", {"100", "200"}}});
  ASSERT_EQ(result.at("cells").size(), 2U);
  EXPECT_TRUE(result.at("cells").at(0).contains("metrics"));
  EXPECT_EQ(result.at("cells").at(1).at("error").at("code"), "internal");
}

TEST_F(RenderToolsTest, RefusesAMatrixWithTooManyColumns) {
  EXPECT_EQ(ToolErrorOf("render_matrix", {{"story", "layout-card--default"}, {"columns", 17}})
                .at("context"),
            "/columns");
  EXPECT_EQ(ToolErrorOf("render_matrix", {{"story", "layout-card--default"}, {"scales", "100"}})
                .at("context"),
            "/scales");
}

// The config's mcp.imageMaxSide goes up to 8192; only a client's own value has the tools' range.
TEST(RenderArguments, TakesTheConfigsImageSideWhenTheClientGivesNone) {
  const Json none = Json::object();
  const Expected<int> fallback = ReadImageSide(JsonObjectReader(none), 6000);
  ASSERT_TRUE(fallback) << fallback.error().ToString();
  EXPECT_EQ(*fallback, 6000);
  const Json explicit_side{{"maxImageSize", 6000}};
  EXPECT_FALSE(ReadImageSide(JsonObjectReader(explicit_side), 1024));
}

TEST(RenderArguments, OffersOnlyStatesTheStoriesUnderstand) {
  for (const std::string_view state : kForcedStates) {
    EXPECT_TRUE(ParseForcedState(state)) << state;
  }
}

}  // namespace
}  // namespace dsb::mcp_tools
