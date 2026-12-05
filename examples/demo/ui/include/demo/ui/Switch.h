#pragma once

#include <string_view>

#include "demo/ui/Size.h"

namespace demo::ui {

struct SwitchProps {
  std::string_view label = "Automatic updates";
  bool on = false;
  bool disabled = false;
  Size size = Size::Medium;
};

struct SwitchResult {
  bool changed = false;  ///< The user flipped the switch this frame.
  bool on = false;       ///< The value after this frame: write it back into the props.
  bool hovered = false;
};

/// A switch for a setting that takes effect at once, with its label beside it. Use a checkbox
/// instead for options that a form submits later. The switch is controlled: it shows `on` and
/// reports a flip in the result, so the caller stores the new value. `id` is the Dear ImGui id,
/// unique in the window ("##updates").
SwitchResult Switch(const char* id, const SwitchProps& props = {});

template <class V>
void Describe(SwitchProps& p, V& v) {
  v.field("label", p.label).doc("The setting the switch controls, without 'on' or 'off'.");
  v.field("on", p.on);
  v.field("disabled", p.disabled);
  v.field("size", p.size).doc("Small fits dense settings lists and table rows.");
}

}  // namespace demo::ui
