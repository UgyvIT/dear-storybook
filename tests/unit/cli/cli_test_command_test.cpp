#include <filesystem>
#include <initializer_list>
#include <regex>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/file_io.h"
#include "dsb/base/json.h"
#include "dsb/cli/cli.h"

#include "cli_harness.h"
#include "support/golden.h"

namespace dsb::cli {
namespace {

using dsb::testing::MatchesGolden;

constexpr int kFailures = ToInt(ExitCode::kTestFailures);

// The card's snapshot in one mode, a single case so that outputs stay short, then `more`.
std::vector<std::string> CardSnapshot(std::initializer_list<std::string> more = {}) {
  std::vector<std::string> args{"test", "--filter", "layout-*", "--modes",
                                "dark", "--kinds",  "snapshot"};
  args.insert(args.end(), more);
  return args;
}

// The run's timing, which changes from run to run, replaced by "<time>".
std::string WithoutTiming(const std::string& out) {
  static const std::regex kTiming(R"( in [0-9.]+ (ms|s)\n)");
  return std::regex_replace(out, kTiming, " in <time>\n");
}

bool Contains(const std::string& text, std::string_view part) {
  return text.find(part) != std::string::npos;
}

class CliTestCommandTest : public ::testing::Test {
 protected:
  [[nodiscard]] std::filesystem::path InWorkingDir(const std::filesystem::path& path) const {
    return cli_.WorkingDir() / path;
  }

  testing::CliHarness cli_;
};

TEST_F(CliTestCommandTest, FailsForMissingBaselinesUntilTheyAreAccepted) {
  const testing::CliRun missing = cli_.Run(CardSnapshot());
  EXPECT_EQ(missing.exit_code, kFailures) << missing.err;
  EXPECT_TRUE(Contains(missing.out, "MISSING  snapshot  layout-card--default  dark,normal,100"))
      << missing.out;
  EXPECT_TRUE(Contains(missing.out, "FAILED: 1 case, 0 passed, 1 missing baseline")) << missing.out;
  EXPECT_TRUE(std::filesystem::exists(
      InWorkingDir(".dearstorybook/out/layout-card--default/dark-normal-100.actual.png")));

  const testing::CliRun accepted = cli_.Run(CardSnapshot({"--update-baselines"}));
  EXPECT_EQ(accepted.exit_code, 0) << accepted.out << accepted.err;
  EXPECT_TRUE(Contains(accepted.out, "UPDATED  snapshot")) << accepted.out;
  EXPECT_TRUE(std::filesystem::exists(
      InWorkingDir("__snapshots__/layout-card--default/dark-normal-100.png")));

  const testing::CliRun passing = cli_.Run(CardSnapshot());
  EXPECT_EQ(passing.exit_code, 0) << passing.out << passing.err;
  EXPECT_TRUE(Contains(passing.out, "PASSED: 1 case, 1 passed in ")) << passing.out;
}

TEST_F(CliTestCommandTest, PrintsALinePerCaseAndASummary) {
  const testing::CliRun run =
      cli_.Run({"test", "--filter", "display-*", "--modes", "dark", "--kinds", "smoke"});
  EXPECT_EQ(run.exit_code, kFailures) << run.err;  // the long text story logs a warning
  EXPECT_TRUE(MatchesGolden("cli/test_smoke.txt", WithoutTiming(run.out)));
  EXPECT_EQ(run.err, "");
}

TEST_F(CliTestCommandTest, FailsForAStoryThatCannotBeDrawn) {
  const testing::CliRun run = cli_.Run({"test", "--filter", "layout-*", "--modes", "dark",
                                        "--scale", "100,200", "--kinds", "smoke"});
  EXPECT_EQ(run.exit_code, kFailures);
  EXPECT_TRUE(Contains(run.out, "PASS     smoke     layout-card--default  dark,normal,100"))
      << run.out;
  EXPECT_TRUE(Contains(run.out, "FAIL     smoke     layout-card--default  dark,normal,200"))
      << run.out;
  EXPECT_TRUE(Contains(run.out, "cards are not drawn at 200%")) << run.out;
}

TEST_F(CliTestCommandTest, WritesTheReportsItIsAskedFor) {
  const testing::CliRun run =
      cli_.Run(CardSnapshot({"--junit", "reports/junit.xml", "--html", "reports/html"}));
  EXPECT_EQ(run.exit_code, kFailures) << run.err;
  const Expected<std::string> junit = ReadTextFile(InWorkingDir("reports/junit.xml"));
  ASSERT_TRUE(junit) << junit.error().ToString();
  EXPECT_TRUE(Contains(*junit, "<testsuite")) << *junit;
  EXPECT_TRUE(Contains(*junit, "layout-card--default")) << *junit;
  EXPECT_TRUE(std::filesystem::exists(InWorkingDir("reports/html/index.html")));
  EXPECT_TRUE(Contains(run.out, "JUnit report: " + InWorkingDir("reports/junit.xml").string()))
      << run.out;
  EXPECT_TRUE(
      Contains(run.out, "HTML report: " + InWorkingDir("reports/html/index.html").string()));
}

TEST_F(CliTestCommandTest, LeavesEvidenceWhereAsked) {
  const testing::CliRun run = cli_.Run(CardSnapshot({"--out", "evidence"}));
  EXPECT_EQ(run.exit_code, kFailures);
  const std::filesystem::path actual =
      InWorkingDir("evidence/layout-card--default/dark-normal-100.actual.png");
  EXPECT_TRUE(std::filesystem::exists(actual));
  EXPECT_TRUE(Contains(run.out, "actual: " + actual.string())) << run.out;
}

TEST_F(CliTestCommandTest, KeepsBaselinesWhereTheGlobalOptionSays) {
  const testing::CliRun run =
      cli_.Run(CardSnapshot({"--update-baselines", "--snapshots", "baselines"}));
  EXPECT_EQ(run.exit_code, 0) << run.err;
  EXPECT_TRUE(
      std::filesystem::exists(InWorkingDir("baselines/layout-card--default/dark-normal-100.png")));
}

TEST_F(CliTestCommandTest, PrintsTheRunAsJson) {
  const testing::CliRun run =
      cli_.Run({"test", "--filter", "layout-*", "--modes", "dark", "--kinds", "smoke", "--json"});
  EXPECT_EQ(run.exit_code, 0) << run.err;
  const Expected<Json> json = ParseJson(run.out);
  ASSERT_TRUE(json) << json.error().ToString() << "\n" << run.out;
  EXPECT_EQ(json->at("succeeded"), true);
  EXPECT_EQ(json->at("total"), 1);
  EXPECT_EQ(json->at("cases").at(0).at("story"), "layout-card--default");
  EXPECT_FALSE(run.out.ends_with("\n\n"));  // one line break at the end, as list --json has
}

TEST_F(CliTestCommandTest, KeepsJsonOutputParseableWithReports) {
  const testing::CliRun run = cli_.Run(CardSnapshot({"--json", "--junit", "junit.xml"}));
  EXPECT_EQ(run.exit_code, kFailures);
  EXPECT_TRUE(ParseJson(run.out)) << run.out;
  EXPECT_TRUE(std::filesystem::exists(InWorkingDir("junit.xml")));
}

TEST_F(CliTestCommandTest, StopsAtTheFirstProblemWhenAsked) {
  const testing::CliRun run =
      cli_.Run({"test", "--filter", "*long-text,layout-*", "--kinds", "smoke", "--fail-fast"});
  EXPECT_EQ(run.exit_code, kFailures);
  EXPECT_TRUE(Contains(run.out, "FAILED: 1 case, 0 passed, 1 failed")) << run.out;
  EXPECT_TRUE(Contains(run.out, "Stopped at the first problem")) << run.out;
}

TEST_F(CliTestCommandTest, ColoursTheOutputForATerminal) {
  const testing::CliRun run =
      cli_.RunInColour({"test", "--filter", "layout-*", "--modes", "dark", "--kinds", "smoke"});
  EXPECT_EQ(run.exit_code, 0);
  EXPECT_TRUE(run.out.starts_with("\x1b[32mPASS")) << run.out;
  EXPECT_TRUE(Contains(run.out, "\x1b[1;32mPASSED\x1b[0m: ")) << run.out;
}

TEST_F(CliTestCommandTest, RefusesAFilterThatMatchesNothing) {
  const testing::CliRun run = cli_.Run({"test", "--filter", "Forms/*"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_TRUE(Contains(run.err, "No story matches 'Forms/*'")) << run.err;
  EXPECT_EQ(run.out, "");
}

TEST_F(CliTestCommandTest, RefusesAnInvalidMode) {
  const testing::CliRun run = cli_.Run({"test", "--modes", "dark,sepia"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_TRUE(Contains(run.err, "sepia")) << run.err;
}

TEST_F(CliTestCommandTest, ReportsAReportThatCannotBeWritten) {
  ASSERT_TRUE(WriteFileAtomic(InWorkingDir("blocked"), "a file, not a directory"));
  const testing::CliRun run = cli_.Run(CardSnapshot({"--junit", "blocked/junit.xml"}));
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_TRUE(Contains(run.out, "FAILED: 1 case")) << run.out;  // the run itself is reported
  EXPECT_TRUE(run.err.starts_with("error: ")) << run.err;
}

}  // namespace
}  // namespace dsb::cli
