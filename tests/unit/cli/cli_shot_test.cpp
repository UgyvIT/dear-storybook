#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/file_io.h"
#include "dsb/base/json.h"
#include "dsb/image/png.h"
#include "dsb/services/workbench_service.h"

#include "cli_harness.h"
#include "support/golden.h"

namespace dsb::cli {
namespace {

class CliShotTest : public ::testing::Test {
 protected:
  // The PNG `run` wrote at `name`; the test fails if it cannot be read.
  [[nodiscard]] Image Written(std::string_view name) const {
    Expected<Image> image = ReadPngFile(cli_.WorkingDir() / name);
    if (!image) {
      ADD_FAILURE() << image.error().ToString();
      return {};
    }
    return std::move(image).value();
  }

  // What the services render for the same request.
  [[nodiscard]] static Image ServiceImage(const services::RenderParams& params) {
    const dsb::testing::FixtureStorybook stories;
    const services::WorkbenchService service(stories.Get(), nullptr, {});
    Expected<services::RenderResult> result = service.Render(params);
    if (!result) {
      ADD_FAILURE() << result.error().ToString();
      return {};
    }
    return std::move(result->image);
  }

  testing::CliHarness cli_;
};

TEST_F(CliShotTest, WritesTheStoryNextToTheWorkingDirectory) {
  const testing::CliRun run = cli_.Run({"shot", "layout-card--default"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  EXPECT_NE(run.out.find("layout-card--default.png"), std::string::npos) << run.out;
  EXPECT_NE(run.out.find("dark,normal,100"), std::string::npos) << run.out;
  EXPECT_EQ(Written("layout-card--default.png"), ServiceImage({.story = "layout-card--default"}));
}

TEST_F(CliShotTest, AppliesEverySetupOption) {
  const testing::CliRun run =
      cli_.Run({"shot", "layout-card--default", "--mode", "light,150", "--args",
                R"({"title": "Order 7"})", "--state", "disabled", "--viewport", "phone",
                "--background", "sunken", "-o", "shots/card.png"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  EXPECT_EQ(Written("shots/card.png"), ServiceImage({.story = "layout-card--default",
                                                     .mode = "light,150",
                                                     .setup = {.args = {{"title", "Order 7"}},
                                                               .viewport = "phone",
                                                               .state = "disabled",
                                                               .background = "sunken"}}));
}

TEST_F(CliShotTest, ReadsArgsFromAFile) {
  ASSERT_TRUE(WriteFileAtomic(cli_.WorkingDir() / "args.json", R"({"title": "From file"})"));
  const testing::CliRun run =
      cli_.Run({"shot", "layout-card--default", "--args", "@args.json", "-o", "a.png"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  EXPECT_EQ(Written("a.png"), ServiceImage({.story = "layout-card--default",
                                            .setup = {.args = {{"title", "From file"}}}}));
}

TEST_F(CliShotTest, WritesMetricsLogsAndActions) {
  const testing::CliRun run =
      cli_.Run({"shot", "display-status-badge--long-text", "-o", "b.png", "--metrics", "b.json"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  const Expected<std::string> text = ReadTextFile(cli_.WorkingDir() / "b.json");
  ASSERT_TRUE(text) << text.error().ToString();
  const Json metrics = Json::parse(*text);
  EXPECT_EQ(metrics.at("story"), "display-status-badge--long-text");
  EXPECT_EQ(metrics.at("image").at("width"), Written("b.png").Width());
  EXPECT_EQ(metrics.at("actions").at(0).at("name"), "measured");
}

TEST_F(CliShotTest, WritesOnlyTheMetricsToStdoutWhenTheyGoThere) {
  const testing::CliRun run =
      cli_.Run({"shot", "display-status-badge--long-text", "-o", "b.png", "--metrics", "-"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  const Expected<Json> metrics = ParseJson(run.out);
  ASSERT_TRUE(metrics) << run.out;
  EXPECT_EQ(metrics->at("story"), "display-status-badge--long-text");
  EXPECT_TRUE(std::filesystem::is_regular_file(cli_.WorkingDir() / "b.png"));
}

TEST_F(CliShotTest, ReportsTheStorysWarningsOnStderr) {
  const testing::CliRun run = cli_.Run({"shot", "display-status-badge--long-text"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  EXPECT_NE(run.err.find("warn: text wraps"), std::string::npos) << run.err;
}

TEST_F(CliShotTest, RefusesInvalidArgsJson) {
  const testing::CliRun run = cli_.Run({"shot", "layout-card--default", "--args", "{title"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(run.err.find("Invalid --args JSON"), std::string::npos) << run.err;
}

TEST_F(CliShotTest, RefusesAMissingArgsFile) {
  const testing::CliRun run = cli_.Run({"shot", "layout-card--default", "--args", "@nope.json"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(run.err.find("nope.json"), std::string::npos) << run.err;
}

TEST_F(CliShotTest, RefusesArgsThePropsDoNotHave) {
  const testing::CliRun run =
      cli_.Run({"shot", "layout-card--default", "--args", R"({"colour": 1})"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(run.err.find("colour"), std::string::npos) << run.err;
}

TEST_F(CliShotTest, ExplainsAnUnknownStory) {
  const testing::CliRun run = cli_.Run({"shot", "layout-card--defualt"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(run.err.find("did you mean 'layout-card--default'"), std::string::npos) << run.err;
}

TEST_F(CliShotTest, ReportsAStoryThatFailsWhileDrawing) {
  const testing::CliRun run = cli_.Run({"shot", "layout-card--default", "--mode", "200"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(run.err.find("cards are not drawn at 200%"), std::string::npos) << run.err;
}

TEST_F(CliShotTest, PrintsAComponentsDocs) {
  const testing::CliRun run = cli_.Run({"docs", "layout-card"});
  EXPECT_EQ(run.exit_code, 0) << run.err;
  EXPECT_TRUE(dsb::testing::MatchesGolden("services/card.md", run.out));
}

TEST_F(CliShotTest, WritesDocsToAFile) {
  const testing::CliRun run = cli_.Run({"docs", "Layout/Card", "-o", "card.md"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  const Expected<std::string> written = ReadTextFile(cli_.WorkingDir() / "card.md");
  ASSERT_TRUE(written) << written.error().ToString();
  EXPECT_TRUE(written->starts_with("# Card\n"));
}

TEST_F(CliShotTest, ExplainsAnUnknownComponent) {
  const testing::CliRun run = cli_.Run({"docs", "layout-crad"});
  EXPECT_EQ(run.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(run.err.find("'layout-card'"), std::string::npos) << run.err;
}

}  // namespace
}  // namespace dsb::cli
