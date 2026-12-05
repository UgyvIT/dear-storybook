#include <exception>
#include <string>
#include <utility>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb_imgui_support.h"

namespace dsb {
namespace {

struct AssertionFailure : std::exception {
  AssertionFailure(std::string expression_text, std::string file_name, int line_number)
      : expression(std::move(expression_text)), file(std::move(file_name)), line(line_number) {}
  [[nodiscard]] const char* what() const noexcept override { return expression.c_str(); }

  std::string expression;
  std::string file;
  int line = 0;
};

void ThrowingHandler(const char* expression, const char* file, int line) {
  throw AssertionFailure{expression, file, line};
}

void ReturningHandler(const char* /*expression*/, const char* /*file*/, int /*line*/) {}

// Installs a handler for one test and restores the previous one.
class ScopedAssertHandler {
 public:
  explicit ScopedAssertHandler(ImGuiAssertHandler handler)
      : previous_(SetImGuiAssertHandler(handler)) {}
  ScopedAssertHandler(const ScopedAssertHandler&) = delete;
  ScopedAssertHandler& operator=(const ScopedAssertHandler&) = delete;
  ScopedAssertHandler(ScopedAssertHandler&&) = delete;
  ScopedAssertHandler& operator=(ScopedAssertHandler&&) = delete;
  ~ScopedAssertHandler() { SetImGuiAssertHandler(previous_); }

 private:
  ImGuiAssertHandler previous_;
};

TEST(ImGuiAssert, RoutesFailedImGuiAssertionsToTheHandler) {
#ifndef DSB_IMGUI_CONFIG
  GTEST_SKIP() << "built with DSB_DETERMINISTIC_IMGUI=OFF: IM_ASSERT is ImGui's own";
#endif
  const ScopedAssertHandler handler(&ThrowingHandler);
  ImGuiContext* const previous = ImGui::GetCurrentContext();
  ImGui::SetCurrentContext(nullptr);
  try {
    (void)ImGui::GetIO();  // asserts: there is no current context
    ADD_FAILURE() << "ImGui::GetIO() did not assert";
  } catch (const AssertionFailure& failure) {
    EXPECT_NE(failure.expression.find("No current context"), std::string::npos);
    EXPECT_TRUE(failure.file.ends_with("imgui.cpp")) << failure.file;
    EXPECT_GT(failure.line, 0);
  }
  ImGui::SetCurrentContext(previous);
}

TEST(ImGuiAssert, ReturnsThePreviousHandler) {
  const ScopedAssertHandler outer(&ThrowingHandler);
  EXPECT_EQ(SetImGuiAssertHandler(&ReturningHandler), &ThrowingHandler);
  EXPECT_EQ(SetImGuiAssertHandler(nullptr), &ReturningHandler);
  EXPECT_EQ(SetImGuiAssertHandler(&ThrowingHandler), nullptr);
}

TEST(ImGuiAssertDeathTest, DefaultHandlerPrintsAndAborts) {
  EXPECT_DEATH(
      {
        SetImGuiAssertHandler(nullptr);
        ImGuiAssertFail("x > 0", "widget.cpp", 12);
      },
      "Dear ImGui assertion failed: x > 0\n  at widget.cpp:12");
}

TEST(ImGuiAssertDeathTest, AbortsWhenTheHandlerReturns) {
  EXPECT_DEATH(
      {
        SetImGuiAssertHandler(&ReturningHandler);
        ImGuiAssertFail("x > 0", "widget.cpp", 12);
      },
      "handler returned");
}

}  // namespace
}  // namespace dsb
