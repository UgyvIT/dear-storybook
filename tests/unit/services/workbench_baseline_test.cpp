#include <chrono>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"
#include "dsb/core/component.h"
#include "dsb/image/ops.h"
#include "dsb/services/workbench_service.h"
#include "dsb/snapshot/evidence.h"
#include "dsb/snapshot/snapshot_store.h"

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

class WorkbenchBaselineTest : public ::testing::Test {
 protected:
  WorkbenchBaselineTest() : service_(stories_.Get(), nullptr, Config(temp_.Path())) {}

  // The result; the test fails if accepting failed.
  [[nodiscard]] BaselineResult Accept(const AcceptBaselineParams& params) const {
    Expected<BaselineResult> result = service_.AcceptBaseline(params);
    if (!result) {
      ADD_FAILURE() << result.error().ToString();
      return {};
    }
    return std::move(result).value();
  }

  [[nodiscard]] ErrorCode Refusal(const AcceptBaselineParams& params) const {
    const Expected<BaselineResult> result = service_.AcceptBaseline(params);
    return result ? ErrorCode::kInternal : result.error().code;
  }

  [[nodiscard]] snapshot::SnapshotStore Store() const {
    return snapshot::SnapshotStore(temp_.Path() / "snapshots");
  }

  // What the story looks like now in the mode, as the snapshot test sees it.
  [[nodiscard]] Image Current(const std::string& story, const std::string& mode) const {
    const Expected<DiffReport> report = service_.Diff({.story = story, .mode = mode});
    EXPECT_TRUE(report && report->diff.identical);
    return Store().Load(story, report ? report->mode_id : "").value_or(Image{});
  }

  dsb::testing::TempDir temp_;
  dsb::testing::FixtureStorybook stories_;
  WorkbenchService service_;
};

TEST_F(WorkbenchBaselineTest, WritesTheFirstBaseline) {
  const BaselineResult result = Accept({.story = "layout-card--default", .mode = "dark"});
  EXPECT_EQ(result.story, "layout-card--default");
  EXPECT_EQ(result.mode, "dark,normal,100");
  EXPECT_EQ(result.mode_id, "dark-normal-100");
  EXPECT_EQ(result.path, Store().PathFor("layout-card--default", "dark-normal-100"));
  EXPECT_FALSE(result.had_baseline);
  EXPECT_TRUE(result.changed);
  const Expected<Image> written = Store().Load("layout-card--default", "dark-normal-100");
  ASSERT_TRUE(written) << written.error().ToString();
  EXPECT_EQ(written->Width(), result.width);
  EXPECT_EQ(written->Height(), result.height);
  EXPECT_EQ(*written, Current("layout-card--default", "dark"));  // the snapshot test now passes
}

TEST_F(WorkbenchBaselineTest, ReplacesAChangedBaseline) {
  const BaselineResult first = Accept({.story = "layout-card--default", .mode = "light"});
  Expected<Image> stale = Store().Load("layout-card--default", "light-normal-100");
  ASSERT_TRUE(stale);
  Fill(*stale, {.x = 0, .y = 0, .width = 4, .height = 4}, {255, 0, 255, 255});
  ASSERT_TRUE(Store().Save("layout-card--default", "light-normal-100", *stale));
  const BaselineResult second = Accept({.story = "layout-card--default", .mode = "light"});
  EXPECT_TRUE(second.had_baseline);
  EXPECT_TRUE(second.changed);
  EXPECT_NE(Store().Load("layout-card--default", "light-normal-100").value_or(Image{}), *stale);
  EXPECT_EQ(second.path, first.path);
}

TEST_F(WorkbenchBaselineTest, LeavesAnIdenticalBaselineUntouched) {
  const BaselineResult first = Accept({.story = "layout-card--default", .mode = "dark"});
  // An hour back, so that a rewrite shows even where file times are counted in seconds.
  std::filesystem::last_write_time(
      first.path, std::filesystem::last_write_time(first.path) - std::chrono::hours(1));
  const auto written_at = std::filesystem::last_write_time(first.path);
  const BaselineResult again = Accept({.story = "layout-card--default", .mode = "dark"});
  EXPECT_TRUE(again.had_baseline);
  EXPECT_FALSE(again.changed);
  EXPECT_EQ(std::filesystem::last_write_time(again.path), written_at);
}

TEST_F(WorkbenchBaselineTest, ReplacesAnUnreadableBaseline) {
  const std::filesystem::path path = Store().PathFor("layout-card--default", "dark-normal-100");
  std::filesystem::create_directories(path.parent_path());
  ASSERT_TRUE(WriteFileAtomic(path, "not a png"));
  const BaselineResult result = Accept({.story = "layout-card--default", .mode = "dark"});
  EXPECT_TRUE(result.had_baseline);
  EXPECT_TRUE(result.changed);
  EXPECT_TRUE(Store().Load("layout-card--default", "dark-normal-100"));
}

TEST_F(WorkbenchBaselineTest, ClearsTheEvidenceOfAnEarlierFailure) {
  const Expected<snapshot::TestRunResult> run = service_.RunTests(
      {.filter = "layout-*", .modes = {"dark"}, .kinds = {snapshot::TestKind::kSnapshot}});
  ASSERT_TRUE(run);
  const std::filesystem::path actual =
      snapshot::EvidencePath(temp_.Path() / "out", "layout-card--default", "dark-normal-100",
                             snapshot::EvidenceKind::kActual);
  ASSERT_TRUE(std::filesystem::exists(actual));
  static_cast<void>(Accept({.story = "layout-card--default", .mode = "dark"}));
  EXPECT_FALSE(std::filesystem::exists(actual));
}

TEST_F(WorkbenchBaselineTest, CanonicalizesTheMode) {
  EXPECT_EQ(Accept({.story = "layout-card--default", .mode = "150,light"}).mode_id,
            "light-normal-150");
}

// A blank mode names none either: it used to accept the default mode's baseline.
TEST_F(WorkbenchBaselineTest, RequiresAMode) {
  EXPECT_EQ(Refusal({.story = "layout-card--default"}), ErrorCode::kInvalidArgument);
  for (const char* blank : {" ", ","}) {
    EXPECT_EQ(Refusal({.story = "layout-card--default", .mode = blank}),
              ErrorCode::kInvalidArgument)
        << '\'' << blank << '\'';
  }
  EXPECT_FALSE(Store().Load("layout-card--default", "dark-normal-100"));
}

TEST_F(WorkbenchBaselineTest, RefusesUnknownStoriesAndModes) {
  EXPECT_EQ(Refusal({.story = "layout-crad--default", .mode = "dark"}), ErrorCode::kNotFound);
  EXPECT_EQ(Refusal({.story = "layout-card--default", .mode = "sepia"}),
            ErrorCode::kInvalidArgument);
}

TEST_F(WorkbenchBaselineTest, NeverWritesOutsideTheSnapshotDirectory) {
  EXPECT_EQ(Refusal({.story = "../../layout-card--default", .mode = "dark"}), ErrorCode::kNotFound);
  EXPECT_EQ(Refusal({.story = "layout-card--default", .mode = "dark/../../x"}),
            ErrorCode::kInvalidArgument);
  EXPECT_FALSE(std::filesystem::exists(temp_.Path() / "snapshots"));
}

TEST_F(WorkbenchBaselineTest, RefusesASymbolicLinkOutOfTheSnapshotDirectory) {
  const std::filesystem::path outside = temp_.Path() / "outside";
  std::filesystem::create_directories(outside);
  std::filesystem::create_directories(temp_.Path() / "snapshots");
  std::error_code error;
  std::filesystem::create_directory_symlink(
      outside, temp_.Path() / "snapshots" / "layout-card--default", error);
  if (error) {
    GTEST_SKIP() << "symbolic links are not available: " << error.message();
  }
  EXPECT_EQ(Refusal({.story = "layout-card--default", .mode = "dark"}),
            ErrorCode::kFailedPrecondition);
  EXPECT_TRUE(std::filesystem::is_empty(outside));
}

TEST_F(WorkbenchBaselineTest, ReportsAStoryThatFailsWhileDrawing) {
  const Expected<BaselineResult> result =
      service_.AcceptBaseline({.story = "layout-card--default", .mode = "200"});
  ASSERT_FALSE(result);
  EXPECT_NE(result.error().message.find("cards are not drawn"), std::string::npos);
  EXPECT_FALSE(std::filesystem::exists(temp_.Path() / "snapshots"));
}

TEST(WorkbenchBaseline, RefusesAStoryWithoutSnapshotTests) {
  Registry registry;
  {
    const ScopedRegistrationTarget target(registry);
    const Component<sample::CardProps> card{
        .title = "Layout/Card",
        .render = [](sample::CardProps& /*props*/, Ctx& /*ctx*/) {},
        .stories = {
            {.name = "Animated", .snapshot = {.skip = true, .skip_reason = "it never settles"}}}};
  }
  const dsb::testing::TempDir temp;
  const WorkbenchService service(registry, nullptr, Config(temp.Path()));
  const Expected<BaselineResult> result =
      service.AcceptBaseline({.story = "layout-card--animated", .mode = "dark"});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kFailedPrecondition);
  EXPECT_NE(result.error().message.find("it never settles"), std::string::npos);
}

}  // namespace
}  // namespace dsb::services
