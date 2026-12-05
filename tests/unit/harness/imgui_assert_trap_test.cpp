#include "imgui_assert_trap.h"

#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "imgui_context_scope.h"

namespace dsb::harness {
namespace {

class ImGuiAssertTrapTest : public ::testing::Test {
 protected:
  void SetUp() override {
    if (!ImGuiAssertTrap::Available()) {
      GTEST_SKIP() << "this build uses an ImGui without the replaceable assertion hook";
    }
  }

  // Fails a hard IM_ASSERT in NewFrame inside a fresh context, which is then destroyed.
  Expected<void> FailInNewFrame() {
    const ImGuiContextScope scope(logs_);
    const CurrentContextGuard active = scope.Activate();
    return RunTrappingAsserts(logs_, [] {
      ImGuiIO& io = ImGui::GetIO();
      io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;  // NOLINT(bugprone-signed-bitwise)
      io.DisplaySize = ImVec2(-1, 100);  // NewFrame asserts on a negative display size
      io.DeltaTime = 1.0F / 60.0F;
      ImGui::NewFrame();
    });
  }

  LogCapture logs_;
};

void FailAnAssert() {
  IM_ASSERT(false && "still trapped");
}

TEST_F(ImGuiAssertTrapTest, TurnsAFailedAssertIntoAnError) {
  const Expected<void> result = FailInNewFrame();
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kInternal);
  EXPECT_NE(result.error().message.find("DisplaySize"), std::string::npos)
      << result.error().message;
  EXPECT_NE(result.error().context.find("imgui.cpp:"), std::string::npos) << result.error().context;
}

TEST_F(ImGuiAssertTrapTest, LogsTheFailedAssertAndTheProcessSurvives) {
  (void)FailInNewFrame();  // the broken context has been destroyed
  ASSERT_EQ(logs_.Entries().size(), 1U);
  EXPECT_EQ(logs_.Entries()[0].level, LogLevel::kError);
  EXPECT_EQ(logs_.Entries()[0].source, LogSource::kImGuiAssert);
}

TEST_F(ImGuiAssertTrapTest, SurvivesAnAssertInTheMiddleOfAWindow) {
  const ImGuiContextScope scope(logs_);
  const CurrentContextGuard active = scope.Activate();
  const Expected<void> result = RunTrappingAsserts(logs_, [] {
    ImGuiIO& io = ImGui::GetIO();
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;  // NOLINT(bugprone-signed-bitwise)
    io.DisplaySize = ImVec2(100, 100);
    io.DeltaTime = 1.0F / 60.0F;
    ImGui::NewFrame();
    ImGui::Begin("Story");
    ImGui::Text("before");
    IM_ASSERT(false && "a story bug");
  });
  ASSERT_FALSE(result);
  EXPECT_NE(result.error().message.find("a story bug"), std::string::npos);
}

TEST_F(ImGuiAssertTrapTest, PassesThroughWhenNothingFails) {
  const ImGuiContextScope scope(logs_);
  const CurrentContextGuard active = scope.Activate();
  EXPECT_TRUE(RunTrappingAsserts(logs_, [] { ImGui::GetStyle().Alpha = 1.0F; }));
  EXPECT_TRUE(logs_.Entries().empty());
}

TEST_F(ImGuiAssertTrapTest, RestoresThePreviousHandler) {
  {
    const ImGuiAssertTrap outer;
    {
      const ImGuiAssertTrap inner;
    }
    EXPECT_THROW(FailAnAssert(), ImGuiAssertError);
  }
}

TEST(ImGuiAssertError, NamesTheExpressionAndLocation) {
  const ImGuiAssertError failure("x > 0", "widget.cpp", 42);
  EXPECT_EQ(failure.ToError(), (Error{.code = ErrorCode::kInternal,
                                      .message = "ImGui assertion failed: x > 0",
                                      .context = "widget.cpp:42"}));
  EXPECT_STREQ(failure.what(), "ImGui assertion failed: x > 0 (widget.cpp:42)");
}

}  // namespace
}  // namespace dsb::harness
