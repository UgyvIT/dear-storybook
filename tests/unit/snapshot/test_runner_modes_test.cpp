// Which modes a run tests a story in, and what it does with modes it cannot test.

#include <filesystem>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"
#include "dsb/core/mode_parser.h"
#include "dsb/snapshot/evidence.h"
#include "dsb/snapshot/test_runner.h"

#include "runner_fixture.h"

namespace dsb::snapshot {
namespace {

// The mode ids of the smoke cases of a run, in order.
std::vector<std::string> SmokeModeIds(const TestRunResult& result) {
  std::vector<std::string> ids;
  for (const TestCaseResult& c : result.cases) {
    if (c.kind == TestKind::kSmoke) {
      ids.push_back(c.mode_id);
    }
  }
  return ids;
}

TEST_F(RunnerTest, TestsInModeDefaultsWhenNoModesAreGiven) {
  const TestCaseResult smoke =
      Case(Run("snap-label--default"), "snap-label--default", TestKind::kSmoke);
  EXPECT_EQ(smoke.mode_id, "dark-normal-100");
  EXPECT_EQ(smoke.mode, "dark,normal,100");
  EXPECT_EQ(smoke.story_path, "Snap/Label/Default");
}

TEST_F(RunnerTest, TestsEveryStoryInTheGivenModes) {
  TestRunOptions options = Options("snap-label--default");
  options.modes = {Mode{.theme = "light", .density = "compact", .scale_percent = 150}, Mode{}};
  const TestRunResult result = Run(options);
  EXPECT_EQ(SmokeModeIds(result),
            (std::vector<std::string>{"light-compact-150", "dark-normal-100"}));
  EXPECT_EQ(Case(result, "snap-label--default", TestKind::kSmoke, "light-compact-150").mode,
            "light,compact,150");
}

TEST_F(RunnerTest, TestsAStoryWithItsOwnModesInThose) {
  TestRunOptions options = Options("snap-label--themed");
  options.modes = {Mode{}, Mode{.density = "spacious"}};
  EXPECT_EQ(SmokeModeIds(Run(options)), std::vector<std::string>{"light-normal-100"});
}

TEST_F(RunnerTest, CanTestEveryStoryInTheGivenModesRegardless) {
  TestRunOptions options = Options("snap-label--themed");
  options.modes = {Mode{.density = "spacious"}};
  options.ignore_story_modes = true;
  EXPECT_EQ(SmokeModeIds(Run(options)), std::vector<std::string>{"dark-spacious-100"});
}

// Succeeds for the error case of a story whose only mode expression, "sepia", does not parse.
::testing::AssertionResult IsUnreadableModeError(const TestCaseResult& c) {
  if (c.status != TestStatus::kError || !c.mode_id.empty() || c.mode != "sepia") {
    return ::testing::AssertionFailure()
           << TestStatusName(c.status) << " in '" << c.mode_id << "' / '" << c.mode << "'";
  }
  if (!c.message.starts_with("Cannot read the story's modes: ")
      || c.message.find("sepia") == std::string::npos) {
    return ::testing::AssertionFailure() << c.message;
  }
  return ::testing::AssertionSuccess();
}

TEST_F(RunnerTest, ReportsUnreadableStoryModesAsErrors) {
  const TestRunResult result = Run("snap-label--misconfigured");
  ASSERT_EQ(result.Total(), 2);
  EXPECT_EQ(result.errors, 2);
  EXPECT_TRUE(IsUnreadableModeError(result.cases[0]));
  EXPECT_TRUE(IsUnreadableModeError(result.cases[1]));
  EXPECT_EQ(result.cases[0].kind, TestKind::kSmoke);
  EXPECT_EQ(result.cases[1].kind, TestKind::kSnapshot);
}

TEST_F(RunnerTest, ReportsAModeTheHostDoesNotSupportAsErrors) {
  TestRunOptions options = Options("snap-label--default");
  options.modes = {Mode{.theme = "sepia"}, Mode{}};
  const TestRunResult result = Run(options);
  ASSERT_EQ(result.Total(), 4);
  const TestCaseResult smoke =
      Case(result, "snap-label--default", TestKind::kSmoke, "sepia-normal-100");
  EXPECT_EQ(smoke.status, TestStatus::kError);
  EXPECT_TRUE(smoke.message.starts_with("The host does not support this mode: Unknown theme"))
      << smoke.message;
  EXPECT_EQ(Case(result, "snap-label--default", TestKind::kSnapshot, "sepia-normal-100").status,
            TestStatus::kError);
  EXPECT_EQ(Case(result, "snap-label--default", TestKind::kSmoke).status, TestStatus::kPassed);
}

// The images an earlier run left for that mode are out of date too: it was checked again.
TEST_F(RunnerTest, RemovesTheEvidenceOfAModeTheHostNoLongerSupports) {
  const std::filesystem::path stale =
      EvidencePath(OutputDir(), "snap-label--default", "sepia-normal-100", EvidenceKind::kActual);
  ASSERT_TRUE(WriteFileAtomic(stale, "png"));
  TestRunOptions options = Options("snap-label--default");
  options.modes = {Mode{.theme = "sepia"}};
  ASSERT_EQ(Run(options).errors, 2);
  EXPECT_FALSE(std::filesystem::exists(stale));
}

// TestModesFor and EffectiveDiffOptions need no rendering.

TEST(TestModesForTest, ExpandsTheStoryModesAgainstTheModeSpace) {
  const StoryEntry story{.id = "x--y", .modes = {"dark,light", "light,compact"}};
  const Expected<std::vector<Mode>> modes = TestModesFor(story, {}, ModeSpace{});
  ASSERT_TRUE(modes) << modes.error().ToString();
  std::vector<std::string> ids;
  for (const Mode& mode : *modes) {
    ids.push_back(ModeId(mode));
  }
  EXPECT_EQ(ids,
            (std::vector<std::string>{"dark-normal-100", "light-normal-100", "light-compact-100"}));
}

TEST(TestModesForTest, KeepsModesSharingAModeIdOnce) {
  TestRunOptions options;
  options.modes = {Mode{}, Mode{.theme = "light"}, Mode{},
                   Mode{.viewport = {.width = 390, .height = 844, .preset = "phone"}},
                   Mode{.viewport = {.width = 391, .height = 845, .preset = "phone"}}};
  const Expected<std::vector<Mode>> modes = TestModesFor(StoryEntry{}, options, ModeSpace{});
  ASSERT_TRUE(modes);
  ASSERT_EQ(modes->size(), 3U);
  EXPECT_EQ(modes->at(2).viewport.width, 390);
}

TEST(TestModesForTest, FallsBackToModeDefaults) {
  const Expected<std::vector<Mode>> modes = TestModesFor(StoryEntry{}, {}, ModeSpace{});
  ASSERT_TRUE(modes);
  EXPECT_EQ(*modes, std::vector<Mode>{Mode{}});
}

TEST(TestModesForTest, NamesTheStoryWhenItsModesDoNotParse) {
  const StoryEntry story{.id = "x--y", .modes = {"dark,nonsense"}};
  const Expected<std::vector<Mode>> modes = TestModesFor(story, {}, ModeSpace{});
  ASSERT_FALSE(modes);
  EXPECT_EQ(modes.error().code, ErrorCode::kInvalidArgument);
  EXPECT_FALSE(modes.error().context.empty());
}

TEST(EffectiveDiffOptionsTest, LetsTheStoryOverrideEachDefault) {
  const DiffOptions defaults{.threshold = 0.2, .max_diff_ratio = 0.01, .max_diff_pixels = 3};
  EXPECT_EQ(EffectiveDiffOptions(defaults, {}), defaults);
  const DiffOptions effective = EffectiveDiffOptions(
      defaults, {.threshold = 0.0, .max_diff_ratio = 0.5, .max_diff_pixels = 0});
  EXPECT_EQ(effective.threshold, 0.0);
  EXPECT_EQ(effective.max_diff_ratio, 0.5);
  EXPECT_EQ(effective.max_diff_pixels, 0);
  EXPECT_EQ(effective.ignore_antialiasing, defaults.ignore_antialiasing);
  EXPECT_EQ(EffectiveDiffOptions(defaults, {.max_diff_pixels = 9}).threshold, 0.2);
}

}  // namespace
}  // namespace dsb::snapshot
