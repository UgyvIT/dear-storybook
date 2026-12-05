#pragma once

#include <string_view>

#include "demo/ui/Size.h"

namespace demo::ui {

/// How much a button stands out.
enum class ButtonVariant {
  Primary,    ///< The main action of a view; one per view.
  Secondary,  ///< Every other action.
  Ghost,      ///< Low-emphasis actions in toolbars and dense layouts.
  Danger,     ///< Actions that destroy data.
};

struct ButtonProps {
  std::string_view label = "Save changes";
  ButtonVariant variant = ButtonVariant::Primary;
  Size size = Size::Medium;
  std::string_view icon{};  ///< One UTF-8 glyph from the host's icon font, before the label.
  bool disabled = false;
  bool loading = false;    ///< A spinner replaces the icon, and clicks are ignored.
  bool fullWidth = false;  ///< Fills the available width.
};

struct ButtonResult {
  bool clicked = false;
  bool hovered = false;
};

/// A push button. `id` is the Dear ImGui id, unique in the window ("##save"); the label is not
/// part of it, so the label may change without the button losing its state. A label wider
/// than the button ends in an ellipsis and shows in full in a tooltip; without a label the
/// button is a square around its icon. Keyboard focus shows the theme's focus ring.
ButtonResult Button(const char* id, const ButtonProps& props = {});

/// The width Button takes for `props` without fullWidth, for layouts that place a button before
/// drawing it: centred, or aligned to the right.
[[nodiscard]] float ButtonWidth(const ButtonProps& props);

template <class V>
void Describe(ButtonProps& p, V& v) {
  v.field("label", p.label).doc("The action as a verb: 'Save changes', not 'OK'.");
  v.field("variant", p.variant).doc("Primary for the main action of a view, one per view.");
  v.field("size", p.size);
  v.field("icon", p.icon).doc("One glyph from the host's icon font, drawn before the label.");
  v.field("disabled", p.disabled);
  v.field("loading", p.loading).doc("Shows a spinner and ignores clicks while work runs.");
  v.field("fullWidth", p.fullWidth).doc("Fills the available width.");
}

}  // namespace demo::ui
