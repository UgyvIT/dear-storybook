#pragma once

#include <string_view>

namespace demo::ui {

struct TextFieldProps {
  std::string_view label = "Project name";
  std::string_view value{};
  std::string_view placeholder = "e.g. Northwind";  ///< Shown while the value is empty.
  std::string_view helper{};                        ///< A hint under the field.
  std::string_view error{};  ///< Replaces the helper and outlines the field in the danger tone.
  bool disabled = false;
  bool password = false;  ///< Hides the characters.
  int maxLength = 0;      ///< The most characters the field takes; 0 is no limit.
  float width = 280.0F;   ///< In logical pixels; 0 fills the available width.
};

struct TextFieldResult {
  bool changed = false;  ///< The user edited the value this frame.
  /// The value after this frame. It views a buffer the field keeps for its id until the next
  /// call with that id: write it back into the props, or copy it.
  std::string_view value{};
  bool active = false;  ///< The field is being edited.
};

/// A single-line text input with its label above and a helper or error line below. The field
/// is controlled: it shows `value` and reports edits in the result. With `maxLength`, a counter
/// joins the line below. `id` is the Dear ImGui id, unique in the window ("##project").
TextFieldResult TextField(const char* id, const TextFieldProps& props = {});

template <class V>
void Describe(TextFieldProps& p, V& v) {
  v.field("label", p.label).doc("Names the value; empty draws no label.");
  v.field("value", p.value);
  v.field("placeholder", p.placeholder).doc("An example of the value, not its label.");
  v.field("helper", p.helper).doc("A hint under the field: format, purpose, limits.");
  v.field("error", p.error).doc("What is wrong and how to fix it; replaces the helper.");
  v.field("disabled", p.disabled);
  v.field("password", p.password).doc("Hides the characters as they are typed.");
  v.field("maxLength", p.maxLength).range(0, 200).doc("Adds a counter; 0 is no limit.");
  v.field("width", p.width).range(0, 600).unit("px").doc("0 fills the available width.");
}

}  // namespace demo::ui
