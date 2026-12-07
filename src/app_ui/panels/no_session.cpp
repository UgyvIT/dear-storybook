#include "panels/no_session.h"

#include <format>
#include <string>
#include <string_view>

#include "story_host.h"
#include "widgets/empty_state.h"

namespace dsb::app_ui {

void DrawNoSession(const AppContext& app, char32_t icon, std::string_view purpose) {
  if (app.story->Failure()) {
    static_cast<void>(EmptyState(
        *app.tokens,
        {.icon = icon, .title = "The story did not open", .body = "The canvas says why."}));
    return;
  }
  const std::string body = std::format("Pick a story in the sidebar to {}.", purpose);
  static_cast<void>(
      EmptyState(*app.tokens, {.icon = icon, .title = "No story selected", .body = body}));
}

}  // namespace dsb::app_ui
