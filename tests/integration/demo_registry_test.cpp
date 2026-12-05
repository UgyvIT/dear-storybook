// The demo storybook as the registry holds it: the components of the plan, each documented
// and opening with its defaults, and every story's props surviving a trip through JSON.

#include <array>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/core/args_instance.h"
#include "dsb/core/registry.h"
#include "dsb/describe/json_codec.h"

namespace {

using dsb::ComponentEntry;
using dsb::Json;
using dsb::Registry;
using dsb::StoryEntry;

// The demo components of the plan's section 6, by title.
constexpr std::array<std::string_view, 15> kTitles{
    "Actions/Button",     "Data/Data table",      "Display/Avatar",        "Display/Status badge",
    "Feedback/Alert",     "Feedback/Empty state", "Feedback/Progress bar", "Inputs/Checkbox",
    "Inputs/Radio group", "Inputs/Select",        "Inputs/Slider",         "Inputs/Switch",
    "Inputs/Text field",  "Layout/Card",          "Navigation/Tabs"};

const Registry& Demo() {
  return Registry::Global();
}

// The live args of a fresh instance of `story`, as JSON.
Json InitialArgs(const StoryEntry& story) {
  const std::unique_ptr<dsb::ArgsInstance> args = story.make_args();
  return dsb::describe::ToJson(args->Reflect());
}

TEST(DemoRegistry, RegistersThePlannedComponentsWithoutErrors) {
  EXPECT_TRUE(Demo().RegistrationErrors().empty());
  std::set<std::string_view> titles;
  for (const ComponentEntry* component : Demo().Components()) {
    titles.insert(component->title);
  }
  EXPECT_EQ(titles, std::set<std::string_view>(kTitles.begin(), kTitles.end()));
}

TEST(DemoRegistry, GivesEveryStoryItsOwnId) {
  std::set<std::string> ids;
  for (const ComponentEntry* component : Demo().Components()) {
    for (const StoryEntry& story : component->stories) {
      EXPECT_TRUE(ids.insert(story.id).second) << story.id;
    }
  }
  EXPECT_EQ(ids.size(), Demo().StoryCount());
}

TEST(DemoRegistry, DocumentsEveryComponentWithAtLeastTwoStories) {
  for (const ComponentEntry* component : Demo().Components()) {
    EXPECT_FALSE(component->doc.empty()) << component->id;
    EXPECT_GE(component->stories.size(), 2U) << component->id;
  }
}

// The first story shows the component as Props{} draws it; it may be named after that state
// ("Unchecked", "Empty") rather than "Default".
TEST(DemoRegistry, OpensEveryComponentWithItsDefaults) {
  for (const ComponentEntry* component : Demo().Components()) {
    const std::unique_ptr<dsb::ArgsInstance> args = component->stories.front().make_args();
    EXPECT_EQ(dsb::describe::ToJson(args->Reflect()),
              dsb::describe::ToJson(args->ReflectDefaults()))
        << component->stories.front().id;
  }
}

// Each story's args, applied as JSON to the component's first story, reproduce themselves:
// every field kind the demo uses (enums, optionals, nested groups, lists of strings and of
// structs) survives the codec the controls, the CLI and MCP share.
TEST(DemoRegistry, RoundTripsEveryStorysArgsThroughJson) {
  for (const ComponentEntry* component : Demo().Components()) {
    for (const StoryEntry& story : component->stories) {
      const Json expected = InitialArgs(story);
      const std::unique_ptr<dsb::ArgsInstance> target = component->stories.front().make_args();
      dsb::describe::FieldTree tree = target->Reflect();
      const auto applied = dsb::describe::ApplyJson(tree, expected, target->Buffers());
      ASSERT_TRUE(applied) << story.id << ": " << applied.error().ToString();
      EXPECT_EQ(dsb::describe::ToJson(target->Reflect()), expected) << story.id;
    }
  }
}

}  // namespace
