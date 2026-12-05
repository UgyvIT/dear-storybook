#include "dsb/services/dto_json.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

namespace dsb::services {
namespace {

TEST(DtoJson, WritesAComponentSummaryInCamelCase) {
  const ComponentSummary summary{.id = "layout-card",
                                 .title = "Layout/Card",
                                 .category = "Layout",
                                 .name = "Card",
                                 .doc = "A framed group.",
                                 .story_count = 2};
  EXPECT_EQ(Json(summary).dump(),
            R"({"id":"layout-card","title":"Layout/Card","category":"Layout","name":"Card",)"
            R"("doc":"A framed group.","storyCount":2})");
}

TEST(DtoJson, WritesListings) {
  const ListStoriesResult stories{.stories = {{.id = "layout-card--default",
                                               .component = "layout-card",
                                               .name = "Default",
                                               .has_play = true}}};
  EXPECT_EQ(Json(stories).dump(),
            R"({"stories":[{"id":"layout-card--default","component":"layout-card",)"
            R"("name":"Default","hasPlay":true}]})");
  EXPECT_EQ(Json(ListComponentsResult{}).dump(), R"({"components":[]})");
}

TEST(DtoJson, LeavesUnsetLimitsOut) {
  EXPECT_EQ(Json(Budget{}).dump(), "{}");
  EXPECT_EQ(Json(Budget{.max_render_ms = 1.5, .max_draw_commands = 40}).dump(),
            R"({"maxRenderMs":1.5,"maxDrawCommands":40})");
  EXPECT_EQ(Json(SnapshotOptions{}).dump(), R"({"skip":false})");
  EXPECT_EQ(
      Json(SnapshotOptions{.skip = true, .skip_reason = "animated", .max_diff_pixels = 3}).dump(),
      R"({"skip":true,"skipReason":"animated","maxDiffPixels":3})");
}

TEST(DtoJson, WritesStoryInfoInDeclarationOrder) {
  StoryInfo info;
  info.story.id = "layout-card--default";
  info.modes = {"dark"};
  const Json json = info;
  std::vector<std::string> keys;
  for (const auto& [key, value] : json.items()) {
    keys.push_back(key);
  }
  EXPECT_EQ(keys, (std::vector<std::string>{"story", "path", "doc", "component", "schema", "args",
                                            "overrides", "snippet", "siblings", "modes", "budget",
                                            "snapshot", "hasCustomRender"}));
  EXPECT_EQ(json.at("story").at("id"), "layout-card--default");
  EXPECT_EQ(json.at("modes"), Json::array({"dark"}));
}

TEST(DtoJson, WritesAnErrorWithItsContextOnlyWhenPresent) {
  EXPECT_EQ(
      Json(Error{.code = ErrorCode::kNotFound, .message = "Unknown story 'x'", .context = "x"})
          .dump(),
      R"({"code":"not_found","message":"Unknown story 'x'","context":"x"})");
  EXPECT_EQ(Json(Error{.code = ErrorCode::kIo, .message = "disk full"}).dump(),
            R"({"code":"io_error","message":"disk full"})");
}

TEST(DtoJson, WritesARenderResultWithTheImageSizeOnly) {
  RenderResult result{.story = "layout-card--default",
                      .mode = "dark,normal,100",
                      .image = Image(4, 2),
                      .metrics = {.vertices = 12, .image_width = 8, .image_height = 4},
                      .logs = {{.level = LogLevel::kWarn,
                                .source = harness::LogSource::kStory,
                                .message = "slow",
                                .frame = 2}},
                      .actions = {{.name = "clicked", .payload = "ok", .frame = 1, .time = 0.5}},
                      .args = {{"title", "A"}}};
  const Json json = result;
  EXPECT_EQ(json.at("image"), Json::parse(R"({"width": 4, "height": 2})"));
  EXPECT_EQ(json.at("metrics").at("vertices"), 12);
  EXPECT_EQ(json.at("metrics").at("imageWidth"), 8);
  EXPECT_EQ(json.at("logs").dump(),
            R"([{"level":"warn","source":"story","message":"slow","frame":2}])");
  EXPECT_EQ(json.at("actions").dump(),
            R"([{"name":"clicked","payload":"ok","frame":1,"time":0.5}])");
  EXPECT_EQ(json.at("args"), Json::parse(R"({"title": "A"})"));
}

TEST(DtoJson, WritesMetricsInCamelCase) {
  const Json json = harness::StoryMetrics{};  // items() would dangle on a temporary
  std::vector<std::string> keys;
  for (const auto& [key, value] : json.items()) {
    keys.push_back(key);
  }
  EXPECT_EQ(keys, (std::vector<std::string>{"vertices", "indices", "drawCommands", "drawLists",
                                            "renderTimeUs", "imageWidth", "imageHeight",
                                            "warningCount", "skippedCallbacks"}));
}

TEST(DtoJson, WritesMatrixCellsWithMetricsOrAnError) {
  const MatrixResult result{
      .story = "layout-card--default",
      .cells = {{.mode = "dark,normal,100", .metrics = harness::StoryMetrics{}},
                {.mode = "dark,normal,200",
                 .error = Error{.code = ErrorCode::kInternal, .message = "boom"}}},
      .sheet = Image(10, 6)};
  const Json json = result;
  EXPECT_TRUE(json.at("cells").at(0).contains("metrics"));
  EXPECT_FALSE(json.at("cells").at(0).contains("error"));
  EXPECT_EQ(json.at("cells").at(1).at("error").at("message"), "boom");
  EXPECT_FALSE(json.at("cells").at(1).contains("metrics"));
  EXPECT_EQ(json.at("sheet"), Json::parse(R"({"width": 10, "height": 6})"));
}

TEST(DtoJson, WritesATestRunWithItsCounts) {
  snapshot::TestRunResult run;
  run.Add({.story_id = "layout-card--default",
           .story_path = "Layout/Card/Default",
           .mode_id = "dark-normal-100",
           .mode = "dark,normal,100",
           .kind = snapshot::TestKind::kSnapshot,
           .status = snapshot::TestStatus::kFailed,
           .message = "100 pixels differ",
           .diff = {.diff_pixels = 100, .total_pixels = 4000, .diff_ratio = 0.025},
           .baseline_path = "/b/dark-normal-100.png",
           .actual_path = "/o/dark-normal-100.actual.png"});
  const Json json = run;
  EXPECT_EQ(json.at("succeeded"), false);
  EXPECT_EQ(json.at("total"), 1);
  EXPECT_EQ(json.at("failed"), 1);
  const Json& test = json.at("cases").at(0);
  EXPECT_EQ(test.at("kind"), "snapshot");
  EXPECT_EQ(test.at("status"), "failed");
  EXPECT_EQ(test.at("diff").at("diffPixels"), 100);
  EXPECT_EQ(test.at("actualPath"), "/o/dark-normal-100.actual.png");
  EXPECT_FALSE(test.contains("diffPath"));  // empty paths are left out
}

TEST(DtoJson, LeavesTheDiffOutOfSmokeCases) {
  const Json json = snapshot::TestCaseResult{.kind = snapshot::TestKind::kSmoke};
  EXPECT_FALSE(json.contains("diff"));
  EXPECT_EQ(json.at("status"), "passed");
}

TEST(DtoJson, WritesADiffReport) {
  const DiffReport report{.story = "layout-card--default",
                          .mode = "dark,normal,100",
                          .mode_id = "dark-normal-100",
                          .baseline_path = "/b/x.png",
                          .options = {.threshold = 0.2},
                          .diff = {.identical = true, .passed = true, .total_pixels = 6},
                          .triptych = Image(30, 12)};
  const Json json = report;
  EXPECT_EQ(json.at("options").at("threshold"), 0.2);
  EXPECT_EQ(json.at("diff").at("identical"), true);
  EXPECT_EQ(json.at("diff").at("diffBounds").at("width"), 0);
  EXPECT_EQ(json.at("triptych"), Json::parse(R"({"width": 30, "height": 12})"));
}

TEST(DtoJson, WritesABaselineResult) {
  const Json json = BaselineResult{.story = "layout-card--default",
                                   .mode = "dark,normal,100",
                                   .mode_id = "dark-normal-100",
                                   .path = "/b/layout-card--default/dark-normal-100.png",
                                   .had_baseline = true,
                                   .changed = false,
                                   .width = 120,
                                   .height = 40};
  EXPECT_EQ(json, Json::parse(R"({"story": "layout-card--default", "mode": "dark,normal,100",
      "modeId": "dark-normal-100", "path": "/b/layout-card--default/dark-normal-100.png",
      "hadBaseline": true, "changed": false, "width": 120, "height": 40})"));
}

TEST(DtoJson, WritesLogs) {
  const Json json = LogsResult{
      .entries = {{.sequence = 7, .level = LogLevel::kWarn, .category = "mcp", .message = "slow"}},
      .dropped = 3};
  EXPECT_EQ(json, Json::parse(R"({"entries": [{"sequence": 7, "level": "warn",
      "category": "mcp", "message": "slow"}], "dropped": 3})"));
}

TEST(DtoJson, WritesASaveStoryResult) {
  const Json json = SaveStoryResult{.story_id = "layout-card--wide",
                                    .name = "Wide",
                                    .code = "// dsb:saved-story layout-card--wide\n",
                                    .file = "/p/stories/card.stories.cpp",
                                    .can_apply = true,
                                    .applied = true};
  EXPECT_EQ(json, Json::parse(R"({"storyId": "layout-card--wide", "name": "Wide",
      "code": "// dsb:saved-story layout-card--wide\n", "file": "/p/stories/card.stories.cpp",
      "canApply": true, "blockedReason": "", "applied": true})"));
  const Json blocked =
      SaveStoryResult{.story_id = "layout-card--wide", .blocked_reason = "storiesDir is not set"};
  EXPECT_EQ(blocked.at("file"), "");
  EXPECT_EQ(blocked.at("canApply"), false);
  EXPECT_EQ(blocked.at("blockedReason"), "storiesDir is not set");
}

TEST(DtoJson, ReadsAListFilter) {
  const Expected<ListFilter> filter = ListFilterFromJson(Json::parse(R"({"filter": "Display/*"})"));
  ASSERT_TRUE(filter) << filter.error().ToString();
  EXPECT_EQ(filter->pattern, "Display/*");
  EXPECT_EQ(ListFilterFromJson(Json()).value_or(ListFilter{.pattern = "x"}), ListFilter{});
  EXPECT_EQ(ListFilterFromJson(Json::object()).value_or(ListFilter{.pattern = "x"}), ListFilter{});
}

TEST(DtoJson, RefusesAMalformedListFilter) {
  const Expected<ListFilter> unknown = ListFilterFromJson(Json::parse(R"({"filtre": "x"})"));
  ASSERT_FALSE(unknown);
  EXPECT_EQ(unknown.error().context, "/filtre");
  const Expected<ListFilter> wrong = ListFilterFromJson(Json::parse(R"({"filter": 3})"));
  ASSERT_FALSE(wrong);
  EXPECT_EQ(wrong.error().context, "/filter");
  EXPECT_FALSE(ListFilterFromJson(Json::array()));
}

}  // namespace
}  // namespace dsb::services
