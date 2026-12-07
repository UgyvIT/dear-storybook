// Snapshot cases in detail: tolerances, skipping, unreadable baselines and the evidence files.

#include <filesystem>
#include <format>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"
#include "dsb/image/png.h"
#include "dsb/snapshot/test_runner.h"

#include "runner_fixture.h"

namespace dsb::snapshot {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kLabel = "snap-label--default";
constexpr std::string_view kTolerant = "snap-label--tolerant";

TEST_F(RunnerTest, ToleratesWhatTheStoryAllows) {
  Record(std::string(kTolerant));
  Tamper(kTolerant, kDefaultModeId, {.x = 2, .y = 2, .width = 5, .height = 4});
  const TestCaseResult tolerated =
      Case(Run(std::string(kTolerant)), kTolerant, TestKind::kSnapshot);
  EXPECT_EQ(tolerated.status, TestStatus::kPassed);
  EXPECT_TRUE(tolerated.message.starts_with("Within tolerance: 20 pixels differ ("))
      << tolerated.message;
  EXPECT_TRUE(tolerated.message.ends_with("; 40 allowed")) << tolerated.message;
  EXPECT_TRUE(tolerated.diff.diff_image.Empty());

  Tamper(kTolerant, kDefaultModeId, {.x = 8, .y = 2, .width = 7, .height = 3});
  const TestCaseResult failed = Case(Run(std::string(kTolerant)), kTolerant, TestKind::kSnapshot);
  EXPECT_EQ(failed.status, TestStatus::kFailed);
  EXPECT_EQ(failed.diff.diff_pixels, 41);
}

TEST_F(RunnerTest, AppliesTheProjectDefaultsToEveryStory) {
  Record(std::string(kLabel));
  Tamper(kLabel, kDefaultModeId, {.x = 2, .y = 2, .width = 3, .height = 3});
  const TestRunResult lenient = Runner({.max_diff_pixels = 9}).Run(Options(std::string(kLabel)));
  EXPECT_EQ(Case(lenient, kLabel, TestKind::kSnapshot).status, TestStatus::kPassed);
  const TestRunResult strict = Runner({.max_diff_pixels = 8}).Run(Options(std::string(kLabel)));
  EXPECT_EQ(Case(strict, kLabel, TestKind::kSnapshot).status, TestStatus::kFailed);
}

TEST_F(RunnerTest, SkipsTheSnapshotsOfStoriesThatAskForIt) {
  const TestRunResult result = Run("snap-label--skipped");
  const TestCaseResult snapshot = Case(result, "snap-label--skipped", TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kSkipped);
  EXPECT_EQ(snapshot.message, "Animated");
  EXPECT_EQ(Case(result, "snap-label--skipped", TestKind::kSmoke).status, TestStatus::kPassed);
  EXPECT_EQ(result.skipped, 1);
  EXPECT_TRUE(result.Succeeded());
  EXPECT_FALSE(fs::exists(BaselineDir()));
}

TEST_F(RunnerTest, ReportsAnUnreadableBaselineAsAnError) {
  const fs::path path = SnapshotStore(BaselineDir()).PathFor(kLabel, kDefaultModeId);
  ASSERT_TRUE(WriteFileAtomic(path, std::string_view("not a png")));
  const TestCaseResult snapshot = Case(Run(std::string(kLabel)), kLabel, TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kError);
  EXPECT_TRUE(snapshot.message.starts_with("Cannot read the baseline: Not a PNG file"))
      << snapshot.message;
  EXPECT_FALSE(snapshot.actual_path.empty());  // something to review
}

// As accepting the baseline replaces it: a damaged file or a Git LFS pointer.
TEST_F(RunnerTest, ReplacesAnUnreadableBaselineWhenUpdating) {
  const fs::path path = SnapshotStore(BaselineDir()).PathFor(kLabel, kDefaultModeId);
  ASSERT_TRUE(WriteFileAtomic(path, std::string_view("version https://git-lfs.github.com/spec")));
  TestRunOptions options = Options(std::string(kLabel));
  options.update_baselines = true;
  const TestCaseResult snapshot = Case(Run(options), kLabel, TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kUpdated);
  EXPECT_TRUE(snapshot.message.starts_with("Unreadable baseline replaced: Not a PNG file"))
      << snapshot.message;
  EXPECT_EQ(SnapshotStore(BaselineDir()).Load(kLabel, kDefaultModeId).value_or(Image()),
            Rendered(kLabel));
}

TEST_F(RunnerTest, ReportsABaselineThatCannotBeWrittenAsAnError) {
  ASSERT_TRUE(WriteFileAtomic(BaselineDir() / kLabel, std::string_view("a file, not a folder")));
  TestRunOptions options = Options(std::string(kLabel));
  options.update_baselines = true;
  const TestCaseResult snapshot = Case(Run(options), kLabel, TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kError);
  EXPECT_TRUE(snapshot.message.starts_with("Cannot ")) << snapshot.message;
  EXPECT_FALSE(snapshot.actual_path.empty());  // what the baseline would have become
}

TEST_F(RunnerTest, FailsWhenTheSizeChanged) {
  Image baseline = Rendered(kLabel);
  baseline = Image(baseline.Width() + 3, baseline.Height(), {.r = 1, .g = 2, .b = 3, .a = 255});
  ASSERT_TRUE(SnapshotStore(BaselineDir()).Save(kLabel, kDefaultModeId, baseline));
  const TestCaseResult snapshot = Case(Run(std::string(kLabel)), kLabel, TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kFailed);
  EXPECT_TRUE(snapshot.diff.size_mismatch);
  const Image actual = Rendered(kLabel);
  EXPECT_EQ(snapshot.message, std::format("The size changed from {}x{} to {}x{}", baseline.Width(),
                                          baseline.Height(), actual.Width(), actual.Height()));
}

TEST_F(RunnerTest, WritesNoEvidenceWithoutAnOutputDirectory) {
  Record(std::string(kLabel));
  Tamper(kLabel, kDefaultModeId, {.x = 2, .y = 2, .width = 2, .height = 2});
  TestRunOptions options = Options("snap-label--default,snap-label--themed");
  options.output_dir.clear();
  const TestRunResult result = Run(options);
  const TestCaseResult failed = Case(result, kLabel, TestKind::kSnapshot);
  EXPECT_EQ(failed.status, TestStatus::kFailed);
  EXPECT_FALSE(failed.diff.diff_image.Empty());
  EXPECT_TRUE(failed.actual_path.empty());
  EXPECT_TRUE(failed.diff_path.empty());
  const TestCaseResult missing =
      Case(result, "snap-label--themed", TestKind::kSnapshot, "light-normal-100");
  EXPECT_EQ(missing.status, TestStatus::kMissingBaseline);
  EXPECT_TRUE(missing.actual_path.empty());
  EXPECT_FALSE(fs::exists(OutputDir()));
}

TEST_F(RunnerTest, NotesEvidenceThatCannotBeWritten) {
  ASSERT_TRUE(WriteFileAtomic(OutputDir(), std::string_view("a file, not a folder")));
  const TestCaseResult snapshot = Case(Run(std::string(kLabel)), kLabel, TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kMissingBaseline);
  EXPECT_TRUE(snapshot.actual_path.empty());
  EXPECT_NE(snapshot.message.find("; could not write "), std::string::npos) << snapshot.message;
}

// A previous run's evidence for the label in Mode{} and in light.
struct StaleEvidence {
  fs::path actual;
  fs::path diff;
  fs::path other_mode;
};

StaleEvidence LeaveStaleEvidence(const fs::path& output_dir) {
  const StaleEvidence stale{.actual = output_dir / kLabel / "dark-normal-100.actual.png",
                            .diff = output_dir / kLabel / "dark-normal-100.diff.png",
                            .other_mode = output_dir / kLabel / "light-normal-100.actual.png"};
  for (const fs::path& path : {stale.actual, stale.diff, stale.other_mode}) {
    EXPECT_TRUE(WriteFileAtomic(path, std::string_view("old")));
  }
  return stale;
}

TEST_F(RunnerTest, ClearsStaleEvidenceWhenItWritesABaseline) {
  const StaleEvidence stale = LeaveStaleEvidence(OutputDir());
  Record(std::string(kLabel));
  EXPECT_FALSE(fs::exists(stale.actual));
  EXPECT_FALSE(fs::exists(stale.diff));
  EXPECT_TRUE(fs::exists(stale.other_mode));
}

TEST_F(RunnerTest, ClearsStaleEvidenceOfPassingCases) {
  Record(std::string(kLabel));
  const StaleEvidence stale = LeaveStaleEvidence(OutputDir());
  EXPECT_EQ(Case(Run(std::string(kLabel)), kLabel, TestKind::kSnapshot).status,
            TestStatus::kPassed);
  EXPECT_FALSE(fs::exists(stale.actual));
  EXPECT_FALSE(fs::exists(stale.diff));
  EXPECT_TRUE(fs::exists(stale.other_mode));
}

// Whatever a case finds now, the images of what an earlier run found are gone: a diff against a
// baseline that no longer exists would sit beside the new actual image.
TEST_F(RunnerTest, ClearsStaleEvidenceOfACaseWithoutABaseline) {
  const StaleEvidence stale = LeaveStaleEvidence(OutputDir());
  EXPECT_EQ(Case(Run(std::string(kLabel)), kLabel, TestKind::kSnapshot).status,
            TestStatus::kMissingBaseline);
  EXPECT_FALSE(fs::exists(stale.diff));
  EXPECT_NE(ReadTextFile(stale.actual).value_or(std::string("old")), "old");  // this run's image
  EXPECT_TRUE(fs::exists(stale.other_mode));
}

TEST_F(RunnerTest, KeepsTheMetricsOfTheRenderOnSnapshotCases) {
  Record(std::string(kLabel));
  const TestRunResult result = Run(std::string(kLabel));
  const TestCaseResult snapshot = Case(result, kLabel, TestKind::kSnapshot);
  const TestCaseResult smoke = Case(result, kLabel, TestKind::kSmoke);
  EXPECT_EQ(snapshot.metrics.vertices, smoke.metrics.vertices);
  EXPECT_EQ(snapshot.metrics.image_width, Rendered(kLabel).Width());
  EXPECT_TRUE(snapshot.logs.empty());
}

}  // namespace
}  // namespace dsb::snapshot
