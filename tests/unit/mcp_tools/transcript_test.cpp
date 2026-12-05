// Recorded sessions: what a client sends and receives, message by message. Reviewing a golden
// shows the server as a client meets it: the tools with their schemas, results and errors,
// the resources and the prompts.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"

#include "support/golden.h"
#include "support/mcp_client.h"
#include "workbench_server.h"

namespace dsb::mcp_tools {
namespace {

using mcp::testing::NotificationJson;
using mcp::testing::RequestJson;

// The first text block repeats structuredContent; the golden says so instead of repeating it.
Json Abbreviated(Json response) {
  Json* result = response.contains("result") ? &response["result"] : nullptr;
  if (result == nullptr || !result->contains("structuredContent")) {
    return response;
  }
  Json& text = (*result)["content"][0]["text"];
  if (Json::parse(text.get<std::string>()) == result->at("structuredContent")) {
    text = "<structuredContent, serialized>";
  }
  return response;
}

class TranscriptTest : public testing::WorkbenchServerTest {
 protected:
  [[nodiscard]] Json Record(const std::vector<Json>& messages) {
    Json transcript = Json::array();
    for (const Json& message : messages) {
      transcript.push_back(
          {{"send", message}, {"receive", Abbreviated(mcp::testing::Exchange(Server(), message))}});
    }
    return transcript;
  }
};

TEST_F(TranscriptTest, ExploresTheStorybook) {
  const Json transcript = Record({
      RequestJson("initialize", {{"protocolVersion", "2025-06-18"},
                                 {"capabilities", Json::object()},
                                 {"clientInfo", {{"name", "transcript"}, {"version", "1"}}}}),
      NotificationJson("notifications/initialized"),
      RequestJson("tools/list", nullptr, 2),
      RequestJson("tools/call", {{"name", "list_components"}, {"arguments", Json::object()}}, 3),
      RequestJson("tools/call", {{"name", "list_stories"}, {"arguments", {{"filter", "layout-*"}}}},
                  4),
      RequestJson("tools/call",
                  {{"name", "get_story"}, {"arguments", {{"story", "layout-card--default"}}}}, 5),
      RequestJson("tools/call",
                  {{"name", "get_story"}, {"arguments", {{"story", "layout-crad--default"}}}}, 6),
      RequestJson("resources/list", nullptr, 7),
      RequestJson("resources/templates/list", nullptr, 8),
      RequestJson("resources/read", {{"uri", "dsb://schema/layout-card"}}, 9),
      RequestJson("prompts/list", nullptr, 10),
      RequestJson("prompts/get",
                  {{"name", "describe_visual_change"}, {"arguments", {{"filter", "layout-*"}}}},
                  11),
  });
  EXPECT_TRUE(dsb::testing::MatchesGolden("mcp_tools/discovery_transcript.json",
                                          DumpJsonPretty(transcript) + "\n"));
}

}  // namespace
}  // namespace dsb::mcp_tools
