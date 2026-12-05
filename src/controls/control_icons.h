#pragma once

#include <imgui.h>

namespace dsb::controls {

/// The glyphs of the controls' small buttons. They are drawn as shapes, not taken from a font,
/// so they look the same whatever fonts the host loads.
enum class Icon {
  kReset,   ///< An anticlockwise arrow.
  kRemove,  ///< A cross.
  kAdd,     ///< A plus.
  kGrip,    ///< Two columns of three dots, the drag handle.
};

/// Draws `icon` centred in a square of side `size`.
void DrawIcon(ImDrawList& draw, Icon icon, ImVec2 centre, float size, ImU32 colour);

/// The side of an icon button: the frame height, so it lines up with the editors.
[[nodiscard]] float IconButtonSize();

/// A square, borderless button showing `icon`, muted until hovered, with `tooltip`. It takes
/// keyboard focus like any button and shows the focus ring. True when pressed.
bool IconButton(const char* id, Icon icon, const char* tooltip);

}  // namespace dsb::controls
