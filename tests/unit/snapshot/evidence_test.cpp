#include "dsb/snapshot/evidence.h"

#include <filesystem>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"

#include "support/temp_dir.h"

namespace dsb::snapshot {
namespace {

TEST(EvidencePath, PutsEachStoryInItsOwnDirectory) {
  EXPECT_EQ(EvidencePath("out", "layout-card--default", "dark-normal-100", EvidenceKind::kActual),
            std::filesystem::path("out/layout-card--default/dark-normal-100.actual.png"));
  EXPECT_EQ(EvidencePath("out", "layout-card--default", "dark-normal-100", EvidenceKind::kDiff),
            std::filesystem::path("out/layout-card--default/dark-normal-100.diff.png"));
}

class RemoveEvidenceTest : public ::testing::Test {
 protected:
  [[nodiscard]] std::filesystem::path Write(std::string_view story, std::string_view mode,
                                            EvidenceKind kind) const {
    std::filesystem::path path = EvidencePath(temp_.Path(), story, mode, kind);
    EXPECT_TRUE(WriteFileAtomic(path, "png"));
    return path;
  }

  dsb::testing::TempDir temp_;
};

TEST_F(RemoveEvidenceTest, RemovesBothImagesOfTheCase) {
  const auto actual = Write("layout-card--default", "dark-normal-100", EvidenceKind::kActual);
  const auto diff = Write("layout-card--default", "dark-normal-100", EvidenceKind::kDiff);
  RemoveEvidence(temp_.Path(), "layout-card--default", "dark-normal-100");
  EXPECT_FALSE(std::filesystem::exists(actual));
  EXPECT_FALSE(std::filesystem::exists(diff));
}

TEST_F(RemoveEvidenceTest, LeavesOtherModesAndStoriesAlone) {
  const auto light = Write("layout-card--default", "light-normal-100", EvidenceKind::kActual);
  const auto other = Write("layout-card--other", "dark-normal-100", EvidenceKind::kActual);
  RemoveEvidence(temp_.Path(), "layout-card--default", "dark-normal-100");
  EXPECT_TRUE(std::filesystem::exists(light));
  EXPECT_TRUE(std::filesystem::exists(other));
}

TEST_F(RemoveEvidenceTest, AcceptsMissingFilesAndNoOutputDirectory) {
  RemoveEvidence(temp_.Path(), "layout-card--default", "dark-normal-100");
  RemoveEvidence({}, "layout-card--default", "dark-normal-100");
  SUCCEED();
}

}  // namespace
}  // namespace dsb::snapshot
