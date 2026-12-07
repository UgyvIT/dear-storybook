#include <filesystem>
#include <format>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/image/image.h"
#include "dsb/services/project_config.h"

namespace dsb::services {
namespace {

namespace fs = std::filesystem;

// Where the parsed documents live.
fs::path Root() {
  return "/project";
}

Expected<ProjectConfig> Parse(const char* text) {
  return ParseProjectConfig(Json::parse(text), Root());
}

// The error of a document that must be refused.
Error Refusal(const char* text) {
  const Expected<ProjectConfig> config = Parse(text);
  if (config) {
    ADD_FAILURE() << "accepted: " << text;
    return {};
  }
  return config.error();
}

TEST(ParseProjectConfig, ReadsEveryMember) {
  const Expected<ProjectConfig> config = Parse(R"({
    "$schema": "https://example.com/dearstorybook.schema.json",
    "snapshotDir": "ui/__snapshots__",
    "outputDir": "../out",
    "conventionsFile": "docs/conventions.md",
    "storiesDir": "ui/stories",
    "defaultModes": ["dark", "light,compact"],
    "diff": {"threshold": 0.2, "ignoreAntialiasing": false, "maxDiffRatio": 0.01, "maxDiffPixels": 5},
    "build": {"command": ["cmake", "--build", "build"], "cwd": "build", "timeoutSec": 120},
    "mcp": {"imageMaxSide": 512}
  })");
  ASSERT_TRUE(config) << config.error().ToString();
  EXPECT_EQ(config->snapshot_dir, Root() / "ui" / "__snapshots__");
  EXPECT_EQ(config->output_dir, fs::path("/out"));
  EXPECT_EQ(config->conventions_file, Root() / "docs" / "conventions.md");
  EXPECT_EQ(config->stories_dir, Root() / "ui" / "stories");
  EXPECT_EQ(config->default_modes, (std::vector<std::string>{"dark", "light,compact"}));
  EXPECT_EQ(config->diff, (DiffOptions{.threshold = 0.2,
                                       .ignore_antialiasing = false,
                                       .max_diff_ratio = 0.01,
                                       .max_diff_pixels = 5}));
  EXPECT_EQ(config->build.command, (std::vector<std::string>{"cmake", "--build", "build"}));
  EXPECT_EQ(config->build.cwd, Root() / "build");
  EXPECT_EQ(config->build.timeout_sec, 120);
  EXPECT_EQ(config->mcp_image_max_side, 512);
}

TEST(ParseProjectConfig, KeepsDefaultsForMissingMembersOfASection) {
  const Expected<ProjectConfig> config = Parse(R"({"diff": {"threshold": 0.3}})");
  ASSERT_TRUE(config) << config.error().ToString();
  EXPECT_DOUBLE_EQ(config->diff.threshold, 0.3);
  EXPECT_TRUE(config->diff.ignore_antialiasing);
}

TEST(ParseProjectConfig, LeavesAnEmptyPathEmpty) {
  const Expected<ProjectConfig> config = Parse(R"({"conventionsFile": ""})");
  ASSERT_TRUE(config) << config.error().ToString();
  EXPECT_TRUE(config->conventions_file.empty());
}

TEST(ParseProjectConfig, RefusesAnEmptySnapshotDir) {
  const Error error = Refusal(R"({"snapshotDir": ""})");
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(error.context, "/snapshotDir");
}

// Empty, the build would run wherever the server was started.
TEST(ParseProjectConfig, RefusesAnEmptyBuildDirectory) {
  const Error error = Refusal(R"({"build": {"command": ["make"], "cwd": ""}})");
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(error.context, "/build/cwd");
}

// Blank, the program would be refused only by each reload, without naming the setting.
TEST(ParseProjectConfig, RefusesABuildCommandWithoutAProgram) {
  for (const char* const config :
       {R"({"build": {"command": [""]}})", R"({"build": {"command": [" ", "--flag"]}})"}) {
    const Error error = Refusal(config);
    EXPECT_EQ(error.code, ErrorCode::kInvalidArgument) << config;
    EXPECT_EQ(error.context, "/build/command/0") << config;
  }
}

TEST(ParseProjectConfig, SuggestsTheClosestNameForAnUnknownMember) {
  const Error error = Refusal(R"({"snapshotsDir": "x"})");
  EXPECT_NE(error.message.find("snapshotDir"), std::string::npos) << error.message;
}

TEST(ParseProjectConfig, RejectsUnknownMembersOfSections) {
  EXPECT_EQ(Refusal(R"({"diff": {"treshold": 0.1}})").context, "/diff/treshold");
  EXPECT_EQ(Refusal(R"({"build": {"commands": []}})").context, "/build/commands");
}

TEST(ParseProjectConfig, LocatesWrongTypes) {
  EXPECT_EQ(Refusal(R"({"snapshotDir": 3})").context, "/snapshotDir");
  EXPECT_EQ(Refusal(R"({"diff": []})").context, "/diff");
  EXPECT_EQ(Refusal(R"({"build": {"command": "make"}})").context, "/build/command");
  EXPECT_EQ(Refusal(R"([1, 2])").code, ErrorCode::kInvalidArgument);
}

TEST(ParseProjectConfig, RefusesValuesOutOfRange) {
  EXPECT_EQ(Refusal(R"({"diff": {"threshold": 1.5}})").context, "/diff/threshold");
  EXPECT_EQ(Refusal(R"({"diff": {"maxDiffPixels": -1}})").context, "/diff/maxDiffPixels");
  EXPECT_EQ(Refusal(R"({"build": {"timeoutSec": 0}})").context, "/build/timeoutSec");
  EXPECT_EQ(Refusal(R"({"mcp": {"imageMaxSide": 16}})").context, "/mcp/imageMaxSide");
}

// Up to every pixel of the largest image: the bound used to be the MCP image side squared.
TEST(ParseProjectConfig, AllowsEveryPixelOfTheLargestImageToDiffer) {
  const long long largest = static_cast<long long>(kMaxImageExtent) * kMaxImageExtent;
  const std::string all = std::format(R"({{"diff": {{"maxDiffPixels": {}}}}})", largest);
  const Expected<ProjectConfig> config = Parse(all.c_str());
  ASSERT_TRUE(config) << config.error().ToString();
  EXPECT_EQ(config->diff.max_diff_pixels, largest);
  const std::string more = std::format(R"({{"diff": {{"maxDiffPixels": {}}}}})", largest + 1);
  EXPECT_EQ(Refusal(more.c_str()).context, "/diff/maxDiffPixels");
}

TEST(ParseProjectConfig, NeedsAtLeastOneDefaultMode) {
  EXPECT_EQ(Refusal(R"({"defaultModes": []})").context, "/defaultModes");
  EXPECT_EQ(Refusal(R"({"defaultModes": ["", " ; "]})").context, "/defaultModes");
  EXPECT_EQ(Refusal(R"({"defaultModes": [",", " , ; "]})").context, "/defaultModes");
}

}  // namespace
}  // namespace dsb::services
