#pragma once

#include <string_view>

namespace demo::ui {

struct SliderProps {
  std::string_view label = "Volume";
  float value = 40.0F;
  float min = 0.0F;
  float max = 100.0F;
  float step = 0.0F;        ///< The value snaps to multiples of it from min; 0 is continuous.
  std::string_view unit{};  ///< Printed after the value, such as "%" or "ms".
  bool showValue = true;    ///< Prints the value at the right end of the label line.
  bool disabled = false;
};

struct SliderResult {
  bool changed = false;  ///< The user moved the slider this frame.
  float value = 0.0F;    ///< The value after this frame: write it back into the props.
  bool active = false;   ///< The thumb is being dragged.
};

/// A track with a thumb for choosing a number in a range, with its label and value above. It
/// fills the available width. A click on the track moves the thumb there, a drag moves it
/// along. The slider is controlled: it shows
/// `value` and reports moves in the result. `id` is the Dear ImGui id, unique in the window
/// ("##volume").
SliderResult Slider(const char* id, const SliderProps& props = {});

template <class V>
void Describe(SliderProps& p, V& v) {
  v.field("label", p.label).doc("Names the value; empty draws no label.");
  v.field("value", p.value);
  v.field("min", p.min);
  v.field("max", p.max);
  v.field("step", p.step).range(0, 100).doc("Snaps the value; 0 is continuous.");
  v.field("unit", p.unit).doc("Printed after the value, with a space: \"40 %\".");
  v.field("showValue", p.showValue).doc("Prints the value above the right end of the track.");
  v.field("disabled", p.disabled);
}

}  // namespace demo::ui
