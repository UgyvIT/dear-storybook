#include <filesystem>
#include <string>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/file_io.h"
#include "dsb/mcp/json_rpc.h"

#include "support/mcp_client.h"
#include "workbench_server.h"

namespace dsb::mcp_tools {
namespace {

using testing::WorkbenchServerTest;

class WriteToolsTest : public WorkbenchServerTest {
 protected:
  WriteToolsTest() : WorkbenchServerTest({.allow_write = true}) {}

  [[nodiscard]] std::string StoryFileText() const {
    return ReadTextFile(StoryFile()).value_or(std::string("<unreadable>"));
  }
};

class ReadOnlyServerTest : public WorkbenchServerTest {};

const Json& WaitingAgain() {
  static const Json kArguments = {{"story", "display-status-badge--warning"},
                                  {"name", "Waiting again"},
                                  {"args", {{"text", "Truck delayed"}}}};
  return kArguments;
}

TEST_F(ReadOnlyServerTest, HidesTheWriteTools) {
  EXPECT_TRUE(ListedTool("accept_baseline").is_null());
  EXPECT_TRUE(ListedTool("save_story").is_null());
  const Json error = mcp::testing::CallError(
      Server(), "tools/call",
      {{"name", "accept_baseline"},
       {"arguments", {{"story", "layout-card--default"}, {"mode", "dark"}}}});
  EXPECT_EQ(error.at("code"), mcp::kInvalidParams);
  EXPECT_FALSE(std::filesystem::exists(ProjectRoot() / "snapshots"));
}

TEST_F(ReadOnlyServerTest, TellsHowTheUserAcceptsBaselines) {
  EXPECT_NE(ListedTool("run_tests")
                .at("description")
                .get<std::string>()
                .find("dearstorybook test --update-baselines"),
            std::string::npos);
}

TEST_F(WriteToolsTest, ListsTheWriteToolsLastWithTheirHints) {
  const Json tools = ListedTools();
  ASSERT_GE(tools.size(), 2U);
  EXPECT_EQ(tools.at(tools.size() - 2).at("name"), "accept_baseline");
  EXPECT_EQ(tools.back().at("name"), "save_story");
  EXPECT_EQ(ListedTool("accept_baseline").at("annotations").at("destructiveHint"), true);
  EXPECT_EQ(ListedTool("save_story").at("annotations"),
            Json::parse(R"({"readOnlyHint": false, "destructiveHint": false,
                "idempotentHint": false, "openWorldHint": false})"));
  EXPECT_NE(ListedTool("run_tests")
                .at("description")
                .get<std::string>()
                .find("accept an intended change with accept_baseline"),
            std::string::npos);
}

TEST_F(WriteToolsTest, AcceptsABaselineTheTestThenPasses) {
  const Json accepted =
      Structured("accept_baseline", {{"story", "layout-card--default"}, {"mode", "light"}});
  EXPECT_EQ(accepted.at("mode"), "light,normal,100");
  EXPECT_EQ(accepted.at("hadBaseline"), false);
  EXPECT_EQ(accepted.at("changed"), true);
  EXPECT_TRUE(std::filesystem::exists(accepted.at("path").get<std::string>()));
  const Json summary = Structured(
      "run_tests", {{"filter", "layout-*"}, {"modes", {"light"}}, {"kinds", {"snapshot"}}});
  EXPECT_EQ(summary.at("passed"), 1);
  const Json again =
      Structured("accept_baseline", {{"story", "layout-card--default"}, {"mode", "light"}});
  EXPECT_EQ(again.at("hadBaseline"), true);
  EXPECT_EQ(again.at("changed"), false);
}

TEST_F(WriteToolsTest, AcceptsOneModeAtATime) {
  EXPECT_EQ(ToolErrorOf("accept_baseline", {{"story", "layout-card--default"}}).at("context"),
            "/mode");
  EXPECT_EQ(ToolErrorOf("accept_baseline", {{"story", "layout-card--default"}, {"mode", ""}})
                .at("context"),
            "/mode");
}

TEST_F(WriteToolsTest, ReturnsTheCodeOfASavedStoryWithoutWriting) {
  const Json saved = Structured("save_story", WaitingAgain());
  EXPECT_EQ(saved.at("storyId"), "display-status-badge--waiting-again");
  EXPECT_TRUE(saved.at("code").get<std::string>().starts_with(
      "// dsb:saved-story display-status-badge--waiting-again\n"));
  EXPECT_NE(saved.at("code").get<std::string>().find("Truck delayed"), std::string::npos);
  EXPECT_EQ(saved.at("canApply"), true);
  EXPECT_EQ(saved.at("applied"), false);
  EXPECT_EQ(StoryFileText(), kStoryFileText);
}

TEST_F(WriteToolsTest, AppendsTheSavedStoryWhenAsked) {
  Json arguments = WaitingAgain();
  arguments["apply"] = true;
  const Json saved = Structured("save_story", arguments);
  EXPECT_EQ(saved.at("applied"), true);
  EXPECT_EQ(std::filesystem::path(saved.at("file").get<std::string>()),
            std::filesystem::canonical(StoryFile()));
  const std::string text = StoryFileText();
  EXPECT_TRUE(text.starts_with(kStoryFileText)) << text;
  EXPECT_TRUE(text.ends_with(saved.at("code").get<std::string>())) << text;
  EXPECT_NE(ToolErrorOf("save_story", arguments)
                .at("message")
                .get<std::string>()
                .find("already holds the saved story"),
            std::string::npos);
}

TEST_F(WriteToolsTest, RefusesANameTheComponentHas) {
  Json arguments = WaitingAgain();
  arguments["name"] = "Long text";
  const Json error = ToolErrorOf("save_story", arguments);
  EXPECT_EQ(error.at("code"), "invalid_argument");
  EXPECT_NE(error.at("message").get<std::string>().find("choose another name"), std::string::npos);
}

TEST_F(WriteToolsTest, RefusesWrongSaveArguments) {
  Json args = WaitingAgain();
  args["args"] = "loud";
  EXPECT_EQ(ToolErrorOf("save_story", args).at("context"), "/args");
  Json apply = WaitingAgain();
  apply["apply"] = "yes";
  EXPECT_EQ(ToolErrorOf("save_story", apply).at("context"), "/apply");
  EXPECT_EQ(ToolErrorOf("save_story", {{"story", "display-status-badge--warning"}}).at("context"),
            "/name");
  EXPECT_EQ(StoryFileText(), kStoryFileText);
}

}  // namespace
}  // namespace dsb::mcp_tools
