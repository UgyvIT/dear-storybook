// reload: listed by the supervisor's worker only, and served by the supervisor, which builds
// with CMake's command mode here and restarts through a counter instead of a worker.

#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/file_io.h"
#include "dsb/mcp/server.h"

#include "support/json_schema_check.h"
#include "support/mcp_client.h"
#include "tools.h"
#include "workbench_server.h"

namespace dsb::mcp_tools {
namespace {

using testing::WorkbenchServerTest;

class ReloadTest : public ::testing::Test {
 protected:
  // The result of calling reload in a supervisor whose project builds with `command`.
  Json Reload(std::vector<std::string> command) {
    services::ProjectConfig config = testing::TestProject(temp_.Path());
    config.build.command = std::move(command);
    const services::WorkbenchService service(stories_.Get(), nullptr, config);
    mcp::Server server(mcp::testing::TestServerInfo());
    const Expected<void> added = server.AddTool(ReloadTool(service, [this]() -> Expected<void> {
      ++restarts_;
      return restart_;
    }));
    EXPECT_TRUE(added);
    output_schema_ = mcp::testing::Call(server, "tools/list").at("tools").at(0).at("outputSchema");
    return mcp::testing::Call(server, "tools/call",
                              {{"name", "reload"}, {"arguments", Json::object()}});
  }

  // A build that fails as CMake does, naming the file and line.
  std::vector<std::string> FailingBuild() {
    const std::filesystem::path script = temp_.Path() / "fail.cmake";
    EXPECT_TRUE(WriteFileAtomic(script, "message(FATAL_ERROR \"boom\")\n"));
    return {DSB_CMAKE_COMMAND, "-P", script.string()};
  }

  // The structured value of an error result, which only its text block carries.
  static Json ErrorValue(const Json& result) {
    EXPECT_EQ(result.value("isError", false), true) << result.dump(2);
    return Json::parse(result.at("content").at(0).at("text").get<std::string>());
  }

  dsb::testing::TempDir temp_;
  dsb::testing::FixtureStorybook stories_{temp_.Path() / "stories" / "fixture.stories.cpp"};
  int restarts_ = 0;
  Expected<void> restart_;
  Json output_schema_;
};

TEST_F(ReloadTest, RestartsTheStorybookAfterABuildThatSucceeds) {
  const Json result = Reload({DSB_CMAKE_COMMAND, "-E", "echo", "ui/Badge.h:3:7: warning: unused"});
  ASSERT_FALSE(result.value("isError", false)) << result.dump(2);
  const Json& reload = result.at("structuredContent");
  EXPECT_TRUE(dsb::testing::MatchesSchema(reload, output_schema_));
  EXPECT_EQ(reload.at("built"), true);
  EXPECT_EQ(reload.at("restarted"), true);
  EXPECT_FALSE(reload.contains("outputTail"));
  EXPECT_EQ(reload.at("diagnostics"), Json::parse(R"([{"file": "ui/Badge.h", "line": 3,
      "column": 7, "severity": "warning", "message": "unused"}])"));
  EXPECT_EQ(restarts_, 1);
}

TEST_F(ReloadTest, KeepsTheStorybookAndListsTheDiagnosticsWhenTheBuildFails) {
  const Json reload = ErrorValue(Reload(FailingBuild()));
  EXPECT_TRUE(dsb::testing::MatchesSchema(reload, output_schema_));
  EXPECT_EQ(reload.at("built"), false);
  EXPECT_EQ(reload.at("restarted"), false);
  EXPECT_NE(reload.at("exitCode"), 0);
  ASSERT_EQ(reload.at("diagnostics").size(), 1U);
  const Json& diagnostic = reload.at("diagnostics").at(0);
  EXPECT_EQ(diagnostic.at("line"), 1);
  EXPECT_EQ(diagnostic.at("severity"), "error");
  EXPECT_EQ(diagnostic.at("message"), "boom");
  EXPECT_NE(reload.at("outputTail").get<std::string>().find("boom"), std::string::npos);
  EXPECT_EQ(restarts_, 0);
}

TEST_F(ReloadTest, SaysWhereToConfigureAMissingBuild) {
  const Json error = ErrorValue(Reload({})).at("error");
  EXPECT_EQ(error.at("code"), "failed_precondition");
  EXPECT_NE(error.at("message").get<std::string>().find("build.command"), std::string::npos);
  EXPECT_EQ(restarts_, 0);
}

TEST_F(ReloadTest, ReportsARestartThatFails) {
  restart_ = MakeError(ErrorCode::kIo, "no worker", "build/demo_storybook");
  const Json error = ErrorValue(Reload({DSB_CMAKE_COMMAND, "-E", "true"})).at("error");
  EXPECT_EQ(error.at("message"),
            "The build succeeded, but the storybook could not be restarted: no worker");
  EXPECT_EQ(error.value("context", ""), "build/demo_storybook");
}

TEST_F(ReloadTest, TakesNoArguments) {
  services::ProjectConfig config = testing::TestProject(temp_.Path());
  const services::WorkbenchService service(stories_.Get(), nullptr, config);
  mcp::Server server(mcp::testing::TestServerInfo());
  ASSERT_TRUE(server.AddTool(ReloadTool(service, [] { return Expected<void>(); })));
  const Json result = mcp::testing::Call(server, "tools/call",
                                         {{"name", "reload"}, {"arguments", {{"target", "all"}}}});
  EXPECT_EQ(ErrorValue(result).at("error").at("code"), "invalid_argument");
}

class UnsupervisedTest : public WorkbenchServerTest {};

TEST_F(UnsupervisedTest, DoesNotOfferReload) {
  EXPECT_TRUE(ListedTool("reload").is_null());
  EXPECT_EQ(WorkbenchInstructions({}).find("reload"), std::string::npos);
}

class SupervisedTest : public WorkbenchServerTest {
 protected:
  SupervisedTest() : WorkbenchServerTest({.supervised = true}) {}
};

TEST_F(SupervisedTest, ListsReloadButLeavesItToTheSupervisor) {
  const Json tool = ListedTool("reload");
  ASSERT_FALSE(tool.is_null());
  EXPECT_EQ(tool.at("annotations").at("readOnlyHint"), false);
  const Json error = ToolErrorOf("reload");
  EXPECT_NE(error.at("message").get<std::string>().find("supervisor"), std::string::npos);
}

TEST_F(SupervisedTest, TellsTheModelToReloadAfterChangingSource) {
  EXPECT_NE(WorkbenchInstructions({.supervised = true}).find("reload rebuilds"), std::string::npos);
  const auto text = [this](std::string_view file) {
    const Json read = mcp::testing::Call(Server(), "resources/read",
                                         {{"uri", "skill://dearstorybook/" + std::string(file)}});
    return read.at("contents").at(0).at("text").get<std::string>();
  };
  EXPECT_NE(text("SKILL.md").find("**reload**"), std::string::npos);
  EXPECT_NE(text("workflows/new-component.md").find("3. Call reload"), std::string::npos);
}

}  // namespace
}  // namespace dsb::mcp_tools
