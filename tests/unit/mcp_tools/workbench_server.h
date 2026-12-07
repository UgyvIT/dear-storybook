#pragma once

// A server with the storybook's tools over the fixture storybook, and helpers that call its
// tools the way a client does.

#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/error.h"
#include "dsb/base/json.h"
#include "dsb/image/image.h"
#include "dsb/mcp/server.h"
#include "dsb/mcp_tools/workbench_tools.h"
#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"
#include "support/temp_dir.h"

namespace dsb::mcp_tools::testing {

/// The project of the tests: baselines, output and stories in a temporary directory, the
/// fixture stories tested in dark and light.
[[nodiscard]] services::ProjectConfig TestProject(const std::filesystem::path& root);

class WorkbenchServerTest : public ::testing::Test {
 protected:
  /// `project` makes the project's config from its root directory.
  explicit WorkbenchServerTest(
      const WorkbenchToolOptions& options = {},
      services::ProjectConfig (*project)(const std::filesystem::path&) = TestProject);

  /// The tools/list result's tools.
  [[nodiscard]] Json ListedTools();
  /// The tools/list entry of `name`; null when it is not listed.
  [[nodiscard]] Json ListedTool(std::string_view name);
  /// The raw tools/call result.
  [[nodiscard]] Json CallTool(std::string_view name, Json arguments = Json::object());
  /// The structuredContent of a successful call, checked against the tool's outputSchema and
  /// against the text block that repeats it; the test fails otherwise.
  [[nodiscard]] Json Structured(std::string_view name, Json arguments = Json::object());
  /// The error of a call the tool refused; the test fails if it succeeded.
  [[nodiscard]] Json ToolErrorOf(std::string_view name, Json arguments = Json::object());
  /// The images of a tools/call result, decoded; the test fails on a block that is not a PNG.
  [[nodiscard]] static std::vector<Image> ImagesOf(const Json& result);

  [[nodiscard]] mcp::Server& Server() { return server_; }
  [[nodiscard]] const std::filesystem::path& ProjectRoot() const { return temp_.Path(); }
  /// Where the fixture components say they are declared: under storiesDir, so that saved
  /// stories can be appended to it. It starts as kStoryFileText.
  [[nodiscard]] std::filesystem::path StoryFile() const;
  static constexpr std::string_view kStoryFileText = "// The fixture stories\n";
  [[nodiscard]] const services::WorkbenchService& Service() const { return *service_; }
  [[nodiscard]] services::WorkbenchService& MutableService() { return *service_; }

 private:
  dsb::testing::TempDir temp_;
  dsb::testing::FixtureStorybook stories_;
  std::unique_ptr<services::WorkbenchService> service_;
  mcp::Server server_;
};

}  // namespace dsb::mcp_tools::testing
