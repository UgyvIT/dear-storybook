#include "workbench_server.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "dsb/base/base64.h"
#include "dsb/base/file_io.h"
#include "dsb/image/png.h"

#include "support/json_schema_check.h"
#include "support/mcp_client.h"

namespace dsb::mcp_tools::testing {

services::ProjectConfig TestProject(const std::filesystem::path& root) {
  services::ProjectConfig config;
  config.root = root;
  config.snapshot_dir = root / "snapshots";
  config.output_dir = root / "out";
  config.stories_dir = root / "stories";
  config.default_modes = {"dark", "light"};
  return config;
}

WorkbenchServerTest::WorkbenchServerTest(
    const WorkbenchToolOptions& options,
    services::ProjectConfig (*project)(const std::filesystem::path&))
    : stories_(StoryFile()),  // temp_ comes first, so StoryFile() can be asked here
      service_(std::make_unique<services::WorkbenchService>(stories_.Get(), nullptr,
                                                            project(temp_.Path()))),
      server_(mcp::testing::TestServerInfo()) {
  std::filesystem::create_directories(StoryFile().parent_path());
  EXPECT_TRUE(WriteFileAtomic(StoryFile(), kStoryFileText));
  const Expected<void> registered = RegisterWorkbench(server_, *service_, options);
  EXPECT_TRUE(registered) << (registered ? "" : registered.error().ToString());
}

std::filesystem::path WorkbenchServerTest::StoryFile() const {
  return temp_.Path() / "stories" / "fixture.stories.cpp";
}

Json WorkbenchServerTest::ListedTools() {
  return mcp::testing::Call(server_, "tools/list").at("tools");
}

Json WorkbenchServerTest::ListedTool(std::string_view name) {
  for (const Json& tool : ListedTools()) {
    if (tool.at("name") == name) {
      return tool;
    }
  }
  return nullptr;
}

Json WorkbenchServerTest::CallTool(std::string_view name, Json arguments) {
  return mcp::testing::Call(server_, "tools/call",
                            {{"name", name}, {"arguments", std::move(arguments)}});
}

Json WorkbenchServerTest::Structured(std::string_view name, Json arguments) {
  const Json result = CallTool(name, std::move(arguments));
  if (result.value("isError", false)) {
    ADD_FAILURE() << name << " failed: " << result.dump(2);
    return nullptr;
  }
  const Json structured = result.value("structuredContent", Json());
  EXPECT_TRUE(
      dsb::testing::MatchesSchema(structured, ListedTool(name).value("outputSchema", Json())))
      << name;
  EXPECT_EQ(Json::parse(result.at("content").at(0).at("text").get<std::string>()), structured);
  return structured;
}

Json WorkbenchServerTest::ToolErrorOf(std::string_view name, Json arguments) {
  const Json result = CallTool(name, std::move(arguments));
  if (!result.value("isError", false)) {
    ADD_FAILURE() << name << " succeeded: " << result.dump(2);
    return nullptr;
  }
  EXPECT_FALSE(result.contains("structuredContent"));
  return Json::parse(result.at("content").at(0).at("text").get<std::string>()).at("error");
}

std::vector<Image> WorkbenchServerTest::ImagesOf(const Json& result) {
  std::vector<Image> images;
  for (const Json& block : result.at("content")) {
    if (block.at("type") != "image") {
      continue;
    }
    EXPECT_EQ(block.at("mimeType"), "image/png");
    const Expected<std::vector<std::uint8_t>> bytes =
        base64::Decode(block.at("data").get<std::string>());
    Expected<Image> image = bytes ? DecodePng(*bytes) : Unexpected(bytes.error());
    if (!image) {
      ADD_FAILURE() << image.error().ToString();
      continue;
    }
    images.push_back(std::move(image).value());
  }
  return images;
}

}  // namespace dsb::mcp_tools::testing
