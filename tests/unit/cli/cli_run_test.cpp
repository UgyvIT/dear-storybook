#include <ios>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/file_io.h"
#include "dsb/base/json.h"
#include "dsb/core/component.h"

#include "cli_harness.h"
#include "gui_launcher.h"
#include "support/golden.h"
#include "support/sample_components.h"

namespace dsb::cli {
namespace {

using dsb::testing::MatchesGolden;

class CliRunTest : public ::testing::Test {
 protected:
  testing::CliHarness cli_;
};

TEST_F(CliRunTest, ListsStoriesAsATable) {
  const testing::CliRun run = cli_.Run({"list"});
  EXPECT_EQ(run.exit_code, 0) << run.err;
  EXPECT_TRUE(MatchesGolden("cli/list.txt", run.out));
  EXPECT_EQ(run.err, "");
}

TEST_F(CliRunTest, ListsComponentsAsATable) {
  const testing::CliRun run = cli_.Run({"list", "--components"});
  EXPECT_EQ(run.exit_code, 0) << run.err;
  EXPECT_TRUE(MatchesGolden("cli/list_components.txt", run.out));
}

TEST_F(CliRunTest, ListsFilteredStoriesAsJson) {
  const testing::CliRun run = cli_.Run({"list", "--filter", "layout/*", "--json"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  const Json json = Json::parse(run.out);
  ASSERT_EQ(json.at("stories").size(), 1U);
  EXPECT_EQ(json.at("stories").at(0).at("id"), "layout-card--default");
}

TEST_F(CliRunTest, SaysWhenNothingMatches) {
  const testing::CliRun run = cli_.Run({"list", "--filter", "Forms/*"});
  EXPECT_EQ(run.exit_code, 0);
  EXPECT_TRUE(run.out.ends_with("0 stories\n")) << run.out;
}

TEST_F(CliRunTest, PrintsASchema) {
  const testing::CliRun run = cli_.Run({"schema", "layout-card"});
  EXPECT_EQ(run.exit_code, 0) << run.err;
  EXPECT_TRUE(MatchesGolden("cli/schema_card.json", run.out));
}

TEST_F(CliRunTest, WritesASchemaToAFile) {
  const testing::CliRun run = cli_.Run({"schema", "layout-card", "-o", "out/card.json"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  EXPECT_EQ(run.out, "");
  const Expected<std::string> written = ReadTextFile(cli_.WorkingDir() / "out" / "card.json");
  ASSERT_TRUE(written) << written.error().ToString();
  EXPECT_EQ(*written, cli_.Run({"schema", "layout-card"}).out);
}

TEST_F(CliRunTest, ExplainsAnUnknownId) {
  const testing::CliRun run = cli_.Run({"schema", "layout-crad"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_EQ(run.out, "");
  EXPECT_EQ(run.err,
            "error: Unknown story or component 'layout-crad'; did you mean 'layout-card'?\n");
}

TEST_F(CliRunTest, ReportsAnInvalidConfig) {
  ASSERT_TRUE(WriteFileAtomic(cli_.WorkingDir() / "dearstorybook.json", R"({"snapshotDirs": 1})"));
  const testing::CliRun run = cli_.Run({"list"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(run.err.find("snapshotDir"), std::string::npos) << run.err;
}

TEST_F(CliRunTest, ReportsAMissingExplicitConfig) {
  const testing::CliRun run = cli_.Run({"list", "--config", "nope.json"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(run.err.find("nope.json"), std::string::npos) << run.err;
}

TEST_F(CliRunTest, ExitsWithTheUsageCodeForABadCommandLine) {
  const testing::CliRun run = cli_.Run({"list", "--colour"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kUsage));
  EXPECT_NE(run.err.find("--colour"), std::string::npos) << run.err;
}

TEST_F(CliRunTest, NamesTheStorybookInTheVersion) {
  const testing::CliRun run = cli_.Run({"--version"}, {.name = "demo_storybook"});
  EXPECT_EQ(run.exit_code, 0);
  EXPECT_TRUE(run.out.starts_with("demo_storybook ")) << run.out;
}

TEST_F(CliRunTest, SaysTheWindowIsNotPartOfAHeadlessBuild) {
  if (HasWindow()) {
    GTEST_SKIP() << "this build has the window; Cli.GuiOpensAndCloses covers it";
  }
  const testing::CliRun run = cli_.Run({"gui"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kUnavailable));
  EXPECT_NE(run.err.find("built without the GUI"), std::string::npos) << run.err;
}

TEST(CliRegistration, RefusesToRunOnConflictingRegistrations) {
  Registry registry;
  {
    const ScopedRegistrationTarget target(registry);
    const auto draw = [](sample::BadgeProps& /*props*/, Ctx& /*ctx*/) {};
    const Component<sample::BadgeProps> first{.title = "Display/Badge", .render = draw};
    const Component<sample::BadgeProps> second{.title = "Display/Badge", .render = draw};
  }
  std::ostringstream out;
  std::ostringstream err;
  const int code =
      RunCli(std::vector<std::string>{"list"}, registry, {}, {.out = &out, .err = &err});
  EXPECT_EQ(code, ToInt(ExitCode::kRegistrationError));
  EXPECT_NE(err.str().find("display-badge"), std::string::npos) << err.str();
  EXPECT_EQ(out.str(), "");
}

// "list > /dev/full" used to leave nothing behind and still report success.
TEST(CliOutput, FailsWhenTheResultsCannotBeWritten) {
  Registry registry;
  std::ostringstream out;
  out.setstate(std::ios::badbit);
  std::ostringstream err;
  const int code =
      RunCli(std::vector<std::string>{"list"}, registry, {}, {.out = &out, .err = &err});
  EXPECT_EQ(code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(err.str().find("standard output"), std::string::npos) << err.str();
}

// Which of two adapters registers first depends on the link order, so the look of every story
// would too.
TEST(CliRegistration, RefusesToRunWithTwoHostAdapters) {
  const Registry registry;
  HostAdapterSlot adapters;
  const auto none = [] { return std::unique_ptr<HostAdapter>(); };
  adapters.Register("orbis::Adapter", none);
  adapters.Register("legacy::Adapter", none);
  std::ostringstream out;
  std::ostringstream err;
  const int code = RunCli(std::vector<std::string>{"list"}, registry, {},
                          {.out = &out, .err = &err, .adapters = &adapters});
  EXPECT_EQ(code, ToInt(ExitCode::kRegistrationError));
  EXPECT_NE(err.str().find("'legacy::Adapter'"), std::string::npos) << err.str();
  EXPECT_NE(err.str().find("'orbis::Adapter'"), std::string::npos) << err.str();
  EXPECT_EQ(out.str(), "");
}

}  // namespace
}  // namespace dsb::cli
