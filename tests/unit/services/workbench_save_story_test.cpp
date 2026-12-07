#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/file_io.h"
#include "dsb/core/component.h"
#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"
#include "support/temp_dir.h"

// NOLINTBEGIN(readability-identifier-naming,misc-non-private-member-variables-in-classes)
namespace save_fixture {
namespace {

/// Props whose type name is a template instantiation, which saved code cannot name.
template <class T>
struct BoxedProps {
  T value{};
};

template <class T, class V>
void Describe(BoxedProps<T>& p, V& v) {
  v.field("value", p.value);
}

/// A list whose elements have a read-only member.
struct Row {
  int id = 0;
  std::string title;
};

template <class V>
void Describe(Row& r, V& v) {
  v.field("id", r.id).readonly();
  v.field("title", r.title);
}

struct RowsProps {
  std::vector<Row> rows{{.id = 1, .title = "a"}, {.id = 2, .title = "b"}};
};

template <class V>
void Describe(RowsProps& p, V& v) {
  v.field("rows", p.rows);
}

}  // namespace
}  // namespace save_fixture
// NOLINTEND(readability-identifier-naming,misc-non-private-member-variables-in-classes)

namespace dsb::services {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kStoryFileText = "// Status badge stories\n";

fs::path StoryFileIn(const fs::path& root) {
  return root / "stories" / "badge.stories.cpp";
}

// Writes the story file under `root` and returns a config whose storiesDir holds it.
ProjectConfig CreateProject(const fs::path& root) {
  fs::create_directories(StoryFileIn(root).parent_path());
  EXPECT_TRUE(WriteFileAtomic(StoryFileIn(root), kStoryFileText));
  ProjectConfig config;
  config.root = root;
  config.stories_dir = root / "stories";
  return config;
}

bool Contains(std::string_view text, std::string_view part) {
  return text.find(part) != std::string_view::npos;
}

/// The fixture storybook, its components declared in <temp>/stories/badge.stories.cpp, with
/// storiesDir set to <temp>/stories. Nothing here applies; see workbench_save_story_apply_test.
class WorkbenchSaveStoryTest : public ::testing::Test {
 protected:
  WorkbenchSaveStoryTest()
      : stories_(StoryFile()), service_(stories_.Get(), nullptr, CreateProject(temp_.Path())) {}

  [[nodiscard]] fs::path StoryFile() const { return StoryFileIn(temp_.Path()); }

  // The result; the test fails if saving failed.
  [[nodiscard]] SaveStoryResult Save(const SaveStoryParams& params) const {
    Expected<SaveStoryResult> result = service_.SaveStory(params);
    if (!result) {
      ADD_FAILURE() << result.error().ToString();
      return {};
    }
    return std::move(result).value();
  }

  // The error of a save that must fail.
  [[nodiscard]] Error Refusal(const SaveStoryParams& params) const {
    const Expected<SaveStoryResult> result = service_.SaveStory(params);
    if (result) {
      ADD_FAILURE() << "saved " << result->story_id;
      return {};
    }
    return result.error();
  }

  dsb::testing::TempDir temp_;
  dsb::testing::FixtureStorybook stories_;
  WorkbenchService service_;
};

TEST_F(WorkbenchSaveStoryTest, ReturnsTheCodeOfTheNewStory) {
  const SaveStoryResult result =
      Save({.story = "display-status-badge--warning", .name = "Waiting again"});
  EXPECT_EQ(result.story_id, "display-status-badge--waiting-again");
  EXPECT_EQ(result.name, "Waiting again");
  EXPECT_EQ(result.code,
            "// dsb:saved-story display-status-badge--waiting-again\n"
            "namespace sample {\n"
            "static const dsb::ExtraStories<BadgeProps> kSavedDisplayStatusBadgeWaitingAgain{\n"
            "    .component = \"Display/Status badge\",\n"
            "    .from = \"Warning\",\n"
            "    .stories = {{.name = \"Waiting again\",\n"
            "                 .args = [](BadgeProps& props) {\n"
            "                   props = {.text = \"Waiting for truck\", .tone = Tone::Warning};\n"
            "                 }}},\n"
            "};\n"
            "}  // namespace sample\n");
  EXPECT_FALSE(result.applied);
}

TEST_F(WorkbenchSaveStoryTest, AppliesTheArgsOverTheStorysOwn) {
  const SaveStoryResult result = Save({.story = "display-status-badge--long-text",
                                       .name = "Short",
                                       .args = {{"text", "Short"}, {"tone", "Danger"}}});
  EXPECT_TRUE(Contains(result.code,
                       "props = {.text = \"Short\", .tone = Tone::Danger, .maxWidth = 120.0f};"))
      << result.code;
  EXPECT_TRUE(Contains(result.code, ".from = \"Long text\",\n"));
}

TEST_F(WorkbenchSaveStoryTest, KeepsTheStorysArgsWithoutOverrides) {
  const SaveStoryParams params{.story = "display-status-badge--warning", .name = "Again"};
  const std::string expected = Save(params).code;
  EXPECT_TRUE(Contains(expected, ".tone = Tone::Warning"));
  SaveStoryParams empty_object = params;
  empty_object.args = Json::object();
  EXPECT_EQ(Save(empty_object).code, expected);
}

TEST_F(WorkbenchSaveStoryTest, LeavesTheArgsOutWhenTheyEqualTheDefaults) {
  const SaveStoryResult result = Save({.story = "display-status-badge--warning",
                                       .name = "Plain",
                                       .args = {{"text", "Received"}, {"tone", "Info"}}});
  EXPECT_TRUE(Contains(result.code, "    .stories = {{.name = \"Plain\"}},\n")) << result.code;
}

TEST_F(WorkbenchSaveStoryTest, TrimsTheName) {
  const SaveStoryResult result =
      Save({.story = "display-status-badge--default", .name = "  Waiting again\t"});
  EXPECT_EQ(result.name, "Waiting again");
  EXPECT_EQ(result.story_id, "display-status-badge--waiting-again");
  EXPECT_TRUE(Contains(result.code, ".name = \"Waiting again\""));
}

TEST_F(WorkbenchSaveStoryTest, RefusesAnUnknownStory) {
  const Error error = Refusal({.story = "display-status-badge--warnign", .name = "X"});
  EXPECT_EQ(error.code, ErrorCode::kNotFound);
  EXPECT_TRUE(Contains(error.message, "did you mean 'display-status-badge--warning'?"));
}

TEST_F(WorkbenchSaveStoryTest, RefusesArgsThatDoNotFitTheProps) {
  const Error enumerator = Refusal(
      {.story = "display-status-badge--warning", .name = "X", .args = {{"tone", "Purple"}}});
  EXPECT_EQ(enumerator.code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(enumerator.context, "/tone");
  const Error unknown =
      Refusal({.story = "display-status-badge--warning", .name = "X", .args = {{"txt", "A"}}});
  EXPECT_EQ(unknown.code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(unknown.context, "/txt");
  EXPECT_EQ(
      Refusal({.story = "display-status-badge--warning", .name = "X", .args = Json::array()}).code,
      ErrorCode::kInvalidArgument);
}

TEST_F(WorkbenchSaveStoryTest, RefusesInvalidNames) {
  for (const std::string& name :
       {std::string(), std::string("  "), std::string("Line\nbreak"), std::string(81, 'a')}) {
    EXPECT_EQ(Refusal({.story = "display-status-badge--warning", .name = name}).code,
              ErrorCode::kInvalidArgument)
        << name;
  }
}

TEST_F(WorkbenchSaveStoryTest, RefusesANameWhoseIdTheComponentHas) {
  const Error error = Refusal({.story = "display-status-badge--default", .name = "Long-TEXT"});
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
  EXPECT_TRUE(Contains(error.message, "the story 'Long text'")) << error.message;
  EXPECT_EQ(error.context, "display-status-badge--long-text");
}

TEST_F(WorkbenchSaveStoryTest, ReportsThatItCanApply) {
  const SaveStoryResult result =
      Save({.story = "display-status-badge--warning", .name = "Waiting again"});
  EXPECT_TRUE(result.can_apply);
  EXPECT_EQ(result.blocked_reason, "");
  EXPECT_EQ(result.file, fs::canonical(StoryFile()));
  EXPECT_EQ(ReadTextFile(StoryFile()).value_or(std::string()), kStoryFileText);
}

TEST(WorkbenchSaveStory, ReportsWhyItCannotApply) {
  const dsb::testing::FixtureStorybook stories;  // declared in the test sources
  const ComponentEntry* const card = stories.Get().FindComponent("layout-card");
  ASSERT_NE(card, nullptr);
  const std::string recorded = card->source_file;
  const WorkbenchService disabled(stories.Get(), nullptr, ProjectConfig{});
  const Expected<SaveStoryResult> result =
      disabled.SaveStory({.story = "layout-card--default", .name = "Wide"});
  ASSERT_TRUE(result) << result.error().ToString();
  EXPECT_FALSE(result->can_apply);
  EXPECT_EQ(result->blocked_reason,
            "Saving stories is not enabled: set storiesDir in dearstorybook.json");
  EXPECT_EQ(result->file, recorded);
  EXPECT_FALSE(result->applied);

  const dsb::testing::TempDir temp;
  ProjectConfig elsewhere;
  elsewhere.stories_dir = temp.Path();
  const WorkbenchService outside(stories.Get(), nullptr, elsewhere);
  const Expected<SaveStoryResult> refused =
      outside.SaveStory({.story = "layout-card--default", .name = "Wide"});
  ASSERT_TRUE(refused) << refused.error().ToString();
  EXPECT_FALSE(refused->can_apply);
  EXPECT_TRUE(Contains(refused->blocked_reason, "is outside storiesDir"))
      << refused->blocked_reason;
}

TEST(WorkbenchSaveStory, RefusesPropsTheCodeCannotName) {
  Registry registry;
  {
    const ScopedRegistrationTarget target(registry);
    const Component<save_fixture::BoxedProps<int>> boxed{
        .title = "Boxed", .render = [](save_fixture::BoxedProps<int>& /*props*/, Ctx& /*ctx*/) {}};
  }
  const WorkbenchService service(registry, nullptr, ProjectConfig{});
  const Expected<SaveStoryResult> result =
      service.SaveStory({.story = "boxed--default", .name = "Full", .args = {{"value", 3}}});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kUnsupported);
  EXPECT_TRUE(result.error().context.starts_with("save_fixture::"));
}

// The workbench saves the props' own values: with the first row removed in the controls, the
// second row's id comes back at index 0, which args from a client may not do.
TEST(WorkbenchSaveStory, SavesThePropsOwnReadOnlyValuesWhenAskedTo) {
  Registry registry;
  {
    const ScopedRegistrationTarget target(registry);
    const Component<save_fixture::RowsProps> rows{
        .title = "Rows", .render = [](save_fixture::RowsProps& /*props*/, Ctx& /*ctx*/) {}};
  }
  const WorkbenchService service(registry, nullptr, ProjectConfig{});
  const Json removed = Json::parse(R"({"rows":[{"id":2,"title":"b"}]})");
  const Expected<SaveStoryResult> from_client =
      service.SaveStory({.story = "rows--default", .name = "Second", .args = removed});
  ASSERT_FALSE(from_client);
  EXPECT_EQ(from_client.error().message, "'id' is read-only");
  const Expected<SaveStoryResult> own = service.SaveStory({.story = "rows--default",
                                                           .name = "Second",
                                                           .args = removed,
                                                           .read_only = describe::ReadOnly::kSet});
  ASSERT_TRUE(own) << own.error().ToString();
  EXPECT_TRUE(Contains(own->code, ".id = 2")) << own->code;
}

}  // namespace
}  // namespace dsb::services
