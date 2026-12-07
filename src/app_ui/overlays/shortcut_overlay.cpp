#include "overlays/shortcut_overlay.h"

#include <algorithm>
#include <cstddef>
#include <span>
#include <string>

#include <imgui.h>

#include "dsb/assets/icons_lucide.h"
#include "dsb/base/strings.h"

#include "imgui_flags.h"
#include "widgets/icon_button.h"
#include "widgets/key_hint.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr const char* kPopupId = "##shortcut-sheet";
// Unscaled pixels, and the share of the workbench's height above the sheet.
constexpr float kWidth = 760.0F;
constexpr float kTop = 0.1F;
constexpr float kPadding = 20.0F;
constexpr float kColumnGap = 40.0F;
constexpr float kKeyGap = 4.0F;
constexpr float kLineGap = 12.0F;  // at least, between a line's action and its keys
constexpr float kGroupGap = 18.0F;

// The title and the close button; returns whether the button was clicked.
bool DrawHeader(const Tokens& tokens) {
  const float padding = tokens.Px(kPadding);
  const float close_x = ImGui::GetWindowWidth() - padding - ImGui::GetFrameHeight();
  ImGui::SetCursorPos(ImVec2(padding, padding * 0.75F));
  {
    const FontScope font(tokens.fonts.semibold, type_size::kHeading3);
    ImGui::AlignTextToFramePadding();
    // Cut before the button: on a phone at twice the size the title would run under it.
    const float room = close_x - padding - tokens.Px(kLineGap);
    ImGui::TextUnformatted(FitToWidth("Keyboard shortcuts", room).c_str());
  }
  ImGui::SameLine();
  ImGui::SetCursorPosX(close_x);
  const bool close =
      IconButton(tokens, "##close", icons::kX,
                 {.tooltip = "Close", .keys = FormatChord(shortcut::kShortcutOverlay)});
  ImGui::Dummy(ImVec2(0.0F, padding * 0.5F));
  return close;
}

// The width of a line's key caps, side by side.
float KeysWidth(const Tokens& tokens, const ShortcutLine& line) {
  float width = 0.0F;
  for (const std::string& keys : line.keys) {
    width += KeyHintSize(tokens, keys).x + tokens.Px(kKeyGap);
  }
  return std::max(width - tokens.Px(kKeyGap), 0.0F);
}

// What the widest line needs: its action, the gap and its keys.
float WidestLine(const Tokens& tokens, std::span<const ShortcutGroup> groups) {
  float widest = 0.0F;
  for (const ShortcutGroup& group : groups) {
    for (const ShortcutLine& line : group.lines) {
      const float action = ImGui::CalcTextSize(line.action.c_str()).x;
      widest = std::max(widest, action + tokens.Px(kLineGap) + KeysWidth(tokens, line));
    }
  }
  return widest;
}

// The keys of a line as key caps, ending at the column's right edge.
void DrawKeys(const Tokens& tokens, const ShortcutLine& line, float right) {
  ImGui::SameLine();
  ImGui::SetCursorScreenPos(ImVec2(right - KeysWidth(tokens, line), ImGui::GetCursorScreenPos().y));
  for (const std::string& keys : line.keys) {
    KeyHint(tokens, keys);
    ImGui::SameLine(0.0F, tokens.Px(kKeyGap));
  }
  ImGui::NewLine();
}

void DrawGroup(const Tokens& tokens, const ShortcutGroup& group) {
  {
    const FontScope font(tokens.fonts.semibold, type_size::kCaption);
    Text(tokens, ToUpperAscii(group.title), TextTone::kMuted);
  }
  const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
  for (const ShortcutLine& line : group.lines) {
    ImGui::AlignTextToFramePadding();
    // Cut where a narrow sheet would put it under its keys.
    const float room =
        right - ImGui::GetCursorScreenPos().x - KeysWidth(tokens, line) - tokens.Px(kLineGap);
    Text(tokens, FitToWidth(line.action, room), TextTone::kSecondary);
    DrawKeys(tokens, line, right);
  }
  ImGui::Dummy(ImVec2(0.0F, tokens.Px(kGroupGap)));
}

// Two columns when the widest line fits in either, else one: a phone's sheet is too narrow.
void DrawColumns(const Tokens& tokens, std::span<const ShortcutGroup> groups) {
  const float padding = tokens.Px(kPadding);
  ImGui::Dummy(ImVec2(0.0F, padding * 0.5F));
  ImGui::SetCursorPosX(padding);
  // Half the gap on each side of the inner border, none at the outer edges.
  const StyleScope cell_padding(ImGuiStyleVar_CellPadding,
                                ImVec2(tokens.Px(kColumnGap) * 0.5F, 0.0F));
  const StyleScope spacing(ImGuiStyleVar_ItemSpacing, ImVec2(tokens.Px(8.0F), tokens.Px(2.0F)));
  const float width = ImGui::GetWindowWidth() - (2.0F * padding);
  const bool two = (2.0F * WidestLine(tokens, groups)) + tokens.Px(kColumnGap) <= width;
  const std::size_t split = two ? SplitColumns(groups) : groups.size();
  if (ImGui::BeginTable(
          two ? "columns" : "column", two ? 2 : 1,
          CombineFlags(ImGuiTableFlags_SizingStretchSame, ImGuiTableFlags_NoPadOuterX),
          ImVec2(width, 0.0F))) {
    ImGui::TableNextColumn();
    for (std::size_t index = 0; index < groups.size(); ++index) {
      if (index == split) {
        ImGui::TableNextColumn();
      }
      DrawGroup(tokens, groups[index]);
    }
    ImGui::EndTable();
  }
  ImGui::Dummy(ImVec2(0.0F, padding * 0.25F));
}

}  // namespace

void ShortcutOverlay::Draw(const AppContext& app) {
  if (gate_.Opening()) {
    groups_ = BuildShortcutSheet(app.commands->All());
  }
  const Tokens& tokens = *app.tokens;
  PlaceOverlay(tokens, kWidth, kTop);
  const OverlayLook look(tokens);
  if (!gate_.Begin(kPopupId)) {
    return;
  }
  const bool close = DrawHeader(tokens);
  OverlayDivider(tokens);
  DrawColumns(tokens, groups_);
  gate_.End(close || gate_.ShouldClose());
}

}  // namespace dsb::app_ui
