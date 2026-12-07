// RunBuild with CMake's own command mode as the build, so that the tests run alike everywhere.

#include "dsb/services/build_runner.h"

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/utf8.h"

#include "support/temp_dir.h"

namespace dsb::services {
namespace {

BuildConfig Cmake(std::vector<std::string> args, int timeout_sec = 120) {
  args.insert(args.begin(), DSB_CMAKE_COMMAND);
  return BuildConfig{.command = std::move(args),
                     .cwd = std::filesystem::current_path(),
                     .timeout_sec = timeout_sec};
}

BuildResult Built(const BuildConfig& build) {
  Expected<BuildResult> result = RunBuild(build);
  EXPECT_TRUE(result) << result.error().ToString();
  return result.value_or(BuildResult{});
}

TEST(RunBuild, ReportsASuccessWithTheDiagnosticsItPrinted) {
  const BuildResult result = Built(Cmake({"-E", "echo", "widget.cpp:3:7: warning: unused 'x'"}));
  EXPECT_TRUE(result.built);
  EXPECT_EQ(result.exit_code, 0);
  EXPECT_FALSE(result.timed_out);
  EXPECT_EQ(result.diagnostics, (std::vector<Diagnostic>{{.file = "widget.cpp",
                                                          .line = 3,
                                                          .column = 7,
                                                          .severity = "warning",
                                                          .message = "unused 'x'"}}));
  EXPECT_EQ(result.output_tail, "widget.cpp:3:7: warning: unused 'x'\n");
}

TEST(RunBuild, ReportsAFailedBuildAsAResult) {
  const BuildResult result = Built(Cmake({"-E", "false"}));
  EXPECT_FALSE(result.built);
  EXPECT_NE(result.exit_code, 0);
}

TEST(RunBuild, RunsInTheConfiguredDirectory) {
  const dsb::testing::TempDir temp;
  BuildConfig build = Cmake({"-E", "touch", "built.txt"});
  build.cwd = temp.Path();
  EXPECT_TRUE(Built(build).built);
  EXPECT_TRUE(std::filesystem::exists(temp.Path() / "built.txt"));
}

// The project's own tool, named relative to build.cwd, wherever the server was started.
TEST(RunBuild, FindsARelativeProgramFromTheConfiguredDirectory) {
  const dsb::testing::TempDir temp;
  const std::filesystem::path cmake(DSB_CMAKE_COMMAND);
  std::filesystem::create_directories(temp.Path() / "tools");
  std::error_code error;
  std::filesystem::create_symlink(cmake, temp.Path() / "tools" / cmake.filename(), error);
  if (error) {
    GTEST_SKIP() << "symbolic links are not available: " << error.message();
  }
  const BuildConfig build{
      .command = {(std::filesystem::path(".") / "tools" / cmake.filename()).string(), "-E", "touch",
                  "built.txt"},
      .cwd = temp.Path(),
      .timeout_sec = 120};
  EXPECT_TRUE(Built(build).built);
  EXPECT_TRUE(std::filesystem::exists(temp.Path() / "built.txt"));
}

TEST(RunBuild, StopsABuildThatOutlivesItsTimeout) {
  const BuildResult result = Built(Cmake({"-E", "sleep", "60"}, 1));
  EXPECT_TRUE(result.timed_out);
  EXPECT_FALSE(result.built);
  EXPECT_LT(result.duration, std::chrono::seconds(30));
}

TEST(RunBuild, KeepsOnlyTheEndOfALongOutput) {
  const std::string long_line(3 * kBuildOutputTailBytes, 'x');
  const BuildResult one_line = Built(Cmake({"-E", "echo", long_line}));
  EXPECT_EQ(one_line.output_tail, std::string(kBuildOutputTailBytes - 1, 'x') + "\n");
  const BuildResult two_lines = Built(Cmake({"-E", "echo", long_line + "\nthe end"}));
  EXPECT_EQ(two_lines.output_tail, "the end\n");  // starts at the line in the kept part
}

TEST(RunBuild, KeepsALineThatBeginsWhereTheTailDoes) {
  const std::string first = "error: the first line\n";
  const std::string kept = first + std::string(kBuildOutputTailBytes - first.size() - 1, 'y');
  const BuildResult result = Built(Cmake({"-E", "echo", std::string(100, 'x') + "\n" + kept}));
  EXPECT_EQ(result.output_tail, kept + "\n");
}

TEST(RunBuild, StartsALongLinesTailAtACharacter) {
  std::string long_line;
  for (std::size_t i = 0; i < kBuildOutputTailBytes; ++i) {
    long_line += "\xC3\xA9";  // é, two bytes; with the line break, the cut falls inside one
  }
  const BuildResult result = Built(Cmake({"-E", "echo", long_line}));
  EXPECT_TRUE(utf8::IsValid(result.output_tail));
  EXPECT_EQ(result.output_tail.size(), kBuildOutputTailBytes - 1);
}

// A coloured compiler's output: the cut, with the line break 4 bytes into the colour's escape,
// left ";31m" of it at the start, read as text.
TEST(RunBuild, KeepsColourEscapesOutOfTheTail) {
  const std::string text(kBuildOutputTailBytes - 5, 'x');
  const BuildResult result = Built(Cmake({"-E", "echo", "\x1b[01;31m" + text}));
  EXPECT_EQ(result.output_tail, text + "\n");
}

TEST(RunBuild, NeedsACommand) {
  const Expected<BuildResult> result = RunBuild(BuildConfig{});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kFailedPrecondition);
  EXPECT_NE(result.error().message.find("build.command"), std::string::npos);
}

TEST(RunBuild, ReportsAMissingProgram) {
  const Expected<BuildResult> result =
      RunBuild(BuildConfig{.command = {"./no-such-build-tool"}, .cwd = {}, .timeout_sec = 10});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kNotFound);
}

}  // namespace
}  // namespace dsb::services
