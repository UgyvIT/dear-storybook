#include "confinement.h"

#include <filesystem>
#include <string>
#include <system_error>

#include <gtest/gtest.h>

#include "support/temp_dir.h"

namespace dsb::services {
namespace {

class EnsureWithinTest : public ::testing::Test {
 protected:
  EnsureWithinTest() { std::filesystem::create_directories(Root()); }

  [[nodiscard]] std::filesystem::path Root() const { return temp_.Path() / "snapshots"; }

  // The error code of the check; kInternal when it passed.
  [[nodiscard]] ErrorCode Refusal(const std::filesystem::path& path) const {
    const Expected<void> inside = EnsureWithin(Root(), path);
    return inside ? ErrorCode::kInternal : inside.error().code;
  }

  dsb::testing::TempDir temp_;
};

TEST_F(EnsureWithinTest, AcceptsFilesInsideTheRootWhetherOrNotTheyExist) {
  EXPECT_TRUE(EnsureWithin(Root(), Root() / "card" / "dark-normal-100.png"));
  EXPECT_TRUE(EnsureWithin(Root() / "", Root() / "card.png"));  // a trailing separator
}

TEST_F(EnsureWithinTest, AcceptsARootNotMadeYetGivenWithATrailingSeparator) {
  const std::filesystem::path root = temp_.Path() / "baselines" / "";  // the first update
  EXPECT_TRUE(EnsureWithin(root, temp_.Path() / "baselines" / "card.png"));
  EXPECT_FALSE(EnsureWithin(root, temp_.Path() / "baselines"));  // the root itself
}

TEST_F(EnsureWithinTest, AcceptsDotDotThatStaysInside) {
  EXPECT_TRUE(EnsureWithin(Root(), Root() / "card" / ".." / "badge" / "dark.png"));
}

TEST_F(EnsureWithinTest, RefusesDotDotThatLeadsOut) {
  EXPECT_EQ(Refusal(Root() / ".." / "elsewhere.png"), ErrorCode::kFailedPrecondition);
  EXPECT_EQ(Refusal(Root() / "card" / ".." / ".." / "x.png"), ErrorCode::kFailedPrecondition);
}

TEST_F(EnsureWithinTest, RefusesASiblingThatSharesTheRootsPrefix) {
  EXPECT_EQ(Refusal(temp_.Path() / "snapshots-old" / "card.png"), ErrorCode::kFailedPrecondition);
}

TEST_F(EnsureWithinTest, RefusesTheRootItselfAndUnrelatedPaths) {
  EXPECT_EQ(Refusal(Root()), ErrorCode::kFailedPrecondition);
  EXPECT_EQ(Refusal(temp_.Path() / "card.png"), ErrorCode::kFailedPrecondition);
}

// The empty path has no absolute form; resolved anyway, it became a root holding every path.
TEST_F(EnsureWithinTest, RefusesAnEmptyRootOrPath) {
  const Expected<void> empty_root = EnsureWithin("", temp_.Path() / "card.png");
  ASSERT_FALSE(empty_root);
  EXPECT_EQ(empty_root.error().code, ErrorCode::kIo);
  EXPECT_EQ(Refusal(""), ErrorCode::kIo);
}

TEST_F(EnsureWithinTest, NamesTheRootAndThePath) {
  const Expected<void> inside = EnsureWithin(Root(), temp_.Path() / "card.png");
  ASSERT_FALSE(inside);
  EXPECT_NE(inside.error().message.find("snapshots"), std::string::npos) << inside.error().message;
  EXPECT_NE(inside.error().context.find("card.png"), std::string::npos);
}

TEST_F(EnsureWithinTest, RefusesASymbolicLinkThatLeadsOut) {
  const std::filesystem::path outside = temp_.Path() / "outside";
  std::filesystem::create_directories(outside);
  std::error_code error;
  std::filesystem::create_directory_symlink(outside, Root() / "card", error);
  if (error) {
    GTEST_SKIP() << "symbolic links are not available: " << error.message();
  }
  EXPECT_EQ(Refusal(Root() / "card" / "dark-normal-100.png"), ErrorCode::kFailedPrecondition);
}

TEST_F(EnsureWithinTest, FollowsARootThatIsASymbolicLink) {
  const std::filesystem::path link = temp_.Path() / "baselines";
  std::error_code error;
  std::filesystem::create_directory_symlink(Root(), link, error);
  if (error) {
    GTEST_SKIP() << "symbolic links are not available: " << error.message();
  }
  EXPECT_TRUE(EnsureWithin(link, link / "card.png"));
  EXPECT_TRUE(EnsureWithin(link, Root() / "card.png"));
}

}  // namespace
}  // namespace dsb::services
