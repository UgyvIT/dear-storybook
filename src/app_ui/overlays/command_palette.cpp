#include "overlays/command_palette.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <format>
#include <string>
#include <utility>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "imgui_flags.h"
#include "overlays/overlay_window.h"
#include "overlays/palette_row.h"
#include "shortcuts.h"
#include "theme/color.h"
#include "widgets/key_hint.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr const char* kPopupId = "##command-palette";
// Unscaled pixels, and the share of the workbench's height above the palette.
constexpr float kWidth = 600.0F;
constexpr float kTop = 0.14F;
constexpr float kFieldText = 16.0F;
constexpr float kFieldPadding = 16.0F;
constexpr float kListPadding = 6.0F;
constexpr float kFooterPadding = 12.0F;
constexpr float kHintGap = 6.0F;
constexpr float kHintGroupGap = 16.0F;
constexpr std::size_t kMaxRows = 50;
constexpr int kVisibleRows = 9;

// Up and Down in the field move the selection; the field owns those keys meanwhile, so
// keyboard navigation does not take the focus away from it. ImGui's callback type fixes the
// non-const parameter.
int OnFieldKey(ImGuiInputTextCallbackData* data) {  // NOLINT(misc-const-correctness)
  int& step = *static_cast<int*>(data->UserData);
  if (data->EventKey == ImGuiKey_UpArrow) {
    step = -1;
  } else if (data->EventKey == ImGuiKey_DownArrow) {
    step = 1;
  }
  return 0;
}

void Divider(const Tokens& tokens) {
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const float width = ImGui::GetContentRegionAvail().x;
  ImGui::GetWindowDrawList()->AddLine(ImVec2(min.x, min.y + 0.5F),
                                      ImVec2(min.x + width, min.y + 0.5F),
                                      ToU32(tokens.colors->border_subtle));
  ImGui::Dummy(ImVec2(width, 1.0F));
}

void Hint(const Tokens& tokens, std::string_view keys, std::string_view action) {
  KeyHint(tokens, keys);
  ImGui::SameLine(0.0F, tokens.Px(kHintGap));
  ImGui::AlignTextToFramePadding();
  const FontScope font(tokens.fonts.regular, type_size::kCaption);
  Text(tokens, action, TextTone::kMuted);
}

// The keys the palette answers to, along its bottom edge.
void DrawFooter(const Tokens& tokens) {
  Divider(tokens);
  const float padding = tokens.Px(kFooterPadding);
  ImGui::SetCursorScreenPos(ImVec2(ImGui::GetCursorScreenPos().x + padding,
                                   ImGui::GetCursorScreenPos().y + (padding * 0.5F)));
  Hint(tokens, assets::IconUtf8(icons::kArrowUp) + assets::IconUtf8(icons::kArrowDown), "Move");
  ImGui::SameLine(0.0F, tokens.Px(kHintGroupGap));
  Hint(tokens, "Enter", "Run");
  ImGui::SameLine(0.0F, tokens.Px(kHintGroupGap));
  Hint(tokens, "Esc", "Close");
  ImGui::Dummy(ImVec2(0.0F, padding * 0.5F));
}

}  // namespace

void CommandPalette::Toggle() noexcept {
  request_ = HasKeyboard() ? Request::kClose : Request::kOpen;
}

void CommandPalette::Start(const AppContext& app) {
  items_ = CollectPaletteItems(app.commands->All(), app.service->Stories());
  query_.clear();
  rows_ = RankPalette(items_, query_, kMaxRows);
  ranked_query_ = query_;
  selected_ = 0;
  focus_field_ = true;
  reveal_selected_ = true;
  ImGui::OpenPopup(kPopupId);
}

void CommandPalette::Draw(const AppContext& app) {
  const bool opening = request_ == Request::kOpen;
  if (opening) {
    Start(app);
  }
  const bool close_requested = request_ == Request::kClose;
  request_ = Request::kNone;
  const Tokens& tokens = *app.tokens;
  PlaceOverlay(tokens, kWidth, kTop);
  const OverlayLook look(tokens);
  if (!ImGui::BeginPopupModal(kPopupId, nullptr, kOverlayFlags)) {
    open_ = false;
    return;
  }
  open_ = true;
  std::optional<std::size_t> chosen = DrawContents(tokens);
  // The click that opened the palette from the toolbar is not a click beside it.
  const bool close = close_requested || ImGui::IsKeyPressed(ImGuiKey_Escape, false)
                     || ImGui::IsKeyChordPressed(shortcut::kCommandPalette)
                     || (!opening && ClickedOutsideWindow());
  if (close) {
    chosen.reset();
  }
  if (close || chosen) {
    ImGui::CloseCurrentPopup();
    open_ = false;
  }
  ImGui::EndPopup();
  if (chosen) {
    Run(app, items_.at(*chosen));
  }
}

std::optional<std::size_t> CommandPalette::DrawContents(const Tokens& tokens) {
  int step = 0;
  const bool submitted = DrawField(tokens, step);
  if (query_ != ranked_query_) {
    rows_ = RankPalette(items_, query_, kMaxRows);
    ranked_query_ = query_;
    selected_ = 0;
    reveal_selected_ = true;
  }
  Move(step);
  Divider(tokens);
  const std::optional<std::size_t> clicked = DrawRows(tokens);
  DrawFooter(tokens);
  if (clicked) {
    return clicked;
  }
  if (submitted && !rows_.empty()) {
    return rows_.at(static_cast<std::size_t>(selected_)).item;
  }
  return std::nullopt;
}

bool CommandPalette::DrawField(const Tokens& tokens, int& step) {
  const FontScope font(tokens.fonts.regular, kFieldText);
  const std::string magnifier = assets::IconUtf8(icons::kSearch);
  const float padding = tokens.Px(kFieldPadding);
  const float indent = padding + ImGui::CalcTextSize(magnifier.c_str()).x + tokens.Px(10.0F);
  const ImVec2 min = ImGui::GetCursorScreenPos();
  if (focus_field_) {
    ImGui::SetKeyboardFocusHere();
    focus_field_ = false;
  }
  ImGui::SetNextItemWidth(-FLT_MIN);
  const ColorScope clear({{ImGuiCol_FrameBg, WithAlpha(tokens.colors->bg_raised, 0.0F)},
                          {ImGuiCol_FrameBgHovered, WithAlpha(tokens.colors->bg_raised, 0.0F)},
                          {ImGuiCol_FrameBgActive, WithAlpha(tokens.colors->bg_raised, 0.0F)}});
  const StyleScope frame_padding(ImGuiStyleVar_FramePadding, ImVec2(indent, padding * 0.85F));
  const StyleScope border(ImGuiStyleVar_FrameBorderSize, 0.0F);
  const bool submitted = ImGui::InputTextWithHint(
      "##query", "Search commands and stories", &query_,
      CombineFlags(ImGuiInputTextFlags_EnterReturnsTrue, ImGuiInputTextFlags_CallbackHistory),
      OnFieldKey, &step);
  // The field is the palette's one focus and the caret shows it; the nav ring around it would
  // only repeat that.
  ImGui::SetNavCursorVisible(false);
  const float height = ImGui::GetItemRectSize().y;
  const ImVec2 size = ImGui::CalcTextSize(magnifier.c_str());
  ImGui::GetWindowDrawList()->AddText(
      ImVec2(min.x + padding, std::round(min.y + ((height - size.y) * 0.5F))),
      ToU32(tokens.colors->text_muted), magnifier.c_str());
  return submitted;
}

void CommandPalette::Move(int step) {
  if (step == 0 || rows_.empty()) {
    return;
  }
  const int count = static_cast<int>(rows_.size());
  selected_ = (selected_ + step + count) % count;  // wraps at either end
  reveal_selected_ = true;
}

std::optional<std::size_t> CommandPalette::DrawRows(const Tokens& tokens) {
  const float padding = tokens.Px(kListPadding);
  const float row = PaletteRowHeight(tokens);
  if (rows_.empty()) {
    ImGui::Dummy(ImVec2(0.0F, padding));
    ImGui::SetCursorPosX(tokens.Px(kFieldPadding));
    ImGui::AlignTextToFramePadding();
    Text(tokens, std::format("Nothing matches \"{}\"", query_), TextTone::kMuted);
    ImGui::Dummy(ImVec2(0.0F, padding));
    return std::nullopt;
  }
  const int shown = std::min(static_cast<int>(rows_.size()), kVisibleRows);
  const float height = (static_cast<float>(shown) * row) + (2.0F * padding);
  const StyleScope window_padding(ImGuiStyleVar_WindowPadding, ImVec2(padding, padding));
  const StyleScope spacing(ImGuiStyleVar_ItemSpacing, ImVec2(0.0F, 0.0F));
  std::optional<std::size_t> clicked;
  if (ImGui::BeginChild("rows", ImVec2(0.0F, height), ImGuiChildFlags_AlwaysUseWindowPadding)) {
    const bool mouse_moved =
        ImGui::GetIO().MouseDelta.x != 0.0F || ImGui::GetIO().MouseDelta.y != 0.0F;
    for (int index = 0; std::cmp_less(index, rows_.size()); ++index) {
      const IdScope id(index);
      const PaletteRow& entry = rows_.at(static_cast<std::size_t>(index));
      const PaletteRowInput input =
          DrawPaletteRow(tokens, items_.at(entry.item), entry.match, index == selected_);
      if (index == selected_ && reveal_selected_) {
        ImGui::SetScrollHereY(0.5F);
      }
      if (input.hovered && mouse_moved) {
        selected_ = index;  // the mouse selects too, so Enter runs what it points at
      }
      if (input.pressed) {
        clicked = entry.item;
      }
    }
    reveal_selected_ = false;
  }
  ImGui::EndChild();
  return clicked;
}

void CommandPalette::Run(const AppContext& app, const PaletteItem& item) {
  if (item.kind == PaletteKind::kCommand) {
    app.commands->Run(item.target);
  } else {
    app.state->selected_story_id = item.target;
  }
}

}  // namespace dsb::app_ui
