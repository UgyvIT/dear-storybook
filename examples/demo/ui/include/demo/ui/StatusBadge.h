#pragma once

#include <string_view>

#include "demo/ui/Tone.h"

namespace demo::ui {

struct StatusBadgeProps {
  std::string_view text = "Received";
  Tone tone = Tone::Info;
  bool filled = true;     ///< A tinted background; otherwise an outline.
  bool bold = false;      ///< Semibold text.
  float maxWidth = 0.0F;  ///< In logical pixels; 0 is no limit.
};

struct StatusBadgeResult {
  bool clicked = false;
  bool hovered = false;
  bool truncated = false;  ///< The text did not fit maxWidth.
};

/// A compact pill that names a status: a dot in the tone's colour, then the text. Text wider
/// than maxWidth ends in an ellipsis and shows in full in a tooltip. `id` is the Dear ImGui id,
/// unique in the window ("##status").
StatusBadgeResult StatusBadge(const char* id, const StatusBadgeProps& props = {});

template <class V>
void Describe(StatusBadgeProps& p, V& v) {
  v.field("text", p.text).doc("The status in words; colour alone never carries the meaning.");
  v.field("tone", p.tone).doc("The semantic colour.");
  v.field("filled", p.filled).doc("A tinted background; off draws an outline.");
  v.field("bold", p.bold).doc("Semibold text, for statuses that need attention.");
  v.field("maxWidth", p.maxWidth)
      .range(0, 400)
      .unit("px")
      .doc("Longer text ends in an ellipsis; 0 is no limit.");
}

}  // namespace demo::ui
