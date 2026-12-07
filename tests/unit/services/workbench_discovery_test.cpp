#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"

namespace dsb::services {
namespace {

// The ids of listed components or stories, in order.
template <class Summary>
std::vector<std::string> Ids(const std::vector<Summary>& summaries) {
  std::vector<std::string> ids;
  ids.reserve(summaries.size());
  for (const Summary& summary : summaries) {
    ids.push_back(summary.id);
  }
  return ids;
}

class WorkbenchDiscoveryTest : public ::testing::Test {
 protected:
  WorkbenchDiscoveryTest() : service_(stories_.Get(), nullptr, Config()) {}

  static ProjectConfig Config() {
    ProjectConfig config;
    config.default_modes = {"dark", "light"};
    return config;
  }

  // The story's info; the test fails if there is none.
  [[nodiscard]] StoryInfo Info(std::string_view id) const {
    Expected<StoryInfo> info = service_.GetStory(id);
    if (!info) {
      ADD_FAILURE() << info.error().ToString();
      return {};
    }
    return std::move(info).value();
  }

  dsb::testing::FixtureStorybook stories_;
  WorkbenchService service_;
};

TEST_F(WorkbenchDiscoveryTest, ListsEveryComponentWithItsStoryCount) {
  const ListComponentsResult result = service_.ListComponents({});
  ASSERT_EQ(result.components.size(), 2U);
  EXPECT_EQ(result.components[0], (ComponentSummary{.id = "display-status-badge",
                                                    .title = "Display/Status badge",
                                                    .category = "Display",
                                                    .name = "Status badge",
                                                    .doc = "Shows the state of an order.",
                                                    .story_count = 3}));
  EXPECT_EQ(result.components[1].id, "layout-card");
  EXPECT_EQ(result.components[1].story_count, 1);  // the implicit Default story
}

TEST_F(WorkbenchDiscoveryTest, FiltersComponentsByTitleOrId) {
  EXPECT_EQ(Ids(service_.ListComponents({.pattern = "layout/*"}).components),
            std::vector<std::string>{"layout-card"});
  EXPECT_EQ(Ids(service_.ListComponents({.pattern = "display-*"}).components),
            std::vector<std::string>{"display-status-badge"});
  EXPECT_TRUE(service_.ListComponents({.pattern = "Forms/*"}).components.empty());
}

TEST_F(WorkbenchDiscoveryTest, ListsStoriesInRegistryOrder) {
  EXPECT_EQ(
      Ids(service_.ListStories({}).stories),
      (std::vector<std::string>{"display-status-badge--default", "display-status-badge--warning",
                                "display-status-badge--long-text", "layout-card--default"}));
}

TEST_F(WorkbenchDiscoveryTest, FiltersStoriesByPathOrId) {
  EXPECT_EQ(Ids(service_.ListStories({.pattern = "Display/*/Long*,*card--default"}).stories),
            (std::vector<std::string>{"display-status-badge--long-text", "layout-card--default"}));
}

TEST_F(WorkbenchDiscoveryTest, MarksStoriesWithAPlayScript) {
  const ListStoriesResult result = service_.ListStories({.pattern = "display-*"});
  ASSERT_EQ(result.stories.size(), 3U);
  EXPECT_FALSE(result.stories[0].has_play);
  EXPECT_EQ(result.stories[2], (StorySummary{.id = "display-status-badge--long-text",
                                             .component = "display-status-badge",
                                             .name = "Long text",
                                             .has_play = true}));
}

TEST_F(WorkbenchDiscoveryTest, DescribesAStory) {
  const StoryInfo info = Info("display-status-badge--long-text");
  EXPECT_EQ(info.story.name, "Long text");
  EXPECT_EQ(info.path, "Display/Status badge/Long text");
  EXPECT_EQ(info.doc, "Wraps at maxWidth.");
  EXPECT_EQ(info.component.id, "display-status-badge");
  EXPECT_EQ(info.modes, (std::vector<std::string>{"dark", "light,compact"}));
  EXPECT_EQ(info.budget, Budget{.max_vertices = 2000});
  EXPECT_EQ(info.snapshot, SnapshotOptions{.threshold = 0.2});
  EXPECT_TRUE(info.has_custom_render);
}

TEST_F(WorkbenchDiscoveryTest, GivesTheStorysArgsAndWhatItChanges) {
  const StoryInfo info = Info("display-status-badge--warning");
  EXPECT_EQ(info.args.at("tone"), "Warning");
  EXPECT_EQ(info.args.at("count"), 3);  // every field, not only the changed ones
  EXPECT_EQ(info.overrides, Json::parse(R"({"text": "Waiting for truck", "tone": "Warning"})"));
}

TEST_F(WorkbenchDiscoveryTest, GivesAPastableSnippetOfTheStorysArgs) {
  EXPECT_EQ(Info("display-status-badge--warning").snippet,
            "StatusBadge(\"##id\", {.text = \"Waiting for truck\", .tone = Tone::Warning});\n");
  EXPECT_EQ(Info("display-status-badge--default").snippet, "StatusBadge(\"##id\", {});\n");
  EXPECT_EQ(Info("layout-card--default").snippet, "Card(\"##id\", {});\n");  // from CardProps
}

TEST_F(WorkbenchDiscoveryTest, ListsTheSiblingStories) {
  const StoryInfo info = Info("display-status-badge--warning");
  ASSERT_EQ(info.siblings.size(), 2U);
  EXPECT_EQ(info.siblings[0].id, "display-status-badge--default");
  EXPECT_EQ(info.siblings[1].id, "display-status-badge--long-text");
  EXPECT_TRUE(Info("layout-card--default").siblings.empty());
}

TEST_F(WorkbenchDiscoveryTest, UsesTheProjectsModesForStoriesWithoutTheirOwn) {
  EXPECT_EQ(Info("display-status-badge--default").modes,
            (std::vector<std::string>{"dark", "light"}));
}

TEST_F(WorkbenchDiscoveryTest, FallsBackToTheComponentDocInTheSchema) {
  EXPECT_EQ(Info("display-status-badge--default").schema.at("description"),
            "Shows the state of an order.");
  EXPECT_EQ(Info("display-status-badge--long-text").schema.at("description"), "Wraps at maxWidth.");
}

TEST_F(WorkbenchDiscoveryTest, SuggestsTheClosestStoryForAnUnknownId) {
  const Expected<StoryInfo> info = service_.GetStory("display-status-badge--warnign");
  ASSERT_FALSE(info);
  EXPECT_EQ(info.error().code, ErrorCode::kNotFound);
  EXPECT_EQ(info.error().context, "display-status-badge--warnign");
  EXPECT_NE(info.error().message.find("did you mean 'display-status-badge--warning'"),
            std::string::npos)
      << info.error().message;
}

TEST_F(WorkbenchDiscoveryTest, BuildsAComponentSchemaFromThePropsDefaults) {
  const Expected<Json> schema = service_.Schema("display-status-badge");
  ASSERT_TRUE(schema) << schema.error().ToString();
  EXPECT_EQ(schema->at("title"), "Display/Status badge");
  EXPECT_EQ(schema->at("properties").at("text").at("default"), "Received");
  EXPECT_EQ(schema->at("properties").at("maxWidth").at("maximum"), 400);
}

TEST_F(WorkbenchDiscoveryTest, AcceptsAComponentTitleForTheSchema) {
  const Expected<Json> schema = service_.Schema("Layout/Card");
  ASSERT_TRUE(schema) << schema.error().ToString();
  EXPECT_EQ(schema->at("title"), "Layout/Card");
}

TEST_F(WorkbenchDiscoveryTest, BuildsAStorySchemaFromTheStorysArgs) {
  const Expected<Json> schema = service_.Schema("display-status-badge--warning");
  ASSERT_TRUE(schema) << schema.error().ToString();
  EXPECT_EQ(schema->at("title"), "Display/Status badge/Warning");
  EXPECT_EQ(schema->at("properties").at("text").at("default"), "Waiting for truck");
}

TEST_F(WorkbenchDiscoveryTest, RefusesAnUnknownSchemaId) {
  const Expected<Json> schema = service_.Schema("layout-crad");
  ASSERT_FALSE(schema);
  EXPECT_EQ(schema.error().code, ErrorCode::kNotFound);
  EXPECT_NE(schema.error().message.find("'layout-card'"), std::string::npos)
      << schema.error().message;
}

TEST_F(WorkbenchDiscoveryTest, DocumentsAComponentByIdOrTitle) {
  const Expected<std::string> by_id = service_.ComponentDocs("layout-card");
  ASSERT_TRUE(by_id) << by_id.error().ToString();
  EXPECT_TRUE(by_id->starts_with("# Card\n"));
  const Expected<std::string> by_title = service_.ComponentDocs("Layout/Card");
  ASSERT_TRUE(by_title) << by_title.error().ToString();
  EXPECT_EQ(*by_id, *by_title);
}

TEST_F(WorkbenchDiscoveryTest, RefusesDocsOfAnUnknownComponent) {
  const Expected<std::string> docs = service_.ComponentDocs("layout-crad");
  ASSERT_FALSE(docs);
  EXPECT_EQ(docs.error().code, ErrorCode::kNotFound);
  EXPECT_NE(docs.error().message.find("'layout-card'"), std::string::npos) << docs.error().message;
}

TEST_F(WorkbenchDiscoveryTest, ServesTheContractWithoutAConventionsFile) {
  EXPECT_TRUE(service_.Conventions().starts_with("# Component conventions\n"));
}

TEST_F(WorkbenchDiscoveryTest, OffersTheAdaptersModes) {
  EXPECT_EQ(service_.Modes().themes, (std::vector<std::string>{"dark", "light"}));
  EXPECT_EQ(service_.Config().default_modes, (std::vector<std::string>{"dark", "light"}));
}

}  // namespace
}  // namespace dsb::services
