#include <filesystem>
#include <string>
#include <utility>

#include <gtest/gtest.h>

#include "dsb/core/component.h"
#include "dsb/core/registry.h"
#include "dsb/image/ops.h"
#include "dsb/services/workbench_service.h"
#include "dsb/snapshot/snapshot_store.h"

#include "support/expected_access.h"
#include "support/fixture_storybook.h"
#include "support/sample_components.h"
#include "support/temp_dir.h"

namespace dsb::services {
namespace {

ProjectConfig Config(const std::filesystem::path& root) {
  ProjectConfig config;
  config.snapshot_dir = root / "snapshots";
  config.output_dir = root / "out";
  config.default_modes = {"dark", "light"};
  return config;
}

class WorkbenchDiffTest : public ::testing::Test {
 protected:
  WorkbenchDiffTest() : service_(stories_.Get(), nullptr, Config(temp_.Path())) {}

  // Accepts the current images of the stories `filter` selects as their baselines.
  void AcceptBaselines(const std::string& filter) const {
    const Expected<snapshot::TestRunResult> run = service_.RunTests(
        {.filter = filter, .kinds = {snapshot::TestKind::kSnapshot}, .update_baselines = true});
    ASSERT_TRUE(run) << run.error().ToString();
  }

  // The report; the test fails if there is none.
  [[nodiscard]] DiffReport Diff(const DiffParams& params) const {
    Expected<DiffReport> report = service_.Diff(params);
    if (!report) {
      ADD_FAILURE() << report.error().ToString();
      return {};
    }
    return std::move(report).value();
  }

  [[nodiscard]] snapshot::SnapshotStore Store() const {
    return snapshot::SnapshotStore(temp_.Path() / "snapshots");
  }

  dsb::testing::TempDir temp_;
  dsb::testing::FixtureStorybook stories_;
  WorkbenchService service_;
};

TEST_F(WorkbenchDiffTest, FindsAnUnchangedStoryIdentical) {
  AcceptBaselines("layout-*");
  const DiffReport report = Diff({.story = "layout-card--default"});
  EXPECT_EQ(report.mode, "dark,normal,100");  // the story's first test mode
  EXPECT_EQ(report.mode_id, "dark-normal-100");
  EXPECT_EQ(report.baseline_path, Store().PathFor("layout-card--default", "dark-normal-100"));
  EXPECT_TRUE(report.diff.identical);
  EXPECT_TRUE(report.diff.passed);
  EXPECT_FALSE(report.triptych.Empty());
  EXPECT_TRUE(report.diff.diff_image.Empty());  // it is in the triptych
}

TEST_F(WorkbenchDiffTest, CountsTheChangedPixels) {
  AcceptBaselines("layout-*");
  Expected<Image> baseline = Store().Load("layout-card--default", "light-normal-100");
  ASSERT_TRUE(baseline) << baseline.error().ToString();
  Fill(*baseline, {.x = 0, .y = 0, .width = 10, .height = 10}, {255, 0, 255, 255});
  ASSERT_TRUE(Store().Save("layout-card--default", "light-normal-100", *baseline));
  const DiffReport report = Diff({.story = "layout-card--default", .mode = "light"});
  EXPECT_EQ(report.mode_id, "light-normal-100");
  EXPECT_FALSE(report.diff.passed);
  EXPECT_EQ(report.diff.diff_pixels, 100);
  EXPECT_EQ(report.diff.diff_bounds, (Rect{.x = 0, .y = 0, .width = 10, .height = 10}));
}

TEST_F(WorkbenchDiffTest, UsesTheStorysOwnModesAndTolerance) {
  AcceptBaselines("*long-text");
  const DiffReport report =
      Diff({.story = "display-status-badge--long-text", .mode = "light,compact"});
  EXPECT_EQ(report.mode_id, "light-compact-100");
  EXPECT_DOUBLE_EQ(report.options.threshold, 0.2);
  EXPECT_TRUE(report.diff.passed);
}

// A blank mode names none: the story's first test mode is compared, not the default mode.
TEST_F(WorkbenchDiffTest, TakesABlankModeForNone) {
  ProjectConfig config = Config(temp_.Path());
  config.default_modes = {"light"};
  const WorkbenchService light(stories_.Get(), nullptr, std::move(config));
  ASSERT_TRUE(light.RunTests(
      {.filter = "layout-*", .kinds = {snapshot::TestKind::kSnapshot}, .update_baselines = true}));
  for (const char* blank : {" ", ","}) {
    const Expected<DiffReport> report =
        light.Diff({.story = "layout-card--default", .mode = blank});
    ASSERT_TRUE(report) << report.error().ToString();
    EXPECT_EQ(report->mode_id, "light-normal-100") << '\'' << blank << '\'';
  }
}

TEST_F(WorkbenchDiffTest, ExplainsAMissingBaseline) {
  const Expected<DiffReport> report = service_.Diff({.story = "layout-card--default"});
  ASSERT_FALSE(report);
  EXPECT_EQ(report.error().code, ErrorCode::kNotFound);
  EXPECT_NE(report.error().message.find("update-baselines"), std::string::npos)
      << report.error().message;
  EXPECT_EQ(report.error().context,
            Store().PathFor("layout-card--default", "dark-normal-100").string());
}

TEST_F(WorkbenchDiffTest, RefusesUnknownStoriesAndModes) {
  EXPECT_EQ(testing::ErrorOf(service_.Diff({.story = "layout-crad--default"})).code,
            ErrorCode::kNotFound);
  EXPECT_EQ(
      testing::ErrorOf(service_.Diff({.story = "layout-card--default", .mode = "sepia"})).code,
      ErrorCode::kInvalidArgument);
}

TEST_F(WorkbenchDiffTest, ReportsAStoryThatFailsWhileDrawing) {
  const Expected<DiffReport> report =
      service_.Diff({.story = "layout-card--default", .mode = "200"});
  ASSERT_FALSE(report);
  EXPECT_NE(report.error().message.find("cards are not drawn"), std::string::npos);
}

// A story left out of snapshot tests has no baseline to compare with, not even one left over
// from before it was left out; accepting one is refused too, so "accept it first" would not do.
TEST(WorkbenchDiff, RefusesAStoryWithoutSnapshotTests) {
  Registry registry;
  {
    const ScopedRegistrationTarget target(registry);
    const Component<sample::CardProps> card{
        .title = "Layout/Card",
        .render = [](sample::CardProps& /*props*/, Ctx& /*ctx*/) {},
        .stories = {{.name = "Animated", .snapshot = {.skip = true}}}};
  }
  const dsb::testing::TempDir temp;
  ASSERT_TRUE(snapshot::SnapshotStore(temp.Path() / "snapshots")
                  .Save("layout-card--animated", "dark-normal-100", Image(4, 4)));
  const WorkbenchService service(registry, nullptr, Config(temp.Path()));
  const Expected<DiffReport> report = service.Diff({.story = "layout-card--animated"});
  ASSERT_FALSE(report);
  EXPECT_EQ(report.error().code, ErrorCode::kFailedPrecondition);
  EXPECT_EQ(report.error().message,
            "'layout-card--animated' is not snapshot-tested, so it has no baseline");
}

}  // namespace
}  // namespace dsb::services
