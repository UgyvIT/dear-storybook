// resources/list, resources/templates/list and resources/read over a test provider, in both
// protocol eras.

#include <format>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/mcp/json_rpc.h"
#include "dsb/mcp/protocol.h"
#include "dsb/mcp/resource.h"
#include "dsb/mcp/server.h"

#include "support/mcp_client.h"

namespace dsb::mcp {
namespace {

using testing::Call;
using testing::CallError;
using testing::Stateless;

using ContentsList = std::vector<ResourceContents>;

// A readme, a logo, an item family behind a template and a few failing URIs.
class TestResources final : public ResourceProvider {
 public:
  [[nodiscard]] std::vector<Resource> List() const override {
    return {{.uri = "test://readme",
             .name = "readme",
             .title = "Read me",
             .description = "How to use the server",
             .mime_type = "text/markdown"},
            {.uri = "test://items/a", .name = "item-a"}};
  }

  [[nodiscard]] std::vector<ResourceTemplate> Templates() const override {
    return {{.uri_template = "test://items/{id}",
             .name = "item",
             .description = "One item",
             .mime_type = "application/json"}};
  }

  [[nodiscard]] Expected<ContentsList> Read(std::string_view uri) const override {
    const std::string text(uri);
    if (uri == "test://readme") {
      return ContentsList{ResourceContents::Text(text, "text/markdown", "# Hello")};
    }
    if (uri == "test://logo") {
      return ContentsList{ResourceContents::Binary(text, "image/png", {1, 2, 3})};
    }
    if (uri == "test://broken") {
      return MakeError(ErrorCode::kIo, "Disk unreadable");
    }
    if (uri == "test://bad") {
      return MakeError(ErrorCode::kInvalidArgument, "Malformed item URI", "/uri");
    }
    if (const std::optional<UriVariables> variables = MatchUriTemplate("test://items/{id}", uri)) {
      const std::string id = variables->at("id");
      if (id == "missing") {
        return MakeError(ErrorCode::kNotFound, "Unknown item 'missing'");
      }
      return ContentsList{ResourceContents::Text(text, "", DumpJson({{"id", id}}))};
    }
    return MakeError(ErrorCode::kNotFound, std::format("No resource at '{}'", uri));
  }
};

class ResourcesHandlerTest : public ::testing::Test {
 protected:
  ResourcesHandlerTest() { server_.SetResourceProvider(std::make_unique<TestResources>()); }

  [[nodiscard]] Json Read(std::string_view uri) {
    return Call(server_, "resources/read", {{"uri", uri}});
  }

  Server server_{testing::TestServerInfo()};
};

TEST(ResourcesCapability, FollowsTheProvider) {
  Server server(testing::TestServerInfo());
  EXPECT_EQ(CallError(server, "resources/list").at("code"), kMethodNotFound);
  EXPECT_FALSE(Call(server, "server/discover").at("capabilities").contains("resources"));
  server.SetResourceProvider(std::make_unique<TestResources>());
  EXPECT_EQ(Call(server, "server/discover").at("capabilities").at("resources"), Json::object());
  EXPECT_TRUE(Call(server, "resources/list").contains("resources"));
  server.SetResourceProvider(nullptr);
  EXPECT_EQ(CallError(server, "resources/read", {{"uri", "test://readme"}}).at("code"),
            kMethodNotFound);
}

TEST_F(ResourcesHandlerTest, ListsTheConcreteResources) {
  const Json result = Call(server_, "resources/list");
  EXPECT_EQ(result.at("resources"), (Json{{{"uri", "test://readme"},
                                           {"name", "readme"},
                                           {"title", "Read me"},
                                           {"description", "How to use the server"},
                                           {"mimeType", "text/markdown"}},
                                          {{"uri", "test://items/a"}, {"name", "item-a"}}}));
  EXPECT_EQ(result.at("ttlMs"), 0);
  EXPECT_EQ(result.at("cacheScope"), "private");
}

TEST_F(ResourcesHandlerTest, ListsTheTemplates) {
  const Json result = Call(server_, "resources/templates/list");
  EXPECT_EQ(result.at("resourceTemplates"), (Json{{{"uriTemplate", "test://items/{id}"},
                                                   {"name", "item"},
                                                   {"description", "One item"},
                                                   {"mimeType", "application/json"}}}));
  EXPECT_EQ(result.at("cacheScope"), "private");
}

TEST_F(ResourcesHandlerTest, ReadsAResourceByUri) {
  const Json result = Read("test://readme");
  EXPECT_EQ(result.at("contents"),
            (Json{{{"uri", "test://readme"}, {"mimeType", "text/markdown"}, {"text", "# Hello"}}}));
  EXPECT_EQ(result.at("ttlMs"), 0);
  EXPECT_EQ(result.at("resultType"), "complete");
}

TEST_F(ResourcesHandlerTest, ReadsAResourceThroughItsTemplate) {
  EXPECT_EQ(Read("test://items/42").at("contents"),
            (Json{{{"uri", "test://items/42"}, {"text", R"({"id":"42"})"}}}));
  EXPECT_EQ(Read("test://items/a%20b").at("contents")[0].at("text"), R"({"id":"a b"})");
}

TEST_F(ResourcesHandlerTest, EncodesBinaryContentsInBase64) {
  EXPECT_EQ(Read("test://logo").at("contents"),
            (Json{{{"uri", "test://logo"}, {"mimeType", "image/png"}, {"blob", "AQID"}}}));
}

TEST_F(ResourcesHandlerTest, ReportsAnUnknownResourceWithTheLegacyCode) {
  for (const std::string_view uri : {"test://nope", "test://items/missing"}) {
    const Json error = CallError(server_, "resources/read", {{"uri", uri}});
    EXPECT_EQ(error.at("code"), kLegacyResourceNotFound) << uri;
    EXPECT_EQ(error.at("data"), (Json{{"uri", uri}}));
  }
  EXPECT_EQ(CallError(server_, "resources/read", {{"uri", "test://nope"}}).at("message"),
            "No resource at 'test://nope'");
}

TEST_F(ResourcesHandlerTest, ReportsAnUnknownResourceAsInvalidParamsStatelessly) {
  const Json error =
      CallError(server_, "resources/read", Stateless("2026-07-28", {{"uri", "test://nope"}}));
  EXPECT_EQ(error.at("code"), kInvalidParams);
  EXPECT_EQ(error.at("data"), (Json{{"uri", "test://nope"}}));
}

TEST_F(ResourcesHandlerTest, MapsOtherProviderErrors) {
  const Json invalid = CallError(server_, "resources/read", {{"uri", "test://bad"}});
  EXPECT_EQ(invalid.at("code"), kInvalidParams);
  EXPECT_EQ(invalid.at("message"), "Malformed item URI");
  EXPECT_EQ(invalid.at("data"), (Json{{"context", "/uri"}}));
  const Json broken = CallError(server_, "resources/read", {{"uri", "test://broken"}});
  EXPECT_EQ(broken.at("code"), kInternalError);
  EXPECT_EQ(broken.at("message"), "Disk unreadable");
}

TEST_F(ResourcesHandlerTest, RefusesAMissingUri) {
  const Json error = CallError(server_, "resources/read", Json::object());
  EXPECT_EQ(error.at("code"), kInvalidParams);
  EXPECT_EQ(error.at("message"), "Missing required 'uri'");
}

TEST_F(ResourcesHandlerTest, RefusesCursorsOnLists) {
  EXPECT_EQ(CallError(server_, "resources/list", {{"cursor", "x"}}).at("code"), kInvalidParams);
  EXPECT_EQ(CallError(server_, "resources/templates/list", {{"cursor", "x"}}).at("code"),
            kInvalidParams);
}

}  // namespace
}  // namespace dsb::mcp
