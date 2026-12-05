#include "story_file.h"

#include <filesystem>
#include <string>
#include <system_error>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"

#include "support/temp_dir.h"

namespace dsb::services {
namespace {

namespace fs = std::filesystem;

/// A project in a temporary directory with the stories directory <root>/stories.
class ResolveStoryFileTest : public ::testing::Test {
 protected:
  ResolveStoryFileTest() {
    fs::create_directories(Stories());
    config_.root = temp_.Path();
    config_.stories_dir = Stories();
  }

  [[nodiscard]] fs::path Stories() const { return temp_.Path() / "stories"; }

  // Creates the file (and its directories) and returns its path.
  [[nodiscard]] static fs::path Create(const fs::path& path) {
    fs::create_directories(path.parent_path());
    EXPECT_TRUE(WriteFileAtomic(path, "// stories\n"));
    return path;
  }

  [[nodiscard]] Expected<fs::path> Resolve(const std::string& source_file) const {
    const ComponentEntry component{.title = "Display/Status badge", .source_file = source_file};
    return ResolveStoryFile(component, config_);
  }

  // The resolved path; the test fails if resolution failed.
  [[nodiscard]] fs::path Resolved(const std::string& source_file) const {
    const Expected<fs::path> file = Resolve(source_file);
    if (!file) {
      ADD_FAILURE() << file.error().ToString();
      return {};
    }
    return *file;
  }

  // The error of a resolution that must fail.
  [[nodiscard]] Error Refusal(const std::string& source_file) const {
    const Expected<fs::path> file = Resolve(source_file);
    if (file) {
      ADD_FAILURE() << "resolved to " << *file;
      return {};
    }
    return file.error();
  }

  // Creates a symbolic link; false when the platform or user cannot.
  static bool Link(const fs::path& target, const fs::path& link, bool directory) {
    std::error_code error;
    if (directory) {
      fs::create_directory_symlink(target, link, error);
    } else {
      fs::create_symlink(target, link, error);
    }
    return !error;
  }

  dsb::testing::TempDir temp_;
  ProjectConfig config_;
};

TEST_F(ResolveStoryFileTest, ResolvesTheFileDeclaringTheComponent) {
  const fs::path file = Create(Stories() / "display" / "badge.stories.cpp");
  EXPECT_EQ(Resolved(file.string()), fs::canonical(file));
}

TEST_F(ResolveStoryFileTest, TakesRelativePathsFromTheProjectRoot) {
  const fs::path file = Create(Stories() / "badge.stories.cpp");
  EXPECT_EQ(Resolved("stories/badge.stories.cpp"), fs::canonical(file));
}

TEST_F(ResolveStoryFileTest, ReturnsTheCanonicalPath) {
  const fs::path file = Create(Stories() / "badge.stories.cpp");
  fs::create_directories(Stories() / "display");
  EXPECT_EQ(Resolved((Stories() / "display" / ".." / "badge.stories.cpp").string()),
            fs::canonical(file));
}

TEST_F(ResolveStoryFileTest, RequiresAStoriesDirectory) {
  const fs::path file = Create(Stories() / "badge.stories.cpp");
  config_.stories_dir.clear();
  const Error error = Refusal(file.string());
  EXPECT_EQ(error.code, ErrorCode::kFailedPrecondition);
  EXPECT_EQ(error.message, "Saving stories is not enabled: set storiesDir in dearstorybook.json");
}

TEST_F(ResolveStoryFileTest, RequiresAKnownFile) {
  const Error error = Refusal("");
  EXPECT_EQ(error.code, ErrorCode::kFailedPrecondition);
  EXPECT_EQ(error.message, "The file declaring 'Display/Status badge' is unknown");
  EXPECT_EQ(error.context, "Display/Status badge");
}

TEST_F(ResolveStoryFileTest, ReportsAMissingFile) {
  const fs::path missing = Stories() / "gone.stories.cpp";
  const Error error = Refusal(missing.string());
  EXPECT_EQ(error.code, ErrorCode::kNotFound);
  EXPECT_EQ(error.message, "The story file " + missing.string() + " does not exist");
  EXPECT_EQ(error.context, missing.string());
}

TEST_F(ResolveStoryFileTest, ReportsAMissingStoriesDirectory) {
  const fs::path file = Create(temp_.Path() / "elsewhere" / "badge.stories.cpp");
  config_.stories_dir = temp_.Path() / "no-stories";
  const Error error = Refusal(file.string());
  EXPECT_EQ(error.code, ErrorCode::kNotFound);
  EXPECT_EQ(error.message, "The storiesDir " + config_.stories_dir.string() + " does not exist");
  EXPECT_EQ(error.context, config_.stories_dir.string());
}

TEST_F(ResolveStoryFileTest, RefusesAFileOutsideTheStoriesDirectory) {
  const fs::path file = Create(temp_.Path() / "src" / "badge.stories.cpp");
  const Error error = Refusal(file.string());
  EXPECT_EQ(error.code, ErrorCode::kFailedPrecondition);
  EXPECT_EQ(error.message, "The story file " + fs::canonical(file).string()
                               + " is outside storiesDir (" + fs::canonical(Stories()).string()
                               + ")");
  EXPECT_EQ(error.context, fs::canonical(file).string());
}

TEST_F(ResolveStoryFileTest, RefusesDotDotThatLeadsOut) {
  static_cast<void>(Create(temp_.Path() / "outside.cpp"));
  EXPECT_EQ(Refusal((Stories() / ".." / "outside.cpp").string()).code,
            ErrorCode::kFailedPrecondition);
  EXPECT_EQ(Refusal("stories/../outside.cpp").code, ErrorCode::kFailedPrecondition);
}

TEST_F(ResolveStoryFileTest, RefusesASiblingThatSharesTheDirectorysPrefix) {
  const fs::path file = Create(temp_.Path() / "stories-old" / "badge.stories.cpp");
  EXPECT_EQ(Refusal(file.string()).code, ErrorCode::kFailedPrecondition);
}

TEST_F(ResolveStoryFileTest, RefusesWhatIsNotARegularFile) {
  fs::create_directories(Stories() / "display");
  const Error directory = Refusal((Stories() / "display").string());
  EXPECT_EQ(directory.code, ErrorCode::kFailedPrecondition);
  EXPECT_NE(directory.message.find("is not a regular file"), std::string::npos);
  EXPECT_EQ(Refusal(Stories().string()).code, ErrorCode::kFailedPrecondition);
}

TEST_F(ResolveStoryFileTest, RefusesAFileLinkThatLeadsOut) {
  const fs::path outside = Create(temp_.Path() / "outside.cpp");
  if (!Link(outside, Stories() / "badge.stories.cpp", /*directory=*/false)) {
    GTEST_SKIP() << "symbolic links are not available";
  }
  const Error error = Refusal((Stories() / "badge.stories.cpp").string());
  EXPECT_EQ(error.code, ErrorCode::kFailedPrecondition);
  EXPECT_EQ(error.context, fs::canonical(outside).string());
}

TEST_F(ResolveStoryFileTest, RefusesADirectoryLinkThatLeadsOut) {
  const fs::path outside = Create(temp_.Path() / "elsewhere" / "badge.stories.cpp");
  if (!Link(outside.parent_path(), Stories() / "linked", /*directory=*/true)) {
    GTEST_SKIP() << "symbolic links are not available";
  }
  EXPECT_EQ(Refusal((Stories() / "linked" / "badge.stories.cpp").string()).code,
            ErrorCode::kFailedPrecondition);
}

TEST_F(ResolveStoryFileTest, FollowsALinkedStoriesDirectory) {
  const fs::path file = Create(temp_.Path() / "real" / "badge.stories.cpp");
  if (!Link(temp_.Path() / "real", temp_.Path() / "linked", /*directory=*/true)) {
    GTEST_SKIP() << "symbolic links are not available";
  }
  config_.stories_dir = temp_.Path() / "linked";
  EXPECT_EQ(Resolved((temp_.Path() / "linked" / "badge.stories.cpp").string()),
            fs::canonical(file));
  EXPECT_EQ(Resolved(file.string()), fs::canonical(file));
}

}  // namespace
}  // namespace dsb::services
