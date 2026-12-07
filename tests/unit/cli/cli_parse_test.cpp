#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/cli/cli.h"

#include "cli_parser.h"
#include "gui_launcher.h"

namespace dsb::cli {
namespace {

ParseOutcome Parse(const std::vector<std::string>& args) {
  return ParseCommandLine(args, "storybook");
}

// The parsed command line; the test fails if parsing did not produce one.
CommandLine Parsed(const std::vector<std::string>& args) {
  const ParseOutcome outcome = Parse(args);
  if (!outcome.command_line) {
    ADD_FAILURE() << "exit " << outcome.exit_code << ": " << outcome.err;
    return {};
  }
  return *outcome.command_line;
}

TEST(CliParse, ReadsListWithItsDefaults) {
  EXPECT_EQ(Parsed({"list"}), (CommandLine{.global = {}, .command = ListCommand{}}));
}

TEST(CliParse, ReadsEveryListOption) {
  EXPECT_EQ(Parsed({"list", "--filter", "Display/*", "--components", "--json"}).command,
            Command(ListCommand{.filter = "Display/*", .components = true, .json = true}));
}

TEST(CliParse, ReadsSchemaWithItsOutput) {
  EXPECT_EQ(Parsed({"schema", "display-status-badge", "-o", "badge.json"}).command,
            Command(SchemaCommand{.id = "display-status-badge", .output = "badge.json"}));
  EXPECT_EQ(Parsed({"schema", "layout-card", "--output=-"}).command,
            Command(SchemaCommand{.id = "layout-card", .output = "-"}));
}

TEST(CliParse, ReadsDocs) {
  EXPECT_EQ(Parsed({"docs", "layout-card", "-o", "card.md"}).command,
            Command(DocsCommand{.id = "layout-card", .output = "card.md"}));
}

TEST(CliParse, ReadsShotWithItsDefaults) {
  EXPECT_EQ(Parsed({"shot", "layout-card--default"}).command,
            Command(ShotCommand{.story = "layout-card--default"}));
}

TEST(CliParse, ReadsEveryShotOption) {
  EXPECT_EQ(Parsed({"shot", "layout-card--default", "--mode", "light,150", "--args", "@a.json",
                    "--state", "hover,focus", "--viewport", "phone", "--background", "sunken", "-o",
                    "card.png", "--metrics", "card.json"})
                .command,
            Command(ShotCommand{.story = "layout-card--default",
                                .mode = "light,150",
                                .args = "@a.json",
                                .state = "hover,focus",
                                .viewport = "phone",
                                .background = "sunken",
                                .output = "card.png",
                                .metrics = "card.json"}));
}

TEST(CliParse, AcceptsGlobalOptionsBeforeAndAfterTheCommand) {
  const GlobalOptions expected{.config = "ci.json", .snapshots = "snaps", .log_level = "debug"};
  EXPECT_EQ(Parsed({"--config", "ci.json", "--snapshots", "snaps", "--log-level", "debug", "list"})
                .global,
            expected);
  EXPECT_EQ(
      Parsed({"list", "--config", "ci.json", "--snapshots=snaps", "--log-level=debug"}).global,
      expected);
}

TEST(CliParse, PrintsTheVersion) {
  const ParseOutcome outcome = Parse({"--version"});
  EXPECT_FALSE(outcome.command_line.has_value());
  EXPECT_EQ(outcome.exit_code, 0);
  EXPECT_TRUE(outcome.out.starts_with("storybook 0.")) << outcome.out;
}

TEST(CliParse, PrintsHelpWithTheCommands) {
  const ParseOutcome outcome = Parse({"--help"});
  EXPECT_EQ(outcome.exit_code, 0);
  EXPECT_NE(outcome.out.find("list"), std::string::npos) << outcome.out;
  EXPECT_NE(outcome.out.find("schema"), std::string::npos);
  EXPECT_NE(outcome.out.find("--config"), std::string::npos);
}

TEST(CliParse, PrintsTheHelpOfACommand) {
  const ParseOutcome outcome = Parse({"list", "--help"});
  EXPECT_EQ(outcome.exit_code, 0);
  EXPECT_NE(outcome.out.find("--components"), std::string::npos) << outcome.out;
}

// The root's footer is about running without a command; CLI11 used to copy it into every
// command's help.
TEST(CliParse, KeepsTheRootsFooterOutOfTheHelpOfACommand) {
  EXPECT_EQ(Parse({"--help"}).out.find("Without a command") != std::string::npos, HasWindow());
  EXPECT_EQ(Parse({"shot", "--help"}).out.find("Without a command"), std::string::npos);
}

TEST(CliParse, ReadsMcpSupervisedByDefault) {
  EXPECT_EQ(Parsed({"mcp"}).command, Command(McpCommand{}));
  EXPECT_EQ(Parsed({"mcp", "--no-supervisor", "--allow-write"}).command,
            Command(McpCommand{.allow_write = true, .no_supervisor = true}));
  EXPECT_EQ(Parsed({"mcp", "--worker"}).command, Command(McpCommand{.worker = true}));
}

TEST(CliParse, HidesTheWorkerFlagFromTheHelp) {
  const ParseOutcome outcome = Parse({"mcp", "--help"});
  EXPECT_NE(outcome.out.find("--no-supervisor"), std::string::npos) << outcome.out;
  EXPECT_EQ(outcome.out.find("--worker"), std::string::npos) << outcome.out;
}

// screenshot-ui restores no settings, so it never opens the story the workbench last showed.
TEST(CliParse, TellsWhichStoryGuiAndScreenshotUiOpenByDefault) {
  EXPECT_NE(Parse({"gui", "--help"}).out.find("the one open when"), std::string::npos);
  const std::string shot = Parse({"screenshot-ui", "--help"}).out;
  EXPECT_NE(shot.find("default: the first story"), std::string::npos) << shot;
  EXPECT_EQ(shot.find("the one open when"), std::string::npos) << shot;
}

TEST(CliParse, ReadsScreenshotUiWithItsDefaults) {
  EXPECT_EQ(Parsed({"screenshot-ui", "-o", "ui.png"}).command,
            Command(ScreenshotUiCommand{.output = "ui.png"}));
}

TEST(CliParse, ReadsEveryScreenshotUiOption) {
  EXPECT_EQ(
      Parsed({"screenshot-ui", "--story", "layout-card--default", "--mode", "light", "--args", "{}",
              "--size", "800x600", "--theme", "light", "--scale", "2", "--output", "ui.png"})
          .command,
      Command(ScreenshotUiCommand{.story = "layout-card--default",
                                  .mode = "light",
                                  .args = "{}",
                                  .size = "800x600",
                                  .theme = "light",
                                  .scale = 2.0F,
                                  .output = "ui.png"}));
}

TEST(CliParse, HidesScreenshotUiFromTheHelp) {
  const ParseOutcome outcome = Parse({"--help"});
  EXPECT_EQ(outcome.out.find("screenshot-ui"), std::string::npos) << outcome.out;
}

TEST(CliParse, ReadsTestWithItsDefaults) {
  EXPECT_EQ(Parsed({"test"}).command, Command(TestCommand{}));
}

TEST(CliParse, ReadsEveryTestOption) {
  EXPECT_EQ(Parsed({"test",
                    "--filter",
                    "Display/*",
                    "--modes",
                    "dark,light",
                    "--modes",
                    "light,compact;dark,150",
                    "--theme",
                    "dark",
                    "--accent",
                    "teal",
                    "--density",
                    "compact,normal",
                    "--locale",
                    "hu",
                    "--scale",
                    "100,150",
                    "--viewport",
                    "phone",
                    "--kinds",
                    "snapshot",
                    "--update-baselines",
                    "--fail-fast",
                    "--junit",
                    "junit.xml",
                    "--html",
                    "report",
                    "--out",
                    "evidence",
                    "--json"})
                .command,
            Command(TestCommand{.filter = "Display/*",
                                .modes = {"dark,light", "light,compact;dark,150"},
                                .axes = {.themes = "dark",
                                         .accents = "teal",
                                         .densities = "compact,normal",
                                         .locales = "hu",
                                         .scales = "100,150",
                                         .viewports = "phone"},
                                .kinds = {"snapshot"},
                                .update_baselines = true,
                                .fail_fast = true,
                                .junit = "junit.xml",
                                .html = "report",
                                .out = "evidence",
                                .json = true}));
}

TEST(CliParse, SplitsTheTestKindsAtCommas) {
  EXPECT_EQ(std::get<TestCommand>(Parsed({"test", "--kinds", "smoke,snapshot"}).command).kinds,
            (std::vector<std::string>{"smoke", "snapshot"}));
}

TEST(CliParse, AcceptsGlobalOptionsAfterTheTestCommand) {
  const CommandLine line = Parsed({"test", "--snapshots", "baselines", "--kinds", "smoke"});
  EXPECT_EQ(line.global.snapshots, "baselines");
  EXPECT_EQ(std::get<TestCommand>(line.command).kinds, (std::vector<std::string>{"smoke"}));
}

TEST(CliParse, OpensTheWorkbenchWithoutACommandWhereTheBuildHasAWindow) {
  if (!HasWindow()) {
    const ParseOutcome outcome = Parse({"--config", "project.json"});
    EXPECT_FALSE(outcome.command_line.has_value());
    EXPECT_EQ(outcome.exit_code, ToInt(ExitCode::kUsage));
    return;
  }
  EXPECT_EQ(Parsed({"--config", "project.json"}),
            (CommandLine{.global = {.config = "project.json"}, .command = GuiCommand{}}));
}

class CliUsageError : public ::testing::TestWithParam<std::vector<std::string>> {};

TEST_P(CliUsageError, ExitsWithTheUsageCode) {
  const ParseOutcome outcome = Parse(GetParam());
  EXPECT_FALSE(outcome.command_line.has_value());
  EXPECT_EQ(outcome.exit_code, ToInt(ExitCode::kUsage));
  EXPECT_FALSE(outcome.err.empty());
}

INSTANTIATE_TEST_SUITE_P(
    CliParse, CliUsageError,
    ::testing::Values(std::vector<std::string>{"lsit"},                         // unknown command
                      std::vector<std::string>{"list", "--colour"},             // unknown option
                      std::vector<std::string>{"schema"},                       // missing id
                      std::vector<std::string>{"list", "--filter"},             // missing value
                      std::vector<std::string>{"--log-level", "loud", "list"},  // bad level
                      std::vector<std::string>{"test", "--kinds", "pixels"},    // bad kind
                      std::vector<std::string>{"test", "--modes", "dark", "light"},  // 2 values
                      std::vector<std::string>{"test", "--modes"},  // missing expression
                      std::vector<std::string>{"screenshot-ui"},    // missing output
                      std::vector<std::string>{"screenshot-ui", "-o", "a.png", "--theme",
                                               "sepia"},  // bad theme
                      // An empty path used to pass for the option not given, such as
                      // --config "$CFG" with CFG unset, which then took another project's.
                      std::vector<std::string>{"list", "--config", ""},
                      std::vector<std::string>{"list", "--snapshots="},
                      std::vector<std::string>{"shot", "id", "-o", ""},
                      std::vector<std::string>{"shot", "id", "--metrics", ""},
                      std::vector<std::string>{"docs", "id", "-o", ""},
                      std::vector<std::string>{"schema", "id", "-o", ""},
                      std::vector<std::string>{"test", "--junit", ""},
                      std::vector<std::string>{"test", "--html", ""},
                      std::vector<std::string>{"test", "--out", ""},
                      std::vector<std::string>{"screenshot-ui", "-o", ""}));

}  // namespace
}  // namespace dsb::cli
