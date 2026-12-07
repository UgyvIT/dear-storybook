#include "dsb/core/extra_stories.h"

#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/core/component.h"
#include "dsb/describe/json_codec.h"

#include "support/field_at.h"
#include "support/found.h"
#include "support/sample_components.h"

namespace dsb {
namespace {

using dsb::testing::FieldAt;
using sample::BadgeProps;
using sample::Tone;

/// A private registry holding "Display/Status badge" with a plain Default story and a
/// "Long text" story that sets everything ExtraStories may inherit.
class ExtraStoriesTest : public ::testing::Test {
 protected:
  ExtraStoriesTest() {
    const Component<BadgeProps> badge{
        .title = "Display/Status badge",
        .render = [this](BadgeProps& /*props*/, Ctx& /*ctx*/) { drawn_ = "component"; },
        .stories = {{.name = "Default"},
                    {.name = "Long text",
                     .doc = "Wraps.",
                     .args = [](BadgeProps& props) { props.maxWidth = 120.0F; },
                     .render = [this](BadgeProps& /*props*/,
                                      Ctx& /*ctx*/) { drawn_ = "long text"; },
                     .play = [](Play& /*play*/) {},
                     .modes = {"dark", "light,compact"},
                     .budget = {.max_vertices = 2000},
                     .decorators = {.padding = 4.0F},
                     .snapshot = {.threshold = 0.2}}},
        .decorators = {.background = "sunken", .padding = 16.0F}};
  }

  [[nodiscard]] const ComponentEntry& Badge() const {
    return dsb::testing::Found(registry_.FindComponent("display-status-badge"),
                               "component display-status-badge");
  }

  [[nodiscard]] const StoryEntry& Story(std::string_view id) const {
    return dsb::testing::Found(registry_.FindStory(id), "story " + std::string(id));
  }

  [[nodiscard]] std::vector<std::string> StoryIds() const {
    std::vector<std::string> ids;
    ids.reserve(Badge().stories.size());
    for (const StoryEntry& story : Badge().stories) {
      ids.push_back(story.id);
    }
    return ids;
  }

  [[nodiscard]] Error OnlyError() const {
    EXPECT_EQ(registry_.RegistrationErrors().size(), 1U);
    return registry_.RegistrationErrors().empty() ? Error{} : registry_.RegistrationErrors()[0];
  }

  // Which render function draws the story.
  std::string Draw(std::string_view id) {
    NullCtxSink sink;
    CtxState state;
    Random rng;
    Ctx ctx(sink, state, rng);
    drawn_.clear();
    Story(id).make_args()->Render(ctx);
    return drawn_;
  }

  static Json Arg(const StoryEntry& story, std::string_view pointer) {
    return describe::FieldToJson(FieldAt(story.make_args()->ReflectInitial(), pointer));
  }

  Registry registry_;
  ScopedRegistrationTarget target_{registry_};
  std::string drawn_;
};

TEST_F(ExtraStoriesTest, AppendsTheStoriesInDeclarationOrder) {
  const ExtraStories<BadgeProps> extra{.component = "Display/Status badge",
                                       .stories = {{.name = "Waiting"}, {.name = "Done"}}};
  EXPECT_TRUE(registry_.RegistrationErrors().empty());
  EXPECT_EQ(StoryIds(), (std::vector<std::string>{
                            "display-status-badge--default", "display-status-badge--long-text",
                            "display-status-badge--waiting", "display-status-badge--done"}));
  EXPECT_EQ(Story("display-status-badge--done").component, &Badge());
  EXPECT_EQ(Story("display-status-badge--done").Path(), "Display/Status badge/Done");
  EXPECT_EQ(registry_.StoryCount(), 4U);
}

TEST_F(ExtraStoriesTest, FindsTheComponentByItsId) {
  const ExtraStories<BadgeProps> extra{.component = "display-status-badge",
                                       .stories = {{.name = "Waiting"}}};
  EXPECT_NE(registry_.FindStory("display-status-badge--waiting"), nullptr);
}

TEST_F(ExtraStoriesTest, AppliesTheStoryArgs) {
  const ExtraStories<BadgeProps> extra{
      .component = "Display/Status badge",
      .stories = {{.name = "Waiting", .args = [](BadgeProps& props) {
                     props = {.text = "Waiting for truck", .tone = Tone::Warning};
                   }}}};
  const StoryEntry& story = Story("display-status-badge--waiting");
  EXPECT_EQ(Arg(story, "/text"), Json("Waiting for truck"));
  EXPECT_EQ(Arg(story, "/tone"), Json("Warning"));
}

TEST_F(ExtraStoriesTest, SharesTheComponentRenderAndDecorators) {
  const ExtraStories<BadgeProps> extra{
      .component = "Display/Status badge",
      .stories = {{.name = "Waiting", .decorators = {.container_width = 200.0F}}}};
  const StoryEntry& story = Story("display-status-badge--waiting");
  EXPECT_FALSE(story.has_custom_render);
  EXPECT_EQ(Draw(story.id), "component");
  EXPECT_EQ(story.decorators,
            (Decorators{.background = "sunken", .padding = 16.0F, .container_width = 200.0F}));
  EXPECT_TRUE(story.modes.empty());
}

TEST_F(ExtraStoriesTest, InheritsWhatTheStoryLeavesAtTheDefaultFromTheBaseStory) {
  const ExtraStories<BadgeProps> extra{
      .component = "Display/Status badge", .from = "Long text", .stories = {{.name = "Waiting"}}};
  const StoryEntry& story = Story("display-status-badge--waiting");
  EXPECT_TRUE(story.has_custom_render);
  EXPECT_EQ(Draw(story.id), "long text");
  EXPECT_EQ(story.modes, (std::vector<std::string>{"dark", "light,compact"}));
  EXPECT_EQ(story.budget, (Budget{.max_vertices = 2000}));
  EXPECT_EQ(story.decorators, (Decorators{.background = "sunken", .padding = 4.0F}));
  EXPECT_EQ(story.snapshot, (SnapshotOptions{.threshold = 0.2}));
}

TEST_F(ExtraStoriesTest, NeverInheritsThePlayScriptDocOrArgs) {
  const ExtraStories<BadgeProps> extra{
      .component = "Display/Status badge", .from = "Long text", .stories = {{.name = "Waiting"}}};
  const StoryEntry& story = Story("display-status-badge--waiting");
  EXPECT_FALSE(story.play);
  EXPECT_EQ(story.doc, "");
  EXPECT_EQ(Arg(story, "/maxWidth"), Json(0.0));
}

TEST_F(ExtraStoriesTest, KeepsWhatTheStorySetsItself) {
  const ExtraStories<BadgeProps> extra{
      .component = "Display/Status badge",
      .from = " Long text ",
      .stories = {{.name = "Waiting",
                   .render = [this](BadgeProps& /*props*/, Ctx& /*ctx*/) { drawn_ = "own"; },
                   .modes = {"light"},
                   .budget = {.max_draw_commands = 9},
                   .decorators = {.background = "frame"},
                   .snapshot = {.skip = true}}}};
  const StoryEntry& story = Story("display-status-badge--waiting");
  EXPECT_EQ(Draw(story.id), "own");
  EXPECT_EQ(story.modes, (std::vector<std::string>{"light"}));
  EXPECT_EQ(story.budget, (Budget{.max_draw_commands = 9}));
  EXPECT_EQ(story.decorators, (Decorators{.background = "frame", .padding = 16.0F}));
  EXPECT_EQ(story.snapshot, (SnapshotOptions{.skip = true}));
}

TEST_F(ExtraStoriesTest, LeavesTheEarlierStoriesWorking) {
  const ExtraStories<BadgeProps> extra{.component = "Display/Status badge",
                                       .stories = {{.name = "Waiting"}}};
  EXPECT_EQ(Draw("display-status-badge--long-text"), "long text");
  EXPECT_EQ(Arg(Story("display-status-badge--long-text"), "/maxWidth"), Json(120.0));
}

TEST_F(ExtraStoriesTest, BuildsOnEarlierExtraStories) {
  const ExtraStories<BadgeProps> first{
      .component = "Display/Status badge",
      .stories = {{.name = "Waiting",
                   .render = [this](BadgeProps& /*props*/, Ctx& /*ctx*/) { drawn_ = "waiting"; },
                   .modes = {"light"}}}};
  const ExtraStories<BadgeProps> second{
      .component = "Display/Status badge", .from = "Waiting", .stories = {{.name = "Done"}}};
  EXPECT_TRUE(registry_.RegistrationErrors().empty());
  EXPECT_EQ(Draw("display-status-badge--done"), "waiting");
  EXPECT_EQ(Story("display-status-badge--done").modes, (std::vector<std::string>{"light"}));
}

TEST_F(ExtraStoriesTest, RecordsAnUnknownComponent) {
  const ExtraStories<BadgeProps> extra{.component = "Display/Badge",
                                       .stories = {{.name = "Waiting"}}};
  const Error error = OnlyError();
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(error.message,
            "ExtraStories names the unknown component 'Display/Badge'; declare ExtraStories "
            "after the component, in the same file");
  EXPECT_EQ(error.context, "Display/Badge");
}

TEST_F(ExtraStoriesTest, RecordsPropsOtherThanTheComponents) {
  const ExtraStories<sample::CardProps> extra{.component = "Display/Status badge",
                                              .stories = {{.name = "Waiting"}}};
  const Error error = OnlyError();
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(error.message,
            "ExtraStories<sample::CardProps> cannot extend 'Display/Status badge', whose props "
            "are sample::BadgeProps");
  EXPECT_EQ(error.context, "Display/Status badge");
  EXPECT_EQ(Badge().stories.size(), 2U);
}

TEST_F(ExtraStoriesTest, RecordsAnUnknownBaseStoryWithTheClosestName) {
  const ExtraStories<BadgeProps> extra{
      .component = "Display/Status badge", .from = "Long txt", .stories = {{.name = "Waiting"}}};
  const Error error = OnlyError();
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(error.message,
            "ExtraStories for 'Display/Status badge' inherits from the unknown story 'Long txt'; "
            "did you mean 'Long text'?");
  EXPECT_EQ(error.context, "Display/Status badge");
}

TEST_F(ExtraStoriesTest, RecordsAnIdTheComponentAlreadyHas) {
  const ExtraStories<BadgeProps> extra{.component = "Display/Status badge",
                                       .stories = {{.name = "Waiting"}, {.name = "Long-text"}}};
  const Error error = OnlyError();
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(error.message,
            "Stories 'Long text' and 'Long-text' of 'Display/Status badge' have the same id "
            "'display-status-badge--long-text'");
  EXPECT_EQ(error.context, "Display/Status badge");
}

TEST_F(ExtraStoriesTest, AddsNoneOfTheStoriesWhenOneIsInvalid) {
  const ExtraStories<BadgeProps> invalid{.component = "Display/Status badge",
                                         .stories = {{.name = "Waiting"}, {.name = "  "}}};
  EXPECT_EQ(OnlyError().message, "Story 4 of 'Display/Status badge' has no name");
  EXPECT_EQ(StoryIds(), (std::vector<std::string>{"display-status-badge--default",
                                                  "display-status-badge--long-text"}));
  // The model was not replaced either: a later addition starts from the component's stories.
  const ExtraStories<BadgeProps> valid{.component = "Display/Status badge",
                                       .stories = {{.name = "Waiting"}}};
  EXPECT_EQ(registry_.RegistrationErrors().size(), 1U);
  EXPECT_EQ(Draw("display-status-badge--waiting"), "component");
  EXPECT_EQ(Story("display-status-badge--waiting").component, &Badge());
}

TEST_F(ExtraStoriesTest, RecordsAnExtraStoriesWithoutStories) {
  const ExtraStories<BadgeProps> extra{.component = "Display/Status badge"};
  EXPECT_EQ(OnlyError().message, "No stories to add to 'Display/Status badge'");
}

TEST(ExtraStories, RequiresSomethingToDraw) {
  Registry registry;
  const ScopedRegistrationTarget target(registry);
  const Component<BadgeProps> gauge{
      .title = "Gauge",
      .stories = {{.name = "Own", .render = [](BadgeProps& /*props*/, Ctx& /*ctx*/) {}}}};
  const ExtraStories<BadgeProps> plain{.component = "Gauge", .stories = {{.name = "Plain"}}};
  ASSERT_EQ(registry.RegistrationErrors().size(), 1U);
  EXPECT_EQ(registry.RegistrationErrors()[0].message,
            "Story 'Plain' of 'Gauge' has nothing to draw: give the component or the story a "
            "render function");
  const ExtraStories<BadgeProps> inherited{
      .component = "Gauge", .from = "Own", .stories = {{.name = "Plain"}}};
  EXPECT_EQ(registry.RegistrationErrors().size(), 1U);
  EXPECT_NE(registry.FindStory("gauge--plain"), nullptr);
}

TEST(RegistryAddStories, RefusesAnUnknownComponent) {
  Registry registry;
  const Expected<void> added = registry.AddStories("nope", {StoryEntry{.name = "A"}}, {});
  ASSERT_FALSE(added);
  EXPECT_EQ(added.error().code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(added.error().message, "Cannot add stories to the unknown component 'nope'");
  EXPECT_EQ(added.error().context, "nope");
}

TEST(ExtraStories, ExtendsOnlyComponentsWithATypedModel) {
  Registry registry;
  ComponentEntry hand_built{
      .title = "Hand built", .props_type = "sample::BadgeProps", .has_render = true};
  hand_built.stories.push_back(
      {.name = "Default", .make_args = [] { return std::unique_ptr<ArgsInstance>(); }});
  ASSERT_TRUE(registry.Add(std::move(hand_built)));
  const ScopedRegistrationTarget target(registry);
  const ExtraStories<BadgeProps> extra{.component = "Hand built", .stories = {{.name = "Waiting"}}};
  ASSERT_EQ(registry.RegistrationErrors().size(), 1U);
  EXPECT_EQ(registry.RegistrationErrors()[0].message,
            "'Hand built' has no story model to extend; ExtraStories extends only components "
            "declared with dsb::Component");
  EXPECT_EQ(registry.RegistrationErrors()[0].context, "Hand built");
}

}  // namespace
}  // namespace dsb
