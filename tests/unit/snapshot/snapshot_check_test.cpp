#include "snapshot_check.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <gtest/gtest.h>

#include "dsb/core/registry.h"
#include "dsb/harness/render_story.h"
#include "dsb/image/diff.h"
#include "dsb/image/image.h"
#include "dsb/snapshot/snapshot_store.h"

#include "support/temp_dir.h"

namespace dsb::snapshot {
namespace {

TEST(DescribeDiffTest, CountsDifferingPixelsAgainstTheAllowance) {
  const Image image(10, 10);
  DiffResult diff{.diff_pixels = 12, .total_pixels = 100, .diff_ratio = 0.12};
  EXPECT_EQ(DescribeDiff(diff, {}, image, image), "12 pixels differ (12.00% of 100); 0 allowed");
  EXPECT_EQ(DescribeDiff(diff, {.max_diff_ratio = 0.05, .max_diff_pixels = 3}, image, image),
            "12 pixels differ (12.00% of 100); 5 allowed");
  diff = {.diff_pixels = 1, .total_pixels = 100, .diff_ratio = 0.01};
  EXPECT_EQ(DescribeDiff(diff, {.max_diff_pixels = 7}, image, image),
            "1 pixel differs (1.00% of 100); 7 allowed");
}

TEST(DescribeDiffTest, MentionsIgnoredAntiAliasing) {
  const Image image(10, 10);
  const DiffResult diff{
      .diff_pixels = 2, .antialiased_pixels = 5, .total_pixels = 100, .diff_ratio = 0.02};
  EXPECT_EQ(DescribeDiff(diff, {}, image, image),
            "2 pixels differ (2.00% of 100); 0 allowed; 5 anti-aliased ignored");
}

TEST(DescribeDiffTest, ReportsASizeChange) {
  const DiffResult diff{.size_mismatch = true, .diff_pixels = 50, .total_pixels = 60};
  EXPECT_EQ(DescribeDiff(diff, {}, Image(5, 10), Image(6, 10)),
            "The size changed from 5x10 to 6x10");
}

class SnapshotCheckerTest : public ::testing::Test {
 protected:
  static constexpr std::string_view kMode = "dark-normal-100";

  // Checks a 4x4 render, white but for the pixel at (`dot`, 0), as story `id`.
  [[nodiscard]] TestCaseResult Check(std::string id, bool update, int dot = -1) const {
    const SnapshotChecker checker(store_,
                                  {.update_baselines = update, .output_dir = temp_.Path() / "out"});
    harness::RenderOutput output;
    output.image = White();
    if (dot >= 0) {
      output.image.At(dot, 0) = Rgba8{.r = 0, .g = 0, .b = 0, .a = 255};
    }
    TestCaseResult result{.story_id = std::move(id), .mode_id = std::string(kMode)};
    checker.Check(StoryEntry{}, output, result);
    return result;
  }

  [[nodiscard]] static Image White() {
    Image image(4, 4);
    for (int y = 0; y < 4; ++y) {
      for (int x = 0; x < 4; ++x) {
        image.At(x, y) = Rgba8{.r = 255, .g = 255, .b = 255, .a = 255};
      }
    }
    return image;
  }

  dsb::testing::TempDir temp_;
  SnapshotStore store_{temp_.Path() / "baselines"};
};

// Such an id names no baseline, so none can be read or written for it; it used to be reported as
// a baseline that could not be read, with an image the report could not show.
TEST_F(SnapshotCheckerTest, RefusesAStoryIdTooLongToNameASnapshot) {
  const TestCaseResult result = Check(std::string(kMaxSnapshotIdLength + 1, 'a'), true);
  EXPECT_EQ(result.status, TestStatus::kError);
  EXPECT_TRUE(result.message.starts_with("Not compared: Invalid story id")) << result.message;
  EXPECT_TRUE(result.actual_path.empty());
  EXPECT_FALSE(std::filesystem::exists(temp_.Path() / "out"));
}

// Takes the owner's write permission from a directory while it lives, and gives it back however
// the test ends, so that the temporary directory can still be removed.
class WriteProtected {
 public:
  explicit WriteProtected(std::filesystem::path dir) : dir_(std::move(dir)) {
    std::filesystem::permissions(dir_, std::filesystem::perms::owner_write,
                                 std::filesystem::perm_options::remove);
  }
  ~WriteProtected() {
    std::error_code ignored;
    std::filesystem::permissions(dir_, std::filesystem::perms::owner_write,
                                 std::filesystem::perm_options::add, ignored);
  }
  WriteProtected(const WriteProtected&) = delete;
  WriteProtected& operator=(const WriteProtected&) = delete;
  WriteProtected(WriteProtected&&) = delete;
  WriteProtected& operator=(WriteProtected&&) = delete;

 private:
  std::filesystem::path dir_;
};

// What changed is what the reviewer needs, the more so when the baseline stays as it was.
TEST_F(SnapshotCheckerTest, KeepsWhatChangedWhenTheBaselineCannotBeUpdated) {
  ASSERT_TRUE(store_.Save("snap-label--default", kMode, White()));
  const std::filesystem::path story = temp_.Path() / "baselines" / "snap-label--default";
  const WriteProtected protect(story);
  // Root, and Windows, which keeps a read-only directory open to new files, write all the same.
  if (std::ofstream(story / "probe").is_open()) {
    GTEST_SKIP() << "permissions do not restrict this user";
  }
  const TestCaseResult result = Check("snap-label--default", true, 2);
  EXPECT_EQ(result.status, TestStatus::kError);
  EXPECT_TRUE(result.message.starts_with("Cannot write the baseline: ")) << result.message;
  EXPECT_TRUE(result.message.ends_with("1 pixel differs (6.25% of 16); 0 allowed"))
      << result.message;
  EXPECT_FALSE(result.actual_path.empty());
  EXPECT_FALSE(result.diff_path.empty());
}

}  // namespace
}  // namespace dsb::snapshot
