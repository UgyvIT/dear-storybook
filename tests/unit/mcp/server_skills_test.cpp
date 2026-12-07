// The skills extension as a filesystem client such as mcpfs walks it: the capability in
// initialize and server/discover, skills/list from a null cursor, then resources/read of every
// manifest entry, each checked against its size and SHA-256 digest.

#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/sha256.h"
#include "dsb/mcp/json_rpc.h"
#include "dsb/mcp/protocol.h"
#include "dsb/mcp/resource.h"
#include "dsb/mcp/server.h"
#include "dsb/mcp/skill.h"

#include "support/mcp_client.h"

namespace dsb::mcp {
namespace {

using testing::Call;
using testing::CallError;
using testing::Stateless;

Skill GuideSkill() {
  return Skill{
      .name = "guide",
      .description = "How to use the test server: \"quoted\", on one line",
      .body = "# Guide\n\nRead [the tools](references/tools.md).\n",
      .files = {
          {.path = "references/tools.md", .text = "# Tools\n"},
          {.path = "data/modes.json", .text = "{\"modes\":[]}", .mime_type = "application/json"}}};
}

Json InitializeParams() {
  return {{"protocolVersion", "2025-11-25"},
          {"capabilities", Json::object()},
          {"clientInfo", {{"name", "test-client"}, {"version", "0.1"}}}};
}

// Reads `uri` and returns the text of its only contents.
std::string ReadText(Server& server, const std::string& uri) {
  const Json result = Call(server, "resources/read", {{"uri", uri}});
  const Json& contents = result.at("contents");
  EXPECT_EQ(contents.size(), 1U) << uri;
  EXPECT_EQ(contents.at(0).at("uri"), uri);
  return contents.at(0).at("text").get<std::string>();
}

// The `key` of every entry of `entries`, as strings.
std::vector<std::string> Field(const Json& entries, std::string_view key) {
  std::vector<std::string> values;
  for (const Json& entry : entries) {
    values.push_back(entry.at(key).get<std::string>());
  }
  return values;
}

// One resource, so that skill files and provider resources can be told apart.
class OneResource final : public ResourceProvider {
 public:
  [[nodiscard]] std::vector<Resource> List() const override {
    return {{.uri = "test://readme", .name = "readme"}};
  }
  [[nodiscard]] std::vector<ResourceTemplate> Templates() const override { return {}; }
  [[nodiscard]] Expected<std::vector<ResourceContents>> Read(std::string_view uri) const override {
    if (uri != "test://readme") {
      return Unexpected(Error{.code = ErrorCode::kNotFound, .message = "No such resource"});
    }
    std::vector<ResourceContents> contents;
    contents.push_back(ResourceContents::Text(std::string(uri), "text/plain", "readme"));
    return contents;
  }
};

class ServerSkillsTest : public ::testing::Test {
 protected:
  void SetUp() override { ASSERT_TRUE(server_.AddSkill(GuideSkill())); }

  Server server_{testing::TestServerInfo()};
};

TEST(SkillsCapability, IsAbsentUntilASkillIsAdded) {
  Server server(testing::TestServerInfo());
  EXPECT_EQ(Call(server, "initialize", InitializeParams()).at("capabilities"), Json::object());
  EXPECT_EQ(CallError(server, "skills/list").at("code"), kMethodNotFound);
  EXPECT_EQ(CallError(server, "resources/read", {{"uri", "skill://guide/SKILL.md"}}).at("code"),
            kMethodNotFound);
}

TEST_F(ServerSkillsTest, AdvertisesTheExtensionInBothEras) {
  const Json expected = {{"extensions", {{kSkillsExtension, Json::object()}}}};
  EXPECT_EQ(Call(server_, "initialize", InitializeParams()).at("capabilities"), expected);
  EXPECT_EQ(Call(server_, "server/discover", Stateless(kLatestProtocolVersion)).at("capabilities"),
            expected);
}

TEST_F(ServerSkillsTest, ListsEachSkillWithItsFrontMatterAndManifest) {
  const Json result = Call(server_, "skills/list", {{"cursor", nullptr}});
  ASSERT_EQ(result.at("skills").size(), 1U);
  const Json& skill = result.at("skills").at(0);
  EXPECT_EQ(skill.at("uri"), "skill://guide/SKILL.md");
  EXPECT_EQ(skill.at("name"), "guide");
  EXPECT_EQ(skill.at("description"), GuideSkill().description);
  EXPECT_EQ(skill.at("frontmatter"),
            (Json{{"name", "guide"}, {"description", GuideSkill().description}}));
  EXPECT_EQ(Field(skill.at("resources"), "uri"),
            (std::vector<std::string>{"skill://guide/SKILL.md", "skill://guide/references/tools.md",
                                      "skill://guide/data/modes.json"}));
  EXPECT_EQ(Field(skill.at("resources"), "mimeType"),
            (std::vector<std::string>{"text/markdown", "text/markdown", "application/json"}));
}

TEST_F(ServerSkillsTest, ServesEveryManifestEntryWithItsSizeAndDigest) {
  const Json skills = Call(server_, "skills/list").at("skills");
  for (const Json& entry : skills.at(0).at("resources")) {
    const std::string text = ReadText(server_, entry.at("uri").get<std::string>());
    EXPECT_EQ(entry.at("size"), text.size()) << entry.at("uri");
    EXPECT_EQ(entry.at("digest"), "sha256:" + sha256::ToHex(sha256::Hash(text))) << entry.at("uri");
  }
}

TEST_F(ServerSkillsTest, WritesTheFrontMatterAboveTheBody) {
  EXPECT_EQ(ReadText(server_, "skill://guide/SKILL.md"),
            "---\n"
            "name: \"guide\"\n"
            "description: \"How to use the test server: \\\"quoted\\\", on one line\"\n"
            "---\n\n"
            "# Guide\n\nRead [the tools](references/tools.md).\n");
}

// Unquoted, YAML would read names such as these as a boolean, a null or a number.
TEST_F(ServerSkillsTest, QuotesANameYamlWouldReadAsAnotherType) {
  for (const std::string name : {"true", "null", "123", "1e3"}) {
    Skill skill = GuideSkill();
    skill.name = name;
    ASSERT_TRUE(server_.AddSkill(skill)) << name;
    EXPECT_TRUE(ReadText(server_, "skill://" + name + "/SKILL.md")
                    .starts_with("---\nname: \"" + name + "\"\n"))
        << name;
  }
}

TEST_F(ServerSkillsTest, ReportsAnUnknownSkillFileAsAMissingResource) {
  const Json error = CallError(server_, "resources/read", {{"uri", "skill://guide/missing.md"}});
  EXPECT_EQ(error.at("code"), kLegacyResourceNotFound);
  EXPECT_EQ(error.at("data"), (Json{{"uri", "skill://guide/missing.md"}}));
}

TEST_F(ServerSkillsTest, ReadsSkillFilesAndProviderResourcesSideBySide) {
  server_.SetResourceProvider(std::make_unique<OneResource>());
  EXPECT_EQ(ReadText(server_, "test://readme"), "readme");
  EXPECT_EQ(ReadText(server_, "skill://guide/references/tools.md"), "# Tools\n");
  const Json resources = Call(server_, "resources/list").at("resources");
  EXPECT_EQ(resources.size(), 1U);
}

TEST_F(ServerSkillsTest, RefusesACursorItNeverHandedOut) {
  EXPECT_EQ(CallError(server_, "skills/list", {{"cursor", "next"}}).at("code"), kInvalidParams);
}

TEST_F(ServerSkillsTest, RefusesMalformedSkillsAndKeepsTheListUnchanged) {
  const auto with = [](auto change) {
    Skill skill = GuideSkill();
    skill.name = "other";
    change(skill);
    return skill;
  };
  const std::vector<std::pair<std::string_view, Skill>> cases = {
      {"taken name", GuideSkill()},
      {"upper case", with([](Skill& skill) { skill.name = "Guide"; })},
      {"empty name", with([](Skill& skill) { skill.name.clear(); })},
      {"no description", with([](Skill& skill) { skill.description.clear(); })},
      {"description not UTF-8", with([](Skill& skill) { skill.description = "caf\xe9"; })},
      {"parent segment", with([](Skill& skill) { skill.files.at(0).path = "../tools.md"; })},
      {"absolute path", with([](Skill& skill) { skill.files.at(0).path = "/tools.md"; })},
      {"dot segment", with([](Skill& skill) { skill.files.at(0).path = "a/./b.md"; })},
      {"fragment mark", with([](Skill& skill) { skill.files.at(0).path = "a#b.md"; })},
      {"query mark", with([](Skill& skill) { skill.files.at(0).path = "a?b.md"; })},
      {"percent sign", with([](Skill& skill) { skill.files.at(0).path = "a%20b.md"; })},
      {"space", with([](Skill& skill) { skill.files.at(0).path = "a b.md"; })},
      {"own SKILL.md", with([](Skill& skill) { skill.files.at(0).path = "SKILL.md"; })},
      {"same path twice",
       with([](Skill& skill) { skill.files.at(1).path = "references/tools.md"; })},
  };
  for (const auto& [label, skill] : cases) {
    const Expected<void> added = server_.AddSkill(skill);
    ASSERT_FALSE(added) << label;
    EXPECT_EQ(added.error().code, ErrorCode::kInvalidArgument) << label;
  }
  EXPECT_EQ(Call(server_, "skills/list").at("skills").size(), 1U);
}

}  // namespace
}  // namespace dsb::mcp
