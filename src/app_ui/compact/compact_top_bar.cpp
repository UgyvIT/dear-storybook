#include "compact/compact_top_bar.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>

#include <imgui_internal.h>

#include "dsb/assets/icons_lucide.h"

#include "shortcuts.h"
#include "theme/color.h"
#include "widgets/icon_button.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr float kEdge = 8.0F;     // between the bar's ends and its parts
constexpr float kButton = 40.0F;  // a thumb's target
constexpr float kButtonGap = 2.0F;
constexpr float kTitleGap = 8.0F;      // between the title and the first button
constexpr float kTitlePadding = 8.0F;  // inside the title's tap highlight
constexpr float kLineGap = 1.0F;

// "Status badge" of "Display/Status badge".
std::string_view Leaf(std::string_view title) {
  const std::size_t slash = title.rfind('/');
  return slash == std::string_view::npos ? title : title.substr(slash + 1);
}

// `text` on one line from `min`, cut with an ellipsis where it would pass `right`.
void FittedText(ImVec2 min, float right, std::string_view text, const ImVec4& color) {
  const ColorScope tone(ImGuiCol_Text, color);
  ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), min,
                            ImVec2(right, min.y + ImGui::GetFontSize()), right, text.data(),
                            text.data() + text.size(), nullptr);
}

// The story's component in small type over its name; returns whether it was tapped.
bool DrawTitle(const AppContext& app, const TopBarLayout& layout) {
  const Tokens& tokens = *app.tokens;
  const Palette& p = *tokens.colors;
  const ImVec2 size(layout.title_max.x - layout.title_min.x,
                    layout.title_max.y - layout.title_min.y);
  if (size.x <= 0.0F) {
    return false;
  }
  ImGui::SetCursorScreenPos(layout.title_min);
  const bool tapped = ImGui::InvisibleButton("##story-title", size, ImGuiButtonFlags_EnableNav);
  if (ImGui::IsItemHovered() || ImGui::IsItemActive()) {
    ImGui::GetWindowDrawList()->AddRectFilled(layout.title_min, layout.title_max, ToU32(p.bg_hover),
                                              tokens.Px(metrics::kRadiusControl));
  }
  const float left = layout.title_min.x + tokens.Px(kTitlePadding);
  const float right = layout.title_max.x - tokens.Px(kTitlePadding);
  const StoryEntry* story = app.service->Stories().FindStory(app.state->selected_story_id);
  if (story == nullptr) {
    const FontScope font(tokens.fonts.regular, type_size::kHeading3);
    const float top = std::round(layout.title_min.y + ((size.y - ImGui::GetFontSize()) * 0.5F));
    FittedText(ImVec2(left, top), right, "No story", p.text_muted);
    return tapped;
  }
  const float caption = tokens.Px(type_size::kCaption);
  const float name = tokens.Px(type_size::kHeading3);
  const float top =
      std::round(layout.title_min.y + ((size.y - caption - tokens.Px(kLineGap) - name) * 0.5F));
  {
    const FontScope font(tokens.fonts.regular, type_size::kCaption);
    FittedText(ImVec2(left, top), right, Leaf(story->component->title), p.text_muted);
  }
  const FontScope font(tokens.fonts.semibold, type_size::kHeading3);
  FittedText(ImVec2(left, top + caption + tokens.Px(kLineGap)), right, story->name, p.text_primary);
  return tapped;
}

}  // namespace

TopBarLayout LayOutTopBar(const Tokens& tokens, ImVec2 min, ImVec2 max) {
  TopBarLayout layout;
  layout.button = tokens.Hit(kButton);
  const float y = std::round(min.y + ((max.y - min.y - layout.button) * 0.5F));
  float x = max.x - tokens.Px(kEdge);
  for (auto button = layout.buttons.rbegin(); button != layout.buttons.rend(); ++button) {
    x -= layout.button;
    *button = ImVec2(x, y);
    x -= tokens.Px(kButtonGap);
  }
  layout.title_min = ImVec2(min.x + tokens.Px(kEdge), y);
  layout.title_max = ImVec2(std::max(layout.title_min.x, x + tokens.Px(kButtonGap - kTitleGap)),
                            y + layout.button);
  return layout;
}

TopBarTap DrawCompactTopBar(const AppContext& app) {
  const Tokens& tokens = *app.tokens;
  const ImVec2 min = ImGui::GetWindowPos();
  const ImVec2 max(min.x + ImGui::GetWindowWidth(), min.y + ImGui::GetWindowHeight());
  // The parts reach closer to the edges than the bar's padding.
  ImGui::PushClipRect(min, max, false);
  const TopBarLayout layout = LayOutTopBar(tokens, min, max);
  TopBarTap tap = DrawTitle(app, layout) ? TopBarTap::kTitle : TopBarTap::kNone;
  ImGui::SetCursorScreenPos(layout.buttons[0]);
  if (IconButton(tokens, "##mode", icons::kPalette, {.tooltip = "Story mode", .size = kButton})) {
    tap = TopBarTap::kMode;
  }
  ImGui::SetCursorScreenPos(layout.buttons[1]);
  {
    const DisabledScope disabled(app.story->Session() == nullptr);
    const std::string restart_keys = FormatChord(shortcut::kRestartStory);
    if (IconButton(tokens, "##restart", icons::kRotateCw,
                   {.tooltip = "Restart story", .keys = restart_keys, .size = kButton})) {
      app.commands->Run("story.restart");
    }
  }
  ImGui::SetCursorScreenPos(layout.buttons[2]);
  const std::string palette_keys = FormatChord(shortcut::kCommandPalette);
  if (IconButton(tokens, "##palette", icons::kSearch,
                 {.tooltip = "Command palette", .keys = palette_keys, .size = kButton})) {
    app.commands->Run("workbench.command-palette");
  }
  ImGui::PopClipRect();
  return tap;
}

}  // namespace dsb::app_ui
