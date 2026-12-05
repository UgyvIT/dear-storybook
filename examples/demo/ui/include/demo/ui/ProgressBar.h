#pragma once

#include <string_view>

#include "demo/ui/Tone.h"

namespace demo::ui {

struct ProgressBarProps {
  float value = 0.0F;  ///< From 0 to 1.
  std::string_view label = "Uploading files";
  Tone tone = Tone::Neutral;   ///< Neutral fills with the accent; the others with their colour.
  bool showPercent = true;     ///< Prints the value at the right end of the label line.
  bool indeterminate = false;  ///< Work of unknown length: a segment sweeps along the track.
  float height = 6.0F;         ///< Of the track, in logical pixels.
};

struct ProgressBarResult {
  bool hovered = false;
};

/// A track that fills as work progresses, with a label and the percentage above it. It fills
/// the available width. An indeterminate bar sweeps a segment along the track with Dear
/// ImGui's clock, and holds it still with reduced motion. `id` is the Dear ImGui id, unique in
/// the window ("##upload").
ProgressBarResult ProgressBar(const char* id, const ProgressBarProps& props = {});

template <class V>
void Describe(ProgressBarProps& p, V& v) {
  v.field("value", p.value).range(0, 1).step(0.01).doc("The share of the work done.");
  v.field("label", p.label).doc("What is in progress; empty draws no label line.");
  v.field("tone", p.tone).doc("Danger for work that is failing, Success once it is done.");
  v.field("showPercent", p.showPercent);
  v.field("indeterminate", p.indeterminate).doc("For work whose length is not known yet.");
  v.field("height", p.height).range(2, 24).unit("px");
}

}  // namespace demo::ui
