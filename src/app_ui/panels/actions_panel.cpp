#include "panels/actions_panel.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <span>
#include <string>
#include <vector>

#include <imgui.h>

#include "panels/feed.h"
#include "panels/no_session.h"
#include "theme/color.h"
#include "widgets/badge.h"
#include "widgets/button.h"
#include "widgets/empty_state.h"
#include "widgets/scopes.h"
#include "widgets/text.h"
#include "widgets/tooltip.h"

namespace dsb::app_ui {
namespace {

// Unscaled pixels.
constexpr float kRowHeight = 28.0F;  // metrics::kControlRowHeight: one line of text and a badge
constexpr float kRowPadding = 6.0F;
constexpr float kGap = 8.0F;
constexpr float kNameShare = 0.6F;  // of the row's text room, at most, when there is a payload

using harness::ActionRecord;

bool SameAction(const ActionRecord& a, const ActionRecord& b) {
  return a.name == b.name && a.payload == b.payload;
}

std::string CountLabel(std::size_t count) {
  return std::format("{} {}", count, count == 1 ? "action" : "actions");
}

float CentredY(float top, float height, float content) {
  return std::round(top + ((height - content) * 0.5F));
}

// The count of actions shown and "Clear" at the right end; returns whether Clear was pressed.
bool DrawToolbar(const Tokens& tokens, std::size_t count) {
  ImGui::AlignTextToFramePadding();
  Text(tokens, CountLabel(count), TextTone::kMuted);
  ImGui::SameLine();
  const float button = ImGui::CalcTextSize("Clear").x + (2.0F * ImGui::GetStyle().FramePadding.x);
  ImGui::SetCursorPosX(ImGui::GetCursorPosX()
                       + std::max(0.0F, ImGui::GetContentRegionAvail().x - button));
  const DisabledScope disabled(count == 0);
  const bool clear = Button(tokens, "Clear", ButtonKind::kGhost);
  ItemTooltip(tokens, "Clear the list; the story keeps running");
  return clear;
}

// Where a row's text goes, between the time column and the badge.
struct RowSpan {
  float x;
  float end;
};

// Draws the name and the payload in `span`; returns whether the payload was cut.
bool DrawNameAndPayload(ImDrawList& list, const Tokens& t, const ActionRecord& action, RowSpan span,
                        ImVec2 row) {
  const float height = t.Px(kRowHeight);
  const float room = span.end - span.x;
  float x = span.x;
  {
    const FontScope semibold(t.fonts.semibold, type_size::kBody);
    const std::string name =
        FitToWidth(action.name, action.payload.empty() ? room : room * kNameShare);
    list.AddText(ImVec2(x, CentredY(row.y, height, ImGui::GetFontSize())),
                 ToU32(t.colors->text_primary), name.c_str());
    x += ImGui::CalcTextSize(name.c_str()).x + t.Px(kGap);
  }
  if (action.payload.empty() || x >= span.end) {
    return !action.payload.empty();
  }
  const FontScope mono(t.fonts.mono, type_size::kMono);
  const std::string payload = FitToWidth(action.payload, span.end - x);
  list.AddText(ImVec2(x, CentredY(row.y, height, ImGui::GetFontSize())),
               ToU32(t.colors->text_secondary), payload.c_str());
  return payload != action.payload;
}

// One run of actions: its newest action and, when repeated, a count badge.
void DrawRow(const Tokens& t, const ActionRecord& action, std::size_t count, float time_width) {
  const float height = t.Px(kRowHeight);
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const float width = ImGui::GetContentRegionAvail().x;
  const ImVec2 max(min.x + width, min.y + height);
  ImGui::InvisibleButton("##row", ImVec2(width, height));
  ImDrawList& list = *ImGui::GetWindowDrawList();
  if (ImGui::IsItemHovered()) {
    list.AddRectFilled(min, max, ToU32(t.colors->bg_hover), t.Px(metrics::kRadiusControl));
  }
  RowSpan span{.x = min.x + t.Px(kRowPadding), .end = max.x - t.Px(kRowPadding)};
  {
    const FontScope mono(t.fonts.mono, type_size::kMono);
    const std::string time = ActionTimeLabel(action.time);
    const float right = span.x + time_width;  // right-aligned, so the digits line up
    list.AddText(ImVec2(right - ImGui::CalcTextSize(time.c_str()).x,
                        CentredY(min.y, height, ImGui::GetFontSize())),
                 ToU32(t.colors->text_muted), time.c_str());
    span.x = right + t.Px(kGap);
  }
  const std::string repeats = RepeatLabel(count);
  if (!repeats.empty()) {
    const ImVec2 badge = BadgeSize(t, repeats);
    span.end -= badge.x;
    DrawBadge(list, ImVec2(span.end, CentredY(min.y, height, badge.y)), t, repeats);
    span.end -= t.Px(kGap);
  }
  if (DrawNameAndPayload(list, t, action, span, min)) {
    const FontScope mono(t.fonts.mono, type_size::kMono);
    ItemTooltip(t, action.payload);
  }
}

}  // namespace

void DrawActionList(const Tokens& tokens, std::span<const ActionRecord> actions) {
  if (actions.empty()) {
    return;
  }
  const std::vector<FeedRow> rows =
      FeedRows(actions, [](const ActionRecord& /*action*/) { return true; }, SameAction);
  float time_width = 0.0F;
  {
    // The newest action has the longest time, so every time fits its width.
    const FontScope mono(tokens.fonts.mono, type_size::kMono);
    time_width = ImGui::CalcTextSize(ActionTimeLabel(actions.back().time).c_str()).x;
  }
  if (BeginFeedList("##actions")) {
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(rows.size()), tokens.Px(kRowHeight));
    while (clipper.Step()) {
      for (int index = clipper.DisplayStart; index < clipper.DisplayEnd; ++index) {
        const IdScope id(index);
        const FeedRow& row = rows[static_cast<std::size_t>(index)];
        DrawRow(tokens, actions[row.newest], row.count, time_width);
      }
    }
  }
  EndFeedList();
}

std::string ActionTimeLabel(double seconds) {
  return std::format("{:.2f}s", seconds);
}

std::span<const ActionRecord> ActionsPanel::Shown(const harness::StorySession& session) const {
  const harness::ActionLog& log = session.Actions();
  const std::span<const ActionRecord> entries = log.Entries();
  if (log.Run() != run_) {
    return entries;
  }
  const std::size_t first = cleared_ > log.Dropped() ? cleared_ - log.Dropped() : 0;
  return entries.subspan(std::min(first, entries.size()));
}

void ActionsPanel::Clear(const harness::StorySession& session) {
  run_ = session.Actions().Run();
  cleared_ = session.Actions().Total();
}

void ActionsPanel::Track(const harness::StorySession& session) {
  // The panel may have been hidden while the story restarted and reported more than it had
  // before: only the run tells that apart from more of the same.
  if (session.Actions().Run() != run_) {
    run_ = session.Actions().Run();
    cleared_ = 0;
  }
}

void ActionsPanel::Draw(AppContext& app) {
  const Tokens& tokens = *app.tokens;
  const harness::StorySession* session = app.story->Session();
  if (session == nullptr) {
    DrawNoSession(app, icons::kZap, "see its actions");
    return;
  }
  Track(*session);
  std::span<const ActionRecord> shown = Shown(*session);
  if (DrawToolbar(tokens, shown.size())) {
    Clear(*session);
    shown = {};
  }
  FeedToolbarRule(tokens);
  if (shown.empty()) {
    static_cast<void>(
        EmptyState(tokens, {.icon = icons::kZap,
                            .title = "No actions yet",
                            .body = "Interact with the component to see actions here."}));
    return;
  }
  DrawActionList(tokens, shown);
}

}  // namespace dsb::app_ui
