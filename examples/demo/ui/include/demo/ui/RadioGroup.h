#pragma once

#include <array>
#include <span>
#include <string_view>

namespace demo::ui {

/// The options of a RadioGroup that names none.
inline constexpr std::array<std::string_view, 3> kRadioGroupDefaultOptions{
    "Standard shipping", "Express shipping", "Pick up in store"};

struct RadioGroupProps {
  std::string_view label = "Delivery";
  std::span<const std::string_view> options = kRadioGroupDefaultOptions;
  int selected = 0;  ///< The index of the chosen option; -1 chooses none.
  bool horizontal = false;
  bool disabled = false;
};

struct RadioGroupResult {
  bool changed = false;  ///< The user chose another option this frame.
  int selected = -1;     ///< The choice after this frame: write it back into the props.
  int hovered = -1;      ///< The option under the mouse, or -1.
};

/// A labelled set of mutually exclusive options, one radio button each. Use it for two to about
/// seven options that should all stay visible; a Select suits longer lists. The group is
/// controlled: it shows `selected` and reports a new choice in the result. `id` is the Dear
/// ImGui id, unique in the window ("##delivery").
RadioGroupResult RadioGroup(const char* id, const RadioGroupProps& props = {});

template <class V>
void Describe(RadioGroupProps& p, V& v) {
  v.field("label", p.label).doc("Names the choice; empty draws no label.");
  v.field("options", p.options).doc("Short, parallel phrases.");
  v.field("selected", p.selected).range(-1, 20).doc("The chosen option's index; -1 is none.");
  v.field("horizontal", p.horizontal).doc("Options side by side: for two or three short ones.");
  v.field("disabled", p.disabled);
}

}  // namespace demo::ui
