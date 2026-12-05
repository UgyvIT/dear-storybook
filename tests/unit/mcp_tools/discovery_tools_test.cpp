#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "workbench_server.h"

namespace dsb::mcp_tools {
namespace {

using testing::WorkbenchServerTest;

std::vector<std::string> Ids(const Json& items) {
  std::vector<std::string> ids;
  ids.reserve(items.size());
  for (const Json& item : items) {
    ids.push_back(item.at("id").get<std::string>());
  }
  return ids;
}

class DiscoveryToolsTest : public WorkbenchServerTest {};

class DiscoveryToolListing : public WorkbenchServerTest,
                             public ::testing::WithParamInterface<std::string_view> {};

TEST_P(DiscoveryToolListing, DescribesTheToolWithSchemasAndHints) {
  const Json tool = ListedTool(GetParam());
  ASSERT_FALSE(tool.is_null());
  EXPECT_FALSE(tool.at("description").get<std::string>().empty());
  EXPECT_EQ(tool.at("inputSchema").at("type"), "object");
  EXPECT_EQ(tool.at("outputSchema").at("type"), "object");
  EXPECT_EQ(tool.at("annotations").at("readOnlyHint"), true);
}

INSTANTIATE_TEST_SUITE_P(DiscoveryTools, DiscoveryToolListing,
                         ::testing::Values("list_components", "list_stories", "get_story"));

TEST_F(DiscoveryToolsTest, ListsComponents) {
  const Json result = Structured("list_components");
  EXPECT_EQ(Ids(result.at("components")),
            (std::vector<std::string>{"display-status-badge", "layout-card"}));
  EXPECT_EQ(result.at("components").at(0).at("storyCount"), 3);
}

TEST_F(DiscoveryToolsTest, FiltersComponentsAndStories) {
  EXPECT_EQ(Ids(Structured("list_components", {{"filter", "Layout/*"}}).at("components")),
            (std::vector<std::string>{"layout-card"}));
  EXPECT_EQ(Ids(Structured("list_stories", {{"filter", "*--warning,layout-*"}}).at("stories")),
            (std::vector<std::string>{"display-status-badge--warning", "layout-card--default"}));
}

TEST_F(DiscoveryToolsTest, ListsStoriesWithTheirComponents) {
  const Json stories = Structured("list_stories").at("stories");
  ASSERT_EQ(stories.size(), 4U);
  EXPECT_EQ(stories.at(2).at("id"), "display-status-badge--long-text");
  EXPECT_EQ(stories.at(2).at("component"), "display-status-badge");
  EXPECT_EQ(stories.at(2).at("hasPlay"), true);
}

TEST_F(DiscoveryToolsTest, DescribesAStory) {
  const Json info = Structured("get_story", {{"story", "display-status-badge--long-text"}});
  EXPECT_EQ(info.at("path"), "Display/Status badge/Long text");
  EXPECT_EQ(info.at("modes"), Json::parse(R"(["dark", "light,compact"])"));
  EXPECT_EQ(info.at("budget"), Json::parse(R"({"maxVertices": 2000})"));
  EXPECT_EQ(info.at("snapshot").at("threshold"), 0.2);
  EXPECT_EQ(info.at("args").at("maxWidth"), 120.0);
  EXPECT_EQ(info.at("schema").at("type"), "object");
  EXPECT_EQ(Ids(info.at("siblings")), (std::vector<std::string>{"display-status-badge--default",
                                                                "display-status-badge--warning"}));
}

TEST_F(DiscoveryToolsTest, NamesTheClosestStoryForATypo) {
  const Json error = ToolErrorOf("get_story", {{"story", "layout-crad--default"}});
  EXPECT_EQ(error.at("code"), "not_found");
  EXPECT_NE(error.at("message").get<std::string>().find("layout-card--default"), std::string::npos)
      << error.dump();
}

TEST_F(DiscoveryToolsTest, RefusesMissingEmptyAndMisspeltArguments) {
  EXPECT_EQ(ToolErrorOf("get_story").at("context"), "/story");
  EXPECT_EQ(ToolErrorOf("get_story", {{"story", ""}}).at("code"), "invalid_argument");
  EXPECT_EQ(ToolErrorOf("get_story", {{"story", 7}}).at("context"), "/story");
  const Json misspelt = ToolErrorOf("list_stories", {{"fitler", "*"}});
  EXPECT_NE(misspelt.at("message").get<std::string>().find("filter"), std::string::npos)
      << misspelt.dump();
}

}  // namespace
}  // namespace dsb::mcp_tools
