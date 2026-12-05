#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/mcp/protocol.h"

#include "support/mcp_client.h"
#include "workbench_server.h"

namespace dsb::mcp_tools {
namespace {

using mcp::testing::Call;
using mcp::testing::CallError;
using testing::WorkbenchServerTest;

class ResourcesTest : public WorkbenchServerTest {
 protected:
  [[nodiscard]] Json ReadOnly(std::string_view uri) {
    const Json contents = Call(Server(), "resources/read", {{"uri", uri}}).at("contents");
    EXPECT_EQ(contents.size(), 1U);
    EXPECT_EQ(contents.at(0).at("uri"), uri);
    return contents.at(0);
  }

  [[nodiscard]] Json ReadError(std::string_view uri) {
    return CallError(Server(), "resources/read", {{"uri", uri}});
  }
};

std::vector<std::string> Uris(const Json& resources) {
  std::vector<std::string> uris;
  for (const Json& resource : resources) {
    uris.push_back(resource.at("uri").get<std::string>());
  }
  return uris;
}

TEST_F(ResourcesTest, ListsTheConventionsAndEachComponentsPages) {
  const Json resources = Call(Server(), "resources/list").at("resources");
  EXPECT_EQ(Uris(resources),
            (std::vector<std::string>{"dsb://conventions", "dsb://components/display-status-badge",
                                      "dsb://schema/display-status-badge",
                                      "dsb://components/layout-card", "dsb://schema/layout-card"}));
  EXPECT_EQ(resources.at(1), Json::parse(R"({
      "uri": "dsb://components/display-status-badge", "name": "components/display-status-badge",
      "title": "Display/Status badge docs", "description": "Shows the state of an order.",
      "mimeType": "text/markdown"})"));
  EXPECT_EQ(resources.at(2).at("mimeType"), "application/schema+json");
}

TEST_F(ResourcesTest, OffersTemplatesForDocsAndSchemas) {
  const Json templates = Call(Server(), "resources/templates/list").at("resourceTemplates");
  ASSERT_EQ(templates.size(), 2U);
  EXPECT_EQ(templates.at(0).at("uriTemplate"), "dsb://components/{id}");
  EXPECT_EQ(templates.at(1).at("uriTemplate"), "dsb://schema/{id}");
}

TEST_F(ResourcesTest, ServesTheConventions) {
  const Json conventions = ReadOnly("dsb://conventions");
  EXPECT_EQ(conventions.at("mimeType"), "text/markdown");
  EXPECT_EQ(conventions.at("text"), Service().Conventions());
}

TEST_F(ResourcesTest, ServesAComponentsDocs) {
  const auto docs = Service().ComponentDocs("layout-card");
  ASSERT_TRUE(docs);
  EXPECT_EQ(ReadOnly("dsb://components/layout-card").at("text"), *docs);
}

TEST_F(ResourcesTest, ServesTheSchemaOfAComponentOrAStory) {
  for (const char* id : {"layout-card", "layout-card--default"}) {
    const Json schema = ReadOnly(std::string("dsb://schema/") + id);
    const auto expected = Service().Schema(id);
    ASSERT_TRUE(expected) << id;
    EXPECT_EQ(Json::parse(schema.at("text").get<std::string>()), *expected) << id;
  }
}

TEST_F(ResourcesTest, ServesEveryListedResource) {
  for (const std::string& uri : Uris(Call(Server(), "resources/list").at("resources"))) {
    EXPECT_FALSE(ReadOnly(uri).at("text").get<std::string>().empty()) << uri;
  }
}

TEST_F(ResourcesTest, SuggestsTheComponentMeantByAMisspelledId) {
  const Json error = ReadError("dsb://components/layout-crad");
  EXPECT_EQ(error.at("code"), mcp::kLegacyResourceNotFound);
  EXPECT_NE(error.at("message").get<std::string>().find("layout-card"), std::string::npos)
      << error.dump();
}

TEST_F(ResourcesTest, NamesTheServedResourcesForAnUnknownUri) {
  const Json error = ReadError("dsb://stories");
  EXPECT_EQ(error.at("code"), mcp::kLegacyResourceNotFound);
  EXPECT_NE(error.at("message").get<std::string>().find("dsb://components/{id}"), std::string::npos)
      << error.dump();
  EXPECT_EQ(ReadError("dsb://schema/").at("code"), mcp::kLegacyResourceNotFound);
}

}  // namespace
}  // namespace dsb::mcp_tools
