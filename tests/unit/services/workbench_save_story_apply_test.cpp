#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"
#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"
#include "support/temp_dir.h"

namespace dsb::services {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kStoryFileText = "// Status badge stories\n";

/// The fixture storybook declared in <temp>/stories/badge.stories.cpp, with storiesDir set to
/// <temp>/stories: what applying a saved story may write to.
class WorkbenchSaveStoryApplyTest : public ::testing::Test {
 protected:
  WorkbenchSaveStoryApplyTest() {
    fs::create_directories(StoriesDir());
    WriteStoryFile(kStoryFileText);
    config_.root = temp_.Path();
    config_.stories_dir = StoriesDir();
  }

  [[nodiscard]] fs::path StoriesDir() const { return temp_.Path() / "stories"; }
  [[nodiscard]] fs::path StoryFile() const { return StoriesDir() / "badge.stories.cpp"; }

  void WriteStoryFile(std::string_view text) const {
    ASSERT_TRUE(WriteFileAtomic(StoryFile(), text));
  }

  [[nodiscard]] std::string StoryFileText() const {
    return ReadTextFile(StoryFile()).value_or(std::string("<unreadable>"));
  }

  [[nodiscard]] Expected<SaveStoryResult> Apply(std::string_view name = "Waiting again") const {
    const dsb::testing::FixtureStorybook stories(StoryFile());
    const WorkbenchService service(stories.Get(), nullptr, config_);
    return service.SaveStory(
        {.story = "display-status-badge--warning", .name = std::string(name), .apply = true});
  }

  // The result; the test fails if applying failed.
  [[nodiscard]] SaveStoryResult Applied(std::string_view name = "Waiting again") const {
    Expected<SaveStoryResult> result = Apply(name);
    if (!result) {
      ADD_FAILURE() << result.error().ToString();
      return {};
    }
    return std::move(result).value();
  }

  // The error of an apply that must fail.
  [[nodiscard]] Error Refusal() const {
    const Expected<SaveStoryResult> result = Apply();
    if (result) {
      ADD_FAILURE() << "applied " << result->story_id;
      return {};
    }
    return result.error();
  }

  dsb::testing::TempDir temp_;
  ProjectConfig config_;
};

TEST_F(WorkbenchSaveStoryApplyTest, AppendsTheCodeToTheStoryFile) {
  const SaveStoryResult result = Applied();
  EXPECT_TRUE(result.applied);
  EXPECT_TRUE(result.can_apply);
  EXPECT_EQ(result.file, fs::canonical(StoryFile()));
  EXPECT_EQ(StoryFileText(), std::string(kStoryFileText) + "\n" + result.code);
}

TEST_F(WorkbenchSaveStoryApplyTest, AddsAMissingFinalNewlineFirst) {
  WriteStoryFile("// Status badge stories");
  const SaveStoryResult result = Applied();
  EXPECT_EQ(StoryFileText(), "// Status badge stories\n\n" + result.code);
}

TEST_F(WorkbenchSaveStoryApplyTest, KeepsTheLineEndsOfACrlfFile) {
  WriteStoryFile("// Status badge stories\r\n");
  const SaveStoryResult result = Applied();
  std::string crlf_code;
  for (const char c : result.code) {
    crlf_code += c == '\n' ? std::string("\r\n") : std::string(1, c);
  }
  EXPECT_EQ(StoryFileText(), "// Status badge stories\r\n\r\n" + crlf_code);
  EXPECT_EQ(result.code.find('\r'), std::string::npos);  // the result itself stays LF
}

TEST_F(WorkbenchSaveStoryApplyTest, AppendsSeveralStoriesInTurn) {
  const SaveStoryResult first = Applied("Waiting again");
  const SaveStoryResult second = Applied("Waiting once more");
  EXPECT_EQ(StoryFileText(), std::string(kStoryFileText) + "\n" + first.code + "\n" + second.code);
}

TEST_F(WorkbenchSaveStoryApplyTest, RefusesToSaveTheSameStoryTwice) {
  static_cast<void>(Applied());
  const std::string once = StoryFileText();
  const Error error = Refusal();
  EXPECT_EQ(error.code, ErrorCode::kFailedPrecondition);
  EXPECT_NE(
      error.message.find("already holds the saved story 'display-status-badge--waiting-again'"),
      std::string::npos)
      << error.message;
  EXPECT_EQ(error.context, fs::canonical(StoryFile()).string());
  EXPECT_EQ(StoryFileText(), once);
}

// "Waiting 2" and "Waiting2" have ids of their own but one variable: the second would not
// compile.
TEST_F(WorkbenchSaveStoryApplyTest, RefusesANameWhoseVariableTheFileDeclares) {
  static_cast<void>(Applied("Waiting 2"));
  const std::string once = StoryFileText();
  const Expected<SaveStoryResult> second = Apply("Waiting2");
  ASSERT_FALSE(second);
  EXPECT_EQ(second.error().code, ErrorCode::kFailedPrecondition);
  EXPECT_NE(second.error().message.find("kSavedDisplayStatusBadgeWaiting2"), std::string::npos)
      << second.error().message;
  EXPECT_EQ(StoryFileText(), once);
}

// As a version control system that locks files leaves it: the atomic write would replace it.
TEST_F(WorkbenchSaveStoryApplyTest, RefusesAReadOnlyStoryFile) {
  fs::permissions(StoryFile(), fs::perms::owner_read);
  if (std::ofstream(StoryFile(), std::ios::app).is_open()) {
    fs::permissions(StoryFile(), fs::perms::owner_read | fs::perms::owner_write);
    GTEST_SKIP() << "permissions do not restrict this user";
  }
  const Error error = Refusal();
  const fs::perms after = fs::status(StoryFile()).permissions();
  fs::permissions(StoryFile(), fs::perms::owner_read | fs::perms::owner_write);
  EXPECT_EQ(error.code, ErrorCode::kFailedPrecondition);
  EXPECT_NE(error.message.find("read-only"), std::string::npos) << error.message;
  EXPECT_EQ(StoryFileText(), kStoryFileText);
  EXPECT_EQ(after, fs::perms::owner_read);
}

TEST_F(WorkbenchSaveStoryApplyTest, ReportsASavedStoryWithoutApplying) {
  static_cast<void>(Applied());
  const dsb::testing::FixtureStorybook stories(StoryFile());
  const WorkbenchService service(stories.Get(), nullptr, config_);
  const Expected<SaveStoryResult> result =
      service.SaveStory({.story = "display-status-badge--warning", .name = "Waiting again"});
  ASSERT_TRUE(result) << result.error().ToString();
  EXPECT_FALSE(result->can_apply);
  EXPECT_NE(result->blocked_reason.find("already holds the saved story"), std::string::npos);
  EXPECT_EQ(result->file, StoryFile());  // as recorded
}

TEST_F(WorkbenchSaveStoryApplyTest, RefusesWithoutAStoriesDirectory) {
  config_.stories_dir.clear();
  EXPECT_EQ(Refusal().code, ErrorCode::kFailedPrecondition);
  EXPECT_EQ(StoryFileText(), kStoryFileText);
}

TEST_F(WorkbenchSaveStoryApplyTest, RefusesAStoryFileOutsideTheStoriesDirectory) {
  config_.stories_dir = temp_.Path() / "other";
  fs::create_directories(config_.stories_dir);
  const Error error = Refusal();
  EXPECT_EQ(error.code, ErrorCode::kFailedPrecondition);
  EXPECT_NE(error.message.find("is outside storiesDir"), std::string::npos);
  EXPECT_EQ(StoryFileText(), kStoryFileText);
}

TEST_F(WorkbenchSaveStoryApplyTest, RefusesAMissingStoryFile) {
  fs::remove(StoryFile());
  const Error error = Refusal();
  EXPECT_EQ(error.code, ErrorCode::kNotFound);
  EXPECT_EQ(error.context, StoryFile().string());
  EXPECT_FALSE(fs::exists(StoryFile()));
}

TEST_F(WorkbenchSaveStoryApplyTest, RefusesALinkOutOfTheStoriesDirectory) {
  const fs::path outside = temp_.Path() / "outside.cpp";
  ASSERT_TRUE(WriteFileAtomic(outside, kStoryFileText));
  fs::remove(StoryFile());
  std::error_code error;
  fs::create_symlink(outside, StoryFile(), error);
  if (error) {
    GTEST_SKIP() << "symbolic links are not available: " << error.message();
  }
  EXPECT_EQ(Refusal().code, ErrorCode::kFailedPrecondition);
  EXPECT_EQ(ReadTextFile(outside).value_or(std::string()), kStoryFileText);
}

TEST_F(WorkbenchSaveStoryApplyTest, ReportsAStoryFileItCannotRead) {
  fs::permissions(StoryFile(), fs::perms::none);
  if (ReadTextFile(StoryFile())) {
    fs::permissions(StoryFile(), fs::perms::owner_all);
    GTEST_SKIP() << "permissions do not restrict this user";
  }
  const Error error = Refusal();
  fs::permissions(StoryFile(), fs::perms::owner_all);
  EXPECT_EQ(error.code, ErrorCode::kIo);
  EXPECT_EQ(error.context, fs::canonical(StoryFile()).string());
  EXPECT_NE(error.message.find(StoryFile().string()), std::string::npos) << error.message;
}

// The atomic write needs a temporary sibling, which a read-only directory refuses: the preview
// used to offer an append that then failed.
TEST_F(WorkbenchSaveStoryApplyTest, RefusesAStoryFileInAReadOnlyDirectory) {
  fs::permissions(StoriesDir(), fs::perms::owner_read | fs::perms::owner_exec);
  if (WriteFileAtomic(StoriesDir() / "probe.tmp", "x")) {
    fs::permissions(StoriesDir(), fs::perms::owner_all);
    GTEST_SKIP() << "permissions do not restrict this user";
  }
  const dsb::testing::FixtureStorybook stories(StoryFile());
  const WorkbenchService service(stories.Get(), nullptr, config_);
  const Expected<SaveStoryResult> preview =
      service.SaveStory({.story = "display-status-badge--warning", .name = "Waiting again"});
  const Error error = Refusal();
  fs::permissions(StoriesDir(), fs::perms::owner_all);
  ASSERT_TRUE(preview) << preview.error().ToString();
  EXPECT_FALSE(preview->can_apply);
  EXPECT_NE(preview->blocked_reason.find("directory"), std::string::npos)
      << preview->blocked_reason;
  EXPECT_EQ(error.code, ErrorCode::kFailedPrecondition);
  EXPECT_EQ(error.context, fs::canonical(StoriesDir()).string());
  EXPECT_EQ(StoryFileText(), kStoryFileText);
}

}  // namespace
}  // namespace dsb::services
