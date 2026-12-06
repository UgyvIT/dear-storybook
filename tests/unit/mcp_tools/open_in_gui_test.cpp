// open_in_gui with a launcher that records the command instead of starting it: no test opens a
// window. The tool is offered only where a window exists, starts the storybook's own gui
// command, and refuses before starting anything what the window could not open.

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/process.h"

#include "support/mcp_client.h"
#include "workbench_server.h"

namespace dsb::mcp_tools {
namespace {

using testing::WorkbenchServerTest;
using Args = std::vector<std::string>;

// What the launcher was asked to start, and what it answers.
struct Launches {
  std::vector<ProcessSpec> specs;
  Expected<int> answer = 4242;
};

WorkbenchToolOptions WithWindow(const std::shared_ptr<Launches>& launches) {
  return {.gui = GuiLauncher{.executable = "/opt/storybook/demo",
                             .options = {"--config", "ci.json"},
                             .spawn = [launches](const ProcessSpec& spec) {
                               launches->specs.push_back(spec);
                               return launches->answer;
                             }}};
}

class OpenInGuiTest : public WorkbenchServerTest {
 protected:
  explicit OpenInGuiTest(std::shared_ptr<Launches> launches = std::make_shared<Launches>())
      : WorkbenchServerTest(WithWindow(launches)), launches_(std::move(launches)) {}

  // The arguments of the only command started; the test fails if there was not exactly one.
  [[nodiscard]] Args StartedArgs() const {
    EXPECT_EQ(launches_->specs.size(), 1U);
    if (launches_->specs.empty()) {
      return {};
    }
    EXPECT_EQ(launches_->specs.front().program, "/opt/storybook/demo");
    return launches_->specs.front().args;
  }

  std::shared_ptr<Launches> launches_;
};

class WithoutWindowTest : public WorkbenchServerTest {};

TEST_F(WithoutWindowTest, IsNotOffered) {
  EXPECT_TRUE(ListedTool("open_in_gui").is_null());
  EXPECT_EQ(WorkbenchInstructions({}).find("open_in_gui"), std::string::npos);
}

TEST_F(OpenInGuiTest, SaysEachCallOpensAnotherWindow) {
  EXPECT_EQ(ListedTool("open_in_gui").at("annotations"),
            Json::parse(R"({"readOnlyHint": false, "destructiveHint": false,
                "idempotentHint": false, "openWorldHint": false})"));
}

TEST_F(OpenInGuiTest, StartsTheGuiCommandAtTheStoryInTheCanonicalMode) {
  const Json result = Structured("open_in_gui", {{"story", "display-status-badge--default"},
                                                 {"mode", "150,LIGHT"},
                                                 {"args", {{"text", "Hello"}}}});
  EXPECT_EQ(result, (Json{{"pid", 4242},
                          {"story", "display-status-badge--default"},
                          {"mode", "light,normal,150"},
                          {"args", {{"text", "Hello"}}}}));
  EXPECT_EQ(StartedArgs(),
            (Args{"gui", "--story", "display-status-badge--default", "--mode", "light,normal,150",
                  "--args", R"({"text":"Hello"})", "--config", "ci.json"}));
}

TEST_F(OpenInGuiTest, KeepsTheStorysArgsAndTheDefaultModeWhenNoneAreGiven) {
  const Json result = Structured("open_in_gui", {{"story", "layout-card--default"}});
  EXPECT_EQ(result.at("args"), Json::object());
  EXPECT_EQ(StartedArgs(), (Args{"gui", "--story", "layout-card--default", "--mode",
                                 "dark,normal,100", "--config", "ci.json"}));
}

TEST_F(OpenInGuiTest, RefusesWhatTheWindowCouldNotOpenAndStartsNothing) {
  const Json unknown = ToolErrorOf("open_in_gui", {{"story", "display-status-badge--defualt"}});
  EXPECT_NE(unknown.at("message").get<std::string>().find("display-status-badge--default"),
            std::string::npos)
      << unknown.dump();
  const Json mode =
      ToolErrorOf("open_in_gui", {{"story", "layout-card--default"}, {"mode", "sepia"}});
  EXPECT_EQ(mode.at("code"), "invalid_argument");
  const Json args = ToolErrorOf(
      "open_in_gui", {{"story", "display-status-badge--default"}, {"args", {{"text", 5}}}});
  EXPECT_NE(args.at("message").get<std::string>().find("text"), std::string::npos) << args.dump();
  const Json not_object = ToolErrorOf(
      "open_in_gui", {{"story", "display-status-badge--default"}, {"args", "text=Hello"}});
  EXPECT_EQ(not_object.at("code"), "invalid_argument");
  EXPECT_TRUE(launches_->specs.empty());
}

TEST_F(OpenInGuiTest, ReportsAWindowThatCouldNotStart) {
  launches_->answer = Unexpected(
      Error{.code = ErrorCode::kNotFound, .message = "Cannot run '/opt/storybook/demo'"});
  const Json error = ToolErrorOf("open_in_gui", {{"story", "layout-card--default"}});
  EXPECT_EQ(error.at("code"), "not_found");
  EXPECT_EQ(error.at("message"), "Cannot run '/opt/storybook/demo'");
}

TEST_F(OpenInGuiTest, IsNamedInTheInstructionsAndTheSkill) {
  EXPECT_NE(WorkbenchInstructions(WithWindow(launches_)).find("open_in_gui"), std::string::npos);
  const Json skill =
      mcp::testing::Call(Server(), "resources/read", {{"uri", "skill://dearstorybook/SKILL.md"}});
  EXPECT_NE(skill.at("contents").at(0).at("text").get<std::string>().find("**open_in_gui**"),
            std::string::npos);
}

}  // namespace
}  // namespace dsb::mcp_tools
