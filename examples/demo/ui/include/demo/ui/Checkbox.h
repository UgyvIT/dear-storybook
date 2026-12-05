#pragma once

#include <string_view>

namespace demo::ui {

struct CheckboxProps {
  std::string_view label = "Email me about new releases";
  bool checked = false;
  bool indeterminate = false;  ///< Some, not all, of the items it stands for are checked.
  bool disabled = false;
  std::string_view description{};  ///< A second, quieter line under the label.
};

struct CheckboxResult {
  bool changed = false;  ///< The user toggled the box this frame.
  bool checked = false;  ///< The value after this frame: write it back into the props.
  bool hovered = false;
};

/// A box that turns an option on or off, with its label beside it. The checkbox is controlled:
/// it shows `checked` and reports a toggle in the result, so the caller stores the new value.
/// A click anywhere on the box, the label or the description toggles it; an indeterminate box
/// becomes checked. `id` is the Dear ImGui id, unique in the window ("##newsletter").
CheckboxResult Checkbox(const char* id, const CheckboxProps& props = {});

template <class V>
void Describe(CheckboxProps& p, V& v) {
  v.field("label", p.label).doc("What checking the box turns on, as a statement.");
  v.field("checked", p.checked);
  v.field("indeterminate", p.indeterminate)
      .doc("Shows a dash: some of the items the box stands for are checked. Wins over checked.");
  v.field("disabled", p.disabled);
  v.field("description", p.description).doc("A quieter second line under the label.");
}

}  // namespace demo::ui
