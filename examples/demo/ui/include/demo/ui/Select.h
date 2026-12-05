#pragma once

#include <array>
#include <span>
#include <string_view>

namespace demo::ui {

/// The options of a Select that names none.
inline constexpr std::array<std::string_view, 5> kSelectDefaultOptions{
    "Austria", "Czechia", "Germany", "Hungary", "Poland"};

struct SelectProps {
  std::string_view label = "Country";
  std::span<const std::string_view> options = kSelectDefaultOptions;
  int selected = -1;  ///< The chosen option's index; -1 shows the placeholder.
  std::string_view placeholder = "Choose a country";
  bool disabled = false;
  float width = 240.0F;  ///< In logical pixels; 0 fills the available width.
};

struct SelectResult {
  bool changed = false;  ///< The user chose another option this frame.
  int selected = -1;     ///< The choice after this frame: write it back into the props.
  bool open = false;     ///< The option list is open.
};

/// A field that opens a list of options and shows the chosen one, with its label above. Use it
/// for longer lists than a radio group holds. A choice too long for the field ends in an
/// ellipsis and shows in full in a tooltip; the list grows to fit its longest option. The
/// select is controlled: it shows `selected` and reports a new choice in the result. `id` is
/// the Dear ImGui id, unique in the window ("##country").
SelectResult Select(const char* id, const SelectProps& props = {});

template <class V>
void Describe(SelectProps& p, V& v) {
  v.field("label", p.label).doc("Names the choice; empty draws no label.");
  v.field("options", p.options);
  v.field("selected", p.selected).range(-1, 50).doc("The chosen option's index; -1 is none.");
  v.field("placeholder", p.placeholder).doc("Shown until something is chosen.");
  v.field("disabled", p.disabled);
  v.field("width", p.width).range(0, 600).unit("px").doc("0 fills the available width.");
}

}  // namespace demo::ui
