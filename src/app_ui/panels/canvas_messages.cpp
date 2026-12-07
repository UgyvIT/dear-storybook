#include "panels/canvas_messages.h"

#include <algorithm>
#include <string>
#include <string_view>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "theme/color.h"
#include "widgets/button.h"
#include "widgets/empty_state.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr float kCardWidth = 420.0F;
constexpr std::string_view kRestart = "Restart story";
constexpr std::string_view kCopy = "Copy error";
constexpr float kCardTop = 48.0F;

void DrawFailureTitle(const Tokens& tokens) {
  const ColorScope danger(ImGuiCol_Text, tokens.colors->danger);
  const FontScope font(tokens.fonts.semibold, type_size::kHeading3);
  const std::string title = assets::IconUtf8(icons::kTriangleAlert) + "  This story failed";
  ImGui::TextUnformatted(title.c_str());
}

}  // namespace

void DrawNoStory(const AppContext& app) {
  EmptyState(*app.tokens, {.icon = icons::kPanelLeft,
                           .title = "No story selected",
                           .body = "Pick a story in the sidebar to see it here, live."});
}

void DrawFailure(const AppContext& app, const CanvasArea& area) {
  const Tokens& tokens = *app.tokens;
  const Error& error = app.story->Failure().value_or(Error{});
  const float width = std::min(tokens.Px(kCardWidth), area.Size().x - tokens.Px(32.0F));
  ImGui::SetCursorScreenPos(
      ImVec2(area.Centre().x - (width * 0.5F), area.min.y + tokens.Px(kCardTop)));
  const ColorScope colors({{ImGuiCol_ChildBg, tokens.colors->bg_raised},
                           {ImGuiCol_Border, tokens.colors->border_strong}});
  const StyleScope rounding(ImGuiStyleVar_ChildRounding, tokens.Px(metrics::kRadiusPanel));
  const StyleScope padding(ImGuiStyleVar_WindowPadding, ImVec2(tokens.Px(16.0F), tokens.Px(14.0F)));
  if (ImGui::BeginChild("failure", ImVec2(width, 0.0F),
                        ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders)) {
    DrawFailureTitle(tokens);
    WrappedText(tokens, error.message, TextTone::kPrimary);
    if (!error.context.empty()) {
      MonoText(tokens, error.context, TextTone::kMuted);
    }
    ImGui::Spacing();
    // The buttons wrap: on a phone at twice the size the card is narrower than both in a row.
    const float room = ImGui::GetContentRegionAvail().x;
    float line = 0.0F;
    // A story that did not open has nothing to restart: its story, mode or props failed.
    if (app.story->Session() != nullptr) {
      FlowButton(ButtonWidth(tokens, kRestart, ButtonKind::kPrimary, icons::kRotateCw), room, line);
      if (Button(tokens, kRestart, ButtonKind::kPrimary, icons::kRotateCw)) {
        app.story->Restart();
      }
    }
    FlowButton(ButtonWidth(tokens, kCopy, ButtonKind::kSecondary, icons::kCopy), room, line);
    if (Button(tokens, kCopy, ButtonKind::kSecondary, icons::kCopy)) {
      ImGui::SetClipboardText(error.ToString().c_str());
    }
  }
  ImGui::EndChild();
}

}  // namespace dsb::app_ui
