#include "imgui_context_scope.h"

#include <cfloat>
#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

namespace dsb::harness {
namespace {

// One frame with `draw` between NewFrame and Render, on the current context. The context claims a
// renderer with dynamic textures, as a story session's software renderer does, so ImGui builds
// fonts on demand; nothing is rasterized.
template <class Draw>
void RunFrame(Draw draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;  // NOLINT(bugprone-signed-bitwise)
  io.DisplaySize = ImVec2(200, 100);
  io.DeltaTime = 1.0F / 60.0F;
  ImGui::NewFrame();
  draw();
  ImGui::Render();
}

bool Contains(const LogEntry& entry, std::string_view text) {
  return entry.message.find(text) != std::string::npos;
}

class ImGuiContextScopeTest : public ::testing::Test {
 protected:
  LogCapture logs_;
};

TEST_F(ImGuiContextScopeTest, CreatesAContextThatIsOnlyCurrentWhenActivated) {
  ASSERT_EQ(ImGui::GetCurrentContext(), nullptr);
  const ImGuiContextScope scope(logs_);
  ASSERT_NE(scope.Get(), nullptr);
  EXPECT_EQ(ImGui::GetCurrentContext(), nullptr);
  {
    const CurrentContextGuard active = scope.Activate();
    EXPECT_EQ(ImGui::GetCurrentContext(), scope.Get());
  }
  EXPECT_EQ(ImGui::GetCurrentContext(), nullptr);
}

TEST_F(ImGuiContextScopeTest, NestsInsideAnotherContextsFrame) {
  ImGuiContext* const host = ImGui::CreateContext();
  RunFrame([&] {
    const ImGuiContextScope story(logs_);
    {
      const CurrentContextGuard active = story.Activate();
      RunFrame([] { ImGui::Text("story"); });
    }
    EXPECT_EQ(ImGui::GetCurrentContext(), host);
    ImGui::Text("host");
  });
  EXPECT_EQ(ImGui::GetCurrentContext(), host);
  ImGui::DestroyContext(host);
}

TEST_F(ImGuiContextScopeTest, ConfiguresReproducibleHeadlessUse) {
  const ImGuiContextScope scope(logs_);
  const CurrentContextGuard active = scope.Activate();
  const ImGuiIO& io = ImGui::GetIO();
  EXPECT_EQ(io.IniFilename, nullptr);
  EXPECT_EQ(io.LogFilename, nullptr);
  EXPECT_FALSE(io.ConfigInputTextCursorBlink);
  EXPECT_FALSE(io.MouseDrawCursor);
  EXPECT_EQ(io.MousePos.x, -FLT_MAX);
  EXPECT_FALSE(io.ConfigErrorRecoveryEnableAssert);
  EXPECT_FALSE(io.ConfigErrorRecoveryEnableTooltip);
  EXPECT_NE(static_cast<unsigned>(io.ConfigFlags)
                & static_cast<unsigned>(ImGuiConfigFlags_NavEnableKeyboard),
            0U);
}

TEST_F(ImGuiContextScopeTest, GivesEveryContextItsOwnFontAtlas) {
  const ImGuiContextScope first(logs_);
  const ImGuiContextScope second(logs_);
  ImFontAtlas* first_atlas = nullptr;
  {
    const CurrentContextGuard active = first.Activate();
    first_atlas = ImGui::GetIO().Fonts;
  }
  const CurrentContextGuard active = second.Activate();
  EXPECT_NE(ImGui::GetIO().Fonts, first_atlas);
}

// Dear ImGui's default on Windows is the system's clipboard, through which a story would paste
// what another story, or another program, left there.
TEST_F(ImGuiContextScopeTest, GivesEveryContextItsOwnClipboard) {
  const ImGuiContextScope first(logs_);
  const ImGuiContextScope second(logs_);
  {
    const CurrentContextGuard active = first.Activate();
    ImGui::SetClipboardText("a longer text");
    ImGui::SetClipboardText("ab");  // replaces it whole
    EXPECT_STREQ(ImGui::GetClipboardText(), "ab");
  }
  const CurrentContextGuard active = second.Activate();
  const char* const text = ImGui::GetClipboardText();
  EXPECT_TRUE(text == nullptr || *text == '\0') << text;
}

TEST_F(ImGuiContextScopeTest, ReportsRecoverableUsageErrorsAsWarnings) {
  const ImGuiContextScope scope(logs_);
  const CurrentContextGuard active = scope.Activate();
  RunFrame([] {
    ImGui::Begin("Story");
    ImGui::PushID("unbalanced");  // never popped: ImGui recovers at the end of the window
    ImGui::End();
  });
  ASSERT_FALSE(logs_.Entries().empty());
  const LogEntry& entry = logs_.Entries().front();
  EXPECT_EQ(entry.level, LogLevel::kWarn);
  EXPECT_EQ(entry.source, LogSource::kImGuiError);
  EXPECT_TRUE(Contains(entry, "PopID")) << entry.message;
  RunFrame([] { ImGui::Text("the context keeps working"); });
}

}  // namespace
}  // namespace dsb::harness
