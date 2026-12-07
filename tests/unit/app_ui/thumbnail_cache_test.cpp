#include "panels/thumbnail_cache.h"

#include <cstddef>
#include <initializer_list>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/error.h"
#include "dsb/image/image.h"
#include "dsb/render/software_renderer.h"

#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using State = ThumbnailCache::State;
using testing::UiHarness;

constexpr int kSide = 160;  // the side the tests ask for, unless one says otherwise

// Renders a 4 x 2 picture and remembers what it was asked for.
struct FakeRenderer {
  std::vector<std::string> calls;
  bool fail = false;

  ThumbnailCache::Renderer Get() {
    return [this](const std::string& story, const std::string& mode, int side) -> Expected<Image> {
      calls.push_back(story + "@" + mode + (side == kSide ? "" : "@" + std::to_string(side)));
      if (fail) {
        return Unexpected(Error{.code = ErrorCode::kInternal, .message = "boom"});
      }
      return Image(4, 2, Rgba8{.r = 200, .a = 255});
    };
  }
};

// Asks for the dark pictures of `stories` in one frame.
void Ask(UiHarness& ui, ThumbnailCache& cache, std::initializer_list<const char*> stories) {
  ui.Frames(
      [&] {
        for (const char* story : stories) {
          static_cast<void>(cache.Get(story, "dark", kSide));
        }
      },
      1);
}

// One RenderNext a frame for `frames` frames; returns how many of them rendered something.
int Render(UiHarness& ui, ThumbnailCache& cache, FakeRenderer& renderer, int frames) {
  int rendered = 0;
  ui.Frames([&] { rendered += cache.RenderNext(renderer.Get()) ? 1 : 0; }, frames);
  return rendered;
}

// What Get answers for the dark picture of `story` in a frame of its own.
ThumbnailCache::Thumbnail Look(UiHarness& ui, ThumbnailCache& cache, const char* story) {
  ThumbnailCache::Thumbnail thumbnail{};
  ui.Frames([&] { thumbnail = cache.Get(story, "dark", kSide); }, 1);
  return thumbnail;
}

TEST(ThumbnailCache, QueuesWhatItDoesNotKnow) {
  UiHarness ui;
  ThumbnailCache cache;
  Ask(ui, cache, {"a", "b", "c"});
  EXPECT_EQ(cache.Size(), 3U);
  EXPECT_EQ(cache.Queued(), 3U);
  EXPECT_EQ(Look(ui, cache, "a").state, State::kPending);
}

TEST(ThumbnailCache, RendersOnePictureAtATimeInTheOrderAskedFor) {
  UiHarness ui;
  ThumbnailCache cache;
  FakeRenderer renderer;
  Ask(ui, cache, {"a", "b", "c"});
  EXPECT_EQ(Render(ui, cache, renderer, 2), 2);
  EXPECT_EQ(renderer.calls, (std::vector<std::string>{"a@dark", "b@dark"}));
  EXPECT_EQ(cache.Queued(), 1U);
  EXPECT_EQ(Render(ui, cache, renderer, 3), 1) << "every picture is rendered once";
  EXPECT_EQ(renderer.calls.size(), 3U);
  cache.Release();
}

TEST(ThumbnailCache, HandsOutARenderedPicture) {
  UiHarness ui;
  ThumbnailCache cache;
  FakeRenderer renderer;
  Ask(ui, cache, {"a"});
  static_cast<void>(Render(ui, cache, renderer, 1));
  const ThumbnailCache::Thumbnail a = Look(ui, cache, "a");
  EXPECT_EQ(a.state, State::kReady);
  ASSERT_NE(a.texture, nullptr);
  EXPECT_FLOAT_EQ(a.texture->Size().x, 4.0F);
  cache.Release();
}

TEST(ThumbnailCache, KeepsAPicturePerMode) {
  UiHarness ui;
  ThumbnailCache cache;
  ui.Frames(
      [&] {
        static_cast<void>(cache.Get("a", "dark", kSide));
        static_cast<void>(cache.Get("a", "light", kSide));
        static_cast<void>(cache.Get("a", "dark", kSide));
      },
      1);
  EXPECT_EQ(cache.Size(), 2U);
  EXPECT_EQ(cache.Queued(), 2U);
}

// Another interface size asks for another side: the picture is drawn again at it.
TEST(ThumbnailCache, KeepsAPicturePerSide) {
  UiHarness ui;
  ThumbnailCache cache;
  FakeRenderer renderer;
  ui.Frames(
      [&] {
        static_cast<void>(cache.Get("a", "dark", kSide));
        static_cast<void>(cache.Get("a", "dark", 2 * kSide));
      },
      1);
  EXPECT_EQ(cache.Size(), 2U);
  EXPECT_EQ(Render(ui, cache, renderer, 2), 2);
  EXPECT_EQ(renderer.calls, (std::vector<std::string>{"a@dark", "a@dark@320"}));
}

TEST(ThumbnailCache, RemembersAFailure) {
  UiHarness ui;
  ThumbnailCache cache;
  FakeRenderer renderer;
  renderer.fail = true;
  Ask(ui, cache, {"a"});
  static_cast<void>(Render(ui, cache, renderer, 2));
  const ThumbnailCache::Thumbnail a = Look(ui, cache, "a");
  EXPECT_EQ(a.state, State::kFailed);
  EXPECT_EQ(a.texture, nullptr);
  EXPECT_EQ(renderer.calls.size(), 1U) << "a failed story is not rendered again and again";
}

TEST(ThumbnailCache, MakesRoomByDroppingTheLeastRecentlyAskedFor) {
  UiHarness ui;
  ThumbnailCache cache(2);
  FakeRenderer renderer;
  Ask(ui, cache, {"a"});
  Ask(ui, cache, {"b"});
  Ask(ui, cache, {"c"});
  EXPECT_EQ(cache.Size(), 2U);
  static_cast<void>(Render(ui, cache, renderer, 3));
  EXPECT_EQ(renderer.calls, (std::vector<std::string>{"b@dark", "c@dark"})) << "a was dropped";
  cache.Release();
}

// The dropped picture's texture goes through the backend, which frees its copy: forgotten, it
// stayed in the GPU for the rest of the run.
TEST(ThumbnailCache, HasTheBackendDestroyTheTextureOfADroppedPicture) {
  UiHarness ui;
  ui.Frames([] {}, 1);  // the font atlas's texture
  const render::SoftwareRenderer& backend = ui.Fixture().Renderer();
  const std::size_t baseline = backend.TextureCount();
  ThumbnailCache cache(2);
  FakeRenderer renderer;
  Ask(ui, cache, {"a", "b"});
  static_cast<void>(Render(ui, cache, renderer, 3));
  EXPECT_EQ(backend.TextureCount(), baseline + 2);
  Ask(ui, cache, {"c"});  // drops a
  static_cast<void>(Render(ui, cache, renderer, 4));
  EXPECT_EQ(backend.TextureCount(), baseline + 2);
  cache.Release();
}

TEST(ThumbnailCache, NeverDropsAPictureAskedForInThisFrame) {
  UiHarness ui;
  ThumbnailCache cache(1);
  Ask(ui, cache, {"a", "b"});
  EXPECT_EQ(cache.Size(), 2U) << "both may be on screen";
}

}  // namespace
}  // namespace dsb::app_ui
