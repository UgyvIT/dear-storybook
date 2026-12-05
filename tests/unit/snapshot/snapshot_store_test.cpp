#include "dsb/snapshot/snapshot_store.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"
#include "dsb/base/slug.h"
#include "dsb/core/mode.h"
#include "dsb/core/mode_parser.h"

#include "support/image_matchers.h"
#include "support/temp_dir.h"

namespace dsb::snapshot {
namespace {

namespace fs = std::filesystem;

// A small image whose pixels all differ, so a round trip that reorders bytes fails.
Image Gradient(int width, int height) {
  Image image(width, height);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      image.At(x, y) = {.r = static_cast<std::uint8_t>(x * 40),
                        .g = static_cast<std::uint8_t>(y * 60),
                        .b = 0x80,
                        .a = static_cast<std::uint8_t>(255 - x)};
    }
  }
  return image;
}

void Touch(const fs::path& path) {
  ASSERT_TRUE(WriteFileAtomic(path, std::string_view("not a baseline")));
}

class SnapshotStoreTest : public ::testing::Test {
 protected:
  [[nodiscard]] fs::path Root() const { return temp_.Path() / "__snapshots__"; }

  void SaveBaseline(std::string_view story_id, std::string_view mode_id) const {
    ASSERT_TRUE(store_.Save(story_id, mode_id, Gradient(3, 2)));
  }

  testing::TempDir temp_;
  SnapshotStore store_{Root()};
};

TEST_F(SnapshotStoreTest, LaysBaselinesOutByStoryAndMode) {
  EXPECT_EQ(store_.Root(), Root());
  EXPECT_EQ(store_.PathFor("test-label--default", "dark-normal-100"),
            Root() / "test-label--default" / "dark-normal-100.png");
}

TEST_F(SnapshotStoreTest, KeepsTheDotsOfAModeIdInTheFileName) {
  EXPECT_EQ(store_.PathFor("test-label--default", "dark-normal-100-v.phone").filename(),
            "dark-normal-100-v.phone.png");
}

TEST_F(SnapshotStoreTest, LoadsWhatItSaved) {
  ASSERT_TRUE(store_.Save("test-label--default", "dark-normal-100", Gradient(5, 4)));
  EXPECT_TRUE(fs::is_regular_file(Root() / "test-label--default" / "dark-normal-100.png"));
  const Expected<Image> loaded = store_.Load("test-label--default", "dark-normal-100");
  ASSERT_TRUE(loaded) << loaded.error().ToString();
  EXPECT_THAT(*loaded, testing::ImageEq(Gradient(5, 4)));
}

TEST_F(SnapshotStoreTest, ReplacesAnExistingBaseline) {
  SaveBaseline("test-label--default", "dark-normal-100");
  ASSERT_TRUE(store_.Save("test-label--default", "dark-normal-100", Gradient(7, 1)));
  const Expected<Image> loaded = store_.Load("test-label--default", "dark-normal-100");
  ASSERT_TRUE(loaded);
  EXPECT_THAT(*loaded, testing::ImageEq(Gradient(7, 1)));
}

TEST_F(SnapshotStoreTest, ReportsAMissingBaselineAsNotFound) {
  const Expected<Image> loaded = store_.Load("test-label--default", "light-normal-100");
  ASSERT_FALSE(loaded);
  EXPECT_EQ(loaded.error().code, ErrorCode::kNotFound);
  EXPECT_EQ(loaded.error().message,
            "No baseline for story 'test-label--default' in mode 'light-normal-100'");
  EXPECT_EQ(loaded.error().context,
            store_.PathFor("test-label--default", "light-normal-100").generic_string());
}

TEST_F(SnapshotStoreTest, ReportsAFileThatIsNotAPng) {
  Touch(store_.PathFor("test-label--default", "dark-normal-100"));
  const Expected<Image> loaded = store_.Load("test-label--default", "dark-normal-100");
  ASSERT_FALSE(loaded);
  EXPECT_EQ(loaded.error().code, ErrorCode::kParse);
}

TEST_F(SnapshotStoreTest, RefusesToSaveAnEmptyImage) {
  const Expected<void> saved = store_.Save("test-label--default", "dark-normal-100", Image{});
  ASSERT_FALSE(saved);
  EXPECT_EQ(saved.error().code, ErrorCode::kInvalidArgument);
  EXPECT_FALSE(fs::exists(Root()));
}

TEST_F(SnapshotStoreTest, ReportsAFileThatCannotBeWritten) {
  Touch(Root() / "test-label--default");  // a file where the story directory should be
  const Expected<void> saved =
      store_.Save("test-label--default", "dark-normal-100", Gradient(2, 2));
  ASSERT_FALSE(saved);
  EXPECT_EQ(saved.error().code, ErrorCode::kIo);
}

TEST(ValidateSnapshotKeyTest, AcceptsTheIdsTheRegistryAndModeIdMake) {
  const Mode mode{.theme = "light",
                  .accent = "violet",
                  .density = "compact",
                  .scale_percent = 150,
                  .viewport = {.width = 390, .height = 844, .preset = "phone"},
                  .reduced_motion = true};
  const std::string story_id = MakeStoryId("Kijelzők/Állapotcímke", "Hosszú szöveg");
  EXPECT_TRUE(ValidateSnapshotKey(story_id, ModeId(mode)));
  EXPECT_TRUE(ValidateSnapshotKey("a", "dark-normal-100-v.1366x768"));
  EXPECT_TRUE(ValidateSnapshotKey("snake_case", "x"));
}

// Succeeds when `key` is refused with kInvalidArgument and a message naming `what`.
::testing::AssertionResult Refused(const Expected<void>& key, std::string_view what) {
  if (key) {
    return ::testing::AssertionFailure() << "the " << what << " was accepted";
  }
  if (key.error().code != ErrorCode::kInvalidArgument
      || !key.error().message.starts_with("Invalid " + std::string(what))) {
    return ::testing::AssertionFailure() << key.error().ToString();
  }
  return ::testing::AssertionSuccess();
}

TEST(ValidateSnapshotKeyTest, RejectsIdsThatAreNotPlainFileNames) {
  const std::string too_long(kMaxSnapshotIdLength + 1, 'a');
  for (const std::string& id :
       {std::string(), std::string("."), std::string(".."), std::string(".hidden"),
        std::string("../escape"), std::string("a/b"), std::string("a\\b"), std::string("Upper"),
        std::string("with space"), std::string("colon:"), std::string("nul\0", 4), too_long}) {
    EXPECT_TRUE(Refused(ValidateSnapshotKey(id, "dark-normal-100"), "story id")) << id;
    EXPECT_TRUE(Refused(ValidateSnapshotKey("test-label--default", id), "mode id")) << id;
  }
  EXPECT_TRUE(ValidateSnapshotKey(std::string(kMaxSnapshotIdLength, 'a'), "m"));
}

TEST_F(SnapshotStoreTest, LoadAndSaveStayInsideTheStore) {
  const Expected<void> saved = store_.Save("..", "escaped", Gradient(2, 2));
  ASSERT_FALSE(saved);
  EXPECT_EQ(saved.error().code, ErrorCode::kInvalidArgument);
  EXPECT_FALSE(fs::exists(temp_.Path() / "escaped.png"));
  EXPECT_FALSE(store_.Save("test-label--default", "../../escaped", Gradient(2, 2)));
  EXPECT_FALSE(fs::exists(temp_.Path() / "escaped.png"));

  const Expected<Image> loaded = store_.Load("../__snapshots__", "dark-normal-100");
  ASSERT_FALSE(loaded);
  EXPECT_EQ(loaded.error().code, ErrorCode::kInvalidArgument);
}

TEST_F(SnapshotStoreTest, HoldsNothingBeforeTheFirstSave) {
  const Expected<std::vector<SnapshotKey>> keys = store_.List();
  ASSERT_TRUE(keys) << keys.error().ToString();
  EXPECT_TRUE(keys->empty());
}

TEST_F(SnapshotStoreTest, ListsBaselinesSortedByStoryAndMode) {
  SaveBaseline("test-label--default", "light-normal-100");
  SaveBaseline("test-card--default", "dark-normal-100");
  SaveBaseline("test-label--default", "dark-normal-100");
  SaveBaseline("test-label--default", "dark-normal-100-v.phone");
  const Expected<std::vector<SnapshotKey>> keys = store_.List();
  ASSERT_TRUE(keys) << keys.error().ToString();
  const std::vector<SnapshotKey> expected{
      {.story_id = "test-card--default", .mode_id = "dark-normal-100"},
      {.story_id = "test-label--default", .mode_id = "dark-normal-100"},
      {.story_id = "test-label--default", .mode_id = "dark-normal-100-v.phone"},
      {.story_id = "test-label--default", .mode_id = "light-normal-100"}};
  EXPECT_EQ(*keys, expected);
}

TEST_F(SnapshotStoreTest, IgnoresFilesThatAreNotBaselines) {
  SaveBaseline("test-label--default", "dark-normal-100");
  Touch(Root() / "README.md");
  Touch(Root() / "loose.png");
  Touch(Root() / "test-label--default" / "notes.txt");
  Touch(Root() / "test-label--default" / "Dark-normal-100.png");
  Touch(Root() / "test-label--default" / "nested" / "dark-normal-100.png");
  Touch(Root() / ".git" / "dark-normal-100.png");
  Touch(Root() / "Upper-Case" / "dark-normal-100.png");
  ASSERT_TRUE(EnsureDirectory(Root() / "test-label--default" / "folder.png"));
  const Expected<std::vector<SnapshotKey>> keys = store_.List();
  ASSERT_TRUE(keys) << keys.error().ToString();
  const std::vector<SnapshotKey> expected{
      {.story_id = "test-label--default", .mode_id = "dark-normal-100"}};
  EXPECT_EQ(*keys, expected);
}

TEST_F(SnapshotStoreTest, FailsToListARootThatIsNotADirectory) {
  Touch(Root());
  const Expected<std::vector<SnapshotKey>> keys = store_.List();
  ASSERT_FALSE(keys);
  EXPECT_EQ(keys.error().code, ErrorCode::kIo);
  EXPECT_EQ(keys.error().context, Root().generic_string());
}

TEST_F(SnapshotStoreTest, FindsBaselinesNoLongerExpected) {
  SaveBaseline("test-label--default", "dark-normal-100");
  SaveBaseline("test-label--default", "dark-compact-100");
  SaveBaseline("test-label--renamed", "dark-normal-100");
  SaveBaseline("test-card--default", "dark-normal-100");
  const std::vector<SnapshotKey> expected{
      {.story_id = "test-label--default", .mode_id = "dark-normal-100"},
      {.story_id = "test-card--default", .mode_id = "dark-normal-100"},
      {.story_id = "test-card--default", .mode_id = "light-normal-100"}};  // missing: not orphan
  const Expected<std::vector<SnapshotKey>> orphans = store_.FindOrphans(expected);
  ASSERT_TRUE(orphans) << orphans.error().ToString();
  const std::vector<SnapshotKey> want{
      {.story_id = "test-label--default", .mode_id = "dark-compact-100"},
      {.story_id = "test-label--renamed", .mode_id = "dark-normal-100"}};
  EXPECT_EQ(*orphans, want);
}

TEST_F(SnapshotStoreTest, FindsNoOrphansWhenEveryBaselineIsExpected) {
  SaveBaseline("test-label--default", "dark-normal-100");
  const std::vector<SnapshotKey> expected{
      {.story_id = "test-label--default", .mode_id = "dark-normal-100"},
      {.story_id = "test-label--default", .mode_id = "dark-normal-100"}};
  const Expected<std::vector<SnapshotKey>> orphans = store_.FindOrphans(expected);
  ASSERT_TRUE(orphans);
  EXPECT_TRUE(orphans->empty());
}

TEST_F(SnapshotStoreTest, ReportsEveryBaselineAsOrphanWhenNothingIsExpected) {
  SaveBaseline("test-label--default", "dark-normal-100");
  const Expected<std::vector<SnapshotKey>> orphans = store_.FindOrphans({});
  ASSERT_TRUE(orphans);
  ASSERT_EQ(orphans->size(), 1U);
  EXPECT_EQ(orphans->front().story_id, "test-label--default");
}

TEST_F(SnapshotStoreTest, PassesListFailuresThroughFindOrphans) {
  Touch(Root());
  EXPECT_FALSE(store_.FindOrphans({}));
}

}  // namespace
}  // namespace dsb::snapshot
