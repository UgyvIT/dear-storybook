#include "dsb/harness/render_story.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/core/component.h"
#include "dsb/core/registry.h"

#include "test_stories.h"

namespace dsb::harness {
namespace {

class RenderStoryTest : public ::testing::Test {
 protected:
  [[nodiscard]] Expected<RenderOutput> Render(std::string_view id, Json args = nullptr) const {
    return RenderStory({.story = &stories_.Story(id), .args = std::move(args)});
  }

  // The output of a render that must succeed.
  [[nodiscard]] RenderOutput Rendered(std::string_view id, Json args = nullptr) const {
    Expected<RenderOutput> output = Render(id, std::move(args));
    if (!output) {
      ADD_FAILURE() << output.error().message;
      return {};
    }
    return std::move(output).value();
  }

  testing::TestStories stories_;
};

TEST_F(RenderStoryTest, MeasuresTheCapturedFrame) {
  const RenderOutput output = Rendered("test-label--default");
  EXPECT_GT(output.metrics.vertices, 0);
  EXPECT_GT(output.metrics.indices, 0);
  EXPECT_GE(output.metrics.draw_commands, 1);
  EXPECT_GE(output.metrics.draw_lists, 1);
  EXPECT_GE(output.metrics.render_time_us, 0);
  EXPECT_EQ(output.metrics.warning_count, 0);
  EXPECT_EQ(output.metrics.skipped_callbacks, 0);
}

TEST_F(RenderStoryTest, ReportsTheImageSize) {
  const RenderOutput output = Rendered("test-label--default");
  EXPECT_GT(output.image.Width(), 0);
  EXPECT_EQ(output.metrics.image_width, output.image.Width());
  EXPECT_EQ(output.metrics.image_height, output.image.Height());
}

TEST_F(RenderStoryTest, AppliesTheArgs) {
  const RenderOutput plain = Rendered("test-label--default");
  const RenderOutput tall = Rendered("test-label--default", Json{{"lines", 3}});
  EXPECT_EQ(tall.args, (Json{{"text", "Hello"}, {"lines", 3}}));
  EXPECT_GT(tall.image.Height(), plain.image.Height());
}

TEST_F(RenderStoryTest, KeepsTheStoryArgsForAnEmptyObject) {
  EXPECT_EQ(Rendered("test-label--default", Json::object()).args,
            (Json{{"text", "Hello"}, {"lines", 1}}));
}

TEST_F(RenderStoryTest, DrawsTheSameImageEveryTime) {
  const RenderOutput first = Rendered("test-label--default");
  const RenderOutput second = Rendered("test-label--default");
  EXPECT_EQ(first.image, second.image);
  EXPECT_EQ(first.metrics.vertices, second.metrics.vertices);
}

TEST_F(RenderStoryTest, IsUnaffectedByWhatWasRenderedBefore) {
  const RenderOutput before = Rendered("test-label--default");
  const RenderOutput other = Rendered("test-card--default", Json{{"text", "Something else"}});
  EXPECT_FALSE(other.image.Empty());
  EXPECT_EQ(Rendered("test-label--default").image, before.image);
}

TEST_F(RenderStoryTest, ReturnsWhatTheStoryReported) {
  const RenderOutput output = Rendered("test-label--reporter");
  const auto frames = static_cast<std::size_t>(RenderOptions{}.warmup_frames);
  ASSERT_EQ(output.actions.size(), frames);
  EXPECT_EQ(output.logs.size(), frames);
  EXPECT_EQ(output.actions.back().name, "rendered");
}

TEST_F(RenderStoryTest, CountsWarningsOverAllFrames) {
  EXPECT_EQ(Rendered("test-label--unbalanced").metrics.warning_count,
            RenderOptions{}.warmup_frames);
}

TEST_F(RenderStoryTest, CountsCustomDrawCallbacks) {
  EXPECT_EQ(Rendered("test-label--callback").metrics.skipped_callbacks, 1);
}

TEST_F(RenderStoryTest, RefusesArgsThatDoNotFit) {
  EXPECT_FALSE(Render("test-label--default", Json{{"lines", "many"}}));
}

TEST_F(RenderStoryTest, FailsWhenAFrameFails) {
  const Expected<RenderOutput> output = Render("test-label--throwing", Json{{"text", "throw"}});
  ASSERT_FALSE(output);
  EXPECT_EQ(output.error().message, "The story threw: bad text");
}

TEST_F(RenderStoryTest, NeedsAStory) {
  EXPECT_FALSE(RenderStory(RenderRequest{}));
}

struct LinkProps {};

template <class V>
void Describe(LinkProps& /*props*/, V& /*v*/) {}

bool story_can_open_links = true;

TEST(RenderStory, GivesStoriesNoProgramToOpenLinksWith) {
  Registry registry;
  {
    const ScopedRegistrationTarget target(registry);
    const Component<LinkProps> link{
        .title = "Test/Link", .render = [](LinkProps& /*props*/, Ctx& /*ctx*/) {
          story_can_open_links = ImGui::GetPlatformIO().Platform_OpenInShellFn != nullptr;
          ImGui::TextLinkOpenURL("Docs", "https://example.com");
        }};
  }
  ASSERT_TRUE(RenderStory({.story = registry.FindStory("test-link--default")}));
  EXPECT_FALSE(story_can_open_links);
}

}  // namespace
}  // namespace dsb::harness
