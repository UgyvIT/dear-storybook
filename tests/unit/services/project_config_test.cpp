#include "dsb/services/project_config.h"

#include <filesystem>
#include <string>

#include <gtest/gtest.h>

#include "config_test_files.h"
#include "support/temp_dir.h"

namespace dsb::services {
namespace {

namespace fs = std::filesystem;
using testing::WriteFile;

class LoadProjectConfigTest : public ::testing::Test {
 protected:
  [[nodiscard]] fs::path Root() const { return temp_.Path(); }

  [[nodiscard]] static Expected<ProjectConfig> LoadFrom(const fs::path& start) {
    return LoadProjectConfig({.start_dir = start});
  }

  dsb::testing::TempDir temp_;
};

// For the tests that expect a search from Root() to find no file: they are skipped where one
// lies above the temporary directory, as with a TMPDIR inside a checkout.
class LoadProjectConfigWithNoneAboveTest : public LoadProjectConfigTest {
 protected:
  void SetUp() override {
    for (fs::path directory = Root().parent_path();; directory = directory.parent_path()) {
      if (fs::exists(directory / "dearstorybook.json")) {
        GTEST_SKIP() << "a search from the temporary directory finds "
                     << directory / "dearstorybook.json";
      }
      if (directory == directory.parent_path()) {
        return;
      }
    }
  }
};

TEST_F(LoadProjectConfigWithNoneAboveTest, FillsInDefaultsWithoutAFile) {
  const Expected<ProjectConfig> config = LoadFrom(Root());
  ASSERT_TRUE(config) << config.error().ToString();
  EXPECT_TRUE(config->config_file.empty());
  EXPECT_EQ(config->root, Root().lexically_normal());
  EXPECT_EQ(config->snapshot_dir, Root() / "__snapshots__");
  EXPECT_EQ(config->output_dir, Root() / ".dearstorybook" / "out");
  EXPECT_EQ(config->default_modes, DefaultTestModes());
  EXPECT_EQ(config->diff, DiffOptions{});
  EXPECT_EQ(config->build.cwd, Root());
  EXPECT_EQ(config->build.timeout_sec, 600);
  EXPECT_EQ(config->mcp_image_max_side, 1024);
}

TEST_F(LoadProjectConfigTest, FindsTheFileInAParentDirectory) {
  WriteFile(Root() / "dearstorybook.json", R"({"snapshotDir": "baselines"})");
  const fs::path nested = Root() / "src" / "ui";
  fs::create_directories(nested);
  const Expected<ProjectConfig> config = LoadFrom(nested);
  ASSERT_TRUE(config) << config.error().ToString();
  EXPECT_EQ(config->config_file, Root() / "dearstorybook.json");
  EXPECT_EQ(config->root, Root());
  EXPECT_EQ(config->snapshot_dir, Root() / "baselines");  // relative to the file, not the start
}

TEST_F(LoadProjectConfigTest, PrefersTheExplicitFile) {
  WriteFile(Root() / "dearstorybook.json", R"({"outputDir": "found"})");
  WriteFile(Root() / "ci" / "custom.json", R"({"outputDir": "explicit"})");
  const Expected<ProjectConfig> config =
      LoadProjectConfig({.explicit_path = Root() / "ci" / "custom.json", .start_dir = Root()});
  ASSERT_TRUE(config) << config.error().ToString();
  EXPECT_EQ(config->output_dir, Root() / "ci" / "explicit");
}

TEST_F(LoadProjectConfigTest, PrefersTheBakedDefaultToTheSearch) {
  WriteFile(Root() / "dearstorybook.json", R"({"outputDir": "found"})");
  WriteFile(Root() / "app" / "dearstorybook.json", R"({"outputDir": "baked"})");
  const Expected<ProjectConfig> config = LoadProjectConfig(
      {.baked_default = Root() / "app" / "dearstorybook.json", .start_dir = Root()});
  ASSERT_TRUE(config) << config.error().ToString();
  EXPECT_EQ(config->output_dir, Root() / "app" / "baked");
}

TEST_F(LoadProjectConfigTest, SearchesWhenTheBakedDefaultIsGone) {
  WriteFile(Root() / "dearstorybook.json", R"({"outputDir": "found"})");
  const Expected<ProjectConfig> config = LoadProjectConfig(
      {.baked_default = Root() / "moved" / "dearstorybook.json", .start_dir = Root()});
  ASSERT_TRUE(config) << config.error().ToString();
  EXPECT_EQ(config->output_dir, Root() / "found");
}

TEST_F(LoadProjectConfigTest, FailsForAMissingExplicitFile) {
  const Expected<ProjectConfig> config =
      LoadProjectConfig({.explicit_path = Root() / "nope.json", .start_dir = Root()});
  ASSERT_FALSE(config);
  EXPECT_EQ(config.error().code, ErrorCode::kNotFound);
}

TEST_F(LoadProjectConfigTest, ReportsInvalidJsonWithTheFile) {
  WriteFile(Root() / "dearstorybook.json", R"({"snapshotDir": )");
  const Expected<ProjectConfig> config = LoadFrom(Root());
  ASSERT_FALSE(config);
  EXPECT_EQ(config.error().code, ErrorCode::kParse);
  EXPECT_EQ(config.error().context, (Root() / "dearstorybook.json").string());
}

TEST_F(LoadProjectConfigTest, NamesTheFileInValidationErrors) {
  WriteFile(Root() / "dearstorybook.json", R"({"snapshotDirs": "x"})");
  const Expected<ProjectConfig> config = LoadFrom(Root());
  ASSERT_FALSE(config);
  EXPECT_NE(config.error().message.find("dearstorybook.json"), std::string::npos);
}

TEST_F(LoadProjectConfigWithNoneAboveTest, UsesTheStorybooksSnapshotDirUnlessTheFileNamesOne) {
  const Expected<ProjectConfig> plain = LoadProjectConfig(
      {.start_dir = Root(), .default_snapshot_dir = Root() / "stories" / "snaps"});
  ASSERT_TRUE(plain) << plain.error().ToString();
  EXPECT_EQ(plain->snapshot_dir, Root() / "stories" / "snaps");
  WriteFile(Root() / "dearstorybook.json", R"({"snapshotDir": "mine"})");
  const Expected<ProjectConfig> named = LoadProjectConfig(
      {.start_dir = Root(), .default_snapshot_dir = Root() / "stories" / "snaps"});
  ASSERT_TRUE(named) << named.error().ToString();
  EXPECT_EQ(named->snapshot_dir, Root() / "mine");
}

}  // namespace
}  // namespace dsb::services
