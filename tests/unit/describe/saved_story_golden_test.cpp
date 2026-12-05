// Compiles the reviewed saved-story golden the way a story file holds it, after the component it
// extends, and checks that the story it declares registers. Both register into the global
// registry during static initialization, in declaration order, as in a real story file.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/json_codec.h"
#include "dsb/dsb.h"

#include "support/sample_components.h"

// NOLINTBEGIN(bugprone-throwing-static-initialization): story files register this way.
namespace sample {

static const dsb::Component<BadgeProps> kStatusBadge{
    .title = "Display/Status badge",
    .render = [](BadgeProps& /*props*/, dsb::Ctx& /*ctx*/) {},
    .stories = {{.name = "Default"},
                {.name = "Long text",
                 .args = [](BadgeProps& props) { props.maxWidth = 120.0F; },
                 .modes = {"dark"},
                 .budget = {.max_vertices = 2000}}},
};

}  // namespace sample

#include "golden/snippets/saved_story.inc"
// NOLINTEND(bugprone-throwing-static-initialization)

namespace dsb::describe {
namespace {

const StoryEntry* SavedStory() {
  return Registry::Global().FindStory("display-status-badge--waiting-for-truck");
}

TEST(SavedStoryGolden, RegistersTheStoryItDeclares) {
  for (const Error& error : Registry::Global().RegistrationErrors()) {
    ADD_FAILURE() << error.ToString();
  }
  const StoryEntry* saved = SavedStory();
  ASSERT_NE(saved, nullptr);
  EXPECT_EQ(saved->name, "Waiting for truck");
  ASSERT_EQ(saved->component, Registry::Global().FindComponent("Display/Status badge"));
  EXPECT_EQ(&saved->component->stories.back(), saved);  // after the component's own stories
}

TEST(SavedStoryGolden, StartsFromTheArgsItSpellsOut) {
  const StoryEntry* saved = SavedStory();
  ASSERT_NE(saved, nullptr);
  const auto args = saved->make_args();
  EXPECT_EQ(ToJsonDiff(args->ReflectInitial(), args->ReflectDefaults()),
            Json::parse(R"({"text": "Waiting for truck", "tone": "Warning"})"));
}

TEST(SavedStoryGolden, InheritsFromTheStoryItWasSavedFrom) {
  const StoryEntry* saved = SavedStory();
  ASSERT_NE(saved, nullptr);
  EXPECT_EQ(saved->modes, (std::vector<std::string>{"dark"}));
  EXPECT_EQ(saved->budget.max_vertices, 2000);
}

}  // namespace
}  // namespace dsb::describe
