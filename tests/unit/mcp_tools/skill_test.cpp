// The storybook's skill: its name, its files as a client lists and reads them, links that stay
// inside the skill, and texts that follow the write policy. The texts themselves are goldens, so
// that a change to them is reviewed as Markdown.

#include "dsb/mcp/skill.h"

#include <format>
#include <regex>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/core/mode.h"

#include "skill.h"
#include "skill_texts.h"
#include "support/golden.h"
#include "support/mcp_client.h"
#include "workbench_server.h"

namespace dsb::mcp_tools {
namespace {

using mcp::testing::Call;
using testing::WorkbenchServerTest;

constexpr std::string_view kPrefix = "skill://dearstorybook/";

// The skill's files as skills/list names them, relative to the skill: "SKILL.md", ...
std::vector<std::string> ListedPaths(mcp::Server& server) {
  const Json skills = Call(server, "skills/list").at("skills");
  EXPECT_EQ(skills.size(), 1U);
  std::vector<std::string> paths;
  for (const Json& entry : skills.at(0).at("resources")) {
    const std::string uri = entry.at("uri").get<std::string>();
    EXPECT_TRUE(uri.starts_with(kPrefix)) << uri;
    paths.push_back(uri.substr(kPrefix.size()));
  }
  return paths;
}

std::string ReadFile(mcp::Server& server, std::string_view path) {
  const Json result =
      Call(server, "resources/read", {{"uri", std::string(kPrefix) + std::string(path)}});
  return result.at("contents").at(0).at("text").get<std::string>();
}

// The relative targets of the Markdown links in `text`: "workflows/a.md" in "[A](workflows/a.md)".
std::vector<std::string> RelativeLinks(const std::string& text) {
  static const std::regex kLink(R"(\]\(([^):]+)\))");
  std::vector<std::string> links;
  for (std::sregex_iterator it(text.begin(), text.end(), kLink), end; it != end; ++it) {
    links.push_back((*it)[1].str());
  }
  return links;
}

TEST(SkillName, FollowsTheProgramInTheSkillAlphabet) {
  EXPECT_EQ(SkillName("demo_storybook"), "demo-storybook");
  EXPECT_EQ(SkillName("DearStorybook"), "dearstorybook");
  EXPECT_EQ(SkillName("__my  storybook 2__"), "my-storybook-2");
  EXPECT_EQ(SkillName(""), "storybook");
  EXPECT_EQ(SkillName("_-_"), "storybook");
}

class SkillTest : public WorkbenchServerTest {};

TEST_F(SkillTest, ListsTheOverviewWorkflowsAndModesReference) {
  EXPECT_EQ(ListedPaths(Server()),
            (std::vector<std::string>{"SKILL.md", "workflows/new-component.md",
                                      "workflows/review-component.md", "workflows/visual-change.md",
                                      "reference/modes.md"}));
}

TEST_F(SkillTest, LinksOnlyToItsOwnFiles) {
  const std::vector<std::string> paths = ListedPaths(Server());
  const std::set<std::string> files(paths.begin(), paths.end());
  const std::vector<std::string> links = RelativeLinks(ReadFile(Server(), "SKILL.md"));
  EXPECT_EQ(links.size(), 4U);
  for (const std::string& link : links) {
    EXPECT_TRUE(files.contains(link)) << link;
  }
}

TEST_F(SkillTest, ListsTheStorybooksOwnModeValues) {
  const std::string modes = ReadFile(Server(), "reference/modes.md");
  for (const std::string& theme : Service().Modes().themes) {
    EXPECT_NE(modes.find(std::format("`{}`", theme)), std::string::npos) << theme;
  }
  for (const Viewport& viewport : Service().Modes().viewports) {
    EXPECT_NE(
        modes.find(std::format("`{}` ({}x{})", viewport.preset, viewport.width, viewport.height)),
        std::string::npos)
        << viewport.preset;
  }
}

// A host that offers neither "dark" nor "normal" starts its modes from its own first values.
TEST(SkillTexts, GiveTheDefaultsOfTheHostsOwnModes) {
  ModeSpace space;
  space.themes = {"day", "night"};
  space.densities = {"cozy", "roomy"};
  const std::string modes = ModesReference({.program = "app", .modes = space});
  EXPECT_NE(modes.find("default to `day`, `cozy` and `100`"), std::string::npos) << modes;
}

// An axis the host lists nothing on holds Mode{}'s value, which the table names; a host may offer
// no scales, viewport presets or backgrounds at all.
TEST(SkillTexts, NameWhatAnAxisWithoutValuesHolds) {
  ModeSpace space;
  space.themes.clear();
  space.scales.clear();
  space.viewports.clear();
  space.backgrounds.clear();
  const std::string modes = ModesReference({.program = "app", .modes = space});
  EXPECT_NE(modes.find("| theme | `dark` |"), std::string::npos) << modes;
  EXPECT_NE(modes.find("| scale | any percent from 25 to 400 |"), std::string::npos) << modes;
  EXPECT_NE(modes.find("| viewport | any size; `auto` fits the content |"), std::string::npos)
      << modes;
  EXPECT_NE(modes.find("This host offers no backgrounds: leave render's `background` argument "
                       "out."),
            std::string::npos)
      << modes;
}

TEST_F(SkillTest, MatchesTheReviewedTexts) {
  for (const std::string& path : ListedPaths(Server())) {
    EXPECT_TRUE(dsb::testing::MatchesGolden("mcp_tools/skill/" + path, ReadFile(Server(), path)));
  }
}

TEST_F(SkillTest, LeavesBaselinesToTheUserWithoutTheWriteTools) {
  const std::string overview = ReadFile(Server(), "SKILL.md");
  EXPECT_EQ(overview.find("accept_baseline"), std::string::npos);
  EXPECT_NE(overview.find("test --update-baselines"), std::string::npos);
}

class WritableSkillTest : public WorkbenchServerTest {
 protected:
  WritableSkillTest() : WorkbenchServerTest({.allow_write = true}) {}
};

TEST_F(WritableSkillTest, OffersTheWriteToolsAfterTheUserConfirms) {
  const std::string overview = ReadFile(Server(), "SKILL.md");
  EXPECT_NE(overview.find("**accept_baseline**"), std::string::npos);
  EXPECT_NE(overview.find("ask the user first"), std::string::npos);
  EXPECT_NE(ReadFile(Server(), "workflows/new-component.md")
                .find("record them with "
                      "accept_baseline"),
            std::string::npos);
}

}  // namespace
}  // namespace dsb::mcp_tools
