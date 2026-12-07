#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/image/ops.h"
#include "dsb/services/log_store.h"
#include "dsb/snapshot/snapshot_store.h"

#include "workbench_server.h"

namespace dsb::mcp_tools {
namespace {

using testing::WorkbenchServerTest;

// The texts of a result's content blocks after the first (which repeats structuredContent).
std::vector<std::string> Captions(const Json& result) {
  std::vector<std::string> captions;
  for (std::size_t i = 1; i < result.at("content").size(); ++i) {
    const Json& block = result.at("content").at(i);
    if (block.at("type") == "text") {
      captions.push_back(block.at("text").get<std::string>());
    }
  }
  return captions;
}

class TestToolsTest : public WorkbenchServerTest {
 protected:
  explicit TestToolsTest(
      services::ProjectConfig (*project)(const std::filesystem::path&) = testing::TestProject)
      : WorkbenchServerTest({}, project) {}

  void AcceptCard() {
    for (const char* mode : {"dark", "light"}) {
      const auto accepted =
          Service().AcceptBaseline({.story = "layout-card--default", .mode = mode});
      ASSERT_TRUE(accepted) << accepted.error().ToString();
    }
  }

  // Paints a corner of the card's light baseline, so its snapshot test fails.
  void SpoilCardBaseline() {
    const snapshot::SnapshotStore store(ProjectRoot() / "snapshots");
    Expected<Image> baseline = store.Load("layout-card--default", "light-normal-100");
    ASSERT_TRUE(baseline);
    Fill(*baseline, {.x = 0, .y = 0, .width = 6, .height = 6}, {255, 0, 255, 255});
    ASSERT_TRUE(store.Save("layout-card--default", "light-normal-100", *baseline));
  }
};

// A project whose clients take images of at most 64 pixels a side.
services::ProjectConfig SmallImages(const std::filesystem::path& root) {
  services::ProjectConfig config = testing::TestProject(root);
  config.mcp_image_max_side = 64;
  return config;
}

class SmallImagesTest : public TestToolsTest {
 protected:
  SmallImagesTest() : TestToolsTest(SmallImages) {}
};

TEST_F(SmallImagesTest, ScalesTheImagesOfDiffAndRunTestsDown) {
  AcceptCard();
  SpoilCardBaseline();
  const Json result = CallTool("diff", {{"story", "layout-card--default"}, {"mode", "light"}});
  const std::vector<Image> diff = ImagesOf(result);
  ASSERT_EQ(diff.size(), 1U);
  EXPECT_LE(std::max(diff.front().Width(), diff.front().Height()), 64);
  EXPECT_GT(result.at("structuredContent").at("triptych").at("width").get<int>(), 64);
  const std::vector<Image> failures =
      ImagesOf(CallTool("run_tests", {{"filter", "layout-*"}, {"kinds", {"snapshot"}}}));
  ASSERT_EQ(failures.size(), 1U);
  EXPECT_LE(std::max(failures.front().Width(), failures.front().Height()), 64);
}

TEST_F(TestToolsTest, ReportsMissingBaselinesWithTheCurrentImages) {
  const Json arguments = {{"filter", "layout-*"}, {"kinds", {"snapshot"}}};
  const Json summary = Structured("run_tests", arguments);
  EXPECT_EQ(summary.at("succeeded"), false);
  EXPECT_EQ(summary.at("missing"), 2);
  EXPECT_EQ(summary.at("cases").size(), 2U);
  EXPECT_EQ(summary.at("cases").at(0).at("status"), "missing-baseline");
  const Json result = CallTool("run_tests", arguments);
  EXPECT_EQ(ImagesOf(result).size(), 2U);
  EXPECT_EQ(Captions(result).at(0),
            "layout-card--default in dark,normal,100: no baseline yet; this is how it looks now");
}

TEST_F(TestToolsTest, ListsOnlyProblemsUnlessAskedForEverything) {
  AcceptCard();
  const Json quiet = Structured("run_tests", {{"filter", "layout-*"}});
  EXPECT_EQ(quiet.at("succeeded"), true);
  EXPECT_EQ(quiet.at("total"), 4);
  EXPECT_EQ(quiet.at("passed"), 4);
  EXPECT_TRUE(quiet.at("cases").empty());
  EXPECT_EQ(
      Structured("run_tests", {{"filter", "layout-*"}, {"includePassed", true}}).at("cases").size(),
      4U);
}

TEST_F(TestToolsTest, ShowsAChangedSnapshotAsATriptych) {
  AcceptCard();
  SpoilCardBaseline();
  const Json result = CallTool("run_tests", {{"filter", "layout-*"}, {"kinds", {"snapshot"}}});
  const Json& summary = result.at("structuredContent");
  EXPECT_EQ(summary.at("failed"), 1);
  EXPECT_EQ(summary.at("cases").at(0).at("diff").at("diffPixels"), 36);
  const std::vector<Image> images = ImagesOf(result);
  ASSERT_EQ(images.size(), 1U);
  const auto report = Service().Diff({.story = "layout-card--default", .mode = "light"});
  ASSERT_TRUE(report);
  EXPECT_EQ(images.front(), report->triptych);
  EXPECT_EQ(Captions(result).at(0),
            "layout-card--default in light,normal,100: baseline, actual and diff");
}

TEST_F(TestToolsTest, AttachesAtMostTheImagesAskedFor) {
  // No baselines yet: every snapshot case fails with an image, more of them than one.
  const Json arguments = {{"filter", "layout-*"}, {"kinds", {"snapshot"}}};
  ASSERT_GT(ImagesOf(CallTool("run_tests", arguments)).size(), 1U);
  Json one = arguments;
  one["maxImages"] = 1;
  EXPECT_EQ(ImagesOf(CallTool("run_tests", one)).size(), 1U);
  Json none = arguments;
  none["maxImages"] = 0;
  EXPECT_TRUE(ImagesOf(CallTool("run_tests", none)).empty());
}

TEST_F(TestToolsTest, ReportsSmokeFailuresWithTheirLogsButNoImage) {
  const Json result =
      CallTool("run_tests", {{"filter", "*long-text"}, {"kinds", {"smoke", "smoke"}}});
  const Json& summary = result.at("structuredContent");
  EXPECT_EQ(summary.at("failed"), 2);
  EXPECT_EQ(summary.at("cases").at(0).at("logs").at(0).at("message"), "text wraps");
  EXPECT_TRUE(ImagesOf(result).empty());
}

TEST_F(TestToolsTest, StopsAtTheFirstProblemWhenAsked) {
  const Json summary = Structured(
      "run_tests", {{"failFast", true}, {"kinds", {"smoke"}}, {"filter", "*long-text,layout-*"}});
  EXPECT_EQ(summary.at("stoppedEarly"), true);
  EXPECT_EQ(summary.at("total"), 1);
}

TEST_F(TestToolsTest, TestsInTheModesAskedFor) {
  AcceptCard();
  const Json summary = Structured(
      "run_tests", {{"filter", "layout-*"}, {"modes", {"light,150"}}, {"includePassed", true}});
  ASSERT_EQ(summary.at("cases").size(), 2U);
  EXPECT_EQ(summary.at("cases").at(0).at("mode"), "light,normal,150");
}

TEST_F(TestToolsTest, RefusesWrongTestArguments) {
  EXPECT_EQ(ToolErrorOf("run_tests", {{"kinds", {"pixels"}}}).at("context"), "/kinds");
  EXPECT_EQ(ToolErrorOf("run_tests", {{"maxImages", 17}}).at("context"), "/maxImages");
  EXPECT_EQ(ToolErrorOf("run_tests", {{"filter", "Forms/*"}}).at("code"), "not_found");
  EXPECT_EQ(ToolErrorOf("run_tests", {{"modes", {"sepia"}}}).at("code"), "invalid_argument");
  EXPECT_EQ(ToolErrorOf("run_tests", {{"updateBaselines", true}}).at("code"), "invalid_argument");
}

TEST_F(TestToolsTest, ComparesAStoryWithItsBaseline) {
  AcceptCard();
  const Json report = Structured("diff", {{"story", "layout-card--default"}});
  EXPECT_EQ(report.at("mode"), "dark,normal,100");
  EXPECT_EQ(report.at("diff").at("identical"), true);
  const std::vector<Image> images = ImagesOf(CallTool("diff", {{"story", "layout-card--default"}}));
  ASSERT_EQ(images.size(), 1U);
  EXPECT_EQ(report.at("triptych"),
            Json({{"width", images.front().Width()}, {"height", images.front().Height()}}));
}

TEST_F(TestToolsTest, ShowsWhereAStoryChanged) {
  AcceptCard();
  SpoilCardBaseline();
  const Json report = Structured("diff", {{"story", "layout-card--default"}, {"mode", "light"}});
  EXPECT_EQ(report.at("diff").at("passed"), false);
  EXPECT_EQ(report.at("diff").at("diffBounds"),
            Json::parse(R"({"x": 0, "y": 0, "width": 6, "height": 6})"));
}

TEST_F(TestToolsTest, ExplainsAMissingBaseline) {
  const Json error = ToolErrorOf("diff", {{"story", "layout-card--default"}});
  EXPECT_EQ(error.at("code"), "not_found");
  EXPECT_NE(error.at("message").get<std::string>().find("accept_baseline"), std::string::npos);
}

TEST_F(TestToolsTest, ReturnsNoLogsWithoutAStore) {
  const Json logs = Structured("get_logs");
  EXPECT_TRUE(logs.at("entries").empty());
  EXPECT_EQ(logs.at("dropped"), 0);
}

TEST_F(TestToolsTest, ReturnsTheRecentLogMessages) {
  auto store = std::make_shared<services::LogStore>();
  store->Write({.level = LogLevel::kInfo, .category = "mcp", .message = "started"});
  store->Write({.level = LogLevel::kError, .category = "mcp", .message = "a tool failed"});
  store->Write({.level = LogLevel::kWarn, .category = "mcp", .message = "slow"});
  MutableService().UseLogStore(store);
  const Json logs = Structured("get_logs", {{"minLevel", "warn"}, {"limit", 1}});
  ASSERT_EQ(logs.at("entries").size(), 1U);
  EXPECT_EQ(
      logs.at("entries").at(0),
      Json::parse(R"({"sequence": 3, "level": "warn", "category": "mcp", "message": "slow"})"));
}

TEST_F(TestToolsTest, RefusesWrongLogArguments) {
  EXPECT_EQ(ToolErrorOf("get_logs", {{"limit", 0}}).at("context"), "/limit");
  EXPECT_EQ(ToolErrorOf("get_logs", {{"minLevel", "loud"}}).at("context"), "/minLevel");
}

}  // namespace
}  // namespace dsb::mcp_tools
