// The MCP server end to end over the real demo storybook, in process: discovery, a story with
// its per-story modes, a render that decodes, and a test run against the committed baselines.

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/base64.h"
#include "dsb/base/json.h"
#include "dsb/core/host_adapter.h"
#include "dsb/core/registry.h"
#include "dsb/image/png.h"
#include "dsb/mcp/server.h"
#include "dsb/mcp_tools/workbench_tools.h"
#include "dsb/services/project_config.h"
#include "dsb/services/workbench_service.h"

#include "support/expected_access.h"
#include "support/mcp_client.h"
#include "support/temp_dir.h"

namespace {

using dsb::Json;

// The repository's own config, with test artifacts in `output` and saving stories turned off.
dsb::services::ProjectConfig DemoProject(const std::filesystem::path& output) {
  // Throws, which ends the test, where the tests would otherwise run against a default config.
  dsb::services::ProjectConfig project =
      dsb::testing::ValueOf(dsb::services::LoadProjectConfig({.explicit_path = DEMO_CONFIG_FILE}));
  project.output_dir = output;
  project.stories_dir.clear();
  return project;
}

class DemoMcpTest : public ::testing::Test {
 protected:
  DemoMcpTest()
      : service_(dsb::Registry::Global(), dsb::CreateHostAdapter(), DemoProject(temp_.Path())),
        server_(dsb::mcp::testing::TestServerInfo()) {
    const dsb::Expected<void> registered =
        dsb::mcp_tools::RegisterWorkbench(server_, service_, {.program = "demo_storybook"});
    if (!registered) {
      throw std::runtime_error("registering the tools failed: " + registered.error().ToString());
    }
  }

  [[nodiscard]] Json CallTool(std::string_view name, Json arguments = Json::object()) {
    return dsb::mcp::testing::Call(server_, "tools/call",
                                   {{"name", name}, {"arguments", std::move(arguments)}});
  }

  // The structured result of a call that must succeed.
  [[nodiscard]] Json Structured(std::string_view name, Json arguments = Json::object()) {
    const Json result = CallTool(name, std::move(arguments));
    EXPECT_FALSE(result.value("isError", false)) << result.dump(2);
    return result.value("structuredContent", Json());
  }

  [[nodiscard]] std::vector<std::string> ToolNames() {
    std::vector<std::string> names;
    const Json listed = dsb::mcp::testing::Call(server_, "tools/list");
    for (const Json& tool : listed.at("tools")) {
      names.push_back(tool.at("name").get<std::string>());
    }
    return names;
  }

  dsb::testing::TempDir temp_;
  dsb::services::WorkbenchService service_;
  dsb::mcp::Server server_;
};

TEST_F(DemoMcpTest, ListsTheDemoComponentsAndTheirStories) {
  EXPECT_EQ(Structured("list_components").at("components").size(),
            dsb::Registry::Global().Components().size());
  const Json stories = Structured("list_stories", {{"filter", "data-*"}}).at("stories");
  ASSERT_EQ(stories.size(), 7U);
  EXPECT_EQ(stories.at(0).at("id"), "data-data-table--ten-rows");
}

TEST_F(DemoMcpTest, GetsAStoryWithItsOwnModes) {
  const Json story = Structured("get_story", {{"story", "data-data-table--phone-viewport"}});
  EXPECT_EQ(story.at("modes"), Json({"dark,phone", "light,phone"}));
  EXPECT_TRUE(story.at("args").contains("columns"));
}

TEST_F(DemoMcpTest, RendersAStoryAsAPng) {
  const Json result = CallTool("render", {{"story", "layout-card--elevated"}, {"mode", "light"}});
  ASSERT_FALSE(result.value("isError", false)) << result.dump(2);
  int images = 0;
  for (const Json& block : result.at("content")) {
    if (block.at("type") != "image") {
      continue;
    }
    ++images;
    const auto bytes = dsb::base64::Decode(block.at("data").get<std::string>());
    ASSERT_TRUE(bytes);
    const auto image = dsb::DecodePng(*bytes);
    ASSERT_TRUE(image);
    EXPECT_EQ(result.at("structuredContent").at("image"),
              Json({{"width", image->Width()}, {"height", image->Height()}}));
  }
  EXPECT_EQ(images, 1);
}

// The determinism proof in miniature: a fresh process renders the feedback components exactly
// as the committed baselines show them, in every default mode.
TEST_F(DemoMcpTest, PassesTheCommittedBaselines) {
  const Json summary = Structured("run_tests", {{"filter", "feedback-*"}});
  EXPECT_EQ(summary.at("succeeded"), true) << summary.dump(2);
  EXPECT_GT(summary.at("total").get<int>(), 0);
  EXPECT_EQ(summary.at("passed"), summary.at("total"));
}

TEST_F(DemoMcpTest, HidesTheWriteToolsWithoutTheFlag) {
  const std::vector<std::string> names = ToolNames();
  EXPECT_NE(std::ranges::find(names, "run_tests"), names.end());
  EXPECT_EQ(std::ranges::find(names, "accept_baseline"), names.end());
  EXPECT_EQ(std::ranges::find(names, "save_story"), names.end());
}

}  // namespace
