#include <algorithm>
#include <ios>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/base/strings.h"
#include "dsb/cli/cli.h"
#include "dsb/version.h"

#include "cli_harness.h"
#include "gui_launcher.h"
#include "support/fixture_storybook.h"

namespace dsb::cli {
namespace {

Json Request(int id, std::string_view method, Json params = Json::object()) {
  return {{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", std::move(params)}};
}

std::string Lines(const std::vector<Json>& messages) {
  std::string text;
  for (const Json& message : messages) {
    text += message.dump() + "\n";
  }
  return text;
}

std::string Initialize() {
  return Lines({Request(1, "initialize",
                        {{"protocolVersion", "2025-06-18"},
                         {"capabilities", Json::object()},
                         {"clientInfo", {{"name", "test"}, {"version", "1"}}}}),
                {{"jsonrpc", "2.0"}, {"method", "notifications/initialized"}}});
}

Json CallTool(int id, std::string_view name, Json arguments = Json::object()) {
  return Request(id, "tools/call", {{"name", name}, {"arguments", std::move(arguments)}});
}

// Every line of stdout as JSON; the test fails on a line that is not a JSON-RPC message.
std::vector<Json> Replies(const std::string& out) {
  std::vector<Json> replies;
  for (const std::string_view line : Split(out, '\n')) {
    if (line.empty()) {
      continue;
    }
    const Expected<Json> reply = ParseJson(line);
    if (!reply || reply->value("jsonrpc", "") != "2.0") {
      ADD_FAILURE() << "not a protocol line: " << line;
      continue;
    }
    replies.push_back(*reply);
  }
  return replies;
}

std::vector<std::string> ToolNames(const Json& tools_list) {
  std::vector<std::string> names;
  for (const Json& tool : tools_list.at("result").at("tools")) {
    names.push_back(tool.at("name").get<std::string>());
  }
  return names;
}

class CliMcpCommandTest : public ::testing::Test {
 protected:
  testing::CliHarness cli_;
};

TEST_F(CliMcpCommandTest, ServesTheStorybookUntilTheInputEnds) {
  const testing::CliRun run = cli_.RunWithInput(
      {"mcp", "--no-supervisor"},
      Initialize() + Lines({CallTool(2, "list_stories", {{"filter", "layout-*"}})}));
  EXPECT_EQ(run.exit_code, 0) << run.err;
  const std::vector<Json> replies = Replies(run.out);
  ASSERT_EQ(replies.size(), 2U) << run.out;
  const Json& hello = replies[0].at("result");
  EXPECT_EQ(hello.at("serverInfo").at("name"), "dearstorybook");
  EXPECT_EQ(hello.at("serverInfo").at("title"), "storybook (DearStorybook)");
  EXPECT_EQ(hello.at("serverInfo").at("version"), std::string(kVersion));
  EXPECT_EQ(replies[1].at("result").at("structuredContent").at("stories").at(0).at("id"),
            "layout-card--default");
}

TEST_F(CliMcpCommandTest, TellsTheModelWhereToStart) {
  const testing::CliRun run =
      cli_.RunWithInput({"mcp", "--no-supervisor"}, Initialize(), {.name = "demo_storybook"});
  const std::string instructions =
      Replies(run.out).at(0).at("result").at("instructions").get<std::string>();
  EXPECT_TRUE(
      instructions.starts_with("This server is the visual workbench of the "
                               "demo_storybook storybook"))
      << instructions;
  EXPECT_NE(instructions.find("dsb://conventions"), std::string::npos) << instructions;
  EXPECT_NE(instructions.find("`demo_storybook test --update-baselines`"), std::string::npos)
      << instructions;
}

TEST_F(CliMcpCommandTest, OffersTheWriteToolsOnlyWhenAllowed) {
  const std::string input = Lines({Request(1, "tools/list")});
  const std::vector<std::string> read_only =
      ToolNames(Replies(cli_.RunWithInput({"mcp", "--no-supervisor"}, input).out).at(0));
  const testing::CliRun writable =
      cli_.RunWithInput({"mcp", "--no-supervisor", "--allow-write"}, input);
  const std::vector<std::string> names = ToolNames(Replies(writable.out).at(0));
  for (const char* const tool : {"accept_baseline", "save_story"}) {
    EXPECT_EQ(std::ranges::count(read_only, tool), 0) << tool;
    EXPECT_EQ(std::ranges::count(names, tool), 1) << tool;
  }
  const Json hello =
      Replies(cli_.RunWithInput({"mcp", "--no-supervisor", "--allow-write"}, Initialize()).out)
          .at(0);
  EXPECT_NE(hello.at("result").at("instructions").get<std::string>().find("Writing is allowed"),
            std::string::npos);
}

TEST_F(CliMcpCommandTest, OffersOpenInGuiOnlyWhereTheBuildHasAWindow) {
  const std::vector<std::string> names = ToolNames(
      Replies(cli_.RunWithInput({"mcp", "--no-supervisor"}, Lines({Request(1, "tools/list")})).out)
          .at(0));
  EXPECT_EQ(std::ranges::count(names, "open_in_gui"), HasWindow() ? 1 : 0);
}

TEST_F(CliMcpCommandTest, LogsToStderrAndToGetLogs) {
  const testing::CliRun run = cli_.RunWithInput(
      {"mcp", "--no-supervisor"}, Lines({CallTool(1, "get_logs", {{"minLevel", "info"}})}));
  EXPECT_NE(run.err.find("[info] mcp: dearstorybook "), std::string::npos) << run.err;
  const Json logs = Replies(run.out).at(0).at("result").at("structuredContent");
  ASSERT_FALSE(logs.at("entries").empty());
  EXPECT_NE(logs.at("entries").at(0).at("message").get<std::string>().find("is serving MCP"),
            std::string::npos)
      << logs.dump();
}

TEST_F(CliMcpCommandTest, AnswersMalformedLinesAndKeepsServing) {
  const testing::CliRun run =
      cli_.RunWithInput({"mcp", "--no-supervisor"}, "{not json\n" + Lines({Request(2, "ping")}));
  EXPECT_EQ(run.exit_code, 0);
  const std::vector<Json> replies = Replies(run.out);
  ASSERT_EQ(replies.size(), 2U);
  EXPECT_EQ(replies[0].at("error").at("code"), -32700);
  EXPECT_EQ(replies[1].at("id"), 2);
}

TEST_F(CliMcpCommandTest, EndsQuietlyWithoutInput) {
  const testing::CliRun run = cli_.RunWithInput({"mcp", "--no-supervisor"}, "");
  EXPECT_EQ(run.exit_code, 0) << run.err;
  EXPECT_EQ(run.out, "");
}

TEST_F(CliMcpCommandTest, FailsWhenTheRepliesCannotBeWritten) {
  const dsb::testing::FixtureStorybook stories;
  std::istringstream in(Lines({Request(1, "ping")}));
  std::ostringstream out;
  out.setstate(std::ios::badbit);
  std::ostringstream err;
  const int code =
      RunCli(std::vector<std::string>{"mcp", "--no-supervisor"}, stories.Get(),
             {.name = "storybook"}, {.in = &in, .out = &out, .err = &err, .working_dir = "."});
  EXPECT_EQ(code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(err.str().find("error: "), std::string::npos) << err.str();
}

// In-process tests only: a supervised mcp would start this test program as its worker. The
// supervisor itself is tested in dsb_mcp_tests and, with the real program, in Mcp.stdio.
TEST_F(CliMcpCommandTest, ListsReloadOnlyInTheSupervisorsWorker) {
  const std::string input = Lines({Request(1, "tools/list")});
  const std::vector<std::string> in_process =
      ToolNames(Replies(cli_.RunWithInput({"mcp", "--no-supervisor"}, input).out).at(0));
  EXPECT_EQ(std::ranges::count(in_process, "reload"), 0);
  const std::vector<std::string> worker =
      ToolNames(Replies(cli_.RunWithInput({"mcp", "--worker"}, input).out).at(0));
  EXPECT_EQ(std::ranges::count(worker, "reload"), 1);
}

TEST_F(CliMcpCommandTest, RefusesArguments) {
  EXPECT_EQ(cli_.RunWithInput({"mcp", "--no-supervisor", "now"}, "").exit_code,
            ToInt(ExitCode::kUsage));
}

}  // namespace
}  // namespace dsb::cli
