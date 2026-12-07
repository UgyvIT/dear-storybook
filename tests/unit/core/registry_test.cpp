#include "dsb/core/registry.h"

#include <cstddef>
#include <functional>
#include <source_location>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/core/component.h"

#include "support/sample_components.h"

namespace dsb {
namespace {

using sample::BadgeProps;

void DrawNothing(BadgeProps& /*props*/, Ctx& /*ctx*/) {}

/// Registers components into a private registry instead of the global one.
class RegistryTest : public ::testing::Test {
 protected:
  static void Register(std::string_view title, std::vector<Story<BadgeProps>> stories = {},
                       bool with_render = true) {
    const Component<BadgeProps> component{
        .title = title,
        .render = with_render ? DrawNothing : std::function<void(BadgeProps&, Ctx&)>{},
        .stories = std::move(stories)};
  }

  [[nodiscard]] std::string FirstError() const {
    return registry_.RegistrationErrors().empty() ? "" : registry_.RegistrationErrors()[0].message;
  }

  Registry registry_;
  ScopedRegistrationTarget target_{registry_};
};

TEST_F(RegistryTest, RegistersComponentsThroughTheAggregate) {
  Register("Display/Status badge", {{.name = "Default"}, {.name = "Long text"}});
  ASSERT_EQ(registry_.Components().size(), 1U);
  const ComponentEntry& badge = *registry_.Components()[0];
  EXPECT_EQ(badge.id, "display-status-badge");
  EXPECT_EQ(badge.category, "Display");
  EXPECT_EQ(badge.name, "Status badge");
  EXPECT_EQ(badge.function, "Badge");
  EXPECT_EQ(badge.props_type, "sample::BadgeProps");
  ASSERT_EQ(badge.stories.size(), 2U);
  EXPECT_EQ(badge.stories[1].id, "display-status-badge--long-text");
  EXPECT_EQ(badge.stories[1].component, &badge);
  EXPECT_EQ(badge.stories[1].Path(), "Display/Status badge/Long text");
}

TEST_F(RegistryTest, RecordsTheFileDeclaringTheComponent) {
  const Component<BadgeProps> badge{.title = "Badge", .render = DrawNothing};
  const std::source_location here = std::source_location::current();
  // The default member initializer must report the aggregate initialization, not component.h:
  // saved stories are appended to this file.
  EXPECT_STREQ(badge.source.file_name(), here.file_name());
  EXPECT_EQ(badge.source.line(), here.line() - 1);
  const ComponentEntry* entry = registry_.FindComponent("badge");
  ASSERT_NE(entry, nullptr);
  EXPECT_EQ(entry->source_file, here.file_name());
}

TEST_F(RegistryTest, DoesNotTouchTheGlobalRegistry) {
  const std::size_t before = Registry::Global().StoryCount();
  Register("Display/Status badge");
  EXPECT_EQ(Registry::Global().StoryCount(), before);
}

TEST_F(RegistryTest, GivesComponentsWithoutStoriesADefaultStory) {
  Register("Display/Status badge");
  ASSERT_EQ(registry_.Components().size(), 1U);
  const ComponentEntry& badge = *registry_.Components()[0];
  ASSERT_EQ(badge.stories.size(), 1U);
  EXPECT_EQ(badge.stories[0].id, "display-status-badge--default");
}

TEST_F(RegistryTest, DerivesTheSpecsAccentFreeIds) {
  Register("Kijelzők/Állapotcímke", {{.name = "Hosszú szöveg levágva"}});
  EXPECT_NE(registry_.FindStory("kijelzok-allapotcimke--hosszu-szoveg-levagva"), nullptr);
}

TEST_F(RegistryTest, TrimsTheCategoryAndTheNameOfATitle) {
  Register(" Display / Status badge ");
  ASSERT_EQ(registry_.Components().size(), 1U);
  const ComponentEntry& badge = *registry_.Components()[0];
  EXPECT_EQ(badge.title, "Display / Status badge");
  EXPECT_EQ(badge.category, "Display");
  EXPECT_EQ(badge.name, "Status badge");
}

TEST_F(RegistryTest, SortsComponentsById) {
  Register("Inputs/Text field");
  Register("Display/Status badge");
  Register("Ábra");  // sorts as "abra"
  const std::vector<const ComponentEntry*> components = registry_.Components();
  ASSERT_EQ(components.size(), 3U);
  EXPECT_EQ(components[0]->id, "abra");
  EXPECT_EQ(components[0]->category, "");
  EXPECT_EQ(components[1]->id, "display-status-badge");
  EXPECT_EQ(components[2]->id, "inputs-text-field");
}

TEST_F(RegistryTest, KeepsEntriesAtStableAddresses) {
  Register("M");
  const ComponentEntry* m = registry_.FindComponent("m");
  for (const char* title : {"A", "B", "C", "D", "E", "Z"}) {
    Register(title);
  }
  EXPECT_EQ(registry_.FindComponent("m"), m);
  EXPECT_EQ(m->stories[0].component, m);
}

TEST_F(RegistryTest, RecordsDuplicateComponentIds) {
  Register("Display/Status badge");
  Register("Display / Status-badge");
  EXPECT_EQ(registry_.Components().size(), 1U);
  EXPECT_EQ(FirstError(),
            "Component 'Display / Status-badge' has the id 'display-status-badge' that "
            "'Display/Status badge' already uses");
}

TEST_F(RegistryTest, RecordsDuplicateStoryIds) {
  Register("Badge", {{.name = "Long text"}, {.name = "Long-text"}});
  EXPECT_TRUE(registry_.Components().empty());
  EXPECT_EQ(FirstError(),
            "Stories 'Long text' and 'Long-text' of 'Badge' have the same id 'badge--long-text'");
}

TEST_F(RegistryTest, RecordsInvalidTitlesAndStories) {
  Register("  ");
  Register("Display/");
  Register("Badge", {{.name = " "}});
  ASSERT_EQ(registry_.RegistrationErrors().size(), 3U);
  EXPECT_EQ(registry_.RegistrationErrors()[0].message,
            "A component needs a title such as \"Display/Status badge\"");
  EXPECT_EQ(registry_.RegistrationErrors()[1].message,
            "The title 'Display/' has no component name after its last '/'");
  EXPECT_EQ(registry_.RegistrationErrors()[2].message, "Story 1 of 'Badge' has no name");
}

// What the aggregate always fills in, an entry built by hand may leave out.
TEST(RegistryAdd, RefusesHandBuiltEntriesWithoutStoriesOrArgs) {
  Registry registry;
  const Expected<void> bare = registry.Add({.title = "Gauge", .has_render = true});
  ASSERT_FALSE(bare);
  EXPECT_EQ(bare.error().message, "Component 'Gauge' has no stories");
  ComponentEntry argless{.title = "Meter", .has_render = true};
  argless.stories.push_back({.name = "Plain"});
  const Expected<void> added = registry.Add(std::move(argless));
  ASSERT_FALSE(added);
  EXPECT_EQ(added.error().message, "Story 'Plain' of 'Meter' cannot create its args");
  EXPECT_EQ(added.error().context, "Meter");
  EXPECT_TRUE(registry.Components().empty());
}

TEST_F(RegistryTest, RequiresSomethingToDraw) {
  Register("Badge", {{.name = "Plain"}}, /*with_render=*/false);
  EXPECT_EQ(FirstError(),
            "Story 'Plain' of 'Badge' has nothing to draw: give the component or the story a "
            "render function");
  Register("Gauge", {{.name = "Own", .render = DrawNothing}}, /*with_render=*/false);
  EXPECT_NE(registry_.FindComponent("gauge"), nullptr);
}

TEST_F(RegistryTest, FindsComponentsByIdOrTitle) {
  Register("Display/Status badge");
  EXPECT_NE(registry_.FindComponent("display-status-badge"), nullptr);
  EXPECT_NE(registry_.FindComponent("Display/Status badge"), nullptr);
  EXPECT_EQ(registry_.FindComponent("status"), nullptr);
  EXPECT_EQ(registry_.FindStory("display-status-badge--nope"), nullptr);
}

TEST_F(RegistryTest, MatchesStoriesByIdOrPathGlobs) {
  Register("Kijelzők/Állapotcímke", {{.name = "Alap"}, {.name = "Hosszú"}});
  Register("Inputs/Text field");
  EXPECT_EQ(registry_.MatchStories("Kijelzők/*").size(), 2U);
  EXPECT_EQ(registry_.MatchStories("*--alap").size(), 1U);
  EXPECT_EQ(registry_.MatchStories("inputs-*, *hossz*").size(), 2U);
  EXPECT_EQ(registry_.MatchStories("").size(), 3U);
  EXPECT_TRUE(registry_.MatchStories("nothing").empty());
  EXPECT_EQ(registry_.StoryCount(), 3U);
}

}  // namespace
}  // namespace dsb
