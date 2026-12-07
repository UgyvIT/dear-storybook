#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/core/component.h"
#include "dsb/describe/json_codec.h"

#include "support/expected_access.h"
#include "support/field_at.h"
#include "support/found.h"
#include "support/sample_components.h"

namespace dsb {
namespace {

using dsb::testing::FieldAt;
using dsb::testing::ValueOf;
using sample::BadgeProps;
using sample::Tone;

class ComponentModelTest : public ::testing::Test {
 protected:
  [[nodiscard]] const StoryEntry& Story(std::string_view id) const {
    return dsb::testing::Found(registry_.FindStory(id), "story " + std::string(id));
  }

  static std::string ArgsJson(ArgsInstance& args) {
    return DumpJson(describe::ToJson(args.Reflect()));
  }

  void Draw(ArgsInstance& args) {
    Ctx ctx(sink_, state_, rng_);
    args.Render(ctx);
  }

  Registry registry_;
  ScopedRegistrationTarget target_{registry_};
  NullCtxSink sink_;
  CtxState state_;
  Random rng_;
  std::string drawn_;  // which render function ran
};

TEST_F(ComponentModelTest, ResetAppliesTheStoryArgsToDefaultProps) {
  const Component<BadgeProps> badge{.title = "Badge",
                                    .render = [](BadgeProps& /*p*/, Ctx& /*ctx*/) {},
                                    .stories = {{.name = "Warning", .args = [](BadgeProps& a) {
                                                   a.tone = Tone::Warning;
                                                   a.text = "Waiting";
                                                 }}}};
  const std::unique_ptr<ArgsInstance> args = Story("badge--warning").make_args();
  const describe::FieldTree live = args->Reflect();
  EXPECT_EQ(describe::FieldToJson(FieldAt(live, "/tone")), Json("Warning"));
  EXPECT_EQ(describe::FieldToJson(FieldAt(live, "/text")), Json("Waiting"));
  EXPECT_EQ(describe::FieldToJson(FieldAt(args->ReflectInitial(), "/tone")), Json("Warning"));
  EXPECT_EQ(describe::FieldToJson(FieldAt(args->ReflectDefaults(), "/tone")), Json("Info"));
}

TEST_F(ComponentModelTest, StoryRenderReplacesTheComponentRender) {
  const Component<BadgeProps> badge{
      .title = "Badge",
      .render = [this](BadgeProps& /*p*/, Ctx& /*ctx*/) { drawn_ = "component"; },
      .stories = {{.name = "Plain"},
                  {.name = "Custom",
                   .render = [this](BadgeProps& /*p*/, Ctx& /*ctx*/) { drawn_ = "story"; }}}};
  Draw(*Story("badge--plain").make_args());
  EXPECT_EQ(drawn_, "component");
  Draw(*Story("badge--custom").make_args());
  EXPECT_EQ(drawn_, "story");
  EXPECT_FALSE(Story("badge--plain").has_custom_render);
  EXPECT_TRUE(Story("badge--custom").has_custom_render);
}

TEST_F(ComponentModelTest, RenderWritesBackToTheLiveProps) {
  const Component<BadgeProps> badge{.title = "Badge",
                                    .render = [](BadgeProps& p, Ctx& /*ctx*/) { ++p.count; }};
  const std::unique_ptr<ArgsInstance> args = Story("badge--default").make_args();
  Draw(*args);
  Draw(*args);
  EXPECT_EQ(describe::FieldToJson(FieldAt(args->Reflect(), "/count")), Json(5));
  args->Reset();
  EXPECT_EQ(describe::FieldToJson(FieldAt(args->Reflect(), "/count")), Json(3));
}

TEST_F(ComponentModelTest, JsonOverridesLiveInTheBuffersUntilReset) {
  const Component<BadgeProps> badge{.title = "Badge", .render = [](BadgeProps&, Ctx&) {}};
  const std::unique_ptr<ArgsInstance> args = Story("badge--default").make_args();
  describe::FieldTree tree = args->Reflect();
  ASSERT_TRUE(
      describe::ApplyJson(tree, ValueOf(ParseJson(R"({"text":"Changed"})")), args->Buffers()));
  EXPECT_NE(ArgsJson(*args).find("Changed"), std::string::npos);
  EXPECT_EQ(args->Buffers().StringCount(), 1U);
  args->Reset();
  EXPECT_EQ(args->Buffers().StringCount(), 0U);
  EXPECT_EQ(ArgsJson(*args).find("Changed"), std::string::npos);
}

TEST_F(ComponentModelTest, CreatesIndependentInstances) {
  const Component<BadgeProps> badge{.title = "Badge",
                                    .render = [](BadgeProps& p, Ctx& /*ctx*/) { ++p.count; }};
  const std::unique_ptr<ArgsInstance> first = Story("badge--default").make_args();
  const std::unique_ptr<ArgsInstance> second = Story("badge--default").make_args();
  Draw(*first);
  EXPECT_EQ(describe::FieldToJson(FieldAt(second->Reflect(), "/count")), Json(3));
}

TEST_F(ComponentModelTest, CopiesStoryDocsModesAndPlay) {
  const Component<BadgeProps> badge{.title = "Badge",
                                    .function = "ui::StatusBadge",
                                    .render = [](BadgeProps&, Ctx&) {},
                                    .stories = {{.name = "Dense",
                                                 .doc = "Tight layout.",
                                                 .play = [](Play& /*play*/) {},
                                                 .modes = {"dark,compact", "light"}}}};
  const StoryEntry& story = Story("badge--dense");
  EXPECT_EQ(story.component->function, "ui::StatusBadge");
  EXPECT_EQ(story.doc, "Tight layout.");
  EXPECT_EQ(story.modes, (std::vector<std::string>{"dark,compact", "light"}));
  EXPECT_TRUE(story.play);
}

TEST_F(ComponentModelTest, CopiesBudgetsAndSnapshotOptions) {
  const Component<BadgeProps> badge{
      .title = "Badge",
      .render = [](BadgeProps&, Ctx&) {},
      .stories = {
          {.name = "Dense", .budget = {.max_vertices = 400}, .snapshot = {.max_diff_pixels = 2}}}};
  const StoryEntry& story = Story("badge--dense");
  EXPECT_EQ(story.budget.max_vertices, 400);
  EXPECT_EQ(story.snapshot.max_diff_pixels, 2);
}

TEST_F(ComponentModelTest, AppliesStoryDecoratorsOverTheComponents) {
  const Component<BadgeProps> badge{.title = "Badge",
                                    .render = [](BadgeProps&, Ctx&) {},
                                    .stories = {{.name = "Dense", .decorators = {.padding = 4.0F}}},
                                    .decorators = {.background = "sunken", .padding = 16.0F}};
  EXPECT_EQ(Story("badge--dense").decorators,
            (Decorators{.background = "sunken", .padding = 4.0F}));
}

TEST(MergeDecorators, LetsSetFieldsOverride) {
  const Decorators base{.background = "surface", .padding = 16.0F, .container_width = 320.0F};
  EXPECT_EQ(MergeDecorators(base, {}), base);
  EXPECT_EQ(MergeDecorators(base, {.background = "frame"}),
            (Decorators{.background = "frame", .padding = 16.0F, .container_width = 320.0F}));
  EXPECT_EQ(MergeDecorators({}, {.container_width = 200.0F}).container_width, 200.0F);
}

}  // namespace
}  // namespace dsb
