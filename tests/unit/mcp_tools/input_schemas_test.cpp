// Every property a tool's input schema names is one the tool reads: a client that follows the
// schema is never refused for an unknown property. Every tool is offered, the write tools and
// open_in_gui too, with a launcher that starts nothing.

#include <string>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/process.h"

#include "workbench_server.h"

namespace dsb::mcp_tools {
namespace {

using testing::WorkbenchServerTest;

WorkbenchToolOptions EveryTool() {
  return {.allow_write = true,
          .gui = GuiLauncher{.executable = "/opt/storybook/demo",
                             .spawn = [](const ProcessSpec& /*spec*/) -> Expected<int> {
                               ADD_FAILURE() << "a call with a null argument started the window";
                               return 0;
                             }}};
}

class InputSchemasTest : public WorkbenchServerTest {
 protected:
  InputSchemasTest() : WorkbenchServerTest(EveryTool()) {}
};

TEST_F(InputSchemasTest, ReadsEveryPropertyItsSchemaNames) {
  int properties = 0;
  for (const Json& tool : ListedTools()) {
    const std::string name = tool.at("name").get<std::string>();
    const Json listed = tool.at("inputSchema").value("properties", Json::object());
    for (const auto& [key, schema] : listed.items()) {
      ++properties;
      // A null value fits none of them, so the call goes no further than reading its arguments.
      const std::string result = CallTool(name, Json{{key, nullptr}}).dump();
      EXPECT_EQ(result.find("Unknown property"), std::string::npos)
          << name << " lists '" << key << "' but refuses it: " << result;
    }
  }
  EXPECT_GE(properties, 39) << "fewer properties than the tools had when this test was written";
}

}  // namespace
}  // namespace dsb::mcp_tools
