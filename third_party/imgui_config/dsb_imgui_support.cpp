#include "dsb_imgui_support.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>

namespace dsb {
namespace {

[[noreturn]] void PrintAndAbort(const char* expression, const char* file, int line) {
  std::fprintf(stderr, "Dear ImGui assertion failed: %s\n  at %s:%d\n", expression, file, line);
  std::fflush(stderr);
  std::abort();
}

std::atomic<ImGuiAssertHandler>& Handler() {
  static std::atomic<ImGuiAssertHandler> handler{nullptr};
  return handler;
}

}  // namespace

ImGuiAssertHandler SetImGuiAssertHandler(ImGuiAssertHandler handler) noexcept {
  return Handler().exchange(handler);
}

void ImGuiAssertFail(const char* expression, const char* file, int line) {
  if (const ImGuiAssertHandler handler = Handler().load()) {
    handler(expression, file, line);
    std::fprintf(stderr, "The Dear ImGui assertion handler returned; aborting.\n");
  }
  PrintAndAbort(expression, file, line);
}

}  // namespace dsb
